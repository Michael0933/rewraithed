"""Prepare and install optional Uncut data for an existing Android installation (Windows)."""
import argparse
import hashlib
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import tarfile

ROOT = Path(__file__).resolve().parents[1]


def compile_helper(work):
    shared = ROOT / "port/shared"
    sources = [ROOT / "port/android/prepare_uncut.c"]
    sources.extend(shared / (name + ".c") for name in
                   ("game_folders", "proto_disc", "area_convert", "lost_levels", "defiance_level",
                    "subtitle_files", "settings"))
    cl = ["cl", "/nologo", "/O2", "/std:c11", "/D_CRT_SECURE_NO_WARNINGS",
          "/I" + str(shared), *sources, "advapi32.lib", "user32.lib", "/Fe:prepare.exe"]
    if shutil.which("cl"):
        subprocess.run(cl, cwd=work, check=True)
    else:
        finder = Path(os.environ["ProgramFiles(x86)"]) / "Microsoft Visual Studio/Installer/vswhere.exe"
        vs = subprocess.check_output([finder, "-latest", "-products", "*", "-requires",
                                      "Microsoft.VisualStudio.Component.VC.Tools.x86.x64",
                                      "-property", "installationPath"], text=True).strip()
        if not vs:
            raise SystemExit("Install Visual Studio with Desktop development with C++.")
        env = Path(vs) / "VC/Auxiliary/Build/vcvars64.bat"
        batch = work / "build.cmd"
        batch.write_text(f'@echo off\ncall "{env}" >nul || exit /b 1\n' +
                         subprocess.list2cmdline(cl) + "\n", encoding="mbcs")
        subprocess.run(["cmd.exe", "/d", "/c", "build.cmd"], cwd=work, check=True)


def prepare(work, args):
    compile_helper(work)
    ini = f"[Folders]\nProto={args.prototypes.resolve()}\n"
    command = [work / "prepare.exe"]
    if args.check or args.prototypes_only:
        command.append("--check")
    else:
        ini += f"Disc={args.disc.resolve()}\n"
        if args.remaster:
            command += ["--remaster", args.remaster.resolve()]
        if args.defiance:
            command += ["--defiance", args.defiance.resolve()]
    (work / "rewraithed.ini").write_text(ini, encoding="mbcs")
    images = {}
    with subprocess.Popen(command, cwd=work, stdout=subprocess.PIPE, text=True, encoding="mbcs") as process:
        for line in process.stdout:
            print(line.rstrip(), flush=True)
            if line.startswith("Disc\t"):
                _, slot, image = line.rstrip().split("\t")
                images[int(slot)] = Path(image)
    if process.returncode and not args.prototypes_only:
        raise SystemExit(process.returncode)
    return images


def install(work, args, images):
    package = "org.rewraithed.ds" if args.ds else "org.rewraithed"
    root = f"/sdcard/Android/data/{package}/files"

    def adb(*command):
        return subprocess.run([args.adb, *command], check=True)

    adb("shell", "test", "-d", root + "/disc")
    adb("shell", "mkdir", "-p", root + "/proto")
    for slot, path in images.items():
        dest = f"{root}/proto/disc{slot}.bin"
        with path.open("rb") as file:
            digest = hashlib.file_digest(file, "sha256").hexdigest()

        def matches(remote):
            result = subprocess.run([args.adb, "shell", "sha256sum", remote],
                                    capture_output=True, text=True)
            return result.returncode == 0 and result.stdout.startswith(digest + " ")

        if not matches(dest):
            adb("push", path, dest + ".part")
            if not matches(dest + ".part"):
                raise SystemExit(f"Transfer failed for {path}")
            adb("shell", "mv", dest + ".part", dest)
        print(f"Verified {dest}")
    if not args.prototypes_only:
        # Publish the conversion index last so a partial copy cannot enable Uncut.
        lost = work / "lost"
        (lost / "index.txt").rename(lost / "index.tmp")
        # adbd cannot create nested folders under Android/data on some devices.
        # Extract a seekable archive locally on the device instead.
        archive = work / "lost.tar"
        with tarfile.open(archive, "w", format=tarfile.USTAR_FORMAT) as tar:
            tar.add(lost, arcname="lost")
        remote = root + "/lost-install.tar"
        adb("push", archive, remote)
        try:
            adb("shell", "rm", "-f", root + "/lost/index.txt")
            adb("shell", "tar", "-xf", remote, "-C", root)
        finally:
            adb("shell", "rm", "-f", remote)
        adb("shell", "test", "-s", root + "/lost/units.txt")
        adb("shell", "test", "-s", root + "/lost/kain2/area/cathy/bin/cathy56.drm")
        adb("shell", "test", "-s", root + "/lost/index.tmp")
        adb("shell", "mv", root + "/lost/index.tmp", root + "/lost/index.txt")
        print("Open Rewraithed and select Uncut.")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("prototypes", type=Path, help="Folder containing the prototype disc folders")
    parser.add_argument("--disc", type=Path, help="Folder containing the US retail disc")
    parser.add_argument("--remaster", type=Path, help="Soul Reaver I-II installation (default Steam)")
    parser.add_argument("--defiance", type=Path, help="Defiance Remastered installation (default Steam)")
    parser.add_argument("--adb", default="adb")
    parser.add_argument("--ds", action="store_true", help="Target Rewraithed DS")
    parser.add_argument("--check", action="store_true", help="Only validate the prototype discs")
    parser.add_argument("--prototypes-only", action="store_true", help="Stage available prototypes only")
    args = parser.parse_args()
    if not (args.check or args.prototypes_only or args.disc):
        parser.error("--disc is required for conversion")
    with tempfile.TemporaryDirectory() as folder:
        work = Path(folder)
        images = prepare(work, args)
        if images and not args.check:
            install(work, args, images)


if __name__ == "__main__":
    main()
