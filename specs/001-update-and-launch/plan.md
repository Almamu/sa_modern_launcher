# Implementation Plan: Install, update and launch sa_modern in portable and installed modes

**Branch**: `feature/001-update-and-launch` | **Date**: 2027-01-01 | **Spec**: [spec.md](spec.md)

**Input** — [Update-and-launch specification](spec.md) and the requirement to
share as much logic as possible across user interfaces and operating systems.

## Summary

Use one headless workflow for both modes. Resolve storage from distribution
identity and user choices, then discover original game data. Derive runtime
integrity from verified official packages and retain every verified download.
Use the selected game folder directly without copying or managing its assets. The game resolves overlapping files. Installed
Settings exposes only the original game data path. Export produces an independent
portable copy without changing the installed launcher.

This design supersedes the current-folder plan. Regenerate tasks before implementation.
Prior captures and native runs establish a baseline only.

## Technical Context

| Area | Decision |
| --- | --- |
| Language and build | C++20, CMake 3.24+, separate library targets in one project |
| Primary dependencies | Standard library in core, Qt 6.5+ Core and Network for services, Widgets for desktop, libarchive for ZIP and tar.xz |
| Storage | Relative portable roots or host-standard per-user directories. Durable archive collection, transaction journal, protected host evidence and versioned preferences |
| Testing | CTest for headless and integration scenarios, Qt Test for presentation and input, native screenshot review |
| Targets | Windows, Linux GNOME and macOS with compatible game assets. See [platform matrix](contracts/release.md) |
| Project type | Desktop launcher with a reusable in-process library |
| Performance | Progress within one second, lookup uncertainty by 30 seconds, transfer stall at 30 idle seconds. No fixed local deadline. Stream large files. |
| Constraints | Official stable releases only, independently trusted imports, no downgrade, no automatic fallback or package eviction |
| Scale | One writer per affected root, one handoff per attempt. Retain multiple releases and architectures subject to available disk space. |

## Constitution Check

[Constitution v5.0.0](../../.specify/memory/constitution.md) governs this design.
Entry review uses the [recorded UI 01–05 decisions](spec.md#maintainer-decision).
Almamu approved UI 05 on 2027-01-01. The plan uses direct game-folder access and runtime-only repair. Native validation remains due before acceptance.

| Principles | Design and acceptance gate |
| --- | --- |
| I, VI | Zero, one and multiple candidates, editable overrides, settings persistence, native controls and user isolation. Verify every host with SC-010–011. |
| II, III | Stable GitHub release assets, exact sums, separate data, protected edits and no downgrade. Verify SC-001–002 and SC-004–008. |
| IV, V | Check actual handoff paths and child environment, fail safely, recover interrupted work and gate explicit play. Verify SC-003–004, SC-007, SC-009 and SC-013–015. |
| VII–IX | Source builds, launcher updates and package publishing remain separate. Preserve package-manager ownership. No fallback to other sources. |
| X | UI 05 supersedes affected UI 03–04 views and retires S04b. Compare all applicable running states at both scales before acceptance. Return design changes for approval. |
| XI | Portable relocation, installed defaults, offline trust, permanent retention, migration and independent export. Verify SC-010–013 and SC-016. |
| Governance | Keep work on the feature branch with PR to develop. Record native evidence before merge. |

## Project Structure

### Documentation (this feature)

- [Research and decisions](research.md)
- [Data model, transitions and recovery](data-model.md)
- [Edition checks and direct handoff](contracts/catalog.md)
- [Storage and migration](contracts/storage.md)
- [Library and portable export](contracts/transfer.md)
- [Session and UI contract](contracts/session.md)
- [Release, filesystem and process contract](contracts/release.md)
- [Validation quickstart](quickstart.md)
- [Storage guide](ui/storage.html), [earlier guides](ui/review.html) and [quality checklist](checklists/requirements.md)

### Source Code (repository root)

```text
CMakeLists.txt
src/
  core/           Session transitions, version and asset policy, file decisions, effect types
  runtime/        Serialized runner, deadlines, cancellation and adapter wiring interfaces
  adapters/       GitHub transport, inventories, archive reader, transaction store, process start
    platform/     Host file guarantees, executable inspection and child descriptors
  presentation/   Shared snapshot-to-view mapping, messages, action roles and platform policy
  desktop/        Qt windows, native pickers, controls and keyboard bindings
  app/            Composition root, distribution and host discovery and application lifetime
  core/catalog/   Edition and file records, compatible asset groups
  core/validation/ Base edition and independent runtime validation
  core/installation/ Pure per-file decisions for runtime installation and repair
tools/catalog/    Offline base edition metadata only
resources/catalog/ PC and PS2 references only, no release inventories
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

1. **Initialize (FR-001, FR-019–021)** — Replace the working-directory-only
   entry in `src/app/main.cpp` with injected distribution identity and host paths.
   Keep selection, reset, permissions and migration decisions in core. Platform
   adapters resolve paths, secure records and native process descriptors.
2. **Inspect (FR-002–004, FR-012–014, FR-024)** — Separate source, runtime and
   library observations in `src/adapters/inspect.cpp`. Remove bundled release
   profiles, generation mode and test dependencies from `resources/catalog/releases/`,
   `tools/catalog/main.cpp`, `cmake/Desktop.cmake` and `tests/CMakeLists.txt`.
   Keep edition references. Stream archive validation without extracting on repeat.
3. **Coordinate (FR-005–007, FR-018, FR-025)** — Replace the single check deadline
   and boolean work request with typed effects. Run local I/O apart from the
   monotonic lookup and transfer timers. Serialize decisions, reject stale results
   and gate launch on settings, uncertainty, cancellation and fresh validation.
4. **Persist (FR-008–009, FR-011, FR-015, FR-017)** — Commit verified library
   entries separately from runtime activation. Use the existing journaling and
   safe file adapters for staged runtime files, rollback and identity rechecks. Preserve
   both old packages and the user's edits. Reuse validators on retry and repair.
5. **Present and start (FR-010, FR-016)** — Send immutable snapshots through
   the shared presenter. Desktop hosts dialogs and input only. Verify child paths
   against direct launches and document upstream file selection without merging.
6. **Transfer (FR-022–023, FR-026)** — Separate archive selection from full
   portable export. Implement host-bound evidence checks in platform adapters.
   Package relocatable payloads in the desktop install rules. Validate each on a
   clean supported host with the source unavailable before accepting export.

## Verification and handoff

Phase 0 decisions are in [research.md](research.md). Phase 1 ends with the model,
five contracts and [validation guide](quickstart.md) for SC-001–016. Keep the
five-player walkthrough deferred. Update README and release compatibility guidance
during implementation. No new application code or tasks are part of this phase.
