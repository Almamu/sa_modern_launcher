# Official game release and launch contract

## Proposed launcher validation matrix

| Launcher baseline | Player assets to validate |
| --- | --- |
| Windows 11 x64 | x64 and compatible installed x86 |
| Ubuntu 24.04 GNOME x86-64 or arm64 | Matching Linux x86-64 or aarch64 |
| macOS 15 Intel or Apple Silicon | Universal on both, arm64 on Apple Silicon only |

These are initial test targets. Asset recognition below does not promise a 32-bit
launcher or support on untested distributions. No package repository is introduced.

## Discovery

Use HTTPS GET https://api.github.com/repos/Almamu/sa_modern/releases/latest with a
launcher User-Agent and GitHub JSON accept header. Require a published, non-draft,
non-prerelease response with a stable vX.Y.Z tag. Compare checked numeric components,
never lexical strings. Reject malformed, missing or ambiguous identity. Treat transport,
timeout, rate limits and invalid metadata as unavailable online evidence. Use the
[ordered decisions](../spec.md#ordered-decisions-and-deadlines) for local packages,
offline play and unsafe repair. No mirrors,
branch builds, launcher releases, or speculative game downloads.

For first installation or a confirmed older managed version, select one uploaded asset named `gtasa-pc-{tag}-{suffix}` with the exact tag including v.
Prefer an exact verified library match before network transfer. Apply the saved
compatible build choice. Otherwise prefer a native build on first install. Preserve an installed compatible architecture. Do not silently migrate architectures.
Follow only HTTPS redirects from the official release asset to GitHub's asset delivery
service, with bounded hops and no forwarded credentials. Verify the exact byte count
when supplied and SHA-256 against the unique matching entry of that release's
`SHA256SUMS`. Require agreement with the asset digest when available. Missing or
conflicting integrity evidence blocks installation at S13 before extraction. This detects damaged downloads,
not compromise of the upstream publisher.

| Host | Suffix | Runtime-relative executable | Arguments |
| --- | --- | --- | --- |
| Windows | windows-x64.zip or windows-x86.zip | gta_sa.exe | None |
| Linux | linux-x86-64.tar.xz, linux-i386.tar.xz or linux-aarch64.tar.xz | gta_sa | --data followed by absolute data directory |
| macOS | macos-universal.zip, otherwise macos-arm64.zip on Apple Silicon only | gtasa-pc.app/Contents/MacOS/gtasa-pc | --data followed by absolute data directory |

A missing compatible player asset is S11. Exclude debug and source archives. Strip
exactly the expected archive stem directory on Windows and Linux. macOS has a bundle
and sibling payload at archive root. Validate the layout before touching live files.

## File and process boundary

- Resolve [authorized roots](storage.md) and check [base assets](catalog.md).
  Keep Archives and Game/Runtime separate from the selected game folder. Resolve the executable under
  Runtime. Set the child working directory to the absolute selected game folder. Where
  supported, pass the data option and absolute directory as separate arguments.
  Never search source executables. Use the selected portable subtree when customized.
- Pin the package identity in the [receipt](../data-model.md). Verify the complete
  compressed file before parsing. Stream the normalized inventory from that same
  stable file, including scripts, libraries, text and executable. Check executable
  format and architecture. Compare regular files by size, digest and required
  permissions. Validate bundle structure and links. Keep every packaged file
  within runtime, including paths also present in player data.
- For repair, recheck the retained bytes against the saved verified digest. Reject
  missing or inconsistent evidence. When the package is unusable, permit an
  explicit retry against its original official release by independently confirmed ID (or confirmed stable tag and exact filename until IDs are trusted) with fresh SHA256SUMS
  and matching asset identity. A changed identity or digest blocks repair at S13.
  Do not silently substitute the latest release. No unattended downgrade.
  For missing or damaged archives, compare a fresh complete runtime scan with
  [independent evidence](transfer.md). With trusted matching files offer explicit
  play, otherwise block. No untrusted package may repair an installation.
- Reject absolute, parent, drive-relative, device, alternate-stream, duplicate and
  case/normalization-colliding destinations, special files, links and reparse escapes. The only allowed archive link is the
  official macOS bundle’s Contents/Frameworks/libSDL3.dylib pointing at its verified
  sibling libSDL3.0.dylib. Create it last, after all regular files.
  For every archive cap entries at 100,000, relative UTF-8 paths at 1,024 bytes,
  components at 255 bytes and expanded data at 8 GiB total or 2 GiB per file.
  Apply stricter host limits where necessary. Check declared sizes and actual streamed
  bytes with overflow-safe counters. Abort at S13 on excess and S17 for unsafe paths.
  Test limits with synthetic archives and real supported packages.
  Use root-relative handles and no-follow checks through mutation. Never extract
  directly into the game tree. Preserve required executable bits and bundle integrity.
- Never overwrite saves, settings, launcher files or unidentified modifications.
  Missing write access must not prevent a read-only current-copy launch when no
  recovery is pending. Use a process-scoped lock keyed by root identity for that case.
- Pass paths as individual arguments with the data working directory. Revalidate
  the executable and selected folder identity immediately before spawn. Never invoke a shell, remove quarantine,
  elevate privileges, or change global settings. Report an OS refusal as S19.
  The game's own device picker, data writes and lifetime are outside the launcher.
