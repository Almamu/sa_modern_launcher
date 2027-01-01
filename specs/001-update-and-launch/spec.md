# Feature Specification: Install, update and launch sa_modern in portable and installed modes

**Feature Branch**: `feature/001-update-and-launch`

**Created**: 2026-12-31

**Status**: Approved for planning · UI 05 on all three platforms. Prior approvals cover unchanged views only.

**Revised 2027-01-01** — Support a movable standalone launcher and a conventional
installed launcher. Keep every verified release package for reuse, offline repair
and sharing. Separate game files from official releases and let sa_modern resolve
overlapping paths. Compatible new releases work without a launcher update.

This revision supersedes the original current-folder restriction. Existing
platform evidence and task history cover the earlier implementation.

## Clarifications

### Session 2026-12-31

- Q: How should the launcher manage the downloaded archive between launches? → A: Keep the verified archive and its isolated extracted runtime for repeat launches, offline validation and repair.
- Q: How should the launcher combine original game files with sa_modern fixes? → A: Use the selected game folder directly. Never copy player assets.
- Q: What should happen when a supported base game has no sa_modern installation? → A: Automatically install the latest compatible stable official release into a separate runtime directory and launch once without confirmation.
- Q: How should the launcher handle an existing manual installation? → A: Leave it untouched and check for the required base assets. Allow play with modified original files, even when their checksums differ from the clean edition.
- Q: Who decides which file wins when player data and sa_modern supply the same path? → A: sa_modern decides. Launch its verified executable with the separate game data directory and leave both files intact.

### Session 2027-01-01

- Q: Which paths can players change in installed mode? → A: Only the original game data folder. The launcher uses standard per-user locations for everything it manages. Users can still choose an export destination.
- Q: Does exporting a portable copy switch the installed launcher to portable mode? → A: No. Export the launcher, managed runtime and all retained archives as an independent copy. Leave the installed version unchanged.

- Both storage modes are required. The distribution supplies the initial default.
- Keep all verified packages across versions, platforms and architectures. Only
  the user can remove them. Sharing must work without sharing personal game files.

## User Scenarios & Testing *(mandatory)*

Run each scenario on Windows, Linux, and macOS. Record the platform, starting folder
contents, expected outcome, and observed result.

### User Story 1 - Play an up-to-date game (Priority: P1)

As a player, I want to start the launcher and go straight into the game when my copy
is already current.

**Why this priority** — This is the routine path for returning players.

**Independent Test** — Start with a current, playable installation in the selected folder
and a different installation beside it. Confirm which copy starts and which files change.

**Acceptance Scenarios**

1. **Given** a current installation with intact repair evidence, **when** the check succeeds, **then** the game starts
   once without a download, progress bar, or additional click.
2. **Given** a saved installation, **when** the working directory changes,
   **then** it runs only that installation's isolated runtime and directs it to the
   selected game folder using the platform's supported launch options.
3. **Given** a verified retained archive and a missing managed runtime file, **when**
   the launcher can restore the file safely, **then** it repairs and verifies the
   runtime without downloading the archive. Offline play still requires explicit consent.

---

### User Story 2 - Install or update and play automatically (Priority: P1)

As a player with a supported base game, I want to see download progress and have
sa_modern start automatically after first installation or an update.

**Why this priority** — Players need to know why they are waiting and must never start
a partially updated game.

**Independent Test** — Test a supported base game alone, then an older supported
copy, each with a compatible release.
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
4. **Given** a supported base game without sa_modern, **when** a compatible stable
   release is confirmed online, **then** the launcher reuses or downloads and verifies
   its package, installs only the managed runtime, verifies the result and launches once.
   No confirmation, manual copying or separate Play action is required.
5. **Given** a failed first installation, **when** the player retries, **then**
   the launcher recovers interrupted work before resuming the first-install path.
   It never offers to play an incomplete copy or claims a previous copy exists.

---

### User Story 3 - Decide whether to play after a failed check (Priority: P1)

As a player, I want to know when the launcher cannot determine whether I am up to date
so I can decide whether to play my existing copy.

**Why this priority** — A failed check leaves the player uncertain about the installed version.

**Independent Test** — Disconnect the network and start once with a playable copy and
once with a missing executable and no usable archive for repair.

**Acceptance Scenarios**

1. **Given** a playable copy, **when** the online check fails or the local version is
   unreadable, **then** a warning explains what could not be checked. The player can
   retry, exit, or explicitly launch the existing copy without downloading anything.
