# Launcher home validation guide

Run from the repository root in an isolated test account or disposable installation. Use CMake 3.24+, a C++20 toolchain, Qt 6.5+ Core, Widgets, Network and Test, and libarchive with ZIP and XZ support. Use the same platform environment as [desktop validation](../../.github/workflows/validate.yml). Never use a player’s live runtime for destructive tests.

## Establish the baseline

```sh
cmake -S . -B build/home-core -DSA_CORE_ONLY=ON
cmake --build build/home-core --config Release --parallel 3
ctest --test-dir build/home-core -C Release --no-tests=error --output-on-failure
cmake -S . -B build/home -DCMAKE_BUILD_TYPE=Release
cmake --build build/home --config Release --parallel 3
ctest --test-dir build/home -C Release --no-tests=error --output-on-failure
cmake --install build/home --config Release --prefix "$PWD/build/home-stage"
```

The original baseline is recorded in [baseline.md](evidence/baseline.md). Use these CTest commands at their respective checkpoints. Each command requires the listed tests to exist.

```sh
# US1 after T024 — three targets, default version and Play
ctest --test-dir build/home -C Release -R '^home_(catalog|workflow|replay)$' --no-tests=error --output-on-failure
# US2 after T038 — all five targets including pinning and switching
ctest --test-dir build/home -C Release -R '^home_(selection|catalog|workflow|switch|replay)$' --no-tests=error --output-on-failure
# US3 after T048 — repeat all five with the new failure cases and offline regressions
ctest --test-dir build/home -C Release -R '^(home_(selection|catalog|workflow|switch|replay)|offline_start|offline_synthetic|offline_install)$' --no-tests=error --output-on-failure
# Final — full regression suite
ctest --test-dir build/home -C Release --no-tests=error --output-on-failure
```

Check the reported names and counts for the current phase. A partial regex match is insufficient. Use the existing synthetic fixtures, controlled release responses and child-process recorder. Keep fake network sources confined to tests. No external service or proprietary game files are needed for synthetic runs.

## Acceptance runs

| Test | Arrange and exercise | Expected evidence |
| --- | --- | --- |
| home_selection | Feed v1.9.0, v1.10.0, duplicates and incompatible builds. Commit Latest, pin the same tag, add a newer version and restart. Change the build and reconnect a missing source. | Numeric order, distinct policies, unavailable pin preserved, no silent fallback. Check old schema-1 settings, failed saves and migration. |
| home_catalog | Serve multiple pages, a newer incompatible release, empty and hostile notes, bad assets, changed identities, interrupted pages and rate limits. Delay A → B → A responses across 20 selections. | Only compatible complete results establish Latest. No external media requests, stale notes or archive requests while browsing. Cached notes appear within one second. |
| home_workflow | Complete setup, edit settings, import, idle and close. Repeat with Play, double Play, close during work and retry after a failed child start. Disconnect with a valid runtime, a clean host with two trusted packages, a missing pin and an untrusted import. | Zero automatic starts. Exactly one child per successful attempt. Recorded tag, build, data path and options match the display. Offline requires acknowledgment. No archive bytes for a reusable release. |
| home_switch | Start at v1.3.0, select v1.2.0, then return to Latest. Inject cancellation before commit, after commit, interrupted writes, storage exhaustion, corrupt packages, modified managed files and unowned collisions. | Both tags visible before downgrade. Validate rollback or a complete committed runtime after restart. Compare before/after hashes of every retained archive and player file. Confirm zero player-data writes and no duplicate child. |
| home_replay | Render states 01–34 and traverse controls by keyboard. Test focus, Escape, long text and progress with changing digit counts. | Compare against [approved home](ui/review.html) and [interaction contract](contracts/home.md). No window resizing, clipped controls, selection on highlight or focus theft. |

## Native review and handoff

From a Bash-compatible shell, capture both scales separately. CTest uses the offscreen plugin for repeatable CI results. For a native review, run the home_replay executable directly in the desktop session with the same capture variables and the platform’s normal Qt plugin.

```sh
for scale in 1 1.5; do
  folder="$PWD/build/home-captures/$scale"
  mkdir -p "$folder"
  SA_CAPTURE_DIR="$folder" QT_SCALE_FACTOR="$scale" \
    ctest --test-dir build/home -C Release -R '^home_replay$' --no-tests=error --output-on-failure
  for state in {1..34}; do test -s "$folder/$(printf 'H%02d.png' "$state")" || exit 1; done
done
```

Use a deployed portable copy for the interactive walkthrough. Run `build/home-stage/bin/sa_modern_launcher.exe` on Windows, `open build/home-stage/sa_modern_launcher.app` on macOS, or `build/home-stage/bin/sa_modern_launcher` on Linux with Qt and dependencies available. Use a user-supplied game directory. Repeat in installed mode with the existing portable payload procedure and in a package-managed build. Move the portable copy and launch from a different working directory. Check installed settings stay per account.

1. Review the selected tag, installed version and download requirement. Press Play once for the default. Reopen, select another compatible version in three pointer actions including Play, then switch back. Exclude safety prompts from action counts.
2. Repeat offline and with modified base assets. Verify the child uses the chosen data folder and the launcher leaves mods, saves and assets untouched. Check repair after a missing file and cancellation during download.
3. Record OS, build, storage mode, scale, initial files, actions, expected and observed outcomes, screenshots and reviewer verdict for each state. Capture on real Windows, macOS and GNOME desktops as well as running synthetic tests. Compare all 204 state/platform/scale combinations. Include the evidence in the PR and obtain approval for any visual deviation before acceptance.

## Additional acceptance cases

- **US1** — Load cached notes before returning delayed metadata. Change the official update time, remove the body and simulate a failed refresh. Check immediate cached labels, correct replacement, successful empty state and no stale overwrite. With a newer installation, confirm both tags appear and Latest starts the installed version.
- **US2** — Inject a malformed gameVersion only, then a valid unavailable tag. Confirm only the malformed value resets. Supply two versions of the same official filename with different digests. Verify that no default copy is chosen, a failed replacement leaves the original playable, both verified copies survive restart, and equal content under a changed ID requires no redundant download after revalidation. Reject a tampered copy and mismatched legacy proof.
- **US3** — Retry each failed operation, then repeat after changing tag, digest, settings or offline context. Only an unchanged explicit operation retry can launch once. Cancel and close separately during each phase, including both sides of the launch claim. Check safe exit, committed or restored files and survival of an existing child. Compare combined warning states 29–30 with the approved guides.
- **SC-006** — On Windows, macOS and GNOME use a fixture of 100 distinct retained archives, including an eligible selected copy and delayed background validation. Record OS, hardware, archive sizes, cold and warm runs. Measure from process start to the first responsive Settings action (≤2 s), from each of 20 commits to the updated selection (≤200 ms), and to matching local notes (≤1 s). Require zero unnecessary game archive bytes, no full unpack before interaction and no pending candidate treated as trusted. Record maxima and failures separately per platform.


## Recovery walkthrough

Disconnect before startup with a retained package. Confirm that Play offline is required and that an unavailable pin stays selected. Restore connectivity and retry the lookup. No child should start. Choose a republished tag and confirm Play stays disabled until you choose a copy. Cancel during verification and reopen the same tag. Retry a failed startup only after checking that the committed version is still selected. Close during activation and reopen to verify a complete commit or rollback. The running game must survive launcher exit.

Run `ctest --test-dir build/home -C Release -R '^home_workflow$' -V` to print the 100-archive process and selection timings. The child fixture supplies synthetic game bytes. The two fresh processes each render the Qt home, exercise Settings and make 20 selections with cached notes.
