# Launcher release packages

The **Package launcher** workflow runs on packaging pull requests and manual dispatches. These builds only upload Actions artifacts. Both CMake and the packaging jobs derive the version from the exact stable Git tag. Untagged development builds use `0.0.0`. Use a fresh checkout for each build. The scripts install dependencies and test packages on disposable runners.

| Target | Installer or bundle | Portable |
| --- | --- | --- |
| Windows x86 | Inno Setup EXE | ZIP |
| Windows x64 | Inno Setup EXE | ZIP |
| macOS Apple Silicon | DMG with an Applications shortcut | ZIP containing the app |
| Linux x86-64 | AppImage and Flatpak | tar.gz |

The Windows jobs build separate native executables. The x86 job builds Qt from source with vcpkg and may take considerably longer on a cold cache. Both installers are per-user. On macOS drag the app out of the disk image into Applications. For portable use, extract the archive to a writable folder before launching.

The AppImage uses installed storage because its mount is read-only. The Linux bundles include Qt plugins for Wayland and X11. The packaging workflow checks startup on a headless Weston compositor for all three formats. The Linux bundles target Ubuntu 24.04 or compatible glibc and require host graphics drivers. The Flatpak is a standalone bundle for the Freedesktop 25.08 runtime. It can read home folders and write to Documents and Downloads for exports. Grant access to any additional game or export folders in Flatpak settings. The game runs in the same sandbox. Flatpak owns launcher updates. This workflow does not publish to Flathub or a distribution repository.

## Prepare a stable release

1. Merge the reviewed release PR from `develop` into `main`. Tag the resulting commit with a stable version such as `v1.2.3` and push the tag. The workflow rejects malformed versions and commits outside the first-parent history of `main`.
2. Wait for validation and all four packaging jobs. The workflow checks the nine filenames, generates `SHA256SUMS`, and uploads the complete set as the `release` artifact. Only a tag push can create a draft GitHub Release. Existing releases are never overwritten.
3. Download the draft assets and run `sha256sum -c SHA256SUMS` from the download directory. Mark the AppImage executable after download. Test installation, startup, portable export and game launch with existing data on clean target systems. Check that the copied macOS app still exports after ejecting the DMG.
4. Review the release notes and publish the draft once the checks pass. Windows binaries are unsigned and the macOS app is ad hoc signed without notarization. Account for operating-system security warnings before distribution.

The AppImage packager and runtime are verified against the digests in `packaging/linux.sh`. If a continuous upstream asset changes, review the new upstream release and update its digest before rebuilding.
