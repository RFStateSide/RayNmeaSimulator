# Windows CMake development

Qualified native kit: Qt6.10.3 mingw_64, MinGW GCC13.1.0 x64, CMake3.30.5,
Ninja1.12.1, SDL2 2.30.9 MinGW SDK. Use [the CMake guide](build-cmake.md)
for Debug/Release presets, focused tests and helpers. The Qt Creator workflow
below starts from a fresh clone; command-line builds are an alternative.

## Install prerequisites and provision the clone

Install Git, Python **3.11 or newer**, and Qt with the **Desktop Qt 6.10.3
MinGW 64-bit** kit, its matching **MinGW 13.1.0 64-bit** compiler, CMake and
Ninja. Select Qt modules Core, Gui, Widgets, Network, SerialPort, Xml, Charts,
Positioning and WebSockets; add Qt Test for regression builds. Do not select an
MSVC, LLVM-MinGW, 32-bit or WebAssembly kit for this workflow.

In a normal PowerShell window under the same Windows account that will run
Qt Creator, check that `python --version` and `git --version` work, then run:

```powershell
git clone https://github.com/RFStateSide/RayNmeaSimulator.git
Set-Location RayNmeaSimulator
python scripts/dependencies.py acquire --with-sdl2
python scripts/dependencies.py verify --with-sdl2
```

The explicit acquisition step downloads the pinned marine sources and SDL2 SDK
to the clone's ignored `.dependencies` directory. CMake configuration and builds
verify these files; they do not acquire missing dependencies. Keep both the
SDL2 SDK and `.dependencies/.downloads/SDL2-devel-2.30.9-mingw.tar.gz`: verification
requires the archive as well as the extracted files.

Restart Qt Creator after installing tools or changing PATH so it inherits the
new environment. If Python is not found, set `Python3_EXECUTABLE` in the project's
CMake configuration to the installed interpreter, for example
`C:/Program Files/Python313/python.exe` (use your actual path).

## Configure and build in Qt Creator

Paths below use `C:/Programming/Qt/RayNmeaSimulator` as an example clone and
`C:/Qt` as an example Qt installation. Substitute your own paths; the clone
does not need to be under `C:/Programming/Qt`.

1. Choose **File > Open Project**, open the clone's top-level `CMakeLists.txt`,
   and select **Desktop Qt 6.10.3 MinGW 64-bit**. Deselect any automatically
   selected different kit. Select **Debug** and click **Configure Project**.
2. Open **Projects > Build Settings** for RayNmeaSimulator. Use a dedicated
   build directory such as
   `C:/Programming/Qt/RayNmeaSimulator/build/cmake/qtcreator-debug-ninja`.
   Keep Release and test builds in separate directories. Do not reuse a build
   directory copied from another computer or generated with another kit.
3. Under **CMake > Initial Configuration**, set the following values. You can
   use **Batch Edit** to enter these two lines:

   ```text
   -DCMAKE_GENERATOR:STRING=Ninja
   -DBUILD_TESTING:BOOL=OFF
   ```

   Set **Build type** to `Debug`. The selected kit should supply
   `CMAKE_PREFIX_PATH=C:/Qt/6.10.3/mingw_64` and the compilers under
   `C:/Qt/Tools/mingw1310_64/bin`. Verify that the kit uses the installed CMake
   and Ninja tools; the qualified versions are CMake 3.30.5 and Ninja 1.12.1.
   With the default clone-local stage, dependency-root overrides are unnecessary.
4. Click **Re-configure with Initial Parameters** below the CMake configuration
   table and confirm the configuration reset. This regenerates CMake's cache
   in the selected build directory; source files are preserved. Changing a
   value in **Initial Configuration** alone does not apply it to an existing
   cache. If you change the build directory, check/re-enter these values in
   that directory before reconfiguring.
5. Confirm **Current Configuration** shows `CMAKE_GENERATOR=Ninja`,
   `CMAKE_BUILD_TYPE=Debug`, and `BUILD_TESTING=OFF`. CMake output should report
   successful marine/SDL2 verification and finish with **Configuring done** and
   **Generating done**. If it still shows `MinGW Makefiles`, repeat step 4;
   renaming the directory to include `ninja` does not select the generator.
6. In **Build Steps**, leave the ordinary `all` target selected (or select
   `RayNmeaSimulator` for the application). Choose **Build > Build Project
   "RayNmeaSimulator"** or press **Ctrl+B**. Avoid **Build All Projects** when
   other projects are open. A successful build creates `RayNmeaSimulator.exe`
   in the selected build directory. This does not create an installer.

