# Uncut on Android

Start with a working US retail installation on the device. Close the game before updating the optional files. Retail uses `memcard1.mcd` and Uncut uses `memcard1-uncut.mcd`.

Run the installer from the repository root on Windows with Python 3.11 or newer, Visual Studio with C++ tools, and one connected ADB device. Keep your game data outside the repository. Supply a folder containing the February 4, February 16, April 14 and May 12 prototypes from 1999. Each image can be in its own immediate subfolder. The retail disc folder must contain the US image used by the game. Uncut also needs Soul Reaver 1 & 2 Remastered (the Lost Levels) and Legacy of Kain: Defiance Remastered (the Cathedral Pinnacle) installed on the PC.

```powershell
python tools/android_uncut.py "D:\Games\Prototypes" --check
python tools/android_uncut.py "D:\Games\Prototypes" --disc "D:\Games\Retail" --adb "..\platform-tools\adb.exe" --ds
```

Use `--ds` for Rewraithed DS. Its application ID is `org.rewraithed.ds`. Build it with `python tools/build_android.py --ds`. Omit `--ds` for the standard org.rewraithed app. The installer uses the desktop launcher's Steam detection and converters. Use `--remaster "D:\Games\Soul Reaver I-II"` and `--defiance "D:\Games\Legacy of Kain Defiance Remastered"` to specify the installed remasters manually. Use `--prototypes-only` to stage the available prototypes while waiting for the rest. The tool checks their SHA-256 hashes and skips identical copies on subsequent runs.

The converted files go to the app's external files directory under `lost` and the images under `proto`. The installer publishes the conversion index last. Open the app icon to choose Normal or Uncut. Explicit ADB launch arguments bypass the chooser. If the engine rejects Uncut, check `rewraithed.log` in the same directory for missing inputs or an outdated conversion.

## Controller

Open **Button bindings** and select an action. Press the desired controller button or tap its name. Assigning a button already in use swaps the two actions. **Unbind** clears a binding. **Thor defaults** swaps the face buttons and exchanges the bumpers with the triggers. **Original layout** restores the desktop defaults. Both modes share these settings.

The left stick always moves. The right stick turns and tilts the camera during exploration and adjusts aim while looking around. Releasing it restores the terrain-following tilt. The launcher can disable the right stick camera or invert either axis.
