#!/usr/bin/env python3
"""Builds the Android app: build-android/rewraithed.apk (arm64, debug-signed).

  build_android.py [--ds] [--test] [--abi x86_64] [--config Release] [--install] [-D NAME=VALUE ...]

Needs CMake 3.24, Ninja, Python, the Android SDK with an NDK, JDK 17 or later and Gradle 8.7 or later.
The SDK comes from ANDROID_HOME, Java from JAVA_HOME; both default to Android Studio's.
The app has no game data. Its disc goes to Android/data/org.rewraithed/files/disc on the device.
--ds builds rewraithed-ds.apk for dual-screen devices. Its disc goes to Android/data/org.rewraithed.ds/files/disc.
--abi x86_64 is for the emulator on a PC, in build-android-x86_64.
-D goes to CMake, for example -D FETCHCONTENT_SOURCE_DIR_OPENAL=<folder> without that download.
"""
import argparse
import os
import re
import shutil
import struct
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
WINDOWS = os.name == 'nt'


def first(what, paths):
    for path in paths:
        if path and Path(path).exists():
            return Path(path)
    sys.exit(f'{what} not found')


def newest(paths):
    return sorted(paths, key=lambda p: [int(n) for n in re.findall(r'\d+', p.name)], reverse=True)


def run(*command, **options):
    print('>', *command, flush=True)
    result = subprocess.run([str(c) for c in command], **options)
    if result.returncode:
        sys.exit(result.returncode)


def largest_image(ico):
    """The PNG of 256 pixels in an icon file (tools/make_icon.ps1 puts it first)."""
    data = ico.read_bytes()
    size, offset = struct.unpack_from('<2I', data, 6 + 8)
    if data[offset:offset + 4] != b'\x89PNG':
        sys.exit(f'{ico}: the first image is not a PNG')
    return data[offset:offset + size]


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--config', default='Release', choices=['Debug', 'Release', 'RelWithDebInfo'])
    parser.add_argument('--abi', default='arm64-v8a', choices=['arm64-v8a', 'x86_64'])
    parser.add_argument('--build', type=Path)
    parser.add_argument('--ndk-version', help='use this installed SDK/ndk version instead of the newest')
    parser.add_argument('--ds', action='store_true', help='build Rewraithed DS')
    parser.add_argument('--test', action='store_true', help='run Android unit tests for the selected APK')
    parser.add_argument('--install', action='store_true', help='install on the connected device')
    parser.add_argument('-D', dest='defines', action='append', default=[], metavar='NAME=VALUE')
    args = parser.parse_args()
    build = (args.build or ROOT / ('build-android' if args.abi == 'arm64-v8a' else f'build-android-{args.abi}')).resolve()

    local = Path(os.environ.get('LOCALAPPDATA', ''))
    sdk = first('Android SDK (ANDROID_HOME)', [os.environ.get('ANDROID_HOME'), local / 'Android/Sdk' if WINDOWS
        else None, Path.home() / 'Library/Android/sdk', Path.home() / 'Android/Sdk'])
    versions = sdk / 'ndk'
    ndk = first('Android NDK', [versions / args.ndk_version] if args.ndk_version else newest(versions.glob('*')))
    java = first('JDK (JAVA_HOME)', [os.environ.get('JAVA_HOME'), 'C:/Program Files/Android/Android Studio/jbr',
        '/Applications/Android Studio.app/Contents/jbr/Contents/Home', '/opt/android-studio/jbr'])
    name = 'gradle.bat' if WINDOWS else 'gradle'
    gradle = first('Gradle', [shutil.which('gradle'),
        *newest((Path.home() / '.gradle/wrapper/dists').glob(f'gradle-8*/*/gradle-8*/bin/{name}'))])
    version = re.search(r'set\(REWRAITHED_VERSION "(.*?)"\)', (ROOT / 'CMakeLists.txt').read_text(encoding='utf-8'))[1]

    run('cmake', '-G', 'Ninja', '-S', ROOT, '-B', build, f'-DCMAKE_BUILD_TYPE={args.config}',
        f'-DCMAKE_TOOLCHAIN_FILE={(ndk / "build/cmake/android.toolchain.cmake").as_posix()}',
        f'-DANDROID_ABI={args.abi}', '-DANDROID_PLATFORM=android-29', '-DANDROID_STL=c++_static',
        f'-DREWRAITHED_ANDROID_DS={"ON" if args.ds else "OFF"}',
        *(f'-D{define}' for define in args.defines))
    run('cmake', '--build', build, '--target', 'main')

    libraries = build / 'jniLibs' / args.abi
    libraries.mkdir(parents=True, exist_ok=True)
    shutil.copy2(build / 'libmain.so', libraries)
    icons = build / 'res/mipmap-xxxhdpi'
    icons.mkdir(parents=True, exist_ok=True)
    (icons / 'ic_launcher.png').write_bytes(largest_image(ROOT / 'art/rewraithed.ico'))

    environment = {**os.environ, 'JAVA_HOME': str(java), 'ANDROID_HOME': str(sdk)}
    sdl = Path((build / 'sdl2_source.txt').read_text().strip())
    run(gradle, '-p', ROOT / 'port/android', '--project-cache-dir', build / 'gradle/cache', '--no-daemon', '--quiet',
        f'-Pwork={build.as_posix()}', f'-Psdl={sdl.as_posix()}', f'-Pversion_name={version}',
        f'-PdualScreen={str(args.ds).lower()}', ':app:assembleDebug',
        *([':app:testDebugUnitTest'] if args.test else []), env=environment)
    apk = build / ('rewraithed-ds.apk' if args.ds else 'rewraithed.apk')
    shutil.copy2(build / 'gradle/app/outputs/apk/debug/app-debug.apk', apk)
    print(f'{apk} ({apk.stat().st_size / 1e6:.1f} MB)')
    if args.install:
        run(sdk / 'platform-tools' / ('adb.exe' if WINDOWS else 'adb'), 'install', '-r', apk)


if __name__ == '__main__':
    main()
