# Validation guide — install, update and launch

These scenarios target the revised design. Earlier results cover the prior workflow. Run from the repository root on Windows, Linux GNOME and macOS.
Use a C++20 toolchain, CMake 3.24+, Qt 6.5+ Core, Network, Widgets and Test,
and libarchive with ZIP and XZ support. Make their development packages discoverable
to CMake. Use an interactive desktop for keyboard and screenshot checks.

## Build and run

```sh
cmake -S . -B build/core -DSA_CORE_ONLY=ON -DBUILD_TESTING=ON
cmake --build build/core --config Debug
ctest --test-dir build/core -C Debug --output-on-failure
cmake -S . -B build/desktop -DBUILD_TESTING=ON
cmake --build build/desktop --config Debug
ctest --test-dir build/desktop -C Debug --output-on-failure
cmake --install build/desktop --config Debug --prefix build/stage
```

The first build must work without Qt or libarchive. The full suite uses isolated
temporary game roots, generated archives, fake release responses, a controlled clock
and a harmless child that records its working directory and arguments. Fixture
substitution is test-only. Never ship a switch for redirecting production updates.

## Reproduce the acceptance scenarios

Run these groups from the desktop build. Each group must discover at least one test.

```sh
ctest --test-dir build/desktop -C Debug --no-tests=error -L workflow --output-on-failure
ctest --test-dir build/desktop -C Debug --no-tests=error -L transaction --output-on-failure
ctest --test-dir build/desktop -C Debug --no-tests=error -L presentation --output-on-failure
```

1. **Workflow** — Intact online current and newer copies go V01/V25 → S06 once. For an older copy
   observe V01/V25 → S02 or S03 → S04 → S05 → S06. Use a ten-second transfer. Check
   visible progress by one second, zero prompts and no second download on rerun.
   Test unsupported assets, local and remote uncertainty, duplicate retry and close.
2. **Transaction** — Inject interruptions before and after each journal mutation,
   corrupt archives, unsafe paths, changed files, access denial and low space.
   Verify S10–S22 as applicable, unchanged protected files and neighboring folders,
   no partial launch and successful repeat recovery. Check all three archive layouts.
3. **Presentation** — Replay the [session contract](contracts/session.md) on each
   desktop. Compare the [original states](ui/review.html) and [UI 03](ui/review.html?install) where still active. Include active [UI 04 views](ui/storage.html) and all 48 [UI 05 views](ui/direct.html) at normal and enlarged
   scale. Verify focus, keyboard order, long paths, close behavior and labels.
   Attach per-platform screenshots and results to the PR. Resolve deviations before
   acceptance and return changed designs to specification review.

## Catalog, isolation and recovery checks

Use the proposed [host matrix and limits](contracts/release.md) and
[reference profiles](contracts/catalog.md). After the desktop build, run

```sh
ctest --test-dir build/desktop -C Debug --no-tests=error -R 'catalog|editions|locking|environment|update_limits' --output-on-failure
```

Generate each synthetic edition twice and compare bytes. Use a package with a
previously unseen tag and no corresponding launcher resource. Assert FR-013 by
running install and update with the same launcher binary. Test PC only, complete
PS2 maps and independent replacements. Pass modified data and reject missing
required files or a proven mixed map. Reject forged ownership and a bad archive.
Check source hashes before and after each run. Include identical relative names
with different contents across runtime and data. Neither may replace the other.
Check each limit at its boundary and one unit beyond. Test an occupied state directory,
two simultaneous launchers and child-only environment changes. Confirm retry after
lock release, cleanup after verified recovery and retained evidence on uncertainty.
Simulate 45 seconds of inspection with a stalled lookup. Expect V17 by 30
seconds, continued local work and no automatic play. With successful lookup,
slow inspection alone must never time out. Verify V23 after 30 seconds without
bytes. Send periodic bytes to confirm a longer active transfer remains valid.

## Live smoke test

Use a disposable copy of a player-owned PC 1.0 US folder with no managed
runtime. Install host dependencies and back up the source. Repeat with a manual
installation and a modified data file. Set GAME_ROOT to its
absolute path. Keep the launcher outside it. Use a second untouched folder as a control.
These commands assume the planned install layout.

```sh
# Linux
launcher="$PWD/build/stage/bin/sa_modern_launcher"
(cd "$GAME_ROOT" && "$launcher")
# macOS
launcher="$PWD/build/stage/sa_modern_launcher.app/Contents/MacOS/sa_modern_launcher"
(cd "$GAME_ROOT" && "$launcher")
```

```powershell
# Windows PowerShell
$launcher = Join-Path $PWD 'build/stage/bin/sa_modern_launcher.exe'
Push-Location -LiteralPath $env:GAME_ROOT
try { & $launcher } finally { Pop-Location }
```

