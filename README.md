# Rewraithed

<img src="https://i.imgur.com/VXFqWWl.png"/> 

# Description

***Rewraithed*** is a work-in-progress PC port of Soul Reaver which aspires to eventually become a Deleted Scenes rendition of the game, featuring an extra "Uncut" mode where you'll get to experience the story closer to how it was originally envisioned with all planned reavers, glyphs, forges, boss fights, and more content that was excised from the game's development cycle, including the original ending. This will be achieved via performing extensive research into the aforementioned content, and by providing a competent software development kit with a full-featured level editor capable of modifying any aspect of the game world.

While the [decompilation](https://github.com/fmil95/soul-re) that this port is based on wasn't done with AI and is in fact one of the oldest matching decomps for PSX, this project uses coding agents under an *"AI is the shield, humans are the spear"* motto. In this case, AI is used to expedite the porting and SDK development processes in order to allow more time for testing and devising strategies for reinserting cut content into the game without disrupting gameplay balance and filling any necessary gaps along the way for the stuff that remained incomplete in the early console prototypes. 

The **1999-07-14** prototype build requires your own dump of the prototype. The [Android builds](#android) use the US PlayStation retail disc.

The **Uncut** mode requires the US PlayStation retail disc, your own dumps of the **1999-02-04**, **1999-02-16**, **1999-04-14** and **1999-05-12** prototypes, and your own copies of *Soul Reaver 1 & 2 Remastered* and *Legacy of Kain: Defiance Remastered*. The **subtitles**, and the menus in French, German, Italian and Spanish, only require *Soul Reaver 1 & 2 Remastered*. The lines that only Uncut plays need their subtitles in a separate download.

# Languages and subtitles

The voices and the movies are in English. The subtitles, menus and hints can also be in French, German, Italian or Spanish (Options > Game, or the launcher's QoLs). The game takes these texts from your own copy of *Soul Reaver 1 & 2 Remastered*, and starts with the language that it has in Steam. Without it there are no subtitles, and the rest is in English.

You can add a subtitle that it lacks, or correct one, with a small file next to the game. The name has the language (`en`, `fr`, `de`, `it` or `es`) and the number of the voice, for example `subtitles/en/123.txt`:

```
[0:00:000] Who left this door open?
[0:02:500] It was not me.
[0:04:000]
```

Each text stays until the next time (minutes, seconds, thousandths of a second of the English voice), and a time with no text clears the screen. Save the file as UTF-8. One text has room for about 100 letters.

# Building

## Requirements

- Windows*
- Visual Studio 2022 with the "Desktop development with C++" workload
- CMake 3.24 or newer
- Python 3
- Git

*For [Linux](#linux), [macOS](#macos) and [Android](#android), see below.

## Steps

Clone the repository with its submodules:

```
git clone --recursive https://github.com/fmil95/rewraithed.git
```

Configure a 32-bit build:

```
cmake -S . -B build -A Win32
```

Build:

```
cmake --build build --config Release
```

You can set the config parameter above to Debug instead of Release to compile an unoptimized binary. The executables are written to the `build/<config>` path. SDL2 and OpenAL Soft are downloaded automatically during configuration.

## Linux

<details>
<summary>Steps</summary>

Install the requirements on Ubuntu or Debian:

```
sudo dpkg --add-architecture i386
sudo apt update
sudo apt install git cmake ninja-build pkg-config python3 g++-multilib qt6-base-dev libarchive-tools libcurl4t64 libcurl4t64:i386 libpipewire-0.3-dev:i386 libpulse-dev libpulse0:i386 libgl-dev:i386 libx11-dev:i386 libxext-dev:i386 libxrandr-dev:i386 libxcursor-dev:i386 libxi-dev:i386
```

Or on Arch Linux, with the multilib repository enabled:

```
sudo pacman -S --needed git cmake ninja pkgconf python gcc lib32-gcc-libs qt6-base libarchive curl lib32-curl lib32-pipewire lib32-libpulse lib32-libglvnd lib32-libx11 lib32-libxext lib32-libxrandr lib32-libxcursor lib32-libxi
```

Clone the repository as above, then configure a build:

```
cmake -S . -B build -G Ninja
```

Build:

```
cmake --build build
```

</details>

## macOS

<details>
<summary>Steps</summary>

Install the requirements on a Mac with Apple silicon and macOS 15 or newer, with [Homebrew](https://brew.sh):

```
brew install cmake ninja qtbase python3
```

Clone the repository as above, then configure a build:

```
cmake -S . -B build -G Ninja
```

Build, then make the disk image:

```
cmake --build build
tools/make_release_macos.sh --no-build
```

</details>

## Android

<details>
<summary>Steps for Rewraithed and Rewraithed DS</summary>

Both versions require Android 10 or later and OpenGL ES 3.0. Use **Rewraithed** for a single screen or **Rewraithed DS** for a dual-screen handheld such as the AYN Thor.

Install the following tools on your build machine.

- Git, Python 3, CMake 3.24 or newer, Ninja and a native C compiler
- JDK 17 and Gradle 8.7 or a newer 8.x release
- Android SDK Platform 35, SDK Build-Tools and the side-by-side NDK. Install SDK Platform-Tools for deployment over ADB.

Set `ANDROID_HOME` to the Android SDK directory and `JAVA_HOME` to the JDK directory. Make sure `python`, `cmake`, `ninja` and `gradle` are on your `PATH`.

Clone the repository with its submodules as shown above. From the repository root, run the command for your device. The first build downloads additional dependencies.

| Target | Build command | Debug-signed APK |
| --- | --- | --- |
| Single screen (ARM64) | `python tools/build_android.py` | `build-android/rewraithed.apk` |
| Dual screen (ARM64) | `python tools/build_android.py --ds` | `build-android/rewraithed-ds.apk` |
| x86-64 emulator | `python tools/build_android.py --abi x86_64` | `build-android-x86_64/rewraithed.apk` |

Install the APK manually or append `--install` to the build command to install it on a connected device with USB debugging enabled. For example, to build and install Rewraithed DS, run

```
python tools/build_android.py --ds --install
```

The APK contains no game data. On first launch, tap **Choose disc image** and select your own US PlayStation Soul Reaver disc image in raw `.bin` or `.img` format (2352-byte sectors). Allow about 700 MB of free space for the local copy.

See [Android setup and controls](port/android/README.md) and [optional Uncut setup](port/android/UNCUT.md).

</details>

# Releasing

<details>
<summary>Steps</summary>

A nightly needs no work: the *Release* workflow makes one each day when `main` changed. Its tag moves, so use `git fetch --tags --force`.

For a stable release:

1. Raise `REWRAITHED_VERSION` in `CMakeLists.txt` above the latest release, and push it.
2. In *Actions > Release > Run workflow*, choose the branch and the channel `stable`. It makes a draft with the files for all systems.
3. Open the draft in *Releases*, write the notes and press *Publish release*. Only then do players get it.

When GitHub has no Mac, a nightly goes out without the macOS file. A stable release waits for it: use *Re-run failed jobs* later. Keep *Immutable releases* off in the settings of the repository, or the nightly can't be replaced.

</details>
