# Feature Specification: Update and launch sa_modern in the current folder

**Feature Branch**: `feature/001-update-and-launch`

**Created**: 2026-12-31

**Status**: Ready for implementation · UI 01 and UI 02 approved

**Input**: "Let's get the critical path setup on each system. For now the launcher just checks the version, shows a download progress bar (if needed), warns if version cannot be checked, and launches the game once the update is completed. All of that should happen on the current folder for now."

## User Scenarios & Testing *(mandatory)*

Run each scenario on Windows, Linux, and macOS. Record the platform, starting folder
contents, expected outcome, and observed result.

### User Story 1 - Play an up-to-date game (Priority: P1)

As a player, I want to start the launcher and go straight into the game when my copy
is already current.

**Why this priority** — This is the routine path for returning players.

**Independent Test** — Start with a current, playable installation in the working folder
and a different installation beside it. Confirm which copy starts and which files change.

**Acceptance Scenarios**

1. **Given** a current installation, **when** the check succeeds, **then** the game starts
   once without a download, progress bar, or additional click.
2. **Given** the launcher resides elsewhere, **when** it starts in a valid working folder,
   **then** it checks and runs only that folder's game with that folder as its working directory.

---

### User Story 2 - See the update and play automatically (Priority: P1)

As a player with an older copy, I want to see download progress and have the updated
game start as soon as it is ready.

**Why this priority** — Players need to know why they are waiting and must never start
a partially updated game.

**Independent Test** — Start with an older supported copy and a compatible release.
Observe a slow download, then start the launcher again after the game exits.

**Acceptance Scenarios**

1. **Given** an older copy, **when** a compatible update downloads, **then** a progress
   bar advances with the transfer. When the total is unknown, the bar indicates activity
   without displaying a percentage.
2. **Given** the download finishes, **when** installation and verification succeed,
   **then** the updated game starts once without a Play prompt. A second run with the
   same release available skips the download.
3. **Given** a required update, **when** the transfer breaks or verification fails,
   **then** the player sees the failed step and recovery instructions, no game starts,
   and restarting the launcher allows a safe retry.

---

### User Story 3 - Decide whether to play after a failed check (Priority: P1)

As a player, I want to know when the launcher cannot determine whether I am up to date
so I can decide whether to play my existing copy.

**Why this priority** — A failed check leaves the player uncertain about the installed version.

**Independent Test** — Disconnect the network and start once with a playable copy and
once with a missing executable.

**Acceptance Scenarios**

1. **Given** a playable copy, **when** the online check fails or the local version is
   unreadable, **then** a warning explains what could not be checked. The player can
   retry, exit, or explicitly launch the existing copy without downloading anything.
2. **Given** an incomplete copy, **when** the check fails, **then** the warning explains
   why launch is unavailable and offers retry or exit.
3. **Given** connectivity returns, **when** the player retries, **then** a fresh check
   leads to the current or update path without starting a second game.

### Edge Cases

- A missing base game, an empty folder, or an installation missing required files
  blocks launch. Identify the folder and explain what must be restored.
- A locally newer version must never be downgraded. If playable, launch it unchanged.
- If an update is required but no compatible asset exists, stop and explain which
  platform lacks an asset. Do not fetch a different platform's build.
- If permissions, insufficient space, a conflicting user file, or a destination outside
  the working folder prevents a safe update, stop before replacing affected files.
- If the game cannot start, explain the launch failure and suggest a corrective action.
  A subsequent attempt must reuse a verified update.

### Edition and update decisions

The initial base edition is PC 1.0 US. Optional PAL PS2 SLES-52541 v1.03 assets
can supplement that installation. A PS2 disc alone cannot supply the PC runtime.
Compare local files with the [edition catalog](contracts/catalog.md). A recognized
PS2 map group must be complete. Preserve compatible independent replacements.

Apply the first matching rule. Retry starts again at the top. A fresh check starts
its 30-second budget only after exclusive access and any required recovery.

| Condition | Result |
| --- | --- |
| Folder busy or recovery unsafe | S21b for contention, S21 for locked files, S21c for unverified recovery. Preserve evidence and block launch. |
| Interrupted work with a safe recovery path | S20. Recover before checking. |
| Local inspection unfinished at the deadline | S09b. Explain the timeout and offer retry or exit. |
| Remote check failed and local play is unsafe | S09. Explain both problems. |
| Missing or incompatible required data, including an incomplete PS2 map | S10. Identify the affected paths and required edition. |
| Known launch conflict | S22. Explain how to remove the blocker. |
| Playable, remote version unavailable, including both versions unknown | S07. Explicit local play only. |
| Playable, only local version unknown | S08. Explicit local play only. |
| Current or newer playable copy | S06. Skip asset selection and download. |
| Older copy with no compatible player archive | S11. Stop without fallback. |
| Older copy with compatible archive | S02 or S03, then S04–S06 after successful verification. |