For a Release configuration, use a separate `qtcreator-release-ninja` directory,
`CMAKE_BUILD_TYPE=Release`, `BUILD_TESTING=OFF`, and
`CMAKE_CXX_FLAGS_RELEASE=-O2 -DNDEBUG`. For dedicated test configurations and
explicit test-target selection, see [the CMake guide](build-cmake.md#qt-creator).

## Run from Qt Creator

1. Open **Projects > Run Settings** and select the `RayNmeaSimulator` run
   configuration. Verify the executable is in your selected build directory.
   Leave **Add build library search path to PATH** enabled for the kit's Qt and
   compiler runtime libraries.
2. Expand **Environment**, retain **Use Build Environment**, and use **Batch
   Edit** to prepend SDL2's `bin` directory to the existing `Path`:

   ```text
   Path=+C:\Programming\Qt\RayNmeaSimulator\.dependencies\SDL2-2.30.9\x86_64-w64-mingw32\bin
   ```

   Replace the example clone path with yours. Qt Creator's `=+` syntax prepends
   the value; it preserves the inherited PATH. Do not replace PATH with only
   this directory or copy SDL2.dll into a Windows system directory.
3. Press **Ctrl+R** to run. Ordinary runs use normal user preferences; use the
   [isolated manual helper](build-cmake.md#isolated-manual-helpers) when you need
   a disposable settings profile.
4. Close and reopen the project after configuration to save and verify the
   machine-local Qt Creator settings. These settings are ignored by Git, so
   each fresh clone/computer must configure its own kit and runtime paths.

## Troubleshooting a fresh workstation

- **Missing Python or Git:** check their availability under the account running
  Qt Creator, restart the IDE after PATH changes, and set `Python3_EXECUTABLE`
  explicitly if necessary. Python is needed during builds as well as provisioning.
- **Missing dependency or integrity failure:** run the verification command above
  from the clone directory. Check cached `DEPS_ROOT`, individual marine roots,
  `SDL2_ROOT`, and `SDL2_ARCHIVE` for paths belonging to another computer. Use a
  fresh build directory with the clone-local stage; do not bypass verification.
- **SDL2 PermissionError / access denied during configuration:** dependencies
  staged by an administrator or a different account can verify in that session
  while remaining unreadable to desktop Qt Creator. Check access as the Qt
  Creator user to both the cached archive and the complete extracted SDK.
  Provision under that user where possible. If ACL repair is needed, restrict
  it to these staged SDL2 paths and that user: read access for the archive,
  read/traverse access for SDK folders and read access for SDK files. Re-run
  verification under the desktop user. Do not grant broad access to the drive
  or disable the dependency checks.
- **SDL2.dll missing when running:** check the project's Run Environment entry
  above, including the actual clone path and `x86_64-w64-mingw32/bin` suffix.
  A successful compile/link does not establish the runtime DLL search path.
- **Wrong compiler, Qt version or generator:** recheck the selected kit and
  Current Configuration, then use a separate build directory and apply the
  initial parameters. Preserve other projects' kit/run settings.

## Command-line alternative

```powershell
$env:PATH = "$env:QT_ROOT/bin;$env:MINGW_ROOT/bin;<CMake-bin>;<Ninja-directory>;" + $env:PATH
python scripts/dependencies.py acquire --with-sdl2
python scripts/dependencies.py verify --with-sdl2
cmake --preset dev-debug "-DCMAKE_PREFIX_PATH=$env:QT_ROOT"
cmake --build --preset dev-debug --target RayNmeaSimulator
cmake --preset dev-release "-DCMAKE_PREFIX_PATH=$env:QT_ROOT"
cmake --build --preset dev-release --target RayNmeaSimulator
```

Set QT_ROOT/MINGW_ROOT to matching installed SDK prefixes; replace tool-path
placeholders. Runtime PATH also needs .dependencies/SDL2-2.30.9/x86_64-w64-mingw32/bin.
No toolchain upgrade/download occurs during configuration. Do not mix MinGW/MSVC,
x86/x64 or Qt versions. The Windows icon/RC resource is part of the CMake target.

Accepted Qt Creator Debug/Release build/run, GDB and focused CTest remain the
developer workflow. Preserve local kit/run settings. For settings-safe manual
launch use cmake-dev.py run with RayNmeaSimulator-isolated; ordinary production
builds use normal preferences. --no-nmea alone does not isolate those preferences.
Windows route_acceptance_fixture remains memory-only and supports --smoke.

Software qualification is not physical CAN qualification. Keep Actisense Release
RX-only/Debug experimental restrictions and explicit Enable Sending. Installers,
DLL/plugin deployment and clean-machine testing remain Issue #18. Earlier Windows
toolchain/build instructions are preserved under history, not current support claims.