1. **First launch (SC-001, SC-008)** — Expect a single automatic installation.
   Inspect the [resolved roots](contracts/storage.md) for Archives and Game/Runtime. Verify the child uses GAME_ROOT directly. Confirm one child, unchanged originals and no launcher writes
   beyond approved locations. Quit the game
   and repeat. Expect zero package downloads, extractions or asset copies.
2. **Handoff (SC-005, SC-007)** — Compare a direct game start to the launcher
   using the same [executable, working directory and arguments](contracts/release.md).
   Include paths with spaces and a conflicting inherited GTASA_DATA. Verify the
   actual data paths read for a script, text and overlapping asset using host
   file tracing or game diagnostics. Record missing fixes even when launch succeeds.
   Edit a mod, switch sources and return. Trace zero launcher writes or copies of player assets. Distinguish writes by the game process.
3. **Update (SC-002, SC-006)** — Use a previously installed older managed copy.
   Observe progress, verified activation and exactly one launch. Repeat after a
   simulated refusal to spawn. Retry must reuse the completed installation.
   For an automated live check, run `build/desktop/tests/offline_fixture "$GAME_ROOT" v0.4.0`
   (adjust for the build configuration and executable suffix). Choose an older
   stable tag with a compatible asset and SHA256SUMS. This optional test uses
   GitHub API requests and several full source checks. It installs both releases
   under a temporary root, stops at launch authorization, repeats without a
   download, then blocks network requests to test local repair and corrupt
   archive rejection. It leaves the player folder in place. Use the separate
   handoff test above to observe an actual game process.
4. **Offline (SC-003, SC-006)** — With the game closed, move one managed runtime
   file aside in a disposable copy. Disable network access for the launcher.
   Expect local repair from the retained archive and a warning within 30 seconds.
   Only explicit play launches. Repeat with a damaged archive and missing runtime
   file. Require blocked repair and no launch. Test a clean base offline separately
   with no package for V16 and restore connectivity before Retry.
5. **Recovery (SC-004, SC-009)** — In disposable fixtures interrupt transfer,
   close during extraction and during repair, and fail between activation and receipt
   persistence. Check rollback or safe retry, preservation of modified files,
   no launch on close, and a single handoff on successful retry. Exercise low
   space and an independently edited destination before activation.

## Storage and transfer matrix

Configure separate build directories using each
[distribution value](contracts/storage.md), e.g. `cmake -S . -B build/portable -DLAUNCHER_DISTRIBUTION=portable`
with the desktop options above. Verify embedded mode and owner on first run,
after migration and after portable export. No package publication is required.

Use disposable accounts and copies of all three distribution variants. Run the above
launch commands with the staged executable path replaced by the corresponding
distribution executable. Repeat from an unrelated directory and record resolved
paths. Keep test credentials isolated. Use trusted user-supplied assets only.

| Scenario | Procedure and expected result |
| --- | --- |
| SC-010 | Exercise zero, one and two sources. Open Settings before fast handoff, cancel the picker, change source and options, restart, rescan, update and reset. Only validated saved choices persist. |
| SC-011 | Move a portable tree. Check relative references and V24 on denied writes. Run installed under two accounts with read-only application files. Only the original data path is editable. Cancel and interrupt V06–V08, then retry. Check source and all package hashes. |
| SC-012 | Retain three packages across two versions and two CPUs through rollback, cleanup and low space. Export just packages. Import twice on a disconnected machine. Verify V13 rejects a substituted matching pair without independent proof. Supply correct separate official digests. Expect newest compatible local install, no downloads and V19 before play. |
| SC-013 | Remove or corrupt a package in a disposable copy. Repeat with a protected matching inventory, locked trust store and tampered runtime. Repeat online and offline. Check UI 05 messages and explicit play only after independent verification. Import a genuine replacement, interrupt, retry and confirm damaged bytes survive. V22 blocks unsafe repair. Refuse a different version on retry. |
| SC-014 | Run both timer cases above, close during repair and send late completions. No child may start. |
| SC-015 | Include a texture, model, plugin, save and private settings. Verify no launcher transfers any of them. Disconnect the source and expect V03. Compare actual file selection with direct launch and report upstream limitations separately. |
| SC-016 | Export to an empty volume with three packages. Check file inventory, no player files or personal metadata and unchanged installed settings, package owner and paths. Move the result to a clean compatible host without original paths or developer libraries. Reverify trust, select independent game data and run offline. Test nonempty destination, low space and cancellation. Incomplete copies cannot launch. |

Check the whole Windows deployment tree, macOS bundle signing and Linux private
library lookup. Test a host without credential storage using fresh independent
evidence. Record unavailable host combinations as pending.

Record OS, CPU, display scale, start and target versions, elapsed times, expected and
observed outcomes. Treat missing platform runs as outstanding evidence.

### Deferred player walkthrough

Once five players are available, use the [answer sheet](evidence/player.txt)
and [facilitator instructions](evidence/warnings.md#facilitator-instructions).
Ask each player to explain the warning and options without help.
At least four must identify the uncertainty and safe choices.