2. **Given** an incomplete copy, **when** the check fails, **then** the warning explains
   why launch is unavailable and offers retry or exit.
3. **Given** connectivity returns, **when** the player retries, **then** a fresh check
   leads to the current or update path without starting a second game.
4. **Given** a playable installation with modified base assets, **when** the
   online check fails, **then** the same explicit local play option remains
   available. A difference from a clean asset alone cannot disable it.

### User Story 4 - Choose and move my installation (Priority: P1)

As a player, I want automatic setup with the option to correct detected settings
and keep a portable copy or an installation specific to my account.

**Why this priority** — A wrong folder selection can affect another installation.

**Independent Test** — Start each distribution with zero, one and two supported
sources. Change the original game data folder and a launch option, update,
restart and relocate the portable copy.

**Acceptance Scenarios**

1. With one valid source, proceed without an extra confirmation. With none or
   several, show the available choices and a native folder picker before writing.
2. Opening Settings pauses automatic launch. Reset restores detected values for review before saving. Saving validated overrides restarts
   inspection. Cancel preserves the previous choices. A saved location that goes
   missing requires explicit reselection before replacing it.
3. In installed mode, the original game data folder is the only editable
   storage path. With a single valid source, no folder prompt is required.
   Export destinations apply only to that transfer.
4. Moving a portable folder preserves internal paths and packages. An unwritable
   location reports the affected folder. Never silently change modes.
5. A confirmed migration from portable to installed mode copies settings, managed files and archives. Cancel,
   lack of space or failed verification keeps the original mode usable.
6. Export a portable copy from installed Settings. Start it with its own game
   data and disconnect the export drive. The original still starts in installed
   mode with the same paths, settings and packages.

### User Story 5 - Share releases and install offline (Priority: P1)

As a player, I want to take previously downloaded packages to another computer
and install without fetching the same files again.

**Why this priority** — A player may have limited access to the release service.

**Independent Test** — Export two versions and a second architecture, import them
on a disconnected computer with its own PC data and separately trusted checksums,
then repeat with an altered package and matching altered checksum file.

**Acceptance Scenarios**

1. In archive-only sharing, only selected official packages and release evidence transfer. Exact duplicates
   are skipped. Existing packages survive collisions, cancellation and low space.
2. A new computer requires independently trusted evidence. An archive and its
   accompanying checksum alone never qualify, even if they agree.
3. Without a managed runtime, install the newest compatible trusted local stable
   package offline. Explain that currency is unknown and wait for explicit play.
   With no eligible package, offer import, retry or exit.
4. An existing installation uses only its matching package for offline repair.
   Never change its version merely because another package is available offline.

### Edge Cases

- A missing base game, an empty folder, or an installation still missing required files after safe repair
  blocks launch. Identify the folder and explain what must be restored.
- A locally newer version must never be downgraded. With intact repair evidence and a successful lookup, launch it unchanged.
- If an update is required but no compatible asset exists, stop and explain which
  platform lacks an asset. Do not fetch a different platform's build.
- If permissions, insufficient space, a conflicting user file, or a destination outside
  authorized storage prevents a safe update, stop before replacing affected files.
- If the game cannot start, explain the launch failure and suggest a corrective action.
  A subsequent attempt must reuse a verified update.

### Edition and update decisions

The initial base edition is PC 1.0 US. Optional PAL PS2 SLES-52541 v1.03 assets
can supplement that installation. A PS2 disc alone cannot supply the PC runtime.
Use the edition catalog to identify clean reference
files and the minimum required base assets. Check that required assets are
present, readable and nonempty. A different size or checksum can indicate a mod
and does not by itself establish incompatibility. Never require a pristine second
copy of a modified asset. Keep any manually installed sa_modern files in place.
Only the isolated runtime determines the managed version. If none exists, use
the first-install flow regardless of an unmanaged executable in the source folder.
Never import that executable or its libraries as trusted release files.
A recognized PS2 map group must be complete. Preserve compatible independent
replacements. Keep the extracted archive and the selected game folder in separate
directories. A file at the same relative path in each directory is valid. Only
sa_modern decides which file it reads. The launcher must never merge the two
directories, prompt for a winner or treat this overlap as a launch conflict.

### Ordered decisions and deadlines

