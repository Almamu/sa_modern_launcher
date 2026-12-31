# sa_modern launcher

Run the launcher **from the game folder**. It checks an existing sa_modern installation against the latest stable [GitHub release](https://github.com/Almamu/sa_modern/releases), updates an older recognized copy and starts the game. A failed check offers Retry and, when the local copy passes inspection, Play installed. A failed update blocks launch.

This first version requires your own PC game data and an installed sa_modern build. Back up your game and use a disposable copy while testing. Keep the launcher outside that copy. The working directory determines which installation is inspected.

## Build and run

Use CMake 3.24+, a C++20 compiler, Qt 6.5+ with Widgets, Network and Test, and libarchive with ZIP and XZ support. The build uses installed dependencies.

```sh
cmake -S . -B build/desktop -DCMAKE_BUILD_TYPE=Release
cmake --build build/desktop --config Release
ctest --test-dir build/desktop -C Release --no-tests=error --output-on-failure
cmake --install build/desktop --config Release --prefix "$PWD/build/stage"
launcher="$PWD/build/stage/bin/sa_modern_launcher"
(cd "$GAME_ROOT" && "$launcher")
```

Set `GAME_ROOT` to the absolute path of your disposable installation first. See the [quickstart](specs/001-update-and-launch/quickstart.md) for Windows and macOS commands. Linux uses system runtime libraries.

For the portable workflow alone, configure with `cmake -S . -B build/core -DSA_CORE_ONLY=ON`, then build and test that directory. The core has no Qt or libarchive dependency. Runtime code coordinates adapters. Presentation maps snapshots to text and the desktop layer owns widgets.

See [compatibility](docs/release-compatibility.md) and [validation status](specs/001-update-and-launch/evidence/acceptance.md) before testing. Leave `.sa_modern_launcher/` intact during recovery.

On Windows, run the install command in a Visual Studio developer shell with the libarchive runtime available beside its import library, in the corresponding bin directory or on PATH. Keep the entire installed tree together so the launcher can find its DLLs and Qt plugins.

On macOS 27, use Qt 6.12.1 and point CMake at the Qt prefix and Homebrew libarchive. Qt 6.8.3 requests the unavailable AGL framework on the tested SDKs. To launch from the intended game directory, invoke the executable inside the installed bundle as shown in the [quickstart](specs/001-update-and-launch/quickstart.md#live-smoke-test).
