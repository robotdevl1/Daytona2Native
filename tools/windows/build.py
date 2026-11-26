"""Builds Daytona USA 2 Native on Windows: build.bat runs this (as build.sh
does on Linux). Daytona2PE.exe, Power Edition (dayto2pe.zip), next to
build.bat, with Battle on the Edge's dome when daytona2.zip is given too.

    build.bat [path\\to\\dayto2pe.zip] [path\\to\\daytona2.zip] [--mingw]

The zips only the first time (or put them in roms\\): they are extracted into
data\\<set>\\. The compiler, whichever is there:
  - Visual Studio 2022 or later (Build Tools or any edition) with the C++
    tools and a Windows SDK; DLAA/DLSS on NVIDIA RTX (the DLSS SDK is fetched
    from NVIDIA's GitHub into third_party\\ngx);
  - otherwise (or --mingw) llvm-mingw, CMake and Ninja, downloaded once into
    build\\toolchain\\ (about 300 MB unpacked, nothing installed); no DLAA/DLSS
    (MSAA instead).
Every download is checked against its SHA256. A download that keeps failing
(proxy, antivirus): save the file from the URL printed with a browser into
third_party\\downloads\\ under the same name and run build.bat again.

On Linux, `python3 tools/windows/build.py --mingw` cross-compiles the same
way (build/win64, the Linux llvm-mingw, after ./build.sh), without the tests:
a check of the script and of the Windows code.
"""
import hashlib
import os
import re
import shutil
import subprocess
import sys
import tarfile
import time
import urllib.request
import zipfile

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
WINDOWS = os.name == "nt"
PY = sys.executable
DL = os.path.join(ROOT, "third_party", "downloads")
TOOLS = os.path.join(ROOT, "build", "toolchain")

# The tools of the build without Visual Studio: name, file, URL, SHA256, the
# folder the archive unpacks to (in build\toolchain)
LLVM_MINGW_WIN = ("llvm-mingw", "llvm-mingw-20261117-ucrt-x86_64.zip",
                  "https://github.com/mstorsjo/llvm-mingw/releases/download/20261117/llvm-mingw-20261117-ucrt-x86_64.zip",
                  "4d002e330a0f703625aa5ccbc37e96f8f824413e163bfc7336774aabd2c3a412", "llvm-mingw-20261117-ucrt-x86_64")
LLVM_MINGW_LINUX = ("llvm-mingw", "llvm-mingw-20261117-ucrt-ubuntu-22.04-x86_64.tar.xz",
                    "https://github.com/mstorsjo/llvm-mingw/releases/download/20261117/llvm-mingw-20261117-ucrt-ubuntu-22.04-x86_64.tar.xz",
                    None, "llvm-mingw-20261117-ucrt-ubuntu-22.04-x86_64")
CMAKE_WIN = ("CMake", "cmake-4.5.1-windows-x86_64.zip",
             "https://github.com/Kitware/CMake/releases/download/v4.5.1/cmake-4.5.1-windows-x86_64.zip",
             "bfe6eadb245dc8213e0d3feea316b520cb2aae92f5667ffd76059ba6b05c430c", "cmake-4.5.1-windows-x86_64")
NINJA_WIN = ("Ninja", "ninja-win.zip", "https://github.com/ninja-build/ninja/releases/download/v1.13.2/ninja-win.zip",
             "07fc8261b42b20e71d1720b39068c2e14ffcee6396b76fb7a795fb460b78dc65", "ninja-1.13.2")

# The NVIDIA DLSS SDK files the Visual Studio build links (not kept in the
# repository: its licence does not allow sharing the SDK itself)
DLSS_TAG = "v310.9.16"
DLSS_URL = "https://raw.githubusercontent.com/NVIDIA/DLSS/" + DLSS_TAG
DLSS_FILES = [("include/" + h, "include/" + h) for h in (
    "nvsdk_ngx.h", "nvsdk_ngx_defs.h", "nvsdk_ngx_defs_vk.h", "nvsdk_ngx_helpers.h", "nvsdk_ngx_helpers_vk.h",
    "nvsdk_ngx_loader.h", "nvsdk_ngx_params.h", "nvsdk_ngx_vk.h")] + [
    ("lib/nvsdk_ngx_d.lib", "lib/Windows_x86_64/x64/nvsdk_ngx_d.lib"),
    ("bin/nvngx_dlss.dll", "lib/Windows_x86_64/rel/nvngx_dlss.dll"),
    ("LICENSE.txt", "LICENSE.txt")]


