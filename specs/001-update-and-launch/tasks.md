# Tasks: Update and launch sa_modern in the current folder

**Input** — [Spec](spec.md), [plan](plan.md), [research](research.md), [data model](data-model.md),
[session](contracts/session.md) and [release](contracts/release.md) contracts, [quickstart](quickstart.md)
and [constitution](../../.specify/memory/constitution.md).

**Tests** — The specification requires independent scenarios, measured outcomes and platform
evidence. Write each story's checks before its implementation. Use generated fixtures and
fake services for deterministic runs. Reserve real game folders for disposable live checks.

**Gate** — UI 01 and UI 02 approved in [the specification](spec.md#maintainer-decision).
Story checks are repeatable regression checks. Phase 6 collects final host and player evidence.

## Format: `[ID] [P?] [Story] Description`

[P] marks independent work within a batch after its prerequisites. US1–US3 map to the
three P1 stories. Check off work only when its result is verified.

## Path Conventions

Task paths start at the repository root. Contract names in descriptions refer to this
feature directory. Register new source and test files with their owning build targets
at each integration point. Coordinate shared build file changes outside parallel batches.
Keep all feature work on `feature/001-update-and-launch` for a PR to `develop`.

## Phase 1: Setup (Shared Infrastructure)

Establish the two build modes and common test entry points.

- [X] T001 Create separate C++20 targets for core, runtime, adapters, presentation, desktop and app with private dependencies in CMakeLists.txt. Add minimal compilable translation units and executable entry points for every initial target, including src/app/main.cpp. Require CMake 3.24 and support SA_CORE_ONLY without Qt or libarchive.
- [X] T002 [P] Configure Qt 6.5+ Core, Network, Widgets, Test and libarchive with ZIP and XZ support in cmake/Desktop.cmake. Install the executable and runtime dependencies at the quickstart paths.
- [X] T003 [P] Register BUILD_TESTING, a Qt-free core suite and workflow, transaction and presentation CTest labels in tests/CMakeLists.txt. Register catalog, editions, locking, environment and update_limits under their quickstart names. Add each subsequent test to its owning suite as it lands.
- [X] T004 Wire both modules into CMakeLists.txt and confirm separate core-only and desktop configurations configure and build successfully without requiring a network download.

## Phase 2: Foundational (Blocking Prerequisites)

Complete these shared boundaries before starting any story. No Qt dependency may enter the core.

- [X] T005 Define the value types in src/core/session.hpp. Session requires “Fixed canonical startup root and directory identity, host OS and supported CPU, attempt number, active operation, check deadline, close request, launch latch. One writer per root.” Snapshot requires “Attempt, sequence, semantic phase or problem, safe display parameters, optional received/total bytes and allowed commands. No translated text, widgets or callbacks.”
- [X] T006 [P] Define LocalGame in src/core/local_game.hpp with “Base markers, executable path and architecture, permissions, required runtime files, known conflicts, optional version and evidence. Playability is separate from version confidence.”
- [X] T007 [P] Define Release in src/core/release.hpp with “Numeric version triple, original tag, release ID, compatible asset ID, exact name, optional byte count, SHA-256. Pin to the same release for one attempt.”
- [X] T008 [P] Define Inventory and Receipt in src/core/inventory.hpp. Enforce “One normalized root-relative path per entry, type, size, digest, executable mode, required/optional role and source version. No duplicates under host comparison rules.” Receipts require “Schema version, installed release and architecture, archive digest and verified inventory. Written as part of commit. Invalid or stale evidence cannot grant ownership.”
- [X] T009 Define typed commands, results, requested effects and adapter boundaries from contracts/session.md in src/core/events.hpp and src/runtime/ports.hpp. Keep filesystem, transport, widgets and translation outside the core.
- [X] T010 [P] Implement the pure transition entry point in src/core/session.cpp with allowed-command checks, stale result rejection, attempt sequencing, terminal close and single-use launch authorization.
- [X] T011 [P] Implement root identity capture and process-scoped locking in src/adapters/platform/root.cpp. Reject alias escapes and unrelated reserved contents, allow read-only play without recovery and serialize writers across processes.
- [X] T012 [P] Build a fake clock, scripted effects and snapshot recorder in tests/support/session_fixture.hpp plus a disposable two-root fixture and harmless child argument recorder in tests/support/game_fixture.cpp.
- [X] T013 Implement the serialized runner in src/runtime/runner.cpp. Queue worker completions by operation and attempt, keep timers responsive during disk work, suppress launches on close and dispatch immutable snapshots to the UI thread.
- [X] T014 Create the shared view model and presentation mapping boundary in src/presentation/view_model.hpp and src/presentation/presenter.cpp. Accept snapshots only, format safe plain text and expose only core-authorized actions.
- [X] T015 Create one reusable Qt window in src/desktop/window.cpp and platform policies in src/desktop/platform_policy.cpp for the reviewed UI title bars, action order, keyboard focus, Exit/Quit and safe close. Keep all workflow decisions outside widget handlers.

## Phase 3: User Story 1 - Play an up-to-date game (Priority: P1) — MVP

**Goal** — Check and launch a playable, current copy without modifying it (FR-001–004, FR-009–010, FR-012).

**Independent test** — Start from a current or newer game folder with the launcher elsewhere.
Expect S01 → S06 once, no download, no extra click and no changes to the adjacent copy.
Use the child recorder and fake release service without the updater.

### Tests for User Story 1

- [X] T016 [P] [US1] Cover numeric ordering, current/newer no-download paths, duplicate completion, blocked launch and exactly one handoff in tests/core/current_game.cpp.
- [X] T017 [P] [US1] Exercise the release contract in tests/integration/discovery.cpp using synthetic stable, prerelease, malformed and ambiguous metadata, all supported architectures, and a missing compatible asset.
- [X] T018 [P] [US1] Verify working directory isolation, explicit child arguments, launch refusal, paths with spaces and unchanged neighboring files in tests/integration/launch.cpp.
- [X] T019 [P] [US1] Test two concurrent processes, alias roots and a read-only current folder in tests/integration/locking.cpp. Require one writer and S21b for the contender. Verify retry after release.
- [X] T020 [P] [US1] Check inherited and child-only environment values and unchanged launcher and sibling environments in tests/integration/environment.cpp.
- [X] T021 [P] [US1] Test deterministic offline catalog generation in tests/integration/catalog.cpp with synthetic reference trees, absent inputs, duplicate paths, incorrect digest and size, missing receipts and forged ownership claims.
- [X] T022 [P] [US1] Cover PC-only, PS2 map groups, independent assets, exclusions, case variants, unsupported editions and changed required files in tests/core/editions.cpp.

### Implementation for User Story 1

- [X] T023 [US1] Implement strict stable vX.Y.Z comparison and compatible player selection in src/core/release.cpp. Preserve installed architecture, exclude debug assets and never downgrade or fetch an archive to identify the installed version.
- [X] T024 [P] [US1] Implement latest-release lookup in src/adapters/github.cpp using the official endpoint, User-Agent, HTTPS, metadata validation and typed transport failures. Keep all alternate endpoints confined to tests.
- [X] T025 [P] [US1] Build the shared bounded ZIP and tar.xz reader in src/adapters/archive.cpp. Enforce declared and streamed limits and wrapper rules in contracts/release.md and reject traversal, links, special entries, host aliases, duplicates and excessive expansion before extraction.
- [X] T026 [P] [US1] Implement explicit executable and argument selection in src/adapters/platform/launch.cpp. Use absolute paths, captured cwd, Unix --data, child-only environment and detached QProcess without a shell. Honor OS security checks and report refused starts.
- [X] T027 [US1] Define profile records and composition in src/core/catalog/edition.hpp, src/core/catalog/file_entry.hpp and src/core/catalog/compatibility.hpp per contracts/catalog.md. Require relative source and destination, nonnegative byte size, 64 lowercase hex SHA-256 characters, required flag, group and policy.
- [X] T028 [US1] Build the offline reference generator in tools/catalog/editions.cpp. Produce resources/catalog/editions.json, resources/catalog/pc/1.0-us.json and resources/catalog/ps2/sles-52541-1.03.json from reviewed inputs only. Block profile publication on unavailable inputs. Never commit game data.
- [X] T029 [US1] Implement pure matching in src/core/validation/installation.hpp and src/core/validation/integrity.hpp. Combine base, optional disc assets and official overlays, separate playability from version identity, and reject incompatible groups.
- [X] T030 [US1] Generate metadata-only fingerprints for compatible v0.4.0 and v0.5.0 archives using tools/catalog/main.cpp and the shared reader. Check archive ceilings and verify official SHA256SUMS and supplied digests, produce resources/catalog/releases/v0.4.0.json and resources/catalog/releases/v0.5.0.json and bundle both without game files or network-dependent normal builds.
- [X] T031 [US1] Implement catalog and receipt inspection in src/adapters/inspect.cpp. Apply contracts/catalog.md to PC 1.0 US and optional SLES-52541 v1.03 profiles. Validate executable architecture, permissions, scripts, runtime assets and known conflicts. Hash required files, tolerate missing optional symbols and never grant ownership from a name alone.
- [X] T032 [US1] Implement S01 to S06 for playable current or newer copies in src/core/session.cpp. Route invalid folders, blocked conflicts and refused starts to S10, S22 and S19. Hold older and uncertain cases without launch until their story handlers are connected.
- [X] T033 [US1] Map S01, S06, S10, S19 and S22 in src/presentation/presenter.cpp with working folder, corrective messages and approved actions. Retry must recheck without spawning twice.
- [X] T034 [US1] Compose the real runner, adapters and desktop in src/app/main.cpp. Capture cwd once, acquire ownership before inspection, block pending recovery until handled, recheck cancellation at spawn and dismiss only after successful handoff.
- [X] T035 [US1] Run the current-copy scenarios in specs/001-update-and-launch/quickstart.md and record observed launches, zero game downloads and unchanged control folder in specs/001-update-and-launch/evidence/current.md.

## Phase 4: User Story 2 - See the update and play automatically (Priority: P1)

**Goal** — Download, install, verify and launch once with safe recovery (FR-005–006, FR-008–012).

**Independent test** — Use an older fixture and pinned release. Check both transfer modes,
interrupt and resume through safe retry, then repeat against the installed version.
Verify protected files and the previous working copy survive failures.

### Tests for User Story 2

- [X] T036 [P] [US2] Cover S02–S05 progress, completion ordering, close during work, repeat launch and failure without fallback in tests/core/update.cpp.
- [X] T037 [P] [US2] Test the transfer contract in tests/integration/transfer.cpp with controlled known and unknown lengths, bad redirects, short reads, interrupted transfers and missing or conflicting checksums.
- [X] T038 [P] [US2] Exercise Windows, Linux and macOS package layouts, unsafe entries, changed files, space failures and crash injection before and after each journal mutation in tests/integration/transaction.cpp. Assert repeatable restoration and intact neighboring files.
- [X] T039 [P] [US2] Test exact and excessive archive bounds, untrusted state markers, cleanup after rollback and retained backups on unsafe recovery in tests/integration/update_limits.cpp.

### Implementation for User Story 2

- [X] T040 [US2] Define Transaction in src/core/transaction.hpp with “Unique ID, root identity, old receipt, target inventory, planned creates/replacements, backup references, per-entry intent and completion, final commit marker.”
- [X] T041 [P] [US2] Implement bounded streaming to root-local staging in src/adapters/download.cpp. Pin official asset IDs, limit HTTPS delivery redirects, verify byte count, SHA256SUMS and supplied digest, discard failures and report received bytes.
- [X] T042 [P] [US2] Implement the update difference policy in src/core/installation/file_plan.hpp and src/core/update.cpp per contracts/catalog.md. Require trusted per-file checksums and preserve selected PS2 groups. Skip identical files, allow absent destinations or unchanged owned files only, preserve saves, settings, mods and unrelated files, and block unknown bundle contents.
- [X] T043 [P] [US2] Implement handle-relative no-follow writes, same-filesystem staging, executable mode preservation, durable renames and flushes in src/adapters/platform/files.cpp. Recheck destination identity during mutation.
- [X] T044 [US2] Enforce the .sa_modern_launcher/ marker and cleanup lifecycle in data-model.md. Implement preflight and staging in src/adapters/stage.cpp using the shared reader and update policy. Budget download, bounded expansion and backups, validate runtime inventory, guard reserved paths and treat a verified macOS bundle as a unit.
- [X] T045 [US2] Implement write-ahead intents, backups, per-entry completion, post-install verification, durable receipt, commit marker and cleanup in src/adapters/transaction.cpp. Verify live files and launch prerequisites before committing.
- [X] T046 [US2] Implement restart recovery in src/adapters/recover.cpp. Clean committed work or reverse incomplete mutations and restore the old receipt. Preserve ambiguous changes, allow repeated recovery and block unresolved cases.
- [X] T047 [US2] Connect recovery before inspection and S02–S05, S11–S18, S20–S21 transitions in src/core/session.cpp. Distinguish integrity from transfer errors, restore before claiming safety and authorize S06 only after verified commit.
- [X] T048 [US2] Wire update and recovery effects in src/runtime/runner.cpp and src/app/main.cpp. Cancel transfers on close, finish mutations safely, prevent stale completions and retain a usable rollback path.
- [X] T049 [US2] Include S21b for contention and S21c for unverified recovery. Render S02–S05, S11–S18 and S20–S21 in src/presentation/presenter.cpp and src/desktop/window.cpp. Show determinate bytes and percentage or moving activity without a percentage only during download. Include platform, paths, space shortfall and corrective actions where applicable.
- [X] T050 [US2] Run the ten-second transfer, interruption, recovery and repeat-run scenarios from specs/001-update-and-launch/quickstart.md. Record first visible progress within one second, safe retry, exactly one verified handoff and zero repeat downloads in specs/001-update-and-launch/evidence/update.md.

## Phase 5: User Story 3 - Decide whether to play after a failed check (Priority: P1)

**Goal** — Warn on uncertainty and permit explicit play only when safe (FR-002, FR-007, FR-009–010).

**Independent test** — Pair a failed lookup with playable and incomplete fixtures. Check the
warning deadline and allowed choices, then restore connectivity and retry with a current copy.
No real update or installation is required.

### Tests for User Story 3

- [X] T051 [P] [US3] Cover the S07–S09 action matrix, explicit local play, late replies, repeated retry, incomplete checks and close in tests/core/uncertain_version.cpp. Verify forbidden commands cannot bypass playability.
- [X] T052 [P] [US3] Exercise the 30-second deadline with stalled responses, unavailable service, rate limiting, unreadable local evidence and delayed inspection in tests/integration/check_timeout.cpp.
- [X] T053 [P] [US3] Replay playable and blocked warnings under each platform policy in tests/presentation/warnings.cpp. Verify initial Retry focus, keyboard traversal, Exit/Quit and absence of Play installed when unsafe.

### Implementation for User Story 3

- [X] T054 [US3] Implement a monotonic S01 deadline in src/runtime/runner.cpp. Emit uncertainty within 30 seconds independent of network activity, cancel abandoned operations and prevent late results from changing a new attempt.
- [X] T055 [US3] Apply the ordered precedence table in spec.md. Resolve unknown versions in src/core/session.cpp. Use S07 for playable remote failure, S08 for playable local uncertainty with a known remote, S09 for combined failure and S09b for unfinished inspection. Forbid automatic updates or launch, revalidate before explicit local play and restart checks on Retry.
- [X] T056 [US3] Map S07–S09 and S09b timeout wording in src/presentation/presenter.cpp and bind Retry, Play installed and Close through src/desktop/window.cpp. Keep the action set driven by snapshots and distinguish offline uncertainty from failed installation.
- [X] T057 [US3] Run automated disconnected, missing executable, changed-before-play and reconnect scenarios from specs/001-update-and-launch/quickstart.md. Record warning latency and walkthrough instructions in specs/001-update-and-launch/evidence/warnings.md. Reserve the player measurements for T063.

## Phase 6: Polish & Cross-Cutting Concerns

Complete the release evidence only after every P1 path is connected. Missing host or
player evidence remains open.

- [X] T058 [P] Replay S01–S22 plus S09b, S21b and S21c for all three platform policies in tests/presentation/replay.cpp. Check action parity, plain text, progress semantics and duplicate input against specs/001-update-and-launch/contracts/session.md.
- [X] T059 [P] Validate core-only builds without Qt or libarchive and full desktop builds with the three CTest labels in .github/workflows/validate.yml on Windows, Linux and macOS. Fail on missing tests and keep live game files out of automation.
- [X] T060 [P] Document the launcher matrix, PC and PS2 eligibility, per-release profiles, asset inventory rules, launch commands, known conflicts and fingerprint refresh steps in docs/release-compatibility.md against specs/001-update-and-launch/contracts/release.md.
- [X] T061 Capture all 22 running states and three UI 02 variants on Windows 11, Linux GNOME and macOS at standard and enlarged scale. Index screenshots and keyboard, focus, wrapping and close results in specs/001-update-and-launch/evidence/ui.md against specs/001-update-and-launch/ui/review.html. Reopen changed designs for maintainer approval before continuing.
- [X] T062 Execute the [live smoke checks](quickstart.md#live-smoke-test) on all three platforms. Consolidate SC-001–SC-005 in the [acceptance record](evidence/acceptance.md), including OS, CPU, scale, versions, timings, file preservation and unresolved failures. Include the evidence link in the PR draft for develop.

When opening the PR to develop, include the acceptance record and UI comparison from the draft. Keep unresolved checks visible in the PR.

### Deferred player validation

- [ ] T063 Once five players are available, run the [unaided walkthrough](evidence/warnings.md#player-walkthrough-record) and update [SC-003](evidence/acceptance.md). At least four of five must identify version uncertainty and available safe choices. No players were available on 2026-12-31.

## Dependencies & Execution Order

### Phase dependencies

```text
Setup → Foundation → US1 ┬→ US2 ─┐
                         └→ US3 ─┴→ Cross-platform acceptance
```

### User story dependencies

US1 provides inspection, lookup and launch. US2 and US3 both reuse it. US3 can be
demonstrated independently of US2 with a current-copy retry. Run the combined retry
into an older-copy update after both are integrated. Serialize edits to session.cpp,
runner.cpp, presenter.cpp and window.cpp. Use numerical order when working alone.

### Within each user story

Start with the listed scenario tests. Implement decisions and services, connect the
runner and UI, then record the independent result. For every checkpoint, keep any
unimplemented transition blocked and never treat it as a successful handoff.

### Parallel opportunities

After T001 run T002–T003 together. After T005 split T006–T008. After T009 split
T010–T012. After both update and warning paths pass, split T058–T060 before capturing
native evidence. Use separate files for each concurrent change.

## Parallel Example: User Story 1

After T015, split T016–T022 across workflow, isolation and catalog tests. After T023,
T024–T026 can progress independently. Join before catalog generation and inspection.

## Parallel Example: User Story 2

After US1, split T036–T039 by failure boundary. Once T040 defines the transaction,
T041–T043 can proceed together. Join before staging in T044.

## Parallel Example: User Story 3

After US1, split T051–T053 into state, timing and keyboard coverage. Integrate
T054–T056 in order once the shared files are free.

## Implementation Strategy

### MVP first

Stop at T035 to demonstrate the current-copy path. This checkpoint is suitable for
internal review. All three P1 stories are required for feature acceptance.

### Incremental delivery

Add verified updates and interruption recovery, then offline choice and retry.
Repeat the current-copy path after each increment. Finish with SC-001–SC-005 and
review against [UI 01](ui/review.html) on each platform.

### Parallel team strategy

Keep one integration owner for shared targets and transition wiring. Parallel
contributors can work against the typed contracts without duplicating decisions
in a separate workflow per platform.
