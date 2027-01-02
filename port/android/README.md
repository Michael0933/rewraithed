# Rewraithed for Android

Build the arm64 APK from the repository root with `python tools/build_android.py`.
The script lists the SDK, NDK, JDK and Gradle requirements with `--help`.
Install `build-android/rewraithed.apk` on an Android 10 or later device with
OpenGL ES 3.0. The debug build uses the package name `org.rewraithed`.

## Testing

Run these commands from the repository root with the Android build tools installed.

```sh
python3 tools/build_android.py --test
python3 tools/build_android.py --ds --test
```

The tests use Robolectric on the host JVM. They need no disc, connected device
or emulator. Both variants check controller bindings and launcher settings.
Mobile also tests the disc picker, simultaneous movement and actions, and
releasing touches. DS tests screen selection and map interactions with a
synthetic room. The tests replace the native input and map calls, so gameplay
and physical display behavior still need a device check.

The [Android workflow](../../.github/workflows/android.yml) builds both ARM64
debug APKs independently. It verifies signatures, app identities, launcher
activities and native entry points. Successful jobs publish APKs for three days
and test reports for seven days as GitHub Actions artifacts.

## First launch

Choose your own US PlayStation Soul Reaver disc image in the Android file picker.
Select the full raw 2352-byte sector `.bin` or `.img` file. Allow about 700 MB
of free storage for the local copy. The APK contains no game data.

For ADB setup, put the image in `Android/data/org.rewraithed/files/disc`
on the device and reopen the launcher. See [Uncut setup](UNCUT.md) for the
optional additional assets. Normal and Uncut have separate saves.

## Controls

The directional pad supports eight directions. Hold one finger on it and use
another for actions. **A** jumps or confirms, **B** feeds or cancels, **X**
attacks and **Y** uses telekinesis. **Start** starts or pauses the game.
**Glyphs** opens the original ring menu. Use left and right to select a glyph.
Hold **Aim** for both look buttons together.

Tap the crossed eye to hide the controls during play. Tap anywhere once to
bring them back. For controller-only play, turn off **Touch controls** in the
launcher. This setting persists across launches. **Button bindings** remaps
physical controllers independently of the touch layout.

Rewraithed DS defaults to **Modern controls**. On the Thor, the right stick
turns and tilts the camera. Hold **RB** to look around with the stick.
**LB** is free, **LT** crouches and **RT** activates stealth. The Thor keeps
**B** for jump, **A** for feed, **Y** for attack and **X** for telekinesis.

Turn off **Modern controls** to use Classic and its separate camera buttons.
Each layout remembers its own bindings. Single-screen Android starts in Classic.

## Companion tabs

While using a warp gate, the lower screen shows the destination ring. Swipe
left or right or tap an emblem to bring a destination to the front. The gold
rim shows your current gate, which cannot be selected. Wait for the portal
to finish opening before changing destinations again. Tap **Travel** to enter
an open gate or **Cancel** to return to the previous tab.

Outside warp gates the lower screen keeps **Collectibles**, **Map** and **Options** visible.
Tap the map preview to open the map controls. Tap **Back** or **Map** to
return to the preview. **Collectibles** keeps each unlocked ability and
Reaver in its own slot. Before a game loads, both tabs show the journal cover.

**Options** contains the companion settings and video controls. Open **Logs**
there to see performance metrics and recent messages.

## AYN Thor analog lighting

On the lower screen, open **Options** and check **Analog lighting**. The setting
is off by default and persists across launches. Both rings match the active
Reaver. When the blade is dormant or unavailable, both rings show the realm
(amber for Material, turquoise for Spectral).

The game uses the Thor's brightness setting and restores the system ring
colors and enabled states when you uncheck the option, leave gameplay or
switch apps. This requires firmware that allows direct access to both stick
LED drivers. If access fails, the checkbox shows **Lighting unavailable**.

## Rewraithed DS minimap

On the second screen, a red heart marks a health piece, a blue crystal marks
an Eldritch energy upgrade and a purple star marks a glyph. The map shows
uncollected items in the current room and loaded adjoining rooms.

Tap the map, then tap a marker to see the item's name. An arrow indicates
when the item is well above or below you. Use **Fit** to see the whole room
and **All heights** to include other floors.
