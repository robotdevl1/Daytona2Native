@echo off
rem Builds Daytona USA 2 Native on Windows: Daytona2PE.exe, Daytona USA 2 Power
rem Edition, from your own ROMs. The work is done by tools\windows\build.py
rem (its first lines: the compilers it uses and what it downloads).
rem
rem   build.bat D:\roms\dayto2pe.zip D:\roms\daytona2.zip
rem       the zips only the first time (or put them in roms\); daytona2.zip
rem       (Battle on the Edge) adds the dome as BEGINNER's other scenery
rem   build.bat
rem       again, from data\ (after an update)
rem   build.bat --mingw
rem       llvm-mingw instead of Visual Studio (downloaded, nothing installed)
rem
rem Needs Python 3.10 or later (python.org, or: winget install Python.Python.3.13).
rem Visual Studio 2022 Build Tools with "Desktop development with C++" if you
rem have it; without it everything else is downloaded into build\toolchain\.
setlocal
cd /d "%~dp0"
rem Started with a double click (cmd /c): keep the window open at the end so the
rem message can be read
set "PAUSE_AT_END="
for %%a in (%cmdcmdline%) do if /i "%%~a"=="/c" set PAUSE_AT_END=1

rem Python 3.10 or later. Every candidate is run and checked: "python" in PATH can
rem be an older one or the Microsoft Store alias (which only opens the Store). In
rem order: the py launcher's newest Python 3, python in PATH, then the python.org
rem installs (per user and for all users), whether or not they are in PATH
set "BUILD_PY="
call :try_py py -3
if not defined BUILD_PY call :try_py python
if not defined BUILD_PY for /d %%d in ("%LOCALAPPDATA%\Programs\Python\Python3*" "%ProgramFiles%\Python3*") do if not defined BUILD_PY if exist "%%~d\python.exe" call :try_py "%%~d\python.exe"
if not defined BUILD_PY goto no_python
%BUILD_PY% -c "import sys; print('Python ' + sys.version.split()[0] + ': ' + sys.executable)"

%BUILD_PY% tools\windows\build.py %*
set "RESULT=%errorlevel%"
if defined PAUSE_AT_END pause
exit /b %RESULT%

:try_py
%* -c "import sys; sys.exit(sys.version_info < (3, 10))" >nul 2>&1 && set "BUILD_PY=%*"
exit /b 0

:no_python
echo Python 3.10 or later not found ^(an older Python or the Microsoft Store alias does not count^).
echo Install it from https://www.python.org/downloads/ ^(tick "Add python.exe to PATH"^)
echo or with: winget install Python.Python.3.13
echo then run build.bat again.
if defined PAUSE_AT_END pause
exit /b 1
