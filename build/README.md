# Compiling the engine

You only need this to change the C++ code in `engine/`. The files of the page (`play/web/*.html`, `*.js`) are used as they are, except `moteur.js`, which is made here.

On Linux, macOS or Windows with WSL. Allow about 5 GB of disk.

| Tool | Version used |
|---|---|
| Emscripten (emsdk) | 6.0.11 |
| CMake | 3.28 |
| Ninja | 1.11 |
| vcpkg | commit `93b43bed9b476f9a4d0b49137cb3f419073f2dfe` |
| Font | Liberation Sans (package `fonts-liberation` on Debian and Ubuntu) |

```bash
git clone https://github.com/emscripten-core/emsdk ~/emsdk
~/emsdk/emsdk install 6.0.11
~/emsdk/emsdk activate 6.0.11
git clone https://github.com/microsoft/vcpkg ~/vcpkg
git -C ~/vcpkg checkout 93b43bed9b476f9a4d0b49137cb3f419073f2dfe
~/vcpkg/bootstrap-vcpkg.sh
```

Then, from the root of this repository:

```bash
source ~/emsdk/emsdk_env.sh
export VCPKG_ROOT=~/vcpkg
./build/build.sh
```

The first time downloads the libraries and compiles everything; afterwards, only what changed. The result goes to `play/web/` (`moteur.js`, `moteur-code.bin`, `moteur-police.bin`). Restart the server, reload the page.

`vcpkg-overlay/` takes FreeType from GitHub instead of its usual server.

The players of one match must all have the same engine, otherwise the game reports a mismatch.
