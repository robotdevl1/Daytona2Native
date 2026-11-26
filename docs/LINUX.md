# Linux

The game builds and runs natively on Linux (x86-64): the recompiled code
and the Vulkan renderer, with SDL3 for the window, the sound and the
controls. Tested on Arch Linux (Wayland, Intel and Mesa).

## Build

You need your own `dayto2pe.zip` and:

- Python 3.10 or later, CMake 3.27 or later, Ninja (or make), GCC or clang with C++20
- the development headers SDL builds its window and sound against. SDL
  opens them at run time, so the game does not depend on them:
  - Arch: `sudo pacman -S --needed base-devel cmake ninja python libx11 libxext libxrandr libxcursor libxi libxfixes libxss wayland wayland-protocols libxkbcommon libdecor libpipewire libpulse alsa-lib`
  - Debian / Ubuntu: `sudo apt install g++ cmake ninja-build python3 pkg-config libx11-dev libxext-dev libxrandr-dev libxcursor-dev libxi-dev libxfixes-dev libxss-dev libxtst-dev libwayland-dev wayland-protocols libxkbcommon-dev libdecor-0-dev libpipewire-0.3-dev libpulse-dev libasound2-dev libudev-dev libdbus-1-dev`
  - Fedora: `sudo dnf install gcc-c++ cmake ninja-build python3 libX11-devel libXext-devel libXrandr-devel libXcursor-devel libXi-devel libXfixes-devel libXScrnSaver-devel wayland-devel wayland-protocols-devel libxkbcommon-devel libdecor-devel pipewire-devel pulseaudio-libs-devel alsa-lib-devel systemd-devel dbus-devel`

Then:

```
./build.sh ~/roms/dayto2pe.zip ~/roms/daytona2.zip   # the zips only the first time: extracted into data/<set>/
./Daytona2PE
```

`daytona2.zip` (Battle on the Edge) is only needed for the dome; its own
program is no longer built. The game reads
`res/`, `textures/`, `data/<set>/` and `third_party/fonts/` in the
project's folder and writes `save/` and `out/` there. Started from another
folder it changes to its own first.

## A portable build for another Linux PC

A program built here needs this machine's glibc or newer: built on a
rolling distribution (Arch: glibc 2.44) it asks for `GLIBC_2.43`, and a
distribution with an older glibc (Bazzite and Fedora, SteamOS, Ubuntu
24.04...) would refuse it. A portable package is built in a container
instead, apart from the normal build:

```
tools/build_ubuntu24.sh path/to/dayto2pe.zip path/to/daytona2.zip   # the zips only the first time
```

It needs Docker or Podman (Docker: its service running and your user in the
`docker` group) and Python 3; nothing else is installed on this machine. It
runs `build.sh` inside Ubuntu 24.04 (glibc 2.39), in `build/ubuntu24/`
(this machine's `./Daytona2PE` is left as it is), and packages `dist/Daytona2Native/` and
`dist/Daytona2Native.tar.gz`: the program, the ROM's data (and the three
files of Battle on the Edge's the dome reads), the art and fonts, and
`daytona-usa-2.sh`. The package holds your ROMs: it is for your own
machines, never for sharing (README, Terms).

On the other machine: copy the folder (or unpack the `.tar.gz`) anywhere in
your home and run `daytona-usa-2.sh`. For Steam's Game Mode, add
`daytona-usa-2.sh` with Add a Non-Steam Game. Nothing needs installing: the
program needs only glibc 2.39 or newer and a Vulkan 1.3 driver. The
settings and the EEPROM are kept in `save/` in that folder.

Linked play with another PC (README, Linked play): `./daytona-usa-2.sh
--link host` or `--link ADDRESS` from a terminal in that folder (or in the
launch options Steam keeps for it). Tried between this laptop and a Bazzite
PC: no firewall change was needed either way; if hosting on Fedora or
Bazzite is blocked, `sudo firewall-cmd --add-port=7700/tcp
--add-port=7700/udp` opens the port until the next restart. Both PCs need a
package of the same build.

## What is different from Windows

The code still builds for Windows (CMake with MSVC or clang), as Sega Rally 2
Native did, but only Linux is built and tested here.

- **No DLAA / DLSS**: NVIDIA's NGX libraries for Linux are not used.
  Anti-aliasing is MSAA. Ray tracing works on any GPU whose driver offers ray
  queries (RADV on RX 6000 and newer, NVIDIA RTX, Intel Arc). Without one,
  Mesa's software driver (lavapipe, package `vulkan-swrast`) has ray
  queries too, far too slow to play but enough to check a picture:
  `VK_DRIVER_FILES=/usr/share/vulkan/icd.d/lvp_icd.json` (docs/DAYTONA2_TECH.md,
  Debugging aids).
- The menus' text is drawn with stb_truetype (GDI on Windows) from the same
  fonts, measured the way GDI measures, so the layout is the same.
- Gamepads and wheels are read by SDL as on Windows. A keyboard or mouse that
  also reports itself as a joystick can be taken as the wheel: the log says so
  (`[wheel] ... taken as the wheel`). It does nothing unless its axes move;
  to pick the real wheel name it in `save/wheel.ini` (`device =`).

## How

The game calls a small part of the Win32 API (timers, threads, files, the
keys held, the window's size). `src/platform/posix/windows.h` stands in for
`<windows.h>` off Windows (CMakeLists.txt puts it on the include path only
there) and `win32_shim.cpp` implements it on POSIX and SDL. What has no
equivalent there has its own `#ifdef _WIN32` branch: the window
(`vk_presenter.cpp`, an SDL window whose events become the Win32 messages the
menus already handle), the sound (`audio_out.cpp`, SDL audio), the menus'
text (`ui/ttf_text.cpp`), the pictures (`image_io.cpp`, stb_image), the
splash video, the update check and the achievement chime.
