# ![sa_modern launcher](resources/branding/banner.svg)

> [!WARNING]
> **sa_modern_launcher is experimental.** You may encounter problems installing, updating or launching the game. Keep backups of your saves and mods. If something goes wrong, [report it on GitHub](https://github.com/Almamu/sa_modern_launcher/issues) with your operating system, launcher version and package type.

Read the changelog, choose a [sa_modern GitHub release](https://github.com/Almamu/sa_modern/releases) and press **Play**. The launcher waits for your choice before downloading, installing or starting the game. It verifies the platform archive against SHA256SUMS and keeps the runtime separate from your game data. Bring your own PC game data. A prior sa_modern installation is optional.

## <img src="resources/branding/launcher.svg" width="28" height="28" alt=""> First launch

Start the launcher from a writable location. It looks for a saved folder, nearby installations and common host locations. Select a folder when asked. Settings lets you change the game data folder, compatible build and supported launch options. The launcher checks required assets in place. It leaves mods, saves and manual installations where they are. The game decides how to resolve overlapping files.

* Portable builds default to `Game/Runtime`, `Archives` and `.sa_modern_launcher` beside the launcher or outside the macOS app bundle. The portable game subfolder can be changed.
* Installed builds use your account’s application configuration, data and cache locations under `sa_modern`. Only the game data location is configurable. Package-managed builds use the same locations and leave launcher updates to the package manager.

Use **Settings → Storage** to copy managed files and preferences to installed storage. The original files stay in place. An installed distribution can export a fresh portable launcher, verified runtime and all retained releases to an empty folder. Select the recipient’s own game data on first use.

## Offline use

Keep `Archives` intact. The launcher retains verified downloads across versions and architectures. Use **Manage → Export** to share selected archives, or **Import** to verify a shared collection. On another host, check the exact stable tag, platform, architecture and filename against the official GitHub release. Check online or supply its SHA-256 from an independent trusted device. A checksum that travelled with the archive cannot establish trust on its own.

## Choosing a version

**Latest stable** follows the highest compatible game release. If the installed game is newer, it stays selected. Choose an exact tag to pin it across restarts or deliberately downgrade. A missing pin stays selected until you change it. If two builds share a tag and filename but have different checksums, choose the saved or replacement copy. The launcher asks again next session and retains both verified archives.

**Play offline** appears when the release check fails and a trusted copy is available. Latest prefers the installed version. On a clean setup it selects the newest compatible verified archive. To use a different local version, select it explicitly. If game data is missing, reconnect it or change the folder in Settings. You can continue with modified assets after reviewing the warning.

**Retry** on a lookup refreshes information only. Retrying failed preparation or startup can launch the same selection once. Cancel clears that request. Closing during file changes waits for safe completion or rollback and leaves an already started game running. Preserve the runtime’s `.sa_modern_launcher` directory during recovery. See [compatibility and recovery](docs/release-compatibility.md).

## Build and test

Use CMake 3.24+, C++20, Qt 6.5+ Core, Widgets, Network and Test, and libarchive with ZIP and XZ support.

```sh
cmake -S . -B build/desktop -DCMAKE_BUILD_TYPE=Release
cmake --build build/desktop --config Release
ctest --test-dir build/desktop -C Release --no-tests=error --output-on-failure
cmake --install build/desktop --config Release --prefix "$PWD/build/standalone"
```

For the dependency-free workflow tests, configure a separate directory with `-DSA_CORE_ONLY=ON`. The core owns decisions, the runtime coordinates adapters and Qt widgets handle presentation. See the [launcher home quickstart](specs/002-launcher-home/quickstart.md) and [validation record](specs/001-update-and-launch/evidence/acceptance.md) for platform checks and remaining limitations.
