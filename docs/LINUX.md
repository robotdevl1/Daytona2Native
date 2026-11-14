# Linux

The game builds and runs natively on Linux (x86-64): the same recompiled
code and Vulkan renderer, with SDL3 for the window, the sound and the
controls. Tested on Arch Linux (Wayland, Intel and Mesa).

## Build

You need your own `srally2.zip`, as on Windows, and:

- Python 3.10 or later, CMake 3.27 or later, Ninja (or make), GCC or clang with C++20
- the development headers SDL builds its window and sound against. SDL
  opens them at run time, so the game does not depend on them:
  - Arch: `sudo pacman -S --needed base-devel cmake ninja python libx11 libxext libxrandr libxcursor libxi libxfixes libxss wayland wayland-protocols libxkbcommon libdecor libpipewire libpulse alsa-lib`
  - Debian / Ubuntu: `sudo apt install g++ cmake ninja-build python3 pkg-config libx11-dev libxext-dev libxrandr-dev libxcursor-dev libxi-dev libxfixes-dev libxss-dev libxtst-dev libwayland-dev wayland-protocols libxkbcommon-dev libdecor-0-dev libpipewire-0.3-dev libpulse-dev libasound2-dev libudev-dev libdbus-1-dev`
  - Fedora: `sudo dnf install gcc-c++ cmake ninja-build python3 libX11-devel libXext-devel libXrandr-devel libXcursor-devel libXi-devel libXfixes-devel libXScrnSaver-devel wayland-devel wayland-protocols-devel libxkbcommon-devel libdecor-devel pipewire-devel pulseaudio-libs-devel alsa-lib-devel systemd-devel dbus-devel`

Then:

```
./build.sh ~/roms/srally2.zip   # the zip only the first time: it is extracted into data/
./SegaRally2
```

Run it from the project's folder: it reads `res/`, `textures/`, `data/` and
`third_party/fonts/` there and writes `save/`.

## A build for another machine

A rolling distribution (Arch, Tumbleweed) has a newer glibc than most, and a
program built there asks for it. `tools/build_portable_linux.sh` builds in an
Ubuntu 24.04 container instead (Docker or Podman), so the game needs glibc
2.38 or newer (Fedora 39, Ubuntu 24.04, Bazzite and later), and
packages it with what it reads:

```
tools/build_portable_linux.sh ~/roms/srally2.zip
```

Copy `dist/SegaRally2Native-linux/` (or `dist/SegaRally2Native-linux.tar.gz`)
over and start `sega-rally-2.sh`. The package holds your ROM's data and the
program recompiled from it: it is for your own use, not for sharing.

To add it to Steam (Game Mode on a Steam Deck or Bazzite): Steam, Add a Game,
Add a Non-Steam Game, Browse, pick `sega-rally-2.sh`. Leave Proton off: it is a
Linux program.

## What is different from Windows

- **No splash video**: the logo picture is shown instead (Media Foundation
  plays the video on Windows).
- **No DLAA / DLSS**: NVIDIA's NGX libraries for Linux are not used.
  Anti-aliasing is MSAA. Ray tracing works on any GPU whose driver offers ray
  queries (RADV on RX 6000 and newer, NVIDIA RTX, Intel Arc).
- **UPDATE NOW** in the news window opens the GitHub page in the browser:
  pull and run `build.sh` again. The news itself is fetched with `curl`.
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
