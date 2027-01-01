# Tasks: Install, update and launch sa_modern in portable and installed modes

This backlog covers the Constitution v5.0.0 revision on `feature/001-update-and-launch`.
IDs start again for this revision. The [previous task history](https://github.com/Almamu/sa_modern_launcher/blob/93ad1ad/specs/001-update-and-launch/tasks.md)
covers the in-place updater. Its completed tests do not establish acceptance here.

Use the [specification](spec.md), [plan](plan.md), [research](research.md),
[data model](data-model.md), [edition](contracts/catalog.md), [release](contracts/release.md),
[storage](contracts/storage.md), [transfer](contracts/transfer.md) and [session](contracts/session.md) contracts, [quickstart](quickstart.md) and
[constitution](../../.specify/memory/constitution.md). [UI 05](spec.md#maintainer-decision) was approved on 2027-01-01 for Windows, Linux GNOME and macOS. Historical approvals cover unchanged views only.

## Format and paths

Paths are repository-relative. [P] marks separate files that can be worked on
together within the indicated group once its prerequisites pass. Write the
specified regression checks first. Keep test substitution out of production.

Production targets remain C++20 with a Qt-free core. Register new adapter and
desktop sources in cmake/Desktop.cmake and new core sources in CMakeLists.txt
in the task introducing each implementation. Centralize test registration at the
start of each implementation group. Run checks against the old behavior first.
Use isolated user profiles, generated archives and fake services. Never ship
test overrides or commit private data. Revised task IDs are local to this file.

## Phase 1: Setup

- [X] T001 Run the existing core and desktop suites using specs/001-update-and-launch/quickstart.md and record baseline failures and toolchain versions separately from revised results in specs/001-update-and-launch/evidence/acceptance.md.
- [X] T002 [P] Add disposable base-only, manual, intact managed, damaged and interrupted installation builders in tests/support/installation_fixture.hpp with independently editable selected game folder, archive library and runtime paths.
- [X] T003 [P] Create synthetic Windows ZIP, Linux tar.xz and macOS bundle packages for two previously unseen tags in tests/support/package_fixture.hpp with matching SHA256SUMS, malformed variants and paths overlapping player assets.
- [X] T004 [P] Add fake host paths, two accounts, locked and available evidence stores, a monotonic clock and a publication failure injector in tests/support/host_fixture.hpp.
- [X] T005 Wire shared fixture headers into tests/CMakeLists.txt and add a reusable CTest helper for synthetic runs of inspect, upgrade and offline harnesses. Preserve live command modes and a Qt-free core build.

## Phase 2: Foundational prerequisites

- [X] T006 [P] Test installed path defaults, portable relocation, signed bundle boundaries, working directory changes and read-only package roots in tests/integration/storage.cpp.
- [X] T007 [P] Exercise absent, legacy, damaged and valid owner records, read-only reuse, lock contention, changed roots and reparse escapes in tests/integration/locking.cpp and tests/integration/files.cpp.
- [X] T008 [P] Test modified PC assets, independent PS2 replacements, complete and demonstrably mixed maps, unreadable sources and empty files in tests/core/editions.cpp and tests/integration/catalog.cpp. Include an extra TXD and DFF, a renamed executable, plugin, save, settings and escaping link.
- [X] T009 [P] Cover interruption before and after each journal mutation, changed targets, legacy recovery, forged receipts and repeated rollback in tests/integration/transaction.cpp. A durably verified package must survive activation failure.
- [X] T010 [P] Test matching, missing, locked and copied trust references and modified runtime inventories in tests/integration/trust.cpp. Simulate another user and device.
- [X] T011 Register storage and trust fixtures in tests/CMakeLists.txt. Define typed operations, attempt invalidation and launch interlocks in src/core/events.hpp and src/core/session.hpp. Session — “Pinned source and authorized destination identities, host OS and supported CPU, attempt number, active operation, lookup deadline and last byte time, close request, launch latch. One writer per root.” Snapshot — “Attempt, sequence, semantic phase or problem, safe display parameters, optional received/total bytes and allowed commands. No translated text, widgets or callbacks.”
- [X] T012 Define portable and installed ownership independently of mode in src/core/storage.hpp. Storage profile — “Distribution, mode, owner, installation ID, relative portable roots or native per-user roots, settings revision. Working directory is discovery input only.” Preferences — “Original source, optional portable subdirectory, compatible build and typed launch options. Separate saved and draft values.”
- [X] T013 Define official package identity and durable retention in src/core/release.hpp and src/core/inventory.hpp. Release — “Numeric version, tag, release and asset IDs, platform, architecture, exact asset name, byte count and checksum. Pin for the attempt.” Library entry — “Release identity, package bytes, sums, independently confirmed identity, descriptive imported metadata and verification status. Many entries per installation. No automatic eviction.”
- [X] T014 Define edition and asset observations in src/core/local_game.hpp and src/core/catalog/file_entry.hpp. Base source — “Selected source, edition, required relative paths, optional PS2 groups and actual file observations. Clean, modified, missing and incompatible are distinct.” Recheck the selected folder identity before handoff.
- [X] T015 Define protected evidence and canonical inventory ordering in src/core/validation/integrity.hpp and src/core/inventory.hpp. Trust reference — “Independent user and host binding, verified release identity and expected inventory digest. Never transferred. Unavailable proof requires revalidation.” Runtime inventory — “Derived from the verified archive. Keys are normalized relative paths within runtime. Values include type, size, digest, mode and permitted link target.”
- [X] T016 Model journaled tree-specific mutations in src/core/transaction.hpp and src/adapters/update.hpp. Receipt — “Schema, root identity, committed transaction ID, release identity, archive digest and runtime inventory reference. Persist evidence after verification. Never use as sole overwrite authority.” Transaction — “Unique ID, root identity, old receipt, target inventory, planned creates/replacements, backup references, per-entry intent and completion, final commit marker.”
- [X] T017 Define import, sharing, migration and independent export records in src/core/transfer.hpp. Transfer — “Operation ID, archive-only export, import, migration or portable export, selected identities, pinned destination, required bytes, progress, verified entries and publication status.”
- [X] T018 Replace boolean work requests with typed inputs, effects and results from specs/001-update-and-launch/contracts/session.md in src/runtime/ports.hpp and src/runtime/runner.cpp. Serialize results, keep local I/O off timer and UI threads and reject stale callbacks.
- [X] T019 Embed LAUNCHER_DISTRIBUTION in cmake/Desktop.cmake for portable, installed and package-managed artifacts. Reject unknown variants. Resolve distribution identity, bundle-relative portable paths and standard per-user roots in src/adapters/platform/storage.cpp and src/app/main.cpp per specs/001-update-and-launch/contracts/storage.md. Honor native overrides and never infer mode from permissions or working directory.
- [X] T020 Pin authorized directories, reserve managed subtrees, lock roots in stable order and reject aliases, foreign owners and path escapes in src/adapters/platform/root.cpp and src/adapters/platform/files.cpp. Rebind relocated portable roots only after ownership checks.
- [X] T021 Implement device-local protected references in src/adapters/platform/trust.cpp with current-user Windows credentials, local macOS Keychain and host-bound Linux Secret Service. Require independent revalidation if binding is unavailable. Never transfer trust or secrets.
- [X] T022 Implement PC and PS2 eligibility in src/core/catalog/compatibility.hpp and src/core/validation/installation.hpp. Distinguish modified bytes from missing or incompatible groups, inspect required paths in place and leave unrelated files and mod formats to the game.
- [X] T023 Extend src/adapters/transaction.cpp and src/adapters/recover.cpp with same-volume staging, identity rechecks, durable intent and reverse recovery for runtime and receipt. Preserve every verified archive independently. Resolve legacy work first and retain ambiguous evidence at S21c.
- [X] T024 Run foundation cases T006–T010 via tests/CMakeLists.txt, verify the core-only build has no Qt or libarchive dependency and resolve failures before integrating stories.

## Phase 3: User Story 1 - Play an up-to-date game (P1) — MVP

**Goal** — Launch a verified installation once with separate runtime and player data.

**Independent test** — Seed an intact current copy and a neighboring decoy in each mode. Repeat without downloads, extraction or player asset copies. Remove a managed file and verify local repair. Check newer versions never downgrade.

### Tests for User Story 1

- [X] T025 [P] [US1] Extend tests/core/current_game.cpp for current, newer, missing, uncertain and damaged installations. Verify no speculative download, no downgrade, one handoff and rejection of late or repeated starts.
- [X] T026 [P] [US1] Exercise archive-derived inspection and repair from retained packages in tests/integration/inspect.cpp using an unseen tag, stale receipt, damaged archive, missing runtime file and modified player asset. Provide an explicit synthetic mode independent of live media.
- [X] T027 [P] [US1] Extend tests/integration/launch.cpp and tests/support/game_fixture.cpp to capture absolute executable, initial directory, arguments, inherited environment and child count with spaces, conflicting GTASA_DATA and a decoy manual executable.
- [X] T028 [P] [US1] Test direct source use in tests/core/game_source.cpp. Switch folders, edit and remove mods, disconnect a source and overlap a runtime path. Assert no player asset staging, copies, writes or fallback.

### Implementation for User Story 1

- [X] T029 [US1] Register T026 and T028 in tests/CMakeLists.txt. Compare the entire normalized file set, roles, permissions, approved links and actual digests against independently established inventory evidence in src/core/validation/integrity.hpp.
- [X] T030 [US1] Keep player assets out of all mutation plans in src/core/installation/file_plan.hpp and src/core/update.cpp. Revalidate required paths and source identity at handoff. Invalidate observations after reselection. Preserve legacy copies without adopting them.
- [X] T031 [US1] Add streaming inspection in src/adapters/archive.cpp that verifies the compressed digest before parsing the same stable file, derives expected entries without disk extraction and enforces the layout, link and size rules in specs/001-update-and-launch/contracts/release.md.
- [X] T032 [US1] Replace embedded tag enumeration and fallback fingerprints in src/adapters/inspect.cpp and src/adapters/inspect.hpp with independent edition, receipt, retained archive and runtime checks. Validate executable architecture, permissions, bundle integrity and known conflicts. Distinguish missing managed state from damage. Retain the legacy profile helper for the existing staging caller until T046.
- [X] T033 [US1] Implement runtime-only repair from verified retained packages in src/adapters/stage.cpp. Recheck source identity and digest, reserve space, journal only changed entries and verify repaired files. Never link to originals or merge release files into data.
- [X] T034 [US1] Build the child descriptor in src/adapters/platform/launch.cpp using the verified runtime executable, data working directory and absolute --data argument on Linux and macOS only. Revalidate before spawn, isolate environment changes and surface refusal as S19.
- [X] T035 [US1] Integrate current, newer and local repair paths in src/core/session.cpp and src/runtime/workflow.cpp. Remove the tag-specific receipt fallback, recheck after repair, preserve the original lookup outcome and consume exactly one launch token. Use seeded profile and evidence ports until the interactive setup flow lands.
- [X] T036 [US1] Render S05, S06 and S20b from operation snapshots in src/presentation/presenter.cpp and src/presentation/view_model.hpp. Show the selected folder in S06 per UI 05 and keep transfer progress hidden outside downloads.
- [X] T037 [US1] Run T025–T028 against a seeded current installation in each mode. Record one handoff, zero duplicate transfers, extractions or player asset copies, repair results and unchanged neighboring files in specs/001-update-and-launch/evidence/current.md.

## Phase 4: User Story 2 - Install or update and play automatically (P1)

**Goal** — Install or update automatically from official packages without publishing a new launcher.

**Independent test** — Start from base-only, modded manual and older managed fixtures. Supply an unseen tag. Verify one launch, visible progress, retained archives and no extra download on repeat. Interrupt activation and retry.

### Tests for User Story 2

- [X] T038 [P] [US2] Add first-install, manual installation, missing platform, newer local version, unknown managed identity and unseen-tag upgrade transitions in tests/core/update.cpp. Assert automatic launch only after verification and commit.
- [X] T039 [P] [US2] Test stable-only selection, native architecture preference, exact asset identity, official redirects, missing or duplicate sums, short reads and asset-digest conflicts, a 30-second stall and a longer active transfer in tests/integration/discovery.cpp and tests/integration/transfer.cpp.
- [X] T040 [P] [US2] Exercise archive ceilings at and beyond each boundary, traversal, normalization collisions, macOS alias validation, concurrent source edits, insufficient space and complete rollback in tests/integration/update_limits.cpp and tests/integration/upgrade.cpp.
- [X] T041 [P] [US2] Extend tests/presentation/progress.cpp for a ten-second transfer with first visible progress within one second, indeterminate totals, no installed version on first run and no transfer bar while extracting or verifying.
- [X] T042 [P] [US2] Exercise verified reuse, duplicate identity, digest substitution, retention across cleanup, rollback and low space, and an unseen tag in tests/integration/library.cpp.

### Implementation for User Story 2

- [X] T043 [US2] Register library and synthetic upgrade tests in tests/CMakeLists.txt. Implement online selection in src/core/release.cpp and src/core/session.cpp. Distinguish initial absence from damage, honor compatible overrides, preserve architecture and never downgrade or assume an unreadable version.
- [X] T044 [US2] Pin official stable release and asset identities in src/adapters/github.cpp and src/adapters/download.cpp. Stream to staging, verify exact filename, SHA256SUMS and supplied size and digest before extraction. Reject mirrors, prereleases and ambiguous evidence. Query the library through the typed port for a verified match before transfer and abort only after 30 consecutive seconds without incoming bytes (V23).
- [X] T045 [US2] Publish verified bytes and matching release metadata to persistent storage in src/adapters/library.cpp before activation. Bind the verified asset identity and derived runtime inventory to protected evidence on the originating host, with session-only fallback. Preserve all versions and architectures, skip exact duplicates, quarantine inconsistent bytes without eviction and never overwrite a conflicting entry.
- [X] T046 [US2] Replace tag-profile staging in src/adapters/stage.cpp with verified package extraction into isolated staging, including platform layout checks and executable modes. Budget compressed bytes, expansion, backups and metadata before activation.
- [X] T047 [US2] Activate runtime and receipt together in src/adapters/transaction.cpp and src/adapters/recover.cpp. Retire only provably unchanged obsolete runtime files. Keep verified downloads through failed installs, rollback and cleanup.
- [X] T048 [US2] Wire automatic installation and update through src/runtime/workflow.cpp and src/app/main.cpp. Validate sources before mutation, verify runtime and recheck the selected folder in place, support safe cancellation and reuse a committed installation on launch retry. Never start a partial or fallback copy.
- [X] T049 [US2] Render active UI 03 and UI 05 first-install states and V23 in src/presentation/presenter.cpp and src/desktop/window.cpp. Hide Play installed until playable, avoid claims about a prior copy and distinguish transfer from extraction and verification.
- [X] T050 [US2] Remove resources/catalog/releases/v0.4.0.json and resources/catalog/releases/v0.5.0.json, release generation in tools/catalog/main.cpp and remaining tag-profile consumers. Restrict resources in cmake/Desktop.cmake and tests/CMakeLists.txt to reviewed edition metadata. Keep tools/catalog/editions.cpp reproducible.
- [X] T051 [US2] Run T038–T042 without release resources. Record transfer timing, successful base-only and manual-source installs, unseen-tag upgrades, repeat-run counts, retained packages, rollback and protected file hashes in specs/001-update-and-launch/evidence/update.md.

## Phase 5: User Story 3 - Decide whether to play after a failed check (P1)

**Goal** — Report failed checks promptly without interrupting safe local work.

**Independent test** — Disconnect with intact, damaged and repairable fixtures. Check warning timing, allowed actions, explicit play and reconnect. Change the executable before play and reject late starts.

### Tests for User Story 3

- [X] T052 [P] [US3] Extend tests/core/uncertain_version.cpp for offline repaired play, modified source data, unreadable tags with independent integrity evidence and no playable runtime. Reject unauthorized Play installed commands.
- [X] T053 [P] [US3] Replace the local timeout expectation in tests/integration/check_timeout.cpp with 45-second local work, failed and successful lookups, V17 by 30 seconds, retry races, late callbacks and close during repair.
- [X] T054 [P] [US3] Assert focus, Return behavior and available actions for S07–S09, S13, S21c, V17 and all UI 05 variants of V20–V22 in tests/presentation/warnings.cpp. Reject automatic play after a failed lookup.
- [X] T055 [P] [US3] Extend tests/integration/offline.cpp with a missing executable, offline repair, changed-before-play check, damaged retained package and reconnect. Verify exact-asset retry and rejection of a substituted release. Cross missing and corrupt archives with intact, altered and independently unverifiable runtimes.

### Implementation for User Story 3

- [X] T056 [US3] Register the synthetic offline harness in tests/CMakeLists.txt. Implement the ordered blockers in src/core/session.cpp and src/core/local_game.hpp. Show unsafe repair before connectivity errors. Distinguish missing and damaged media from an independently playable installation.
- [X] T057 [US3] Compare a complete runtime scan with the protected reference in src/adapters/inspect.cpp. Offer V20 or V21 only on a match, otherwise require independent evidence or block unsafe repair at V22. Never authorize writes from a receipt alone.
- [X] T058 [US3] Implement explicit retry of missing or damaged repair packages in src/adapters/github.cpp and src/adapters/download.cpp against independently confirmed original IDs or verified stable tag and exact filename when IDs are unconfirmed. Require fresh matching checksums and refuse a silent switch to latest. Verify the exact identity again before replacing missing runtime files.
- [X] T059 [US3] Separate the 30-second monotonic lookup budget from unlimited local work and the download inactivity timer in src/runtime/runner.cpp and src/runtime/workflow.cpp. Continue local checks after V17, invalidate late network responses, and revalidate before a single explicit launch.
- [X] T060 [US3] Map uncertainty, exact-package retrieval, close and explicit play to approved S and V variants in src/presentation/presenter.cpp and src/desktop/platform_policy.cpp. Select UI 05 wording by lookup outcome and observed missing file versus insufficient evidence. Retire S04b and S09b and prevent unavailable actions from bypassing the core.
- [X] T061 [US3] Run T052–T055 and record warning latency, explicit play, unavailable proof, cancellation, blocked repair and reconnect results in specs/001-update-and-launch/evidence/warnings.md. Keep the human walkthrough deferred.

## Phase 6: User Story 4 - Choose and move my installation (P1)

**Goal** — Persist player choices and separate portable migration from independent export.

**Independent test** — Exercise detection and edits in both modes. Move the portable copy and interrupt migration. Export from installed Settings, then confirm unchanged source mode, contents and ownership.

### Tests for User Story 4

- [X] T062 [P] [US4] Cover zero, one and several candidates, deduplication, missing saved locations, reset, invalid overrides and persistence after updates in tests/core/preferences.cpp.
- [X] T063 [P] [US4] Test V01–V05, V24 and V25 in tests/presentation/settings.cpp. Race Settings against fast startup, cancel a picker, reject stale replies and verify only the original game data path is editable in installed mode.
- [X] T064 [P] [US4] Simulate interruption, full storage, conflicting destination, repeated recovery and separate volumes for portable-to-installed migration in tests/integration/migration.cpp. Preserve source, archives and package ownership.
- [X] T065 [P] [US4] Test V26–V28 in tests/integration/portable_export.cpp using a synthetic standalone payload, three packages and private decoys. Reject nested, nonempty or changed destinations. Assert no runnable partial output and no source mutation.

### Implementation for User Story 4

- [X] T066 [US4] Register T062–T065 in tests/CMakeLists.txt. Implement discovery and selection in src/core/storage.hpp and src/adapters/discovery.cpp using saved choices, host records, portable locations and working directory candidates. Never silently replace a missing saved path.
- [X] T067 [US4] Persist validated settings atomically in src/adapters/preferences.cpp. Support compatible builds, typed launch options and portable-only relative destinations. Honor explicit overrides across restart, rescan, update and relocation.
- [X] T068 [US4] Gate launch in src/core/session.cpp and src/runtime/workflow.cpp before settings dispatch. Implement draft, reset, save, cancel and selection commands, invalidate stale completions and revalidate on return.
- [X] T069 [US4] Add native pickers, Ctrl+, and Command+, focus restoration, startup controls and V01–V05/V24/V25 rendering in src/desktop/settings.cpp, src/desktop/window.cpp and src/presentation/presenter.cpp. Replace S01 and preserve automatic startup for a single valid candidate.
- [X] T070 [US4] Implement V06–V08 in src/adapters/migration.cpp and src/runtime/workflow.cpp. Confirm space and boundaries, copy and verify settings, runtime and archives per volume, retaining only the external data reference, publish the mode selection last and recover without changing user files or package ownership.
- [X] T071 [US4] Define versioned package manifests and a verified copy primitive in src/adapters/transfer.cpp per specs/001-update-and-launch/contracts/transfer.md. Recheck destination identity, exclude secrets, reject collisions and retain completed verified copies. Share this primitive with archive-only export.
- [X] T072 [US4] Ensure exported payloads embed portable mode and launcher update ownership. Generate a trusted standalone payload manifest and host deployment rules in cmake/Desktop.cmake and cmake/Portable.cmake. Include Windows plugins and DLLs, preserve signed Mac bundles and use relocatable Linux private libraries. Fail packaging for missing payloads or development-only paths, including absolute Nix store dependencies.
- [X] T073 [US4] Implement independent portable export in src/adapters/portable_export.cpp. Verify the trusted launcher payload, managed runtime and every retained archive. Exclude player data, unrelated files, preferences, credentials, protected references and absolute paths. Publish a fresh portable tree only after verification, leaving installed mode unchanged.
- [X] T074 [US4] Connect V06–V08 and V26–V28 through src/runtime/workflow.cpp, src/presentation/presenter.cpp and src/desktop/settings.cpp. Separate confirmed migration from independent export. Support cancellation, safe retry and a new export destination without early activation.
- [X] T075 [US4] Run T062–T065 and record per-account defaults, overrides, relocation, mode selection, interruption and exported content boundaries in specs/001-update-and-launch/evidence/storage.md. Use a disposable destination and verify the source after export.

## Phase 7: User Story 5 - Share releases and install offline (P1)

**Goal** — Share official archives and install offline with independently verified evidence.

**Independent test** — Use two isolated users and three packages across two versions and architectures. Reject a substituted pair, import with trusted proof twice, install the newest compatible copy offline and wait for explicit play.

### Tests for User Story 5

- [X] T076 [P] [US5] Cover newest compatible stable local selection, numeric ordering, foreign architectures, no eligible package, exact repair and no implicit offline version switch in tests/core/offline_install.cpp.
- [X] T077 [P] [US5] Exercise archive-only sharing between modes and hosts in tests/integration/package_transfer.cpp. Include matching altered sums and bytes, conflicting IDs, duplicates, cancellation, locked evidence, untrusted manifests, false stable tags and a second import. Interrupt and retry genuine replacement of a damaged local archive. Preserve damaged bytes and reject conflicting substitutions.
- [X] T078 [P] [US5] Test V09–V19, including explicit play and Return behavior after offline installation, in tests/presentation/library.cpp with per-host labels, package selection, independent digest entry, no prefilled trust, progress, blocked installation and explicit offline play.

### Implementation for User Story 5

- [X] T079 [US5] Register T076–T078 in tests/CMakeLists.txt. Implement library selection policy in src/core/release.cpp and src/core/transfer.hpp. Restrict offline first install to the newest eligible locally verified stable package. Preserve existing versions and archives for other hosts.
- [X] T080 [US5] Implement V13–V15 verification in src/adapters/library.cpp and src/adapters/github.cpp. Derive official lookup URLs from validated identity. Use V13 to confirm stable tag, host, CPU and exact filename against separately obtained official evidence. Treat transferred IDs as descriptive. Require one exact sums row, rehashed bytes and a separately obtained 64-hex-digit digest or independent official lookup. Never accept copied trust flags.
- [X] T081 [US5] Use the T021 store from src/adapters/library.cpp after independent import or relocation verification. Allow session-only revalidation when secure storage is unavailable. Reestablish proof after import or relocation to a new host before executing transferred content.
- [X] T082 [US5] Implement archive-only transfer in src/adapters/transfer.cpp. Export just selected packages and release evidence. Validate each incoming item independently, rehash collisions, journal preservation and verified replacement of damaged originals, reject substitutions, skip verified duplicates, preserve inputs and report added, rejected and skipped counts.
- [X] T083 [US5] Wire import, offline first installation, explicit repair and cancellation in src/core/session.cpp and src/runtime/workflow.cpp. Use V16 for no package, V18 during local installation and V19 before explicit play. Keep V22 blocked until verified repair succeeds.
- [X] T084 [US5] Implement V09–V16 and V18–V19 in src/desktop/library.cpp and src/presentation/presenter.cpp. Connect Manage from both settings modes and Import from offline and repair screens. Keep selection, trust and launch decisions outside widgets.
- [X] T085 [US5] Run T076–T078 and repeat the independent export from T073–T074 with the source unavailable on a second supported host. Record offline proof, zero downloads, retained versions and explicit play in specs/001-update-and-launch/evidence/transfer.md.

## Phase 8: Polish and cross-platform acceptance

- [ ] T086 [P] Replay all active UI 01–05 variants at 100% and 150% in tests/presentation/replay.cpp. Capture the active baseline and all 48 UI 05 views at both scales. Record native focus, contrast, keyboard order, long paths, close behavior and deviations in specs/001-update-and-launch/evidence/ui.md. Reapprove changed designs before acceptance.
- [X] T087 [P] Update .github/workflows/validate.yml for core-only and desktop targets, all three CTest labels, mode and owner checks for all three distribution artifacts, deployment checks, and screenshot artifacts. Fail on missing tests, embedded release catalogs and non-relocatable payloads.
- [X] T088 [P] Revise README.md and docs/release-compatibility.md for both defaults, edition references, archive retention, mod boundaries, independent trust, offline recovery, host prerequisites and export exclusions. Remove per-tag catalog instructions.
- [ ] T089 Run specs/001-update-and-launch/quickstart.md on Windows, Linux GNOME and macOS with real disposable sources. Verify clean-host portable startup without development paths, source unavailable, two installed accounts, package ownership and independent offline verification. Compare file reads to direct launches and record differences in specs/001-update-and-launch/evidence/acceptance.md.
- [ ] T090 Consolidate SC-001–016 in specs/001-update-and-launch/evidence/acceptance.md with host, CPU, scale, versions, timings, file preservation, UI comparisons, CI outcomes and unresolved failures. Link evidence in the PR to develop and distinguish the earlier implementation from this revision.

### Deferred player walkthrough

- [ ] T091 Once five players are available, follow specs/001-update-and-launch/evidence/warnings.md and collect unaided responses using specs/001-update-and-launch/evidence/player.txt. Record the SC-003 result in specs/001-update-and-launch/evidence/acceptance.md. Require four of five to identify uncertainty and safe choices.

T091 carries forward the original T063. It is deferred independently of the
automated warning checks until five players are available.

## Dependencies & Execution Order

```text
T001 → T002–T004 → T005 → T006–T010 → T011–T024
                                      ↓
                 US1 T025–T037 → US2 T038–T051 → US3 T052–T061
                                                       ↓
                              US5 T076–T085 ← US4 T062–T075
                                     ↓
                       T086–T088 → T089 → T090
                                           ↓
                                  T091 when players exist
```

All stories are P1. The graph orders integration and checkpoints. Within a
phase, start the parallel group together and finish it before unmarked work.
Use test doubles for later integrations. US1 runs with a seeded storage profile,
US2 uses online fixtures, US3 uses a preverified library, US4 uses synthetic
payloads and US5 verifies the complete receiving side. US3 tests may be authored
during US2 after US1 passes. US4 and US5 test groups can use foundation fixtures
after T024. Serialize shared core, runner, CMake and presenter edits.

### Requirement coverage

| Requirements | Main tasks | Outcomes |
| --- | --- | --- |
| FR-001–004, FR-016 | T006–T024, T025–T037, T089 | SC-001, SC-007 |
| FR-005–006, FR-011, FR-013–014, FR-018 | T038–T051, T079–T085 | SC-002, SC-006, SC-008, SC-012 |
| FR-008–009, FR-012, FR-017, FR-024 | T008–T009, T022–T023, T028–T033, T040–T048, T089 | SC-004–005, SC-007, SC-009, SC-015 |
| FR-007, FR-015, FR-023, FR-025 | T010, T021, T052–T061, T080–T083, T091 | SC-003, SC-006, SC-013–014 |
| FR-010, FR-019–021, FR-026 | T019–T020, T062–T075, T085–T090 | SC-010–011, SC-016 |
| FR-022 | T071, T076–T085 | SC-012–013 |

## Parallel examples by user story

- **US1** — T025–T028 cover transitions, inspection, child launch and direct source checks.
- **US2** — T038–T042 cover version rules, transport, limits, progress and retention.
- **US3** — T052–T055 cover offline policy, time, keyboard behavior and repair.
- **US4** — T062–T065 cover preferences, dialogs, migration and export publication.
- **US5** — T076–T078 cover local selection, transfer boundaries and archive UI.

## Implementation strategy

1. **MVP** — Deliver T001–T037 as a repeat-launch and repair demonstration using
   a seeded managed copy. Treat automatic first installation as the next increment.
2. **Incremental delivery** — Add US2, US3, US4 and US5 in that order. Repeat
   earlier checkpoints after each integration. All five are required for acceptance.
3. **Team integration** — Assign one integration owner for shared targets and
   run T086–T088 together before native verification. Keep application logic
   out of desktop views. Record real host evidence and disclose missing results.
