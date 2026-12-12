# ra2yrcpp

Library for interacting with Red Alert 2 Yuri's Revenge game process with protobuf based protocol over TCP. Inspired by [s2client-api](https://github.com/Blizzard/s2client-api).

## Usage

Download the [latest release](https://github.com/shmocz/ra2yrcpp/releases/download/latest/ra2yrcpp.zip) and copy `libra2yrcpp.dll` and `zlib1.dll` next to `gamemd.exe`. Create `ra2yrcpp.json` in that folder, for example:

```json
{
  "port": 14521,
  "allowedHostsRegex": "0.0.0.0|127.0.0.1|172..+",
  "logFilename": "ra2yrcpp.log"
}
```

### Syringe + yrpp-spawner

Use Syringe to load yrpp-spawner, Phobos, Ares and ra2yrcpp from the game folder.

> [!NOTE]
> Syringe expects a trailing space inside the executable argument.

Run the game:

```bash
Syringe.exe "gamemd.exe " -SPAWN -CD -LOG
```

## Building

`ra2yrcpp` depends on following software:

- argparse
- asio
- cmake
- fmt
- protobuf
- websocketpp
- wine (Optional: see section about cross-compilation and protoc)
- xbyak
- zlib

All dependencies except cmake, python, zlib and wine are already included as submodules.

For `clang-cl`, zlib sources might be needed:

```bash
git clone -b v1.2.8 https://github.com/madler/zlib.git 3rdparty/zlib
```

### Build with Docker (recommended)

Build the builder image and the library with MinGW (default):

```bash
docker compose build builder
./scripts/tools.sh docker-build
```

Before CMake, `docker-build` and `docker-release` check formatting, then run cpplint and Cppcheck in that order.
These checks do not rewrite sources or require a clean checkout.
The separate `ra2ai/run.py prepare` workflow requires a clean `ra2yrcpp` checkout (no tracked changes) before and after `docker-format`.

Optional environment variables:

- `RA2YRCPP_BUILDER_IMAGE`: Docker image tag of the builder (default: `shmocz/ra2yrcpp:latest`). This can be used to test local images.
- `RA2YRPROTO_SOURCE_DIR`: Absolute path to a local `ra2yrproto` checkout (defaults to the bundled submodule at `./src/protocol/ra2yrproto`). Uncommitted changes will also be picked up.

#### Optional checks and formatting

Run just the checks:

```bash
./scripts/tools.sh docker-lint
```

Format tracked files in place and recheck them:

```bash
./scripts/tools.sh docker-format
```

#### File scope and fixes

- Formatting applies to `CMakeLists.txt` and C/C++ files, excluding `3rdparty/`, generated `*.pb.cc` and `*.pb.h` files, and symlinks.
- Formatting checks also cover untracked files, except for files ignored by Git. Format untracked files manually or stage them before running `docker-format`.
- Fix cpplint and Cppcheck findings manually.

### General build instructions (for developers)

Run `./scripts/tools.sh <command>`:

| Docker | Local | Purpose |
| --- | --- | --- |
| `docker-build` | `build-cpp` | Check, build and install |
| `docker-release` | `create-release` | Build, test and package |
| `docker-lint` | `lint-project` | Run checks only |
| `docker-format` | `format-project` | Format tracked files in place and recheck them |

Local tools (versions from `docker/Dockerfile`):

- Formatting: Git, cmake-format (`cmakelang[yaml]` 0.6.13) and clang-format 19.1.6.
- Checks and builds: the formatting tools plus cpplint 2.0.2 and Cppcheck 2.17.1.

#### Obtain protobuf

> **Warning**
> Builds of libprotobuf lack compatibility across different compilers. Attempting to link a MinGW compiled library in MSVC/clang-cl toolchain, or vice versa, will result in errors.

If you built the main docker image then protobuf has already been built and you can copy the files from there:

```bash
mkdir -p opt/usr
docker compose cp -L builder:/usr/i686-w64-mingw32 opt/usr
docker compose cp -L builder:/usr/bin/protoc opt/bin
```

#### Build

Pick a toolchain of your choice, release type and the build script:

```bash
export CMAKE_TOOLCHAIN_FILE=<toolchain-path>
export CMAKE_BUILD_TYPE=Release
./scripts/tools.sh build-cpp
```

This performs the build and installation under `cbuild/<toolchain-id>-<release-type>`.

Alternatively invoke cmake directly:

```bash
mkdir -p build pkg
cmake \
  -DCMAKE_INSTALL_PREFIX=pkg \
  --toolchain <toolchain-path> \
  -S . -B build \
  cmake --build build --config Release --target all -j $(nproc) \
  cmake --build build --config Release --target install
```

The following build options are available:

- `RA2YRCPP_BUILD_MAIN_DLL` Whether to build the main YRpp-dependent DLL and related utilities. Default: `ON`
- `RA2YRCPP_BUILD_TESTS` Whether to build test executables. Default: `ON`
- `RA2YRCPP_DEBUG_LOG` Enable debug logging even for non-debug targets. Default: `OFF`
- `RA2YRCPP_SYSTEM_PROTOBUF` Use system protobuf headers instead of the submodule. Useful when working on native builds. Default: `OFF`

### Build using clang-cl

Clang-cl requires MSVC SDK, which will be downloaded when building the `clang-cl-msvc.Dockerfile` image. Once downloaded, modify the toolchain file at `toolchains/clang-cl-msvc.cmake` to point to correct SDK paths.

Also get the static zlib library, and adjust `ZLIB_LIBRARY` in the toolchain file accordingly. On Linux systems the library might be present if MinGW cross compilation toolchain has been installed.

Execute build with:

```bash
export CMAKE_TOOLCHAIN_FILE=toolchains/clang-cl-msvc.cmake
./scripts/tools.sh build-cpp
```

The build and install directories are `build` and `pkg` under `cbuild/<toolchain-name>-$CMAKE_BUILD_TYPE`.

### Build using MinGW

The instructions are identical to `clang-cl`, consult the reference toolchain file at `mingw-w64-i686.cmake`.

```bash
export CMAKE_TOOLCHAIN_FILE=toolchains/mingw-w64-i686.cmake
./scripts/tools.sh build-cpp
```

### Build core library natively without YRpp

The core component and it's related tests do not depend on Windows, and can be built natively using `RA2YRCPP_BUILD_MAIN_DLL=OFF` CMake option. This is useful when debugging code of the main service. You can specify additional compile/link options for test executables in the `RA2YRCPP_EXTRA_FLAGS` variable. For instance, to enable ASan and UBSan on GCC or Clang:

```cmake
set(RA2YRCPP_EXTRA_FLAGS -fsanitize=address -fsanitize=undefined)
```

### Using different protobuf version

> **Warning**
> Currently supported only for native builds (`RA2YRCPP_BUILD_MAIN_DLL=OFF`)

Newer versions of protobuf use abseil library and may require additional linking flags. These can be specified in the toolchain file like this:

```cmake
set(PROTOBUF_EXTRA_LIBS absl_status absl_log_internal_check_op absl_log_internal_message)
```

Exact list of libraries may vary across systems and protobuf versions.

## Options

### Recording game data

> **Warning**
> The uncompressed recording can be very large. Consider downsampling or transforming it into less verbose format for further processing.

A callback is created to save game state at the beginning of each frame. To output these to a file, set the `recordFilename` setting, e.g. `"recordFilename": "record.pb.gz"`. The states are stored as compressed consecutive serialized protobuf messages. After exiting the game, the recording can be dumped as lines of JSON strings with the tool `ra2yrcppcli.exe`.

## Troubleshooting

### The game doesn't start

This can happen if ra2yrcpp cannot load zlib DLL. Ensure that `zlib1.dll` is placed in the same folder as `libra2yrcpp.dll`.

### The game freezes shortly after loading

Anti-cheat mechanism tends to cause this. Use the non-hardened version of the spawner:

- The [yrpp-spawner](https://github.com/CnCNet/yrpp-spawner/releases) (not the "CnCNetYR" version)

### Cannot attach debugger when using Syringe

This happens if debugging on Windows or with `winedbg` on Linux (regular `gdb` should work fine). Compile ra2yrcpp with `Debug` build variant, which causes it to detach from active debugger at initialization.

## Credits

- **shmocz**
- **[CnCNet](https://github.com/CnCNet) Contributors**
- **[Phobos](https://github.com/Phobos-developers/Phobos) and YRpp contributors**

## Legal and license

[![GPL v3](https://www.gnu.org/graphics/gplv3-127x51.png)](https://opensource.org/licenses/GPL-3.0)

This project has no direct association to Electronic Arts Inc. Command and Conquer, Yuri's Revenge, Red Alert, Westwood Studios, EA GAMES, the EA GAMES logo and Electronic Arts are trademarks or registered trademarks of Electronic Arts Inc. in the U.S. and/or other countries. All rights reserved.