Resolve setup and storage first. When a check begins, run the online lookup and
local checks independently. By 30 seconds from lookup start, show any unresolved
online status even during local work (V17). Ignore late lookup results until Retry.
Local validation, extraction, repair and migration have no fixed time limit. Show
activity, remain responsive and honor cancellation. Stop a transfer after 30
consecutive seconds without incoming bytes (V23). Local work never authorizes
automatic play after a failed lookup.

Apply the first matching blocker. Include a secondary connection failure in the
explanation when applicable. Reevaluate after safe repair or recovery.

| Condition | Result |
| --- | --- |
| Another launcher, locked recovery or uncertain restoration | S21b, S21 or S21c. Keep evidence and block launch. |
| Interrupted operation with safe recovery | S20 before a fresh check. |
| Unresolved source selection or unwritable portable destination | V03, V04 or V24. Never substitute another folder. |
| Missing, empty or unreadable required assets or proven incompatible map | S10. Identify the affected data. |
| Known launch conflict or protected destination | S22 or S16. Preserve user edits. |
| Missing managed file with a safe matching repair source | S20b, then verify again. |
| Damaged or unverifiable runtime without safe repair | V22 for missing or invalid repair evidence, S09 for other blocked checks. No play. |
| New download or incoming archive fails verification | S13 or V14. Reject it before extraction. No automatic fallback. |
| Valid runtime with missing or corrupted repair package | V20 or V21. Offer retrieval and explicit play only after independent verification. |
| First install offline | V18 with a verified compatible package, then V19. Otherwise V16. |
| Playable and online check failed, including both versions unknown | S07. Explicit local play only. |
| Playable with only the local version unknown | S08. Explicit local play only. |
| Intact current or newer installation | S06. Skip download and extraction. |
| First install or older managed version online | S11 if the latest stable release lacks a compatible asset. Otherwise reuse the matching verified package or download via S02/S03. Continue through S04, S05 and S06. |

Missing version information alone never establishes absence of an installation.
A failed lookup cannot override an integrity blocker. If work finishes while
Settings is open, defer handoff and revalidate the selected installation on return.

When an update fails, never fall back automatically. If files are untouched or
restoration is verified, show the original failure and allow retry. If restoration
cannot be verified, S21c takes precedence. A failed transfer cannot authorize a write
to live game files.

### UI review and acceptance criteria

**UI 05 · Approved** — [Visual guide](ui/direct.html). These rows
supersede the corresponding historical examples below on Windows 11, Linux GNOME
and macOS. S04b is retired. S04 goes directly to S05. Never display asset-copy
progress. Keep platform focus, button order, scaling and cancellation rules.

| Sheet | Acceptance criteria on every host |
| --- | --- |
| [Direct launch](ui/ui05-1.png) | S06 shows the selected folder. S14–S16 identify managed storage or protected runtime files only. A matching player path never triggers a conflict. |
| [Verification and online repair](ui/ui05-2.png) | V13 requires checking the stable release and exact asset before entering the independent digest. Verify confirms that comparison. V20/V21 allow explicit play only after independent runtime verification. V22 names a proven missing file condition and blocks play. |
| [Lookup failure and missing evidence](ui/ui05-3.png) | V20a/V21a disclose the failed lookup. V22a offers retry or import for a missing file. V22b offers retrieval or import when evidence is insufficient. No claim of missing files without proof. |
| [Storage and verification](ui/ui05-4.png) | V22c covers failed lookup with insufficient evidence. V06/V07 transfer settings, runtime and archives while retaining the external reference. V02 distinguishes game data from the portable runtime location. |

Use V20/V21/V22/V22b after successful lookup and V20a/V21a/V22a/V22c
after failed lookup, respectively. Prefer independent verification via V13
when the matching archive is present but local trust is unavailable. Reevaluate
after verification. General references to V20–V22 include these variants.


**UI 04 · Storage, settings and offline operation** — Open the [review guide](ui/storage.html)
locally or use the sheets below. Each row applies to Windows 11, Linux GNOME
and macOS. UI 04 supersedes S01, the first-install offline S09, the former
local inspection timeout S09b and conflicting earlier wording. The baseline
guides retain their original approvals for unchanged states.