When an update fails, never fall back automatically. If files are untouched or
restoration is verified, show the original failure and allow retry. If restoration
cannot be verified, S21c takes precedence. A failed transfer cannot authorize a write
to live game files.

### UI review and acceptance criteria

Open the [visual guide with UI 02 variants](ui/review.html) locally in a browser to compare all 22
states across Windows 11, Linux (GNOME), and macOS. The static examples use illustrative
paths, versions and sizes. The navigation above the mockups belongs to the guide only.

![Download, playable warning and blocked warning on all three platforms](ui/preview.png)

Each row must pass on all three platforms. S01–S06 and S20 advance automatically.
All other states wait for a choice. Retry starts a fresh check after any necessary
recovery. Exit or Quit closes without starting the game. Only S07 and S08 offer
Play installed, which starts the verified local copy once without updating.

| State | Required visible result and behavior |
| --- | --- |
| S01 | Show the version check with activity, no transfer bar. Go directly to S06 for a playable current or newer copy. |
| S02 | Show installed and target versions, transferred and total size, and a matching percentage and bar. |
| S03 | Show received size and a moving segment without a percentage or invented total. |
| S04 | Remove the transfer bar when installation begins. Identify the target version. |
| S05 | Show verification separately. Wait for success before S06. |
| S06 | Identify the working folder, start once, and dismiss the launcher on successful handoff. |
| S07 | Explain that the remote check failed and the playable copy may be outdated. |
| S08 | Identify the unreadable local version and explain the same uncertainty. |
| S09 | Explain both the failed check and what prevents play. Name missing files and location, or explain an unfinished check without claiming files are missing. |
| S10 | Identify the invalid folder and explain how to supply a supported installation. |
| S11 | Name the platform missing a compatible download. Allow retry without switching sources. |
| S12 | Identify the interrupted transfer and suggest checking connectivity. |
| S13 | Explain failed verification and offer a fresh download after the prior copy is safe. |
| S14 | Identify the unwritable folder and the permission to check. |
| S15 | Show the space shortfall and affected location. |
| S16 | Name the protected file and explain how to resolve the conflict without losing changes. |
| S17 | Warn that the update would escape the folder. Reject the unsafe destination on every retry. |
| S18 | Explain the failed installation and how to retry once the prior copy is safe. |
| S19 | Identify the launch failure and the corrective action. Reuse an intact, verified update. |
| S20 | Show recovery before checking again after an interrupted installation. Never launch during recovery. |
| S21 | Distinguish files in use, another launcher and uncertain restoration. Retry access or recovery before checking. |
| S22 | Identify the blocking conflict and how to disable it before retrying. |

Apply these platform criteria to every row. Omit Play installed wherever it is unavailable.

| Platform | Window and actions in reading order | Keyboard acceptance |
| --- | --- | --- |
| Windows 11 | Left title, right close control. Retry, Play installed, Exit. | Enter activates the focused button. Alt+F4 closes. |
| Linux (GNOME) | Centered header, right circular close control. Quit, Play installed, Retry. | Enter activates the focused button. Alt+F4 closes. |
| macOS | Left window controls, centered title. Quit, Play installed, Retry. | Return defaults to Retry. Command+Q quits. |

Retry has visible initial focus. Keyboard users must be able to reach and activate every
available action. Closing during work must prevent automatic launch and preserve a safe
recovery path. At standard and enlarged display scales, messages and paths must wrap
without obscuring actions. Status text must convey meaning independently of color.

S09b must distinguish a timeout from missing files. S21b must direct the player
to wait for the other launcher. S21c must identify the retained recovery folder
and advise checking the backup. Each offers only Retry and Exit or Quit.

### Maintainer decision

