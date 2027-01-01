# Implementation Plan: Choose a game version and play

**Branch** — `feature/002-launcher-home` | **Date** — 2027-01-01 | **Spec** — [Launcher home](spec.md)

**Input** — `specs/002-launcher-home/spec.md`, approved UI revisions 01 and 02.

**Visual review complete.** Almamu approved [revision 02](spec.md#visual-review--revision-02) on 2027-01-01.

## Summary

Open a persistent launcher home after setup. Show the selected game release’s changelog, a remembered Latest stable or exact version choice, and Play. Split the current automatic workflow into a read-only refresh and an explicitly authorized attempt. Reuse the same selection and verification logic across desktop platforms. The UI displays decisions and sends user actions. No mod management, modpack support, alternate game sources or new updater controls are included.

## Technical Context

| Area | Decision |
| --- | --- |
| Language and build | Existing C++20 and CMake 3.24+ targets. Keep the core build independent of Qt. |
| Dependencies | Existing Qt 6.5+ Core, Network, Widgets and Test, libarchive, native filesystem and trust adapters. No browser or new runtime service. |
| Storage | Current preferences, cache, evidence store, archives and one managed runtime. Optional exact tag with backward-compatible reads. No game asset copies. |
| Testing | CTest core and integration fixtures, Qt replay, recorded child launches and native walkthroughs. |
| Target | Windows x86/x64, macOS and Linux including GNOME. Preserve compatible game builds and portable, installed and package-managed storage. |
| Project type | Cross-platform desktop launcher with shared policy, runtime, adapters, presentation and native widgets. |
| Performance | With 100 archives, interactive home within two seconds, selection within 200 ms, cached notes within one second, zero stale results over 20 rapid selections, no archive transfers for intact verified targets. Preserve the existing lookup deadline. |
| Constraints | Official game releases only, frozen target per attempt, no silent switch, no launch while browsing, no untrusted rendering or unverified execution. |
| Scale | One active home, one attempt, paginated releases, potentially many retained archives. 34 approved states across three platforms at two scales. |

## Constitution Check

The pre-research review used [constitution 5.0.0](../../.specify/memory/constitution.md) and the [approval record](spec.md#visual-review--revision-01). All applicable gates passed for revision 01. Revision 02 also passed visual review. The right column records the Phase 1 recheck and required implementation evidence.

| Principle | Entry review | Post-design review |
| --- | --- | --- |
| I Guided installation | Keep editable detection and setup | Pass. Setup and settings return to home and preserve user choices. |
| II Repeatable updates | Official releases, stable by default | Pass. Numeric ordering, exact evidence, reuse and explicit switching. Existing source selection boundaries remain intact. |
| III Player data | Use selected data in place | Pass. Source identity checked before launch. File protection and hash comparisons cover modifications and switches. |
| IV Clean launch | Preserve host-specific game invocation | Pass. Verify child path, working directory, arguments and environment per target. |
| V Recovery | Retain working files and actionable errors | Pass. Journal, safe cancellation, space and retry cases covered by switch tests. |
| VI Native platforms | Shared behavior, platform-specific controls | Pass. Windows, macOS and GNOME each have review and keyboard criteria. |
| VII Linux source builds | No change to source-build scope | Unaffected. This dropdown lists release binaries only. No implicit source-mode change or new build workflow. |
| VIII Launcher updates | Separate launcher and game versions | Unaffected. No launcher update source or ownership change. |
| IX Package managers | No new distribution or repository | Unaffected. Preserve package ownership. |
| X UI review | Almamu approved revision 01 on 2027-01-01 for states 01–23 on all three platforms | Almamu approved revision 02 for states 24–34 on all three platforms on 2027-01-01. Stop on any design change and obtain approval before proceeding. Native comparison remains required before acceptance. |
| XI Storage and transfer | Preserve retained verified releases and offline consent | Pass. Choice follows settings, archives remain persistent and notes are disposable. Test migration, account boundaries and moved copies. |
| Governance | Feature branch from develop | Pass. Submit a PR to develop with verification evidence. No direct stable branch work. |

Unchanged principles remain project-wide obligations. This feature does not claim delivery of unrelated source-build or updater functionality.

## Project Structure

### Documentation (this feature)

- [Specification](spec.md) and [visual review](ui/review.html)
- [Phase 0 research](research.md)
- [Phase 1 data model](data-model.md)
- [Release and trust contract](contracts/releases.md)
- [Home interaction contract](contracts/home.md)
- [Validation quickstart](quickstart.md)

### Source Code (repository root)

| Area | Responsibility |
| --- | --- |
| `src/core/` | Extend storage preferences, events and Session. Add the choice resolver and explicit attempt transitions using Release and the existing numeric version parser. |
| `src/adapters/` | Extend GitHub listing, safe metadata retrieval, notes cache, preferences and migration. Reuse library, inspection, staging, journal and platform launch adapters. |
| `src/runtime/` | Split home refresh from play preparation. Extend Request and Runner with immutable identity, cancellation, event ordering and one-shot launch handling. |
| `src/presentation/` | Extend the view model and presenter with labels, notes blocks, statuses and actions derived from core state. |
| `src/desktop/` | Render persistent home, committed version selection, accessible progress and the existing native dialogs. Retain platform policy. |
| `src/app/` | Wire setup, settings, archive management, home and shutdown. Replace automatic Start on dialog completion with refresh. |
| `resources/branding/`, `cmake/Desktop.cmake` | Package the approved banner for offline display in every distribution. Ensure the display asset renders without an undeployed image plugin. |
| `tests/core/`, `tests/integration/`, `tests/presentation/`, `tests/support/` | Exercise pure policy, adapter evidence, synthetic workflows, child capture and UI replay under existing CTest labels. |

**Structure decision.** Keep one source of truth for selection and launch permission. State passes through the presenter to the window. Only the runtime executes authorized work through adapters. Retain the current desktop executable and library boundaries.

### Phase 0 · Research outcome

[Research](research.md) resolves release pagination, incompatible latest tags, authorization, offline trust, notes safety, worker lifetime and persistence.

### Phase 1 · Integration design

1. **Home and choice (FR-001–006).** Startup, settings and import completion refresh the home. Allow only pending journal recovery to change managed files during refresh. Reset malformed version fields with a warning and preserve valid missing pins. Read lightweight inventory progressively, prioritize selected evidence and refresh cached notes asynchronously by revision. Fetch the complete compatible list off the GUI thread. If the validated installation is newer than the latest published release, display and play the installed tag with a warning. Publish a coherent selection before asynchronous notes. Keep application version and game tags separate.
2. **Play and recovery (FR-007–010).** Replace the existing Play shortcut and automatic install decision at the workflow boundary. Freeze the displayed identity on consent. Separate inspection of the existing installation from target resolution. Reuse exact verified bytes, perform protected activation when needed, then claim launch once. Only an explicit older pin can authorize a downgrade. Only explicit operation Retry may renew an unchanged launch intent. Keep previously verified revisions independently usable and require a copy choice on republication. Defer close across a transaction until safe, revoking any unclaimed launch.
3. **Concurrency and presentation (FR-005, FR-008, FR-011).** Invalidate prior generations on selection and context changes. Drain cancelled workers asynchronously before replacing dependent work. Keep progress events ordered, control state stable and notes inert. Use the [interaction contract](contracts/home.md) and FR-016 for combined status priority. Preserve the existing shell.
4. **Verification (SC-001–006).** Preserve existing safety assertions while replacing obsolete automatic-launch expectations. Execute the [quickstart](quickstart.md), including exact-version switching, interrupted preparation, offline operation, stale results and platform evidence. A failed gate blocks acceptance.

## Complexity Tracking

No constitutional exceptions or new services are required. The extra state distinguishes browse requests from authorized attempts and prevents stale work from changing a launch.