| Sheet | Required behavior for all three platforms |
| --- | --- |
| [Setup and preferences](ui/ui04-1.png) | V01 shows portable mode and Settings. V02 exposes source, destination, build, launch options, mode and archives. V03 lets the user locate missing data. V04 lists candidates and requires a selection or Browse. |
| [Storage and migration](ui/ui04-2.png) | V05 allows browsing only for original game data. Manage opens the archive collection. Export portable copy opens V26. V06 shows the automatically chosen destinations and required space before Copy and switch. V07 reports progress without switching early. V08 keeps the old mode and allows retry or cancellation. |
| [Archive sharing](ui/ui04-3.png) | V09 identifies version, architecture and status for selection. V10 confirms the export boundary. V11 checks imports without overwriting. V12 reports added and skipped entries. |
| [Offline verification](ui/ui04-4.png) | V13 identifies the exact file and accepts an independently obtained official digest or an online check. V14 rejects mismatches. V15 confirms verified identity. V16 permits import or reconnect without Play. |
| [Offline installation](ui/ui04-5.png) | V17 displays online uncertainty while validation continues. V18 identifies the newest eligible saved release. V19 requires explicit play after successful offline installation. V20 distinguishes absent repair media from an invalid runtime. |
| [Repair and recovery](ui/ui04-6.png) | V21 offers retrieval or explicit play for independently verified files. V22 blocks unsafe repair even when offline. V23 identifies a stalled transfer. V24 identifies a read-only portable folder and offers Settings. |
| [Installed startup and transfer](ui/ui04-7.png) | V25 shows installed mode and Settings. V26 confirms contents, destination and space for an independent portable copy. V27 reports copy and verification progress. V28 offers retry or another folder without activating an incomplete copy. |

V01, V07, V11, V17, V18, V25 and V27 advance automatically unless interrupted.
Other V states wait for the displayed action. In V19–V21, V20a and V21a only an explicit Play
installed command starts the game. If the lookup failed, V20–V22 also identify
the uncertainty. Retrieve requests only the original matching asset. Verify
checks the entered digest, while Check online contacts the official release.
Settings must remain reachable directly at startup even on fast checks. Use
Ctrl+, on Windows and GNOME or Command+, on macOS. Native pickers return to
the originating field on cancel. Keyboard focus starts on the outlined action.
Tab and Shift+Tab reach every enabled control. Escape cancels a secondary dialog.
Closing the launcher prevents handoff. Apply the platform order, focus, wrapping
and scale criteria below, with the primary action first on Windows and last on
GNOME and macOS. Sample locations, package names, amounts and versions vary by host.

Open the [visual guide with UI 02 variants](ui/review.html) locally in a browser to compare all 22
states across Windows 11, Linux (GNOME), and macOS. The static examples use illustrative
paths, versions and sizes. The navigation above the mockups belongs to the guide only.

**UI 03 · First installation and repair** — Open the [full guide](ui/review.html?install)
locally, or review the five sheets below. Each shows Windows 11, Linux GNOME
and macOS side by side. These are design previews. Earlier screenshots and test
results describe the existing launcher only.

| Review sheet | Acceptance criteria on all three platforms |
| --- | --- |
| [Download and installation](ui/ui03-1.png) | S01 checks the release. S02 and S03 show only the target version, with the appropriate transfer indicator. S04 follows successful archive verification. Continue directly to S05. |
| [Launch and checks](ui/ui03-2.png) | S05 checks both directories before S06 launches with the data path. V16 replaces S09 before first installation. V17 replaces the retired S09b timeout. S10 identifies a missing asset, its location and edition. A modified checksum alone never triggers S10. |
| [Download failures](ui/ui03-3.png) | S11 names the unsupported platform. S12 explains how to retry the transfer. S13 rejects an unverified archive. S14 and S15 identify the affected location and the permission or space needed. |
| [Installation and launch errors](ui/ui03-4.png) | S16 protects an independently edited destination. S17 rejects an unsafe path. S18 explains how to retry installation. S19 reuses the completed installation. S22 identifies a known conflict. Matching paths in separate directories trigger neither S16 nor S22. |
| [Recovery and repair](ui/ui03-5.png) | S20 recovers interrupted work. S21, S21b and S21c distinguish locked files, contention and uncertain recovery. S20b restores missing runtime files from a verified archive on later runs, then rechecks playability. Offline repair still requires S07 before play. |

S20b advances automatically without a transfer bar. An incomplete installation
never shows Play installed or promises a previous working copy. Retry rechecks
after recovery. Exit or Quit cancels automatic launch. Apply the keyboard, focus,
wrapping and scale criteria below to every variant. UI 04 takes precedence for revised states. Otherwise the first-install
criteria above take precedence over update-specific wording in the shared table.

![Download, playable warning and blocked warning on all three platforms](ui/preview.png)

