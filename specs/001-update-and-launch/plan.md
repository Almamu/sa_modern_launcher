# Implementation Plan: Update and launch sa_modern in the current folder

**Branch**: `feature/001-update-and-launch` | **Date**: 2026-12-31 | **Spec**: [spec.md](spec.md)

**Input** — [Approved update-and-launch specification](spec.md) and the requirement to
share as much logic as possible across user interfaces and operating systems.

## Summary

Build one headless workflow for checking, updating, recovering and starting the game.
The desktop app translates its decisions into the 22 UI states. Platform
differences stay at the edges. Running the same workflow with fake services and no
window must yield the same decisions as the desktop app.

## Technical Context

| Area | Decision |
| --- | --- |
| Language and build | C++20, CMake 3.24+, separate library targets in one project |
| Primary dependencies | Standard library in core, Qt 6.5+ Core and Network for services, Widgets for desktop, libarchive for ZIP and tar.xz |
| Storage | Read-only bundled fingerprints, root-local receipt, staging, backup and recovery journal. No database or global game settings |
| Testing | CTest for headless and integration scenarios, Qt Test for presentation and input, native screenshot review |
| Targets | Windows, Linux GNOME and macOS with compatible game assets. See [platform matrix](contracts/release.md) |
| Project type | Desktop launcher with a reusable in-process library |
| Performance | Visible progress within one second of transfer, failed-check warning within 30 seconds, bounded streaming buffers, zero game downloads for intact current copies |
| Constraints | Existing co-located game, startup working folder only, official stable releases, no downgrade, no automatic fallback after update failure |
| Scale | One session per game root, one update at a time, one successful handoff, 22 states across three platforms |

## Constitution Check

[Constitution v3.0.0](../../.specify/memory/constitution.md). Entry passed before research
for UI 01. The additional UI 02 views are approved on all three platforms.
Runtime evidence remains due.

| Principles | Entry evidence | Post-design verification |
| --- | --- | --- |
| I, VI | Approved existing-folder scope on three desktops | Validate folder and prerequisites before mutation, use host launch conventions and UI policies. No first-install or settings changes. |
| II | Stable game releases only for this feature | Check exact assets and digests, test no downgrade, missing asset and repeat run. |
| III–V | Protect user files and keep failed updates recoverable | Test confinement, child environment, inventory differences, crash recovery and blocked launches. |
| VII–IX | No source build, launcher self-update or package integration in this slice | Preserve those separate obligations. No implicit package, branch or mirror fallback. |
| X | Almamu approved UI 01 and UI 02 on all three platforms on 2026-12-31 | Use the [approved guides](spec.md#maintainer-decision). Compare running screenshots and keyboard behavior before acceptance. Reapprove changes before continuing. |
| Governance | Feature branch based on local develop | Submit work by PR to develop. Tagging and publication remain separate. |

## Project Structure

### Documentation (this feature)

- [Research and decisions](research.md)
- [Data model, transitions and recovery](data-model.md)
- [Session and UI contract](contracts/session.md)
- [Release, filesystem and process contract](contracts/release.md)
- [Validation quickstart](quickstart.md)
- [Approved visual guide](ui/review.html) and [quality checklist](checklists/requirements.md)

### Source Code (repository root)

```text
CMakeLists.txt
src/
  core/           Session transitions, version and asset policy, file decisions, effect types
  runtime/        Serialized runner, deadlines, cancellation and adapter wiring interfaces
  adapters/       GitHub transport, inventories, archive reader, transaction store, process start
    platform/     Host file guarantees, executable inspection and child descriptors
  presentation/   Shared snapshot-to-view mapping, messages, action roles and platform policy
  desktop/        Qt window, controls and keyboard bindings
  app/            Composition root, startup directory capture and application lifetime
  core/catalog/   Edition and file records, compatible asset groups
  core/validation/ Base edition and independent runtime validation
  core/installation/ Pure per-file decisions shared with future installation
tools/catalog/    Offline edition and release fingerprint generation
resources/catalog/ Reviewed metadata only, no game content
tests/
  core/           Deterministic transition and policy tests
  integration/    Archive fixtures, simulated failures, recovery and child handoff
  presentation/   UI state replay, input and screenshot scenarios
```

**Structure decision** — Core owns rules and emits effect requests. Runtime drives core
and adapters. Presentation depends only on the public snapshot and command types.
Desktop depends on presentation. Only app connects the desktop to a live runner.
Enforce this with private target dependencies and a core-only build without Qt.
Keep platform differences as small policies or adapter functions within shared targets.

### Execution and reuse

1. Capture the working folder once. Run the session on a serialized worker queue.
   Isolate blocking disk work from network timers and UI delivery. Tag asynchronous
   completions so old attempts cannot change a new session.
2. Share inventory comparison, integrity decisions, progress calculation, retry and
   recovery rules across every host. The same verified archive reader supplies
   catalog generation and runtime staging. Keep transport and path handling outside
   the pure decision code.
3. Deliver immutable snapshots to the UI thread. One presenter maps data to words,
   actions and focus. One window renders the result. Only the core permits actions.
   Use this same boundary for UI previews and headless tests.
4. Verify the [acceptance scenarios](quickstart.md) in layers. FR-001–004 and FR-007
   cover inspection and selection, FR-005–006 and FR-008–009 cover safe delivery and
   launch, and FR-010 spans host adapters and UI. FR-011–012 require [archive and edition validation](contracts/catalog.md).
   Report SC-001–005 separately.

Use the [launcher test matrix and archive limits](contracts/release.md) as proposed
baselines. The shared core owns file classification. Platform adapters supply file
observations and execute authorized writes. Presentation receives decisions only.

The design ends at Phase 1. No implementation tasks or application code are included.
