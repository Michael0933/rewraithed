# Rewraithed

<img src="https://i.imgur.com/VXFqWWl.png"/> 

# Description

***Rewraithed*** is a work-in-progress PC port of Soul Reaver which aspires to eventually become a Deleted Scenes rendition of the game, featuring an extra "Uncut" mode where you'll get to experience the story closer to how it was originally envisioned with all planned reavers, glyphs, forges, boss fights, and more content that was excised from the game's development cycle, including the original ending. This will be achieved via performing extensive research into the aforementioned content, and by providing a competent software development kit with a full-featured level editor capable of modifying any aspect of the game world.

While the [decompilation](https://github.com/fmil95/soul-re) that this port is based on wasn't done with AI and is in fact one of the oldest matching decomps for PSX, this project uses coding agents under an *"AI is the shield, humans are the spear"* motto. In this case, AI is used to expedite the porting and SDK development processes in order to allow more time for testing and devising strategies for reinserting cut content into the game without disrupting gameplay balance and filling any necessary gaps along the way for the stuff that remained incomplete in the early console prototypes. 

The port currently works only with the **1999-07-14** build of the game, for which you'll have to provide your own dump of the prototype.

# Downloads

- **Stable**: the [latest release](https://github.com/fmil95/rewraithed/releases/latest).
- **Nightly**: the [newest state of the game](https://github.com/fmil95/rewraithed/releases/tag/nightly), built each night when something changed. It can have more faults.

The launcher tells you when a new version is out. Its **Update** button shows what is new, and has the choice between the two. On Windows and Linux it also installs the update, after a check of its size and SHA-256. On macOS it opens the download.

To check that a file was built here, from the source of this repository: `gh attestation verify <file> --repo fmil95/rewraithed --signer-workflow fmil95/rewraithed/.github/workflows/release.yml`.

# Building

## Requirements

- Windows*
- Visual Studio 2022 with the "Desktop development with C++" workload
- CMake 3.24 or newer
- Python 3
- Git

*For [Linux](#linux) and [macOS](#macos), see below.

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
