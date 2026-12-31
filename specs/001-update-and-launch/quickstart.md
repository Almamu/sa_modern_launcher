# Validation guide — update and launch

These commands describe the planned build and test targets. They become runnable
after implementation. Run from the repository root on Windows, Linux GNOME and macOS.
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

1. **Workflow** — Current and newer copies go S01 → S06 once. For an older copy
   observe S01 → S02 or S03 → S04 → S05 → S06. Use a ten-second transfer. Check
   visible progress by one second, zero prompts and no second download on rerun.
   Test unsupported assets, local and remote uncertainty, duplicate retry and close.
2. **Transaction** — Inject interruptions before and after each journal mutation,
   corrupt archives, unsafe paths, changed files, access denial and low space.
   Verify S10–S22 as applicable, unchanged protected files and neighboring folders,
   no partial launch and successful repeat recovery. Check all three archive layouts.
3. **Presentation** — Replay the [session contract](contracts/session.md) on each
   desktop. Compare all 22 states and UI 02 variants with [the reviewed guide](ui/review.html) at normal and enlarged
   scale. Verify focus, keyboard order, long paths, close behavior and labels.
   Attach per-platform screenshots and results to the PR. Resolve deviations before
   acceptance and return changed designs to specification review.

## Catalog, isolation and recovery checks

Use the proposed [host matrix and limits](contracts/release.md) and
[reference profiles](contracts/catalog.md). After the desktop build, run

```sh
ctest --test-dir build/desktop -C Debug --no-tests=error -R 'catalog|editions|locking|environment|update_limits' --output-on-failure
```

Generate each synthetic catalog twice and compare bytes. Require failure on missing
inputs or bad digests. Independently validate published metadata against owner-supplied
reference files before shipping. Record unavailable evidence explicitly.
Exercise PC only, complete PS2 maps, each independent replacement, mixed maps,
altered required data and invalid archive checksums. Compare live and protected file
hashes before and after each run. Include a forged receipt and an unknown archive.
Check each limit at its boundary and one unit beyond. Test an occupied state directory,
two simultaneous launchers and child-only environment changes. Confirm retry after
lock release, cleanup after verified recovery and retained evidence on uncertainty.
Simulate local inspection taking over 30 seconds. Expect S09b without local play.

## Live smoke test

Use a disposable copy of a player-owned PC 1.0 US folder with a supported co-located
sa_modern release, installed runtime dependencies and a backup. Set GAME_ROOT to its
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

Run with a current copy and a recognized older copy while online, then repeat offline.
Confirm the expected [game executable and arguments](contracts/release.md), one
handoff per success and no launcher writes outside the game root. Disable connectivity
only for the offline run. Within 30 seconds expect a warning. Test Retry after restoring
connectivity, explicit local play when safe, and no play action with a missing executable.
After a launch refusal, restore permissions and retry without redownloading.

Record OS, CPU, display scale, start and target versions, elapsed times, expected and
observed outcomes. Treat missing platform runs as outstanding evidence.

### Deferred player walkthrough

Once five players are available, use the [answer sheet](evidence/player.txt)
and [facilitator instructions](evidence/warnings.md#facilitator-instructions).
Ask each player to explain the warning and options without help.
At least four must identify the uncertainty and safe choices.
