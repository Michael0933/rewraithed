# Rewraithed for Android

Build the arm64 APK from the repository root with `python tools/build_android.py`.
The script lists the SDK, NDK, JDK and Gradle requirements with `--help`.
Install `build-android/rewraithed.apk` on an Android 10 or later device with
OpenGL ES 3.0. The debug build uses the package name `org.rewraithed`.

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

## Rewraithed DS minimap

On the second screen, a red heart marks a health piece, a blue crystal marks
an Eldritch energy upgrade and a purple star marks a glyph. The map shows
uncollected items in the current room and loaded adjoining rooms.

Tap the map, then tap a marker to see the item's name. An arrow indicates
when the item is well above or below you. Use **Fit** to see the whole room
and **All heights** to include other floors.