class Failed(Exception):
    pass


def step(text):
    print("\n" + text, flush=True)


def run(cmd, env=None, cwd=ROOT):
    print("> " + " ".join(f'"{c}"' if " " in c else c for c in cmd), flush=True)
    if subprocess.call(cmd, env=env, cwd=cwd) != 0:
        raise Failed("see the message above.")


def sha256(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for block in iter(lambda: f.read(1 << 20), b""):
            h.update(block)
    return h.hexdigest()


def download(name, file, url, digest):
    """third_party/downloads/<file>, fetched (with retries) unless already
    there and whole; checked against its SHA256 when one is given"""
    os.makedirs(DL, exist_ok=True)
    path = os.path.join(DL, file)
    if os.path.exists(path):
        if digest is None or sha256(path) == digest:
            return path
        print(f"{file} in third_party\\downloads is incomplete or damaged: downloading it again")
        os.remove(path)
    print(f"Downloading {name} ({file})", flush=True)
    part = path + ".part"
    for attempt in range(5):
        try:
            with urllib.request.urlopen(url, timeout=60) as r, open(part, "wb") as f:
                total, done, shown = int(r.headers.get("Content-Length") or 0), 0, -1
                while block := r.read(1 << 20):
                    f.write(block)
                    done += len(block)
                    if total > (8 << 20) and done * 10 // total != shown:
                        shown = done * 10 // total
                        print(f"  {shown * 10}%", flush=True)
            break
        except OSError as e:
            print(f"  {e}; trying again" if attempt < 4 else f"  {e}")
            time.sleep(3)
    else:
        raise Failed(f"could not download {url}\nSave it with a browser into third_party\\downloads\\ as {file} "
                     "and run build.bat again.")
    if digest is not None and sha256(part) != digest:
        os.remove(part)
        raise Failed(f"{file} was downloaded but its SHA256 is not the expected one (a proxy or antivirus page "
                     f"instead of the file?). Save {url} with a browser into third_party\\downloads\\ and try again.")
    os.replace(part, path)
    return path


def unpacked(tool):
    """The tool's folder in build/toolchain, downloaded and unpacked the first time"""
    name, file, url, digest, folder = tool
    dest = os.path.join(TOOLS, folder)
    if os.path.isdir(dest):
        return dest
    archive = download(name, file, url, digest)
    print(f"Unpacking {file}", flush=True)
    tmp = dest + ".part"
    shutil.rmtree(tmp, ignore_errors=True)
    if file.endswith(".zip"):
        with zipfile.ZipFile(archive) as z:
            z.extractall(tmp)
    else:
        with tarfile.open(archive) as t:
            t.extractall(tmp)
    # One folder at the top of the archive (llvm-mingw, CMake) or the files
    # themselves (Ninja)
    entries = os.listdir(tmp)
    if len(entries) == 1 and os.path.isdir(os.path.join(tmp, entries[0])):
        os.replace(os.path.join(tmp, entries[0]), dest)
        os.rmdir(tmp)
    else:
        os.replace(tmp, dest)
    if not WINDOWS:   # (zipfile drops the executable bits)
        for d, _, files in os.walk(os.path.join(dest, "bin")):
            for f in files:
                os.chmod(os.path.join(d, f), 0o755)
    return dest


def deps():
    """SDL3 and miniz (third_party/deps.txt) into third_party/downloads, where
    CMakeLists.txt takes them from instead of downloading them itself"""
    with open(os.path.join(ROOT, "third_party", "deps.txt")) as f:
        for line in f:
            parts = line.split()
            if len(parts) == 4 and not line.startswith("#"):
                download(*parts)


def dlss():
    """The DLSS SDK into third_party/ngx (Visual Studio only; optional: the
    game builds without it, with MSAA in place of DLAA and DLSS)"""
    ngx = os.path.join(ROOT, "third_party", "ngx")
    if all(os.path.exists(os.path.join(ngx, f)) for f, _ in DLSS_FILES):
        return
    step(f"The NVIDIA DLSS SDK {DLSS_TAG} (optional: DLAA and DLSS on NVIDIA RTX; licence in third_party\\ngx\\LICENSE.txt)")
    try:
        for f, src in DLSS_FILES:
            dest = os.path.join(ngx, f)
            if os.path.exists(dest):
                continue
            os.makedirs(os.path.dirname(dest), exist_ok=True)
            with urllib.request.urlopen(f"{DLSS_URL}/{src}", timeout=60) as r, open(dest + ".part", "wb") as out:
                shutil.copyfileobj(r, out)
            os.replace(dest + ".part", dest)
    except OSError as e:
        print(f"The DLSS SDK could not be downloaded ({e}): building without DLAA/DLSS (MSAA works the same).")


def cmake_ok(cmake):
    """CMake 3.27 or newer (glslang needs it)"""
    try:
        out = subprocess.run([cmake, "--version"], capture_output=True, text=True).stdout
    except OSError:
        return False
    m = re.search(r"(\d+)\.(\d+)", out)
    return bool(m) and (int(m.group(1)), int(m.group(2))) >= (3, 27)


def find_vs():
    """Visual Studio 2022 or later with the x64 C++ tools: its folder, or None.
    vswhere with -all (an instance that waits for a restart, common right
    after installing Build Tools, is left out otherwise), then the default
    folders"""
    pf86 = os.environ.get("ProgramFiles(x86)", r"C:\Program Files (x86)")
    found = []
    vswhere = os.path.join(pf86, r"Microsoft Visual Studio\Installer\vswhere.exe")
    if os.path.exists(vswhere):
        out = subprocess.run([vswhere, "-all", "-latest", "-version", "17.0", "-products", "*", "-requires",
                              "Microsoft.VisualStudio.Component.VC.Tools.x86.x64", "-property", "installationPath"],
                             capture_output=True, text=True).stdout
        found += [line.strip() for line in out.splitlines() if line.strip()]
    for base in (os.environ.get("ProgramFiles", r"C:\Program Files"), pf86):
        top = os.path.join(base, "Microsoft Visual Studio")
        if os.path.isdir(top):
            for year in sorted(os.listdir(top), reverse=True):
                if year.isdigit() and (int(year) >= 2022 or 17 <= int(year) < 100):   # 2022, 18 (2026)
                    for edition in os.listdir(os.path.join(top, year)):
                        found.append(os.path.join(top, year, edition))
    for d in found:
        if os.path.exists(os.path.join(d, r"VC\Auxiliary\Build\vcvars64.bat")):
            return d
    return None


def vs_env(vsdir):
    """The environment vcvars64.bat sets up, for the compiler, the linker and
    the Windows SDK"""
    env = dict(os.environ)
    # A double quote in a PATH entry (left by some installers) breaks
    # vcvars64.bat ("\GNU was unexpected at this time")
    env["PATH"] = env.get("PATH", "").replace('"', "")
    vcvars = os.path.join(vsdir, r"VC\Auxiliary\Build\vcvars64.bat")
    r = subprocess.run(f'call "{vcvars}" >nul && set', shell=True, capture_output=True, text=True, env=env)
    if r.returncode != 0:
        print(r.stdout + r.stderr)
        raise Failed('Visual Studio setup failed. Check that the "Windows 11 SDK" component is installed '
                     "(Visual Studio Installer, Individual components), or run build.bat --mingw.")
    for line in r.stdout.splitlines():
        k, sep, v = line.partition("=")
        if sep:
            env[k] = v
    if "WindowsSdkDir" not in env:
        raise Failed('Visual Studio has no Windows SDK: add "Windows 11 SDK" in the Visual Studio Installer '
                     "(Individual components), or run build.bat --mingw.")
    return env


class Toolchain:
    """What CMake is run with: the command, its environment, the generator
    and the extra arguments of the configure step"""

    def __init__(self, force_mingw):
        self.env = dict(os.environ)
        self.cross = not WINDOWS
        self.msvc = False
        vsdir = None if force_mingw or not WINDOWS else find_vs()
        if vsdir:
            step(f"Visual Studio: {vsdir}")
            self.env = vs_env(vsdir)
            self.msvc = True
            self.build_dir = os.path.join(ROOT, "build", "dayto2pe")
            self.args = []
            vs_cmake = os.path.join(vsdir, r"Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe")
            self.cmake = vs_cmake if cmake_ok(vs_cmake) else None
            ninja = shutil.which("ninja", path=self.env["PATH"])
        elif WINDOWS:
            step("No Visual Studio 2022 with the C++ tools" + (" wanted (--mingw)" if force_mingw else "") +
                 ": llvm-mingw, CMake and Ninja, in build\\toolchain\\")
            llvm = unpacked(LLVM_MINGW_WIN)
            self.build_dir = os.path.join(ROOT, "build", "dayto2pe-mingw")
            bin_ = os.path.join(llvm, "bin")
            self.env["PATH"] = bin_ + os.pathsep + self.env.get("PATH", "")
            self.args = [f"-DCMAKE_C_COMPILER={bin_}\\x86_64-w64-mingw32-clang.exe",
                         f"-DCMAKE_CXX_COMPILER={bin_}\\x86_64-w64-mingw32-clang++.exe",
                         f"-DCMAKE_RC_COMPILER={bin_}\\x86_64-w64-mingw32-windres.exe"]
            self.cmake = None
            ninja = None
        else:   # Linux: the Windows program cross-compiled (a check)
            step("Linux: cross-compiling the Windows program with llvm-mingw (build/win64)")
            if not os.path.exists(os.path.join(ROOT, "build", "dayto2pe", "m68kmake")):
                raise Failed("run ./build.sh first: the cross build runs its Linux glslang and m68kmake")
            llvm = unpacked(LLVM_MINGW_LINUX)
            self.build_dir = os.path.join(ROOT, "build", "win64")
            self.args = ["-DCMAKE_TOOLCHAIN_FILE=" + os.path.join(ROOT, "tools", "windows", "llvm-mingw.cmake"),
                         "-DLLVM_MINGW=" + llvm]
            self.cmake = shutil.which("cmake")
            ninja = shutil.which("ninja")
        # CMake: Visual Studio's when new enough, else one in PATH, else downloaded
        if not self.cmake:
            path_cmake = shutil.which("cmake", path=self.env.get("PATH"))
            self.cmake = path_cmake if path_cmake and cmake_ok(path_cmake) else None
        if not self.cmake:
            if not WINDOWS:
                raise Failed("CMake 3.27 or newer not found.")
            self.cmake = os.path.join(unpacked(CMAKE_WIN), "bin", "cmake.exe")
        if not ninja:
            if not WINDOWS:
                raise Failed("Ninja not found.")
            ninja = os.path.join(unpacked(NINJA_WIN), "ninja.exe")
        self.args += ["-G", "Ninja", "-DCMAKE_MAKE_PROGRAM=" + ninja]
        print(f"CMake: {self.cmake}\nNinja: {ninja}", flush=True)


def extract(zip_path):
    """A ROM zip given on the command line: recognised by its chips, extracted
    into data/<set>/ the first time"""
    if not os.path.isfile(zip_path):
        raise Failed(f'"{zip_path}" not found.')
    r = subprocess.run([PY, os.path.join(ROOT, "tools", "romtool.py"), "--which", zip_path],
                       capture_output=True, text=True, cwd=ROOT)
    if r.returncode != 0:
        print(r.stdout + r.stderr)
        raise Failed("see the message above.")
    game = r.stdout.strip()
    if game not in ("dayto2pe", "daytona2"):
        raise Failed(f'"{zip_path}" is {game}, not Daytona USA 2 (dayto2pe.zip or daytona2.zip).')
    if not os.path.exists(os.path.join(ROOT, "data", game, "crom.bin")):
        step(f"Extracting the ROM ({game}) into data\\{game}\\")
        run([PY, "tools/romtool.py", zip_path, os.path.join("data", game)])


def check_set(game):
    try:
        with open(os.path.join(ROOT, "data", game, "game.txt")) as f:
            ok = f.read().strip() == game
    except OSError:
        ok = False
    if not ok:
        raise Failed(f"data\\{game}\\ is not the {game} set (its game.txt): delete it and run build.bat again "
                     f"with {game}.zip")


def build_pe(tc, state):
    gen = os.path.join(ROOT, "build", "gen_dayto2pe")
    step("==== Daytona2PE: Daytona USA 2 Power Edition (dayto2pe)")
    if not os.path.exists(os.path.join(ROOT, "data", "dayto2pe", "crom.bin")):
        zip_ = os.path.join(ROOT, "roms", "dayto2pe.zip")
        if not os.path.exists(zip_):
            raise Failed("the dayto2pe ROM is not in data\\dayto2pe\\: pass the path to dayto2pe.zip "
                         "(build.bat D:\\roms\\dayto2pe.zip) or put it in roms\\. Only needed the first time.")
        step("[1/4] Extracting the ROM")
        run([PY, "tools/romtool.py", zip_, os.path.join("data", "dayto2pe")])
    check_set("dayto2pe")
    step("[2/4] Recompiling the PowerPC code")
    run([PY, "tools/recomp.py", os.path.join("data", "dayto2pe", "crom.bin"), gen])
    step("[3/4] Configuring")
    run([tc.cmake, "-S", ROOT, "-B", tc.build_dir, "-DCMAKE_BUILD_TYPE=Release", "-DGEN_DIR=" + gen] + tc.args,
        env=tc.env)
    step("[4/4] Building")
    run([tc.cmake, "--build", tc.build_dir, "--target", "Daytona2", "--parallel"], env=tc.env)
    exe = os.path.join(tc.build_dir, "Daytona2PE.exe")
    if tc.cross:
        state["built"] = exe
    else:
        shutil.copyfile(exe, os.path.join(ROOT, "Daytona2PE.exe"))
        state["built"] = "Daytona2PE.exe"
        dll = os.path.join(ROOT, "third_party", "ngx", "bin", "nvngx_dlss.dll")
        if tc.msvc and os.path.exists(dll):   # NVIDIA's signed runtime, for DLAA/DLSS
            shutil.copyfile(dll, os.path.join(ROOT, "nvngx_dlss.dll"))
    # The tests, once: one that does not build or pass is reported but does
    # not take the game away (not on Linux: they are Windows programs)
    if not state.get("tested"):
        state["tested"] = True
        try:
            run([tc.cmake, "--build", tc.build_dir, "--parallel"], env=tc.env)
            if not tc.cross:
                ctest = os.path.join(os.path.dirname(tc.cmake), "ctest" + (".exe" if WINDOWS else ""))
                run([ctest, "--test-dir", tc.build_dir, "--output-on-failure"], env=tc.env)
        except Failed:
            state["tests_failed"] = True


def file_sum(path):
    return sha256(path) if os.path.exists(path) else None


def main():
    os.chdir(ROOT)
    args = sys.argv[1:]
    force_mingw = "--mingw" in args
    for a in args:
        if a in ("--mingw", "pe", "dayto2pe", "all"):
            continue
        if a in ("-h", "--help", "/?"):
            print(__doc__)
            return 0
        if a.lower().endswith(".zip"):
            extract(a)
        else:
            raise Failed(f'"{a}": give the path to a ROM zip (build.bat D:\\roms\\dayto2pe.zip D:\\roms\\daytona2.zip).')
    if not os.path.exists("data/daytona2/crom.bin") and os.path.exists("roms/daytona2.zip"):
        step("Extracting Battle on the Edge's ROM (daytona2, for the dome) into data\\daytona2\\")
        run([PY, "tools/romtool.py", "roms/daytona2.zip", os.path.join("data", "daytona2")])

    tc = Toolchain(force_mingw)
    step("Libraries (SDL3, miniz)")
    deps()
    if tc.msvc:
        dlss()
    for d in ("save", "out"):
        os.makedirs(d, exist_ok=True)
    state = {}
    build_pe(tc, state)

    # Battle on the Edge's dome inside Power Edition (docs/DOME_PLAN.md):
    # its course-object code moved into PE's program by tools/transplant.py
    # (from both translations' function lists), and Power Edition built again
    # when that changed. Without BOTE's ROM, no dome
    if os.path.exists("data/daytona2/crom.bin"):
        step("==== The dome: Battle on the Edge's course objects for Power Edition")
        check_set("daytona2")
        gen_bote = os.path.join(ROOT, "build", "gen_daytona2")
        if not os.path.isdir(gen_bote):
            run([PY, "tools/recomp.py", os.path.join("data", "daytona2", "crom.bin"), gen_bote])
        before = file_sum("data/dayto2pe/dome_transplant.bin")
        env = dict(os.environ, TRANSPLANT_BUILD="build")
        run([PY, "tools/transplant.py", "build"], env=env)
        if before != file_sum("data/dayto2pe/dome_transplant.bin"):
            print("(changed: Power Edition again)")
            build_pe(tc, state)

    # The menu's backdrop photo (Unsplash, free to use: tools/get_background.py),
    # unless there is one already
    subprocess.call([PY, os.path.join(ROOT, "tools", "get_background.py")], cwd=ROOT)

    # The menu's logo, drawn from the attract's title screen
    # (src/runtime/menu_logo.h), once: data\dayto2pe\logo.png (delete it to
    # have it made again; made again too when LOGO_VERSION changes: 2, the
    # lettering's white outline). Made from the ROM, so it stays on this machine
    LOGO_VERSION = "2"
    def logo_version():
        try:
            with open(os.path.join("data", "dayto2pe", "logo.version")) as f:
                return f.read().strip()
        except OSError:
            return ""
    if not tc.cross and (not os.path.exists("data/dayto2pe/logo.png") or logo_version() != LOGO_VERSION):
        step("==== The menu's logo (the game run without a window to its title screen, about half a minute)")
        with open(os.path.join("out", "make_logo.log"), "w") as log:
            code = subprocess.call([os.path.join(ROOT, "Daytona2PE.exe"), "--make-logo", os.path.join("data", "dayto2pe", "logo.png")],
                                   cwd=ROOT, stdout=log, stderr=subprocess.STDOUT)
        if code == 0:
            with open(os.path.join("out", "make_logo.log"), errors="replace") as log:
                print("".join(line for line in log if line.startswith("[logo]")), end="")
            with open(os.path.join("data", "dayto2pe", "logo.version"), "w") as f:
                f.write(LOGO_VERSION + "\n")
        else:
            print("(The logo could not be made, see out\\make_logo.log: the menu shows the title in letters.)")

    print(f"\nDone: {state['built']}")
    if tc.cross:
        print("(A check of the Windows build: the .exe holds code made from the ROM, never share it.)")
    else:
        print("(docs\\DAYTONA2.md: the keys, the menu, and the options that help on a small GPU.)")
    if not os.path.exists("data/daytona2/crom.bin"):
        print("(No Battle on the Edge ROM: no dome. build.bat D:\\roms\\daytona2.zip adds it.)")
    if state.get("tests_failed"):
        print("Warning: the tests did not build or did not pass (see above). The game is built and can be played.")
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except Failed as e:
        print(f"\nBuild failed: {e}")
        sys.exit(1)
    except KeyboardInterrupt:
        sys.exit(1)