Each row must pass on all three platforms. S01–S06, S20 and S20b advance automatically.
All other states wait for a choice. Retry starts a fresh check after any necessary
recovery. Exit or Quit closes without starting the game. Among the original S states, only S07 and S08 offer
Play installed, which starts the verified local copy once without updating.

| State | Required visible result and behavior |
| --- | --- |
| S01 | Show the version check with activity, no transfer bar. Go directly to S06 for a playable current or newer copy. |
| S02 | Show installed and target versions, transferred and total size, and a matching percentage and bar. |
| S03 | Show received size and a moving segment without a percentage or invented total. |
| S04 | Remove the transfer bar when installation begins. Identify the target version. |
| S05 | Show verification separately. Wait for success before S06. |
| S06 | Identify the data directory, start once, and dismiss the launcher on successful handoff. |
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
| S17 | Warn that the update would escape an authorized location. Reject the unsafe destination on every retry. |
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

In S states with Retry, Retry has visible initial focus. Keyboard users must be able to reach and activate every
available action. Closing during work must prevent automatic launch and preserve a safe
recovery path. At standard and enlarged display scales, messages and paths must wrap
without obscuring actions. Status text must convey meaning independently of color.

S21b must direct the player
to wait for the other launcher. S21c must identify the retained recovery folder
and advise checking the backup. Each offers only Retry and Exit or Quit.

### Maintainer decision

| Platform | Revision | Scope | Decision | Reviewer and date |
| --- | --- | --- | --- | --- |
| Windows 11 | UI 05 | 16 views and retirement of S04b | Approved | Almamu · 2027-01-01 |
| Linux GNOME | UI 05 | 16 views and retirement of S04b | Approved | Almamu · 2027-01-01 |
| macOS | UI 05 | 16 views and retirement of S04b | Approved | Almamu · 2027-01-01 |

Almamu approved all 48 UI 05 views and retirement of S04b on 2027-01-01. Native implementation checks remain due.
The following approvals apply to earlier revisions only.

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
| Windows 11 | First installation and repair, 25 views | Approved | Almamu | 2027-01-01 | UI 03 |
| Linux (GNOME) | First installation and repair, 25 views | Approved | Almamu | 2027-01-01 | UI 03 |
| macOS | First installation and repair, 25 views | Approved | Almamu | 2027-01-01 | UI 03 |

Almamu approved UI 04 on 2027-01-01 by directing planning to proceed after review. The following decisions cover the
[28 new states](ui/storage.html) per platform.

| Platform | Coverage | Decision | Reviewer | Approval date | Revision |
| --- | --- | --- | --- | --- | --- |
| Windows 11 | V01–V28 | Approved | Almamu | 2027-01-01 | UI 04 |
| Linux (GNOME) | V01–V28 | Approved | Almamu | 2027-01-01 | UI 04 |
| macOS | V01–V28 | Approved | Almamu | 2027-01-01 | UI 04 |

Almamu approved all 75 UI 03 design views on 2027-01-01.
Before accepting the implemented UI, reviewers must compare screenshots from each
platform with the approved guides and record results in the pull request. Resolve
failed checks and obtain approval for design changes before acceptance.