Almamu approved all 66 original UI 01 views and all nine [UI 02 variants](ui/review.html#S09b)
on 2026-12-31 under [Principle X](../../.specify/memory/constitution.md).

![UI 02 inspection timeout, busy folder and recovery variants](ui/revision-02.png)

| Platform | Coverage | Decision | Reviewer | Approval date | Approved revision |
| --- | --- | --- | --- | --- | --- |
| Windows 11 | S01–S22 | Approved | Almamu | 2026-12-31 | UI 01 |
| Linux (GNOME) | S01–S22 | Approved | Almamu | 2026-12-31 | UI 01 |
| macOS | S01–S22 | Approved | Almamu | 2026-12-31 | UI 01 |
| Windows 11 | S09b, S21b, S21c | Approved | Almamu | 2026-12-31 | UI 02 |
| Linux (GNOME) | S09b, S21b, S21c | Approved | Almamu | 2026-12-31 | UI 02 |
| macOS | S09b, S21b, S21c | Approved | Almamu | 2026-12-31 | UI 02 |

Before accepting the implemented UI, reviewers must compare screenshots from each
platform with the approved guides and record results in the pull request. Resolve
failed checks and obtain approval for design changes before acceptance.

On 2026-12-31 Almamu approved the appearance of the implemented UI at
`a20947b`. The [visual comparison](evidence/ui.md#client-area-comparison-on-2026-12-31)
records the S09 and S10 wording differences and limits of screenshot review.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** — On Windows, Linux, and macOS the launcher MUST use the startup working
  directory for game detection, downloads, temporary update files, installation, and
  launch. It MUST NOT search other folders for installations or write through paths
  that escape this directory.
- **FR-002** — On each start the launcher MUST check local playability independently
  of version information. It MUST verify the supported base game, required game files,
  compatible executable, launch permissions, and known blocking conflicts before launch.
- **FR-003** — The launcher MUST show that it is checking for updates and compare the
  installed game version with the latest stable official sa_modern GitHub Release.
  It MUST use only that release's compatible game asset for updates.
- **FR-004** — For a playable current or newer copy, the launcher MUST skip the game
  download and start the local game automatically. It MUST never downgrade the game.
- **FR-005** — For a confirmed older supported copy, the launcher MUST automatically
  download the compatible update. It MUST display a progress bar only during transfer,
  using the fraction received when known and an activity indicator otherwise.
- **FR-006** — The launcher MUST distinguish installation from download completion,
  verify the installed result against the selected release, and start the updated game
  exactly once only after verification succeeds.
- **FR-007** — If either version cannot be determined during S01, the launcher MUST warn the player
  within 30 seconds of starting the check, explain the uncertainty, and offer retry or
  exit. It MUST offer local play only after independent playability checks pass and
  require explicit selection before launching. It MUST NOT assume a version or update.
- **FR-008** — During updates the launcher MUST preserve saves, settings, unrelated mods,
  and locally modified files. It MUST stop on an unresolved conflict, restore the
  previous working copy when safe, and retain backups and block launch if recovery
  cannot be verified. A retry MUST resolve recovery before proceeding.
- **FR-009** — On invalid folders, known update failures, or launch failures, the
  launcher MUST identify the failed step and a corrective action. It MUST NOT start
  an incomplete game or automatically fall back to an older copy after a failed update.
- **FR-010** — Status messages, warnings, and controls MUST follow the host platform's
  keyboard and dialog conventions. Changes to the game's launch environment MUST remain
  scoped to the game and its children.

- **FR-011** — The launcher MUST verify the downloaded player archive against the
  exact filename in the selected release's SHA256SUMS before extracting it. Missing,
  ambiguous or mismatched checksums MUST stop installation with S13.
- **FR-012** — The launcher MUST validate required game files against edition-specific
  sizes and checksums, preserve compatible optional PS2 files, and block incompatible
  combinations. Only proven managed files may be replaced. A local receipt alone
  MUST NOT grant permission to overwrite files.

### Key Entities

- **Edition profile** — Known source and destination files, their expected contents, compatible groups and permitted copy rules.
- **Local game** — The working folder's installation, its version if known, and whether
  its required files and settings permit launch.
- **Game release** — The official stable version and the compatible download for the host.
- **Update** — The transition between installed and target versions, including transfer
  progress, installation outcome, and readiness to launch.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001** — On all three platforms, both successful paths start exactly one game
  with zero additional clicks. A repeat run downloads zero game files for the same version.
- **SC-002** — For a controlled 10-second download on each platform, players see progress
  within one second of transfer starting and see it advance before completion. No game
  starts during download or installation.
- **SC-003** — Every simulated failed check produces a warning within 30 seconds.
  Player comprehension is deferred until five players are available. At that point,
  at least four of five must explain whether their version was verified and identify
  their available choices without assistance. Track this separately from the
  timing requirement for the initial implementation.
- **SC-004** — Across all failure scenarios, zero incomplete copies launch, zero
  protected files change, and zero launcher update files appear outside the working folder.
  After recovery, a successful retry starts the intended game once.

- **SC-005** — Across the PC-only, complete PS2 overlay, independent PS2 replacements,
  mixed map, altered required file and invalid checksum fixtures, all supported sets
  must pass and every incompatible set or bad archive must be rejected before mutation.

## Assumptions

- “Current folder” means the working directory when the launcher starts. The player
  supplies an existing supported base game and sa_modern installation. First installation,
  folder selection, and discovery elsewhere are separate features.
- The version check concerns sa_modern. This slice covers published game binaries.
  Launcher self-updates, package distribution, and local source builds remain separate
  requirements under the constitution.
- Automatic updates depend on a comparable local version, access to the official release,
  and a compatible asset. A failed check permits optional local play. A confirmed update
  that fails requires recovery before this flow launches the game.
