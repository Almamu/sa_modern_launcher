# Tasks: Choose a game version and play

**Input** — [Plan](plan.md), [specification](spec.md), [research](research.md), [data model](data-model.md), [home contract](contracts/home.md), [release contract](contracts/releases.md) and [quickstart](quickstart.md).

**Branch** — `feature/002-launcher-home` from `develop`. Follow [UI revision 01](ui/review.html?state=2) and [revision 02](ui/review.html?state=25), approved by Almamu on 2027-01-01. Exclude mod management, modpacks, new build sources and launcher updates.

**Review gate** — The [approval record](spec.md#visual-review--revision-02) completes visual review for all 34 states. Stop immediately for renewed approval whenever an affected design changes.

## Format and path conventions

Paths start at the repository root. IDs give execution order. Within each phase, run consecutive [P] items concurrently after the preceding checkpoint or serial task. Complete each parallel group before continuing. Story labels indicate ownership. Tests implement the independent scenarios and measurable outcomes in the spec. The five home test names come from the quickstart.

## Phase 1: Setup

**Goal** — Establish a reproducible baseline and a safe environment for release switching.

- [X] T001 Run the baseline commands in `specs/002-launcher-home/quickstart.md` and record toolchain, branch, existing test counts and failures in `specs/002-launcher-home/evidence/baseline.md`. Identify automatic-start expectations separately from safety regressions.
- [X] T002 [P] Create synthetic paginated release responses in `tests/support/home_catalog.hpp` with numeric ordering traps, missing and conflicting assets, delayed notes, failed pages and stable fixture IDs. Keep network substitution confined to tests.
- [X] T003 [P] Extend `tests/support/host_fixture.hpp` with isolated storage roots, two distinct verified game packages, altered and untrusted copies, player file hashes and child-start counters using `tests/support/game_fixture.cpp`.

**Checkpoint** — Fixtures can represent a clean host, a working runtime and a saved earlier release without modifying a real installation.

## Phase 2: Foundational prerequisites

**Goal** — Separate browsing from execution and keep policy independent of Qt.

- [X] T004 Define choice, candidate, installed assessment, inventory, notes status and home state in `src/core/home.hpp` using `src/core/release.hpp`. Carry context, catalog and selection generations, build, storage mode and compact notes references. “Distinguish release identity from notes revision.”
- [X] T005 Define explicit refresh, commit, notes retry, Play, offline consent, attempt retry, cancel and close intents in `src/core/events.hpp` and `src/runtime/ports.hpp`. Give each attempt an immutable tag, build, source, options, evidence, unique ID, sequence and revocable launch claim. “A new attempt cannot share its claim.”
- [X] T006 [P] Update `src/core/session.hpp` and `src/core/session.cpp` to validate intent eligibility and event ordering. “No target means no attempt.” Reject duplicate starts, stale generations and late events. Remove implicit Start authorization on settings completion.
- [X] T007 [P] Define metadata, notes, inventory and child-launch seams in `src/runtime/workflow.hpp` and the response metadata interface in `src/adapters/network.hpp`. Preserve the production source allowlist, deadlines and cancellation. Allow test fixtures to control completion order.
- [X] T008 [P] Define structured home rows, availability, notes blocks, accessible actions and progress in `src/presentation/view_model.hpp`. Keep translated display strings separate from stable choice IDs and core policy.
- [X] T009 Refactor `src/runtime/runner.hpp` and `src/runtime/runner.cpp` to separate refresh and play lifetimes, drain superseded workers asynchronously and invalidate pending events on close or settings changes. Issue launch permission only to an authorized attempt.
- [X] T010 Establish separate entry points and authorization guards in `src/runtime/workflow.cpp` for read-only home assessment and explicit preparation. Leave discovery and execution behavior to T020 and T021. Allow pending journal recovery during refresh. Guard acquisition, repair, activation and child startup at the play boundary. Preserve original-build trust checks and revalidate source identity under the runtime lock.
- [X] T011 Adapt `tests/core/current_game.cpp`, `tests/core/update.cpp`, `tests/core/uncertain_version.cpp` and `tests/integration/check_timeout.cpp` to explicit authorization. Verify refresh, settings return, stale events and timeout cannot start a child. Retain all independent safety assertions.

**Checkpoint** — Core-only builds stay Qt-free. A refresh has no launch claim and cannot initiate installation, download or repair.

## Phase 3: User Story 1 — Read what changed and play (P1, MVP)

**Goal** — Open home, show the latest compatible game changelog and prepare the game only after Play.

**Independent test** — Start with no installation, an older installation and an intact latest installation. Idle, read notes, save Settings and reopen. Expect zero automatic downloads or starts. One Play starts exactly one matching child. An intact release transfers zero game archive bytes.

### Acceptance tests

- [X] T012 [P] [US1] Add `tests/integration/home_catalog.cpp` for complete pagination, invalid continuations, draft and prerelease filtering, missing checksums, empty versus failed notes and inert hostile content. Check cached-first rendering, changed update times, empty replacement notes and background refresh failure.
- [X] T013 [P] [US1] Add `tests/integration/home_workflow.cpp` for first setup, settings dismissal, import, idle, double Play, a changed remote identity and one successful handoff with the selected source and options. Exercise a newer installed target under Latest and confirm the warning and exact child tag.
- [X] T014 [P] [US1] Add `tests/presentation/home_replay.cpp` for approved states 01–02, 05–09 and 13–16. Verify scrollable notes, fixed actions, known and unknown totals, focus stability, and no external content requests. Include states 24 and 32. Confirm both version tags and cached labeling.
- [X] T015 [US1] Register home_catalog, home_workflow and home_replay in `tests/CMakeLists.txt` under existing workflow and presentation labels. Connect synthetic resources, child fixture and Qt replay support. Confirm the new scenarios detect missing behavior.

### Implementation

- [X] T016 [P] [US1] Implement official game listing and exact notes retrieval in `src/adapters/github.cpp`. Follow validated increasing page numbers on the same repository with 30 entries per page, 2 MiB per response, 32 MiB aggregate, 100 pages and one deadline below 30 seconds. Reject incomplete results for Latest. Require unique uploaded archive and SHA256SUMS IDs.
- [X] T017 [P] [US1] Implement the notes cache in `src/adapters/notes.cpp` and `src/adapters/notes.hpp` under existing cache storage. Key by repository, release ID and tag with update, publication and fetch times. “Disposable, atomic and bounded. Match both identity and tag when known. Distinguish an empty published body from a missing entry. Cached notes confer no trust.” Cap at 16 MiB and evict least recently used notes only. Return matching cached content first. Refresh asynchronously by update time, falling back to body comparison. Isolate historical copy notes by archive revision.
- [X] T018 [P] [US1] Implement latest-compatible resolution in `src/core/home.cpp` using numeric ordering from `src/core/release.cpp`. Respect explicit builds, installed and verified local preference, native compatibility, Windows x86 fallback and macOS universal priority. Never implicitly downgrade a newer working installation. If the installed compatible runtime is newer, make it the displayed and playable Latest target and report the published tag separately.
- [X] T019 [US1] Wire new sources and offline banner rendering into `CMakeLists.txt` and `cmake/Desktop.cmake` using `resources/branding/banner.svg`. Verify the installed application can display the banner without development plugins or a network connection.
- [X] T020 [US1] Coordinate local inspection, complete release discovery and matching notes in `src/runtime/workflow.cpp`. Publish a coherent latest selection and availability. Clear stale notes immediately. Distinguish empty, unavailable and cached content. Retry notes independently of playability. Publish pending inventory metadata progressively without conferring trust. Keep the home interactive while checks run.
- [X] T021 [US1] Implement Play in `src/runtime/workflow.cpp` using the captured candidate. Revalidate exact release and asset identity before download, verify SHA256SUMS, retain packages, reuse intact files and check runtime, source and cancellation before the one-shot handoff. Preserve platform data arguments in `src/adapters/platform/launch.cpp`.
- [X] T022 [US1] Map approved checking, ready, first-install, installed, notes and progress states in `src/presentation/presenter.cpp`. Show game tag, publication date when known, installed tag, storage mode, download requirement and enabled actions. Display the newer-installation warning and cached notes indicator.
- [X] T023 [US1] Build the persistent home in `src/desktop/window.hpp` and `src/desktop/window.cpp`. Keep the banner, Settings, version control and Play visible. Insert headings, lists and paragraphs as inert text. Avoid automatic resizing, focus changes and resource loading on updates.
- [X] T024 [US1] Connect detection, settings return, import completion, initial refresh, Play and close in `src/app/main.cpp` and `src/app/archives.cpp`. Keep existing dialogs accessible and remove all startup or settings-driven launch paths.
- [X] T025 [US1] Run the US1 scenarios in `specs/002-launcher-home/quickstart.md` and record action counts, archive bytes and child counts in `specs/002-launcher-home/evidence/us1.md`. Resolve failures before enabling additional choices. Use only the three US1 targets at this checkpoint.

**Checkpoint** — Demonstrate Latest stable from setup through one intentional start. This is the first reviewable increment. Full acceptance also requires US2 and US3.

## Phase 4: User Story 2 — Choose a specific release (P1)

**Goal** — Compare compatible versions, remember the committed policy and switch safely in either direction.

**Independent test** — Present three compatible tags and an incompatible one. Dismiss without changes, pin an older release, restart, play and return to Latest. Confirm the displayed tag always launches, archived copies remain reusable and a missing pin stays visible.

### Acceptance tests

- [X] T026 [P] [US2] Add `tests/core/home_selection.cpp` for numeric ordering, identical and conflicting rows, build fallback, explicit pins equal to Latest, older-version consent, unavailable pins and a refresh racing Play. Include explicit selection of an older published version when the installation is ahead.
- [X] T027 [P] [US2] Add `tests/integration/home_switch.cpp` for upgrade, downgrade, same-tag build change, missing assets, unowned collisions and return to Latest. Compare before/after hashes of archives, game data, saves and mods. Exercise reused filenames with changed bytes, failed replacement, legacy evidence, identical bytes and independent offline reuse of both verified copies after restart.
- [X] T028 [P] [US2] Extend `tests/presentation/home_replay.cpp` with states 03–04 and 12, committed selection, Escape, keyboard activation and 20 rapid changes including A → B → A. Measure cached notes within one second and require zero mismatches. Cover states 25–28 and 34. Exercise both copy choices and verify Play remains disabled before selection.
- [X] T029 [P] [US2] Extend `tests/integration/home_catalog.cpp` and `tests/integration/migration.cpp` for older preferences, invalid pins, failed writes, disconnected sources, migration read-back and out-of-order notes after a build change. Assert malformed-field recovery preserves unrelated preferences and a valid missing pin never resets.
- [X] T030 [US2] Register home_selection before the core-only return and home_switch with the transaction fixtures in `tests/CMakeLists.txt`. Confirm the five quickstart test names are discoverable in the desktop build.

### Implementation

- [X] T031 [US2] Add optional gameVersion to Preferences in `src/core/storage.hpp` and schema-1 reads and writes in `src/adapters/preferences.cpp`. “Missing means Latest stable. A string is one exact canonical stable tag. Choosing Latest removes the field. A malformed stored value resets to Latest stable with a non-blocking warning. An unavailable valid pin stays selected.” Repair only the malformed field and display a non-blocking warning even if persistence fails.
- [X] T032 [US2] Serialize atomic choice-only updates in `src/adapters/preferences.hpp` and `src/adapters/preferences.cpp`. “Persist choice only on committed activation. Serialize writes with settings edits, preserve unrelated fields, and retain the prior committed choice on write failure.” Permit selection while the source drive is disconnected.
- [X] T033 [P] [US2] Preserve the pin through settings drafts in `src/desktop/settings.cpp` and verify destination read-back in `src/adapters/migration.cpp`. “Existing fresh portable exports keep their current preference policy. No new paths for player data or new archive schema.”
- [X] T034 [P] [US2] Extend `src/core/home.cpp` to merge online, installed and independently trusted local choices, list Latest first and every compatible tag once, and preserve unmatched pins. “Group by tag and build. Retain distinct verified digests separately. Block ambiguous online duplicates. Require explicit copy selection for a republished release.” Distinguish same-content asset changes from changed checksums. Keep one row per tag and require an explicit session copy choice for distinct revisions.
- [X] T035 [P] [US2] Add cancellable inventory scanning and targeted revalidation in `src/adapters/library.hpp` and `src/adapters/library.cpp`. “Many builds per release. Keep all verified packages. Recheck exact identity and trust at use. Local records need not contain the remote checksum asset ID.” Avoid full rescans on each selection. Key both session and device evidence by filename and digest in `src/adapters/platform/trust.cpp` and the library. Accept legacy evidence only after matching the full proof. Preserve previous trust when adding a replacement.
- [X] T036 [US2] Connect choice persistence and notes generations in `src/runtime/runner.cpp` and `src/runtime/workflow.cpp`. “Accept only matching context, catalog, selection, tag and release identity.” Invalidate results after settings or storage changes and never retarget an active attempt. Prioritize the selected candidate, invalidate copy consent on identity change and never attribute replacement notes to an older copy.
- [X] T037 [US2] Implement intentional switches in `src/runtime/workflow.cpp` and `src/adapters/stage.cpp`. “Zero or one per storage context. Verify files and independent evidence before use. A matching tag alone cannot prove the correct build.” Require a displayed older pin and explicit Play for downgrade. Preserve receipt journaling, obsolete owned-file removal and protected-file checks. Validate the new official checksums, retain both revisions and keep the original usable if replacement fails.
- [X] T038 [US2] Bind committed choice IDs in `src/desktop/window.cpp`, `src/presentation/presenter.cpp` and `src/app/main.cpp`. Preserve highlight-only dismissal, show installed and saved availability, both downgrade tags and unavailable pins. Surface persistence failures through the existing notice. Render the copy selector, preference reset and explicit published downgrade. Show dates, distinct digest prefixes and download need.
- [X] T039 [US2] Record US2 results in `specs/002-launcher-home/evidence/us2.md` including three-action selection, persistence after restart, stale reply counts, notes latency, exact child identity and archive retention. Run the five US2 targets, including both republished copy outcomes.

**Checkpoint** — An explicit pin and Latest remain distinct across refresh, restart and successful switches. Browsing alone changes no installed game files.

## Phase 5: User Story 3 — Recover and play offline (P2)

**Goal** — Preserve verified play options during failed lookups, interruptions and preparation errors.

**Independent test** — Disconnect with an intact installation, a clean host with retained packages, an unavailable pin and no trusted copy. Confirm explicit offline consent, safe blocked states and recovery. Cancel an update and retry a failed child start without duplicate launches.

### Acceptance tests

- [X] T040 [P] [US3] Extend `tests/core/offline_install.cpp` and `tests/core/home_selection.cpp` for installed-first Latest, exact repair, newest trusted clean-host selection, missing pins, incompatible archives and a complete empty listing versus incomplete lookup.
- [X] T041 [P] [US3] Update `tests/integration/offline.cpp` and `tests/integration/offline_start.cpp` to require Play offline after refresh, repair or import. Retain checks for independent trust, portable export and untrusted transferred evidence.
- [X] T042 [P] [US3] Extend `tests/integration/home_switch.cpp` and `tests/integration/home_workflow.cpp` with interrupted transfer, failed integrity, space shortfall, cancellation around commit, changed source, rollback, late callbacks and failed child retry. Test close in every phase, both sides of the launch claim, retry after a digest change and single handoff on unchanged operation Retry. Add the SC-006 fixture of 100 retained archives to `tests/integration/home_workflow.cpp`.
- [X] T043 [P] [US3] Add states 10–11 and 17–23 to `tests/presentation/home_replay.cpp`. Check blocked actions, explicit consent, modified-asset continuation, recovery choices and display of the actual installed tag. Add states 29–31 and 33. Assert FR-016 precedence and visible secondary warnings.

### Implementation

- [X] T044 [US3] Implement offline and repair resolution in `src/core/home.cpp` and `src/core/release.cpp` per `specs/002-launcher-home/contracts/releases.md`. Prefer a validated installed runtime, repair only its matching package, allow newest verified local on clean setup and enforce exact pins. Never silently substitute.
- [X] T045 [US3] Enforce fresh consent and attempt-scoped retries in `src/core/session.cpp` and `src/runtime/runner.cpp`. Keep metadata, notes and reconnect retries read-only. Bind an explicit operation retry to the same visible identity or require fresh review. Revoke unclaimed launches on cancel or close. Renew failed preparation or launch only on unchanged explicit Retry. Cancel clears intent. Close revokes unclaimed launch and never kills a started child.
- [X] T046 [US3] Preflight both storage volumes in `src/runtime/workflow.cpp`. In `src/adapters/stage.cpp` recheck cancellation immediately before commit. Use existing recovery in `src/adapters/recover.cpp` before commit and reassess the verified installed tag after commit. Never evict retained archives. Defer exit during activation until the journal commits or rolls back safely.
- [X] T047 [US3] Connect offline consent, retry, verified import, folder correction and asset warnings in `src/app/main.cpp` and `src/runtime/workflow.cpp`. Keep modified player assets usable in place. Never allow Continue to bypass runtime integrity.
- [X] T048 [US3] Render recovery states in `src/presentation/presenter.cpp` and `src/desktop/window.cpp` with cached status, unknown currency, target tag, known shortfall, applicable actions and restored focus. Keep Play disabled while blocked. Apply the full FR-016 order, keep secondary warnings visible, show pending verification and closing status.
- [X] T049 [US3] Record offline, cancellation and rollback outcomes in `specs/002-launcher-home/evidence/us3.md` with child counts, verified package hashes, actual installed version and recovery action for each failure. Run the US3 command with all five home targets and the offline regression tests.

**Checkpoint** — Recovery never starts a game without consent. All user stories can be exercised independently using controlled fixtures.

## Phase 6: Polish and cross-cutting validation

- [X] T050 Finalize Windows caption and Alt+Down, macOS pop-up and Command-comma, GNOME header controls, accessible names, contrast, keyboard focus and narrow-window layout in `src/desktop/platform_policy.cpp` and `src/desktop/window.cpp` against `specs/002-launcher-home/ui/review.html`.
- [X] T051 [P] Extend `.github/workflows/validate.yml` to collect home_replay alongside existing replay at scales 1 and 1.5 in distinct capture directories. Fail on missing outputs. Run both the core-only and desktop suites with existing labels. Require 34 distinct home states per scale per platform.
- [X] T052 [P] Update `README.md` and `specs/002-launcher-home/quickstart.md` with explicit Play, version pinning, offline consent, supported recovery actions and the final runnable test and capture commands. Document phase-specific commands, operation retry, replacement choice and safe close.
- [X] T053 Run the full quickstart, moved portable copy, installed account isolation, package-managed storage, migration, import/export and packaged banner checks. Record toolchain, OS, expected and actual outcomes and SC-001 through SC-006 results in `specs/002-launcher-home/evidence/validation.md`. Measure the two-second startup, 200 ms selection and one-second cached notes maxima with 100 archives on each platform.
- [X] T054 [P] Compare all 34 running Windows states at 100% and 150% against revision 01 (01–23) and revision 02 (24–34). Record screenshots, keyboard and focus results and deviations in `specs/002-launcher-home/evidence/windows.md`.
- [X] T055 [P] Compare all 34 running macOS states at 100% and 150% against revision 01 (01–23) and revision 02 (24–34). Record screenshots, native controls, keyboard and focus results and deviations in `specs/002-launcher-home/evidence/macos.md`.
- [X] T056 [P] Compare all 34 running Linux GNOME states at 100% and 150% against revision 01 (01–23) and revision 02 (24–34). Record screenshots, header actions, keyboard and focus results and deviations in `specs/002-launcher-home/evidence/gnome.md`.
- [X] T057 Reconcile all 204 comparisons and acceptance evidence in `specs/002-launcher-home/evidence/validation.md`. Resolve failing cases, confirm that any changed design already received approval before implementation resumed in `specs/002-launcher-home/spec.md` and include the evidence in the feature PR to develop.

## Dependencies and execution order

```text
Setup T001–T003 → Foundation T004–T011 → US1 T012–T025
                                           ↓
                                    US2 T026–T039
                                           ↓
                                    US3 T040–T049
                                           ↓
                              Cross-platform T050–T057
```

US2 extends the home and exact preparation boundary delivered by US1. US3 uses the merged inventory and pinned choices delivered by US2. Run each story’s test cases against fresh fixtures without relying on a previous walkthrough. Keep edits to shared session, workflow, presenter and window files serial. Implementations must satisfy tests before leaving each checkpoint.

## Parallel execution examples

| Story | Concurrent work | Start after |
| --- | --- | --- |
| US1 | T012–T014 cover catalog, workflow and replay. T016–T018 independently implement listing, cache and core resolution. | T011 for tests, T015 for implementation |
| US2 | T026–T029 exercise separate fixtures. T033–T035 split migration, selection and library verification. | T025 for tests, T032 for implementation |
| US3 | T040–T043 cover selection, offline integration, failure injection and visual states in separate files. | T039 |
| Final review | T054–T056 collect evidence on three operating systems. | T053 |

## Implementation strategy

Deliver US1 first for an internal demonstration of changelog and explicit Play. Then add selection and persistence with US2, followed by recovery and offline handling with US3. Do not release an intermediate build that loses existing offline or data protection guarantees. Keep the approved layouts unchanged unless the maintainer approves the revision.

## Coverage

| Requirements | Implementation and evidence |
| --- | --- |
| FR-001–002, FR-005 | T016–T025, T028, T036, T050 |
| FR-003–004, FR-006 | T026–T039, T044 |
| FR-007–008 | T005–T011, T013–T014, T020–T025, T035–T037, T042–T047 |
| FR-009–010 | T040–T049 |
| FR-011 and SC-001–005 | T014, T025, T028, T039, T043, T049–T057 |
| FR-012 | T027–T028, T034–T039 |
| FR-013 | T028–T032, T038 |
| FR-014 | T012, T014, T017, T020, T022, T036 |
| FR-015 | T042–T046, T048–T049 |
| FR-016 | T043, T048, T050–T057 |
| SC-006 | T020, T028, T035–T036, T042, T053 |