On 2026-12-31 Almamu approved the appearance of the implemented UI at
`a20947b`. The [visual comparison](evidence/ui.md#client-area-comparison-on-2026-12-31)
records the S09 and S10 wording differences and limits of screenshot review.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** — On Windows, Linux and macOS, use the selected installation and
  storage mode. Limit launcher writes to its authorized storage, managed game
  location and explicitly chosen transfer destinations. Reject path escapes.
  Never mutate source assets or let the working directory redirect saved locations.
- **FR-002** — On each start the launcher MUST check local playability independently
  of version information. It MUST verify the supported base game, required game files,
  compatible executable, launch permissions, and known blocking conflicts before launch.
- **FR-003** — The launcher MUST show that it is checking for updates and compare the
  managed runtime version, when installed, with the latest stable official sa_modern GitHub Release.
  It MUST use only that release's compatible game asset for updates.
- **FR-004** — For a verified current or newer copy with intact repair evidence and
  a successful online check, the launcher MUST skip the game
  download and start the local game automatically. It MUST never downgrade the game.
- **FR-005** — When a transfer is needed, download the selected compatible
  official asset automatically. Show a transfer bar only during download, with
  progress for known lengths and activity otherwise. Stop after 30 seconds
  without received bytes and allow retry without losing verified packages.
- **FR-006** — The launcher MUST distinguish installation from download completion,
  verify the installed result against the selected release, and start the updated game
  exactly once only after verification succeeds.
- **FR-007** — Warn of a failed or unresolved online lookup within 30 seconds
  of starting it. If only the installed version is unknown, warn as soon as local
  inspection establishes that result. Let the player retry or exit. Require an
  explicit choice and a fresh playability check for any launch under uncertainty.
  Never assume a version or update after a failed check.
- **FR-008** — During installation, repair and updates the launcher MUST preserve saves, settings, unrelated mods,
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
- **FR-012** — The launcher MUST check the base assets required by the edition and
  use reference sizes and checksums to recognize clean files. Differences alone
  MUST NOT block installation, updates or play, trigger replacement of source files,
  or relax verification of official archives and executable files. Preserve compatible
  optional PS2 files and block known incompatible combinations. Only proven managed files may be replaced. A local receipt alone
  MUST NOT grant permission to overwrite files.
- **FR-013** — The launcher MUST use the verified official player archive as the
  reference for the files supplied by sa_modern. It MUST NOT ship or require a
  catalog of individual sa_modern releases. Any compatible release following the
  supported packaging and launch conventions MUST work without a launcher update.
- **FR-014** — Retain every verified official release package and its release
  identity, platform, architecture, exact filename, SHA256SUMS and trusted digest.
  Keep versions side by side, including packages for other machines. Only the user
  may delete them. No eviction during update, cleanup, low space, rollback or
  migration. Remove incomplete temporary transfers only when safe. Recheck
  matching bytes before reuse and prefer a verified match over another download.
- **FR-015** — Reuse an intact runtime without extracting it again. When safe,
  restore missing runtime files from the verified archive. Report missing player assets without writing to the source. Verify the result before launch. Respect
  FR-008 for local changes. Preserve the previous working archive and runtime
  until their replacements pass verification. A failed online check still requires
  the explicit choice in FR-007.
- **FR-016** — Start the verified executable from the runtime directory. Point
  sa_modern to the selected game folder using its supported data-folder argument
  where available and the data directory as the game's working directory. Leave
  file selection to sa_modern. Matching paths across the two directories MUST NOT
  cause a merge, overwrite, warning, prompt or refusal to launch.
- **FR-017** — Validate the selected game folder in place. Launch the verified
  runtime with that absolute folder as the child working directory on every host.
  On Linux and macOS also pass `--data` and that path as separate arguments.
  Never copy, link, stage, restore or synchronize player assets. Budget storage
  only for launcher-managed files and recovery. Revalidate the selected folder
  before launch. A missing source requires reconnection, never a fallback copy.
- **FR-018** — With a valid source and no managed installation, automatically
  install and verify the compatible asset of the latest official stable release.
  Launch once after online success. Offline, use the newest compatible locally
  verified stable release, label its status and require explicit play. Without an
  eligible package offer import, retry or exit. Preserve originals on every failure.
- **FR-019** — Detect candidate game folders, existing installations and supported
  launch settings on first use. Check saved choices, the working folder, portable
  locations and host installation records. Present zero or multiple matches for
  manual selection. Reuse an unambiguous valid choice automatically. Make Settings
  accessible during startup and on subsequent runs. Let users change or reset
  the detected game data source, compatible build and supported launch
  options. Only portable mode exposes a managed installation path within its root. Validate choices and preserve them through restarts, scans and updates.
- **FR-020** — Standalone portable copies default to a writable folder beside
  the launcher, outside signed bundles. Keep settings, packages, runtime, data and
  recovery state there using relative internal paths. Conventional and package
  installations default to installed mode with platform-standard per-user
  configuration, durable data and disposable cache locations. In installed mode
  the launcher selects standard per-user persistent locations for the managed
  runtime, archives and recovery records. Only the original
  game data folder is user-configurable. Honor host directory overrides and
  report permission failures without prompting for alternate internal paths.
  Choosing an import source or export destination never changes storage settings.
  Never write
  to package-owned directories or another account. Never silently change mode.
- **FR-021** — Before migrating from portable to installed mode, show source, destination, contents and
  required space. Require explicit confirmation. Copy and verify settings,
  archives and managed runtime before switching. Carry only the reference to player data. Preserve the original and support
  retry after interruption. Moving a portable folder must keep internal references
  valid. Reconnect missing external sources without discarding the installation.
  Storage mode never transfers update ownership away from a package manager.
- **FR-022** — For archive-only sharing, export selected packages with release evidence only. Exclude
  credentials, settings, game data and saves. Import without overwriting existing
  packages. Skip exact duplicates. Rehash existing bytes first. Reject conflicting bytes for a
  verified identity. When the local file is damaged, preserve it separately and
  atomically register only a replacement matching the independently trusted
  original identity and digest. Failure must leave the library recoverable. Require independent proof on another computer,
  including after relocation. Accept an exact official checksum obtained separately
  for the identified asset or verify it directly against the official release.
  For offline verification, confirm the official stable tag,
  platform, architecture and exact filename independently before accepting the
  digest. Transferred IDs alone never establish identity. Recheck the archive bytes. A copied checksum and matching package alone cannot
  establish trust. Preserve unverified inputs without installing or running them.
- **FR-023** — Record a local inventory from each verified installed package.
  When the archive is missing or damaged, permit explicit play only if independently
  trusted installation evidence and current file checks establish integrity.
  A mutable receipt or copied inventory alone cannot do so. Otherwise block play.
  Offer retrieval or import of the exact verified original package for repair.
  Keep damaged bytes separate from verified replacements. Never downgrade or
  install a different saved version to repair an existing installation.
- **FR-024** — Leave mods and additional files in place. Never filter, import
  or synchronize them. A changed checksum alone cannot block play. Only the game
  resolves overlapping paths. After a folder switch validate the new selection
  and use it directly without modifying either folder or the runtime. Never
  start binaries discovered in player data as the managed executable.
- **FR-025** — Keep local checks, extraction, repair and migration responsive and
  cancellable without a fixed deadline. Show ongoing activity and any failed
  lookup while work continues. Ignore late results from cancelled attempts.
  Never launch during incomplete work or after cancellation.

- **FR-026** — Installed Settings MUST offer an independent portable export.
  Show contents, required space and destination before copying. Include a
  runnable portable launcher for the current host, the verified managed runtime
  and every retained archive with its release evidence. Exclude player-owned
  data, saves, credentials, personal settings and machine-specific paths.
  Use an empty, writable destination separate from the source. Verify the copy
  before declaring success. Never switch modes, redirect future starts or change
  the original files, settings or update ownership. Cancel or failure must leave
  the source usable and the incomplete copy inactive. On another computer apply
  FR-022 trust checks before using transferred packages or their runtime.

### Key Entities

- **Storage mode** — Portable or installed, associated storage locations and
  persistent user choices. Package ownership remains independent of storage.
- **Archive collection** — Persistent official packages identified by release,
  platform, asset and verified digest, with trust assessed on the receiving host.
- **Installation inventory** — Expected managed contents derived from a verified
  package. It belongs to this installation and is never shipped as a tag catalog.
- **Edition profile** — Required paths, clean reference sizes and checksums, compatible groups and minimum presence rules.
- **Game data folder** — Player-selected directory used directly. Only its path
  and validation observations are needed. It is outside launcher ownership.
- **Managed runtime** — The extracted official release in its own directory, paired
  with the verified archive for the installed release and platform. A user-removed archive is handled under FR-023.
- **Local game** — The selected installation, its version if known, and whether
  its required files and settings permit launch.
- **Game release** — The official stable version and the compatible download for the host.
- **Update** — The transition between installed and target versions, including transfer
  progress, installation outcome, and readiness to launch.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001** — On all three platforms, successful online first installation, update and intact current-copy launch
  each start exactly one game
  with zero additional clicks. An intact repeat run downloads zero game files for the same version.
- **SC-002** — For a controlled 10-second download on each platform, players see progress
  within one second of transfer starting and see it advance before completion. No game
  starts during download or installation.
- **SC-003** — Every failed or stalled release lookup produces a warning within 30 seconds.
  Player comprehension is deferred until five players are available. At that point,
  at least four of five must explain whether their version was verified and identify
  their available choices without assistance. Track this separately from the
  timing requirement for the initial implementation.
- **SC-004** — Across all failure scenarios, zero incomplete copies launch, zero
  protected files change, and zero launcher files appear outside authorized locations.
  After recovery, a successful retry starts the intended game once.

- **SC-005** — Accept PC-only data, a complete PS2 overlay, compatible independent
  replacements and a modded required data file with a different size and checksum.
  Confirm the modded file remains unchanged in place even if the release contains the same path.
  Reject a missing required asset, a known incompatible mixed map and an invalid
  release archive before changing the active installation.

- **SC-006** — On each platform, update to a compatible release absent from the
  launcher project. Repeat launch without downloading or extracting again. With
  networking disabled, restore a missing managed file from the retained archive
  and require explicit play. Reject a corrupted archive as a repair source.
  Verify that player-owned data remains unchanged throughout.

- **SC-007** — On each platform, put different contents at the same relative path
  in player data and the official package. Verify that both files retain their
  respective contents, the verified executable starts once with the selected
  data directory and no conflict prompt appears. Compare file selection with a
  direct sa_modern launch using the same directories. An unchanged repeat launch
  copies zero assets. Edit or remove an optional mod and relaunch. Verify the same
  source path, unchanged runtime and no launcher synchronization. Removing a release file in a later package must
  leave the corresponding player asset intact.

- **SC-008** — On all three platforms, test both base data alone and a manually installed
  copy with modified data and no managed runtime.
  Verify one automatic installation and launch, then a repeat launch with no game
  download. Repeat with no available online or verified local package, a bad archive checksum and an interrupted
  installation. Each failure must leave the originals intact and start zero games.
  After correcting the failure, retry must complete exactly one launch.

- **SC-009** — On each platform, interrupt first installation while extracting the runtime
  and close the launcher during repair. No game starts on cancellation. Retry
  recovers or identifies the exact blocker. A successful retry launches once.
  A protected destination or insufficient space leaves all existing files intact.

- **SC-010** — Test zero, one and two matches per host. Only one unambiguous
  valid match starts automatically. Override every detected choice, restart,
  rescan and update. All saved overrides survive until changed or reset.
- **SC-011** — Move a portable copy, change the working directory and separately
  test two installed accounts with a read-only application folder. On each host
  confirm that only the original game data path can be edited in installed mode.
  Verify setup and migration into installed mode require zero managed path choices.
  Confirm all managed files use the host's per-user locations and exports leave
  those locations unchanged. Verify no
  cross-account writes or silent mode change. Migrate from portable to installed mode, interrupt
  verification and retry. The original remains usable and every archive survives.
- **SC-012** — Retain at least three packages across two versions and two
  architectures through update, rollback, cleanup and low space. Export only
  those packages and evidence. Transfer to a disconnected second machine.
  Reject a substituted archive and matching checksum. With independent proof,
  install the newest compatible local release with zero network downloads and
  zero launches before acknowledgement. Reimport duplicates with no new copies.
- **SC-013** — Test absent and corrupt packages with intact and unverifiable
  runtimes, online and offline. Only independently verified runtimes offer
  explicit play. Reject the wrong version for repair. Confirm an offline
  integrity failure takes priority over a connection failure. Replace a damaged
  package with the genuine original offline. Verify preservation on cancellation,
  successful retry, retained damaged bytes and rejection of conflicting content.
- **SC-014** — Stall the online check while local validation runs for 45 seconds.
  Warn by 30 seconds, keep the window responsive, and allow local completion.
  Stop a transfer after 30 seconds of inactivity. Close during repair and confirm
  zero launches, including after a late success.
- **SC-015** — Include an additional texture, model, executable plugin, private
  settings and save in a disposable source. Switch to a second installation and back. Verify the exact
  selected folder at each spawn, no copied assets or launcher writes to either
  folder, and no data staging during migration or export. Disconnect the source
  and require reselection without losing the runtime. Compare actual file selection with a direct launch as in SC-007.
  Record fixes ignored in both runs as upstream compatibility issues. A difference
  introduced by the launcher fails the handoff check. Never impose a merge order.

- **SC-016** — On each host, export an installed launcher with three retained
  packages to a fresh destination. Verify all three packages and the runtime,
  confirm no personal or player-owned files were copied, and start the export
  with its own data source while the original is unavailable. Repeat with
  cancellation, insufficient space and a nonempty destination. In every case
  confirm unchanged original files, settings, storage mode and update ownership.
  Only a completed export may start as a portable installation.

## Assumptions

- The player supplies their own supported base game. Archives alone cannot
  replace those assets. The release channel remains official sa_modern GitHub
  Releases. Offline reuse provides no evidence of the latest published version.
- Previous UI examples show illustrative paths. Use actual selected locations,
  versions and architectures. Native file pickers retain host conventions.
- The initial distribution determines the default mode. Manual rollback,
  executable mod management, launcher self-updates, package distribution and
  local source builds remain separate work under the constitution.
