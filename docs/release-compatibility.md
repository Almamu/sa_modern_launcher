# Game compatibility and catalog maintenance

The launcher captures the process working directory once. The following targets require native validation before release.

| Host | Player archive suffix | Executable relative to the working folder |
| --- | --- | --- |
| Windows 11 x64 | windows-x64.zip or installed windows-x86.zip | gta_sa.exe |
| Ubuntu 24.04 GNOME x86-64 or arm64 | linux-x86-64.tar.xz or linux-aarch64.tar.xz | gta_sa |
| macOS 15 Intel or Apple Silicon | macos-universal.zip, or macos-arm64.zip on Apple Silicon | gtasa-pc.app/Contents/MacOS/gtasa-pc |

Windows receives no arguments. Linux and macOS receive `--data` and the absolute folder as separate arguments. The child starts in that folder with `GTASA_DATA` removed from its environment. A successful launch means the OS started a process. Game initialization and gameplay require separate tests.

## Eligible data

* The PC profile contains 411 records from a retail DVD installation tree. The original script hashes agree with the upstream reference. Independently confirm the US regional identification before publishing the profile.
* Optional PAL SLES-52541 v1.03 replacements cover 103 destinations. Verify the serial and version in SYSTEM.CNF. Use both IMG map archives and the eligible map files together. Keep the PC occlusion IPLs, TUNNELS.IPL and AUDIOZON.IPL. PLAYER.IMG, CUTSCENE.IMG and PLANTS.DAT can be selected independently. Preserve the active group and keep official ps2/ fixes separate.
* Embedded v0.4.0 and v0.5.0 inventories record executable and file hashes, sizes, modes and required flags by architecture. Debug and source packages are excluded. Check the [release contract](../specs/001-update-and-launch/contracts/release.md) for the exact layout and limits.
* An unknown executable cannot grant replacement rights. A matching receipt can identify a newer installed release when corroborated by the latest official archive digest and local files. When that release ceases to be latest, operators may need a refreshed embedded profile before automatic updates resume.
* Missing required assets, changed managed files, unknown bundle contents, ambiguous destinations and unverified recovery can block progress. Preserve local changes separately before retrying. No sample mod names are blacklisted.

## Refresh fingerprints offline

1. Prepare clean, owner-supplied PC and PS2 trees outside version control. The PC root contains data, audio, anim, models, movies, text and the retail executable. Verify the disc revisions independently.
2. For each stable tag, save the official Almamu/sa_modern release response as `RELEASES/vX.Y.Z/meta.json`. Put that release's SHA256SUMS and all matching player archives beside it. Preserve filenames. Do not mix tags.
3. Build and run the offline tool into an empty output directory.

```sh
cmake --build build/desktop --config Release --target catalog_tool
build/desktop/catalog_tool "$PC_ROOT" "$PS2_ROOT" "$RELEASES" "$OUTPUT"
diff -ru resources/catalog "$OUTPUT"
```

4. Repeat generation in a second clean directory and compare bytes. Review every changed destination, digest, script, library and permission. Confirm the executable and siblings against the tagged build. Copy only reviewed JSON into resources/catalog and rebuild. Run the workflow, transaction and presentation tests plus native smoke tests before publishing.

The reader verifies the exact player asset against one SHA256SUMS entry and any GitHub digest. It strips one expected package directory on Windows and Linux. macOS ships a top-level bundle and sibling data. The sole permitted link is the bundle's relative SDL3 alias to libSDL3.0.dylib. No game files or downloaded packages belong in the repository.
