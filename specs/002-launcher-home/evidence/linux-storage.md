# Linux storage and deployment validation

On 2027-01-01, branch `feature/002-launcher-home`, I built the working tree for
Linux x86-64 in an isolated Debian 13.8 environment using GCC 14.2, CMake 3.31.6,
Ninja, Qt 6.8.2 and libarchive 3.7.4. The tests used synthetic game data and a
child-process recorder. The output directories were under `build/home-linux-debian`.

## Distribution matrix

For each distribution I configured a separate Release build with
`-DLAUNCHER_DISTRIBUTION=<variant>`, built the launcher, storage, migration,
portable_export, offline_start and child targets, then installed to a clean prefix.
For both installed variants I passed the standalone installation's bin directory
as `SA_PORTABLE_PAYLOAD` and the resulting `bin/Portable` as `SA_TEST_PAYLOAD`.
I ran the following checks per variant.

```sh
QT_QPA_PLATFORM=offscreen "$prefix/bin/sa_modern_launcher" --check-distribution "$variant"
ctest --test-dir "$build" --no-tests=error --output-on-failure \
  -R '^(storage|migration|portable_export|offline_start)$'
```

| Variant | Expected mode and update owner | Result |
| --- | --- | --- |
| portable | Portable, standalone | Probe passed, 4/4 tests passed |
| installed | Installed, standalone | Probe passed, 4/4 tests passed |
| package-managed | Installed, package manager | Probe passed, 4/4 tests passed |

The distribution probes also loaded the embedded banner. The standalone executable
used the relative runtime search path `$ORIGIN/lib`. The two included portable
executables matched the standalone binary byte for byte. The installed variants
verified their payload manifests during export.

## Independent runtime checks

I reran the distribution probes and offline_start in a separate runtime-only Debian
13.8 filesystem with networking disabled, Qt's offscreen platform, a read-only
application directory and no compiler tree, source checkout, Nix store or SDK
search paths. The system supplied Qt and libarchive. Both installed variants
exported a runnable standalone copy with three retained packages, left personal
settings and game data behind, and started the portable distribution probe. A
simulated new device trusted zero copies until independent digests were supplied.
With the original managed directories unavailable, refresh caused zero starts.
Explicit offline play and acceptance of the game-data warning produced one handoff.

- **Portable relocation** — Started a writable standalone copy, confirmed preferences
  beside the launcher, seeded a v1.2.0 pin and moved the entire folder to a path
  containing a space. Restarted from a different working directory. The portable
  probe passed, the preferences hash stayed identical and neither the old root nor
  launcher state under the working directory or per-user configuration appeared.
- **Account isolation** — Started both installed variants with two distinct home and
  XDG directory sets, including separate user namespaces with UIDs 1001 and 1002.
  Each profile selected its own synthetic game folder and created its own preferences
  and managed runtime. The first profile's files retained their hashes after the
  second run. Neither variant wrote game or preference directories beside the binary.

The idle startup probes were stopped after two seconds. These checks cover Linux
storage behavior on one kernel. The accounts were isolated profiles, and a second
physical computer was not used. Native desktop appearance is reviewed separately.

An additional Nix development build in `build/home-linux-portable` passed the same
four tests. The Nix-linked executable contains host-specific loader paths, so the
redistribution and clean-runtime checks used the Debian builds.
