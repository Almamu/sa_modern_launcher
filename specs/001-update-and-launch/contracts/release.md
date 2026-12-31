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
never lexical strings. Reject malformed, missing or ambiguous identity. Map transport,
timeout, rate limit, invalid metadata and lookup failures to S07 or S09. No mirrors,
branch builds, launcher releases, or speculative game downloads.

Only after confirming an older version, match one uploaded asset named `gtasa-pc-{tag}-{suffix}` with the exact tag including v.
Prefer the installed compatible architecture. Do not silently migrate architectures.
Follow only HTTPS redirects from the official release asset to GitHub's asset delivery
service, with bounded hops and no forwarded credentials. Verify the exact byte count
when supplied and SHA-256 against the unique matching entry of that release's
`SHA256SUMS`. Require agreement with the asset digest when available. Missing or
conflicting integrity evidence blocks installation at S13 before extraction. This detects damaged downloads,
not compromise of the upstream publisher.

| Host | Suffix | Root-relative executable | Arguments |
| --- | --- | --- | --- |
| Windows | windows-x64.zip or windows-x86.zip | gta_sa.exe | None |
| Linux | linux-x86-64.tar.xz, linux-i386.tar.xz or linux-aarch64.tar.xz | gta_sa | --data followed by absolute root |
| macOS | macos-universal.zip, otherwise macos-arm64.zip on Apple Silicon only | gtasa-pc.app/Contents/MacOS/gtasa-pc | --data followed by absolute root |

A missing compatible player asset is S11. Exclude debug and source archives. Strip
exactly the expected archive stem directory on Windows and Linux. macOS has a bundle
and sibling payload at archive root. Validate the layout before touching live files.

## File and process boundary

- Require co-located PC 1.0 data and sa_modern. Check readable, nonempty
  `models/gta3.img`, `data/gta.dat`, populated `audio/` and `movies/`. These are
  minimum markers. Require the [catalog checks](catalog.md) for edition identity. Use checked release profiles for
  required scripts, text, runtime libraries, assets, launch permissions and conflicts.
  Validate profiles against the tagged workflow and actual archives. Keep sample mod
  names in the mockups out of production conflict rules.
- Generate each supported catalog profile from the verified release archive, including
  normalized inventory and executable fingerprint. Cover `data/script/main.scm`,
  `data/script/script.img`, localized text, `models/padbtns.txd` and release-specific
  overlays. For newer releases use the verified archive inventory and compatible
  layout rules. Never assume every file in an overlaid directory is managed.
- Reject absolute, parent, drive-relative, device, alternate-stream, duplicate and
  case/normalization-colliding destinations, special files, links and reparse escapes. The only allowed archive link is the
  official macOS bundle’s Contents/Frameworks/libSDL3.dylib pointing at its verified
  sibling libSDL3.0.dylib. Create it last, after all regular files.
  For known archives enforce reviewed inventory counts, paths and uncompressed sizes.
  For every archive cap entries at 100,000, relative UTF-8 paths at 1,024 bytes,
  components at 255 bytes and expanded data at 8 GiB total or 2 GiB per file.
  Apply stricter host limits where necessary. Check declared sizes and actual streamed
  bytes with overflow-safe counters. Abort at S13 on excess and S17 for unsafe paths.
  Validate these proposed ceilings against supported archives during catalog generation.
  Use root-relative handles and no-follow checks through mutation. Never extract
  directly into the game tree. Preserve required executable bits and bundle integrity.
- Never overwrite saves, settings, launcher files or unidentified modifications.
  Missing write access must not prevent a read-only current-copy launch when no
  recovery is pending. Use a process-scoped lock keyed by root identity for that case.
- Pass paths as individual arguments with the captured working directory. Revalidate
  the executable immediately before spawn. Never invoke a shell, remove quarantine,
  elevate privileges, or change global settings. Report an OS refusal as S19.
  The game's own device picker, data writes and lifetime are outside the launcher.
