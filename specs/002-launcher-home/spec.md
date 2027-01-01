# Feature Specification: Choose a game version and play

**Feature Branch**: `feature/002-launcher-home`\
**Created**: 2027-01-01\
**Status**: UI revisions 01 and 02 approved · Implemented for review\
**Input**: Give players a launcher home with a changelog, version dropdown and Play button. Mod management and modpacks belong in a separate specification.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Read what changed and play (Priority: P1)

A returning player opens the launcher to see what the latest compatible sa_modern release changes. They decide when to start. A first-time player can do the same after reviewing detected game data.

**Why this priority** — Players need a predictable place to review an update before it affects their installation.

**Independent Test** — Open the launcher with a known working installation and a newer compatible release. Read the notes, wait, then press Play once. Repeat on a clean installation.

**Acceptance Scenarios**

1. **Given** a configured launcher with no saved version choice, **when** it opens, **then** it shows Latest stable, its resolved game tag, matching notes and the installed tag or “Not installed”. Waiting, closing and reopening do not install or launch anything.
2. **Given** first-run detection, **when** the player accepts or corrects the suggested folder, **then** they reach home. Existing Settings, archive management and storage controls remain accessible. Saving settings returns home without starting the game.
3. **Given** a ready selection, **when** Play is pressed, **then** the launcher checks the selected runtime, reuses verified files where possible, shows any required preparation and starts exactly one game using the chosen data folder and current launch options. An intact installation needs no download.
4. **Given** a release with long or missing notes, **when** the player reads or scrolls, **then** the version and Play controls stay accessible. Missing notes are identified and do not block an otherwise playable release.

### User Story 2 - Choose a specific release (Priority: P1)

A player wants an older version for a particular save or setup. They can compare releases, choose one and return to it later.

**Why this priority** — The displayed version must be the one that actually runs.

**Independent Test** — With three compatible releases and one incompatible release, browse between them, choose an older release, restart the launcher and play. Then select Latest stable again.

**Acceptance Scenarios**

1. **Given** several releases, **when** the dropdown opens, **then** Latest stable appears first, followed by individual compatible stable tags newest first. The list identifies installed and locally verified versions, excludes incompatible builds and includes the exact tag behind Latest stable.
2. **Given** a selected tag, **when** a player commits another choice, **then** the tag, notes, availability and Play state change together. Opening the list, moving the highlight and dismissing it leave the choice intact. Browsing never changes the installed game.
3. **Given** an older requested version, **when** its notes appear, **then** the launcher identifies the version it would replace. Play authorizes the initial switch. Retry can resume only that same authorized attempt. The prior verified archive, settings, saves, mods and game data remain available.
4. **Given** a saved exact tag, **when** a newer release arrives or the launcher reopens, **then** the tag stays selected. Selecting Latest stable resumes following compatible releases. A refresh during preparation cannot change the launch target.
5. **Given** a selected tag that becomes unavailable for the current build, **when** the list refreshes, **then** the choice stays visible with an explanation and a way to select another version. No other version starts automatically.

### User Story 3 - Recover and play offline (Priority: P2)

A player who cannot reach GitHub or finish an update needs to know what remains playable.

**Why this priority** — Network and storage failures should leave a clear way back to a working game.

**Independent Test** — Disconnect with and without verified archives, then interrupt a version change and retry.

**Acceptance Scenarios**

1. **Given** a failed release check, **when** a compatible verified local copy exists, **then** the player sees that currency is unknown, the exact local target and cached notes if available. Play offline acknowledges the warning and launches only that target after validation.
2. **Given** no eligible local copy for the requested version, **when** offline, **then** Play is disabled. Offer Retry, selection of an eligible copy or the existing verified import flow. Reconnecting does not start a launch.
3. **Given** an interrupted download, failed check, insufficient space or launch error, **when** preparation stops, **then** no unverified game starts. Explain the affected version, what remains usable and a concrete recovery action. Retry requires an explicit action.
4. **Given** modded base files, **when** the existing asset check warns, **then** the player can review the warning and continue unchanged. A missing data location offers folder selection. Neither outcome permits a failed runtime integrity check to be bypassed.

### Additional acceptance scenarios · Revision 02

1. **US1** — With v1.4.0 installed and v1.3.0 the highest published compatible release, Latest shows and plays v1.4.0 with a warning naming both versions. Explicitly choosing v1.3.0 shows the switch warning before Play.
2. **US2** — With a verified archive and a changed official asset for the same tag and build, the player can select the saved or replacement copy. Choosing neither leaves Play disabled. Recheck the selected copy and preserve both verified archives through a restart. A failed replacement check leaves the saved copy usable.
3. **US2** — Corrupt only the saved version field, reopen and observe a warning and Latest without an automatic start. Repeat with a valid missing version and confirm it stays selected.
4. **US3** — Retry a failed download, installation or launch with an unchanged target. It resumes the failed operation and may start the game once. Change the target first and verify a new Play is required. Retry a failed lookup and confirm no launch.
5. **US3** — Close during checking, download, verification, activation and startup. Verify the close policy below, journal recovery and that an already running game survives.
6. **US3** — Select an older saved version offline. Both the downgrade and unknown currency remain visible before Play offline. A missing offline pin remains blocked even if another tag is available.

### Edge Cases

- A delayed response for an earlier selection must never replace newer notes. While waiting, show a loading state for the current tag.
- A release listing may span multiple pages or contain a draft, prerelease, duplicate tag or missing platform archive. Apply the same compatibility and trust rules throughout the list.
- If an online refresh would replace a displayed target just as Play is pressed, finish the displayed target or explain why it became unavailable. Never substitute silently.
- If a player cancels before launch, stop at a safe point and return home with the same choice. Preserve every previously verified archive. Repeated clicks and keyboard repeats during an attempt cannot create a second launch.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** — After existing first-run setup, the launcher MUST open on home and wait for Play. This supersedes the automatic install and launch triggers in [001](../001-update-and-launch/spec.md), including after saving settings. Existing recovery of interrupted work may complete safely.
- **FR-002** — Home MUST identify sa_modern game releases separately from launcher versions, show the active storage mode and installed version, and retain access to Settings and its current tools.
- **FR-003** — Offer Latest stable and each distinct compatible stable version from the official sa_modern GitHub Releases and trusted local collection. Respect the current platform and build preference. Use the existing version ordering and show the resolved tag. Never include a branch, draft, prerelease or unverified import as a playable choice.
- **FR-004** — Remember the last committed choice across restarts in the current launcher settings. Latest stable follows the newest compatible stable release on a successful check unless the validated compatible installation is newer. In that case keep the installed tag as the displayed and playable target, show both tags and require an explicit older pin to downgrade. An exact tag remains pinned until changed, including when unavailable. The choice between copies of that tag lasts only for the session. Ask again on restart if multiple copies still qualify.
- **FR-005** — Show the selected release’s published changelog, tag and publication date when known. Preserve headings, lists and paragraph breaks. Show remote content as read-only text, never run it or fetch embedded media. Identify cached notes and distinguish empty notes from failed retrieval. Allow retry without changing selection.
- **FR-006** — Selection alone MUST NOT download game archives, alter the runtime or launch. Before an older version replaces a newer one, show both tags and the effect of Play. A version switch uses the existing separate managed runtime and retains all verified archives.
- **FR-007** — Play MUST capture the displayed tag and compatible build, validate the game data in place, reuse the exact verified archive or acquire it from that official release, verify against its SHA256SUMS and prepare the runtime. Never copy or replace player assets. Honor existing warnings, conflict handling and rollback safeguards.
- **FR-008** — During an attempt, show its tag and phase, known download progress or an indeterminate indicator, and safe cancellation where possible. Prevent concurrent attempts and selection changes. On success hand off once using the existing launch behavior. On failure return to a recoverable state with the selected tag intact.
- **FR-009** — On lookup failure, identify offline status and require explicit offline consent. For Latest stable, prefer the existing validated installation, otherwise on a clean setup offer the newest verified compatible local version. For a pin require that exact version. Never silently downgrade or claim an offline copy is current.
- **FR-010** — When Play is blocked, explain why and provide the relevant action to retry, choose a compatible tag, import an archive, reconnect game data or address storage. Show any known space shortfall. Restore selected notes after recovery. Lookup, notes, settings and import recovery never authorize a launch. Explicit Retry of failed preparation or launch renews the original Play request only for the unchanged target and context. Otherwise require fresh Play.
- **FR-011** — All home states MUST follow the platform review criteria below. Each action must be keyboard accessible, have a clear accessible name and visible focus, and communicate status without relying on color. Changing notes or progress must not move focus, resize the window or obscure Play.

- **FR-012** — Treat distinct verified contents for one tag and build as immutable copies. Warn about republication and offer a choice identified by date when known, availability and a distinct short checksum. Keep all verified copies. Verify replacements against updated official checksums. Never silently replace a saved copy or transfer authorization to changed bytes.
- **FR-013** — Reset only a malformed version preference to Latest stable, display a non-blocking warning and preserve unrelated settings. Never reset a valid unavailable pin. If saving fails, report it and keep the safe in-session default.
- **FR-014** — Show matching cached notes immediately with a cached indicator while refreshing in the background. Replace changed published notes when their update timestamp changes. Keep the indicator offline or on failure. Never show a replacement’s notes as the saved copy’s notes.
- **FR-015** — Cancel clears launch intent. Closing stops checks, download or verification safely. During file changes finish or roll back the transaction before exit. Revoke any unclaimed start and leave an already started game running.
- **FR-016** — Prioritize unresolved integrity or installation failures, missing data or unavailable versions, active work, downgrade or republication warnings, offline warnings, notes availability, then ready status. Preserve relevant secondary warnings and active progress. Never enable Play over a blocker.

### Key Entities

- **Game release** — A stable game tag with release notes, optional publication date and available builds. One tag can have several platform archives.
- **Version choice** — The remembered Latest stable policy or a specific tag. The displayed target also includes the resolved compatible build and the chosen archive revision when multiple copies exist.
- **Local availability** — Distinguishes the installed runtime from retained, independently verified archives and releases requiring download.
- **Play attempt** — One explicit request for a fixed target, with progress and a single outcome of launch, failure or cancellation.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001** — On all three platforms a configured player can launch the default ready version with one Play activation, or choose another available version and initiate play in three pointer actions. Existing safety prompts are measured separately.
- **SC-002** — Across 20 rapid selection changes per platform, including out-of-order responses, zero mismatched changelogs or launches occur. Locally available notes appear within one second of selection.
- **SC-003** — In clean, installed, pinned, offline, failed and cancelled scenarios, there are zero starts before explicit consent, zero duplicate starts and zero unrequested version changes. Reusing an intact verified release transfers zero game archive bytes.
- **SC-004** — After switching to an older release and back, every previously verified archive remains reusable and all player-owned files remain unchanged by the launcher.
- **SC-005** — In each platform walkthrough a reviewer can identify the selected version, installed version and whether a download is required before pressing Play. They can complete the ready and recovery flows by keyboard at normal and 150% display scaling without clipped controls.

- **SC-006** — With 100 retained archives on each reference desktop, the home accepts input within two seconds of startup and reflects each committed selection within 200 ms. Matching cached notes appear within one second. Full archive scans must not block interaction. Reuse an eligible verified copy with zero unnecessary archive downloads.

## Assumptions

- “Version” refers to the game. The existing build preference still controls architecture. The initial default is Latest stable. Choosing a numbered version pins it even when it happens to be the newest.
- The changelog follows the current choice. The existing game data, settings, import, export and conflict dialogs remain in use. The home replaces the automatic startup flow and introduces no accounts, profiles, mod tools, modpacks, new build sources or launcher update controls.
- The official release listing, published notes and existing trusted local evidence are the inputs. Example versions and notes in the guides are fictional.

## Visual review · Revision 01

[Open the interactive guide](ui/review.html?state=2), [compare the three platform previews](ui/overview.png) or [inspect the version menu](ui/version-menu.png). The guide’s platform and state selectors are review tools outside the proposed window. The existing [game data and recovery guides](../001-update-and-launch/ui/direct.html) apply to unchanged dialogs.

| State | Acceptance on every platform |
| --- | --- |
| 01 Checking | Identify the check, keep Settings accessible and block Play until the target is resolved. |
| 02 Ready | Show matching notes, installed and selected tags, download need and Play. |
| 03 Choose | Highlight the active choice, distinguish local availability and allow dismissal without change. |
| 04 Older version | Show the selected older notes, both affected tags and the switch warning before Play. |
| 05 First install | State that no version is installed and identify the download. |
| 06 Installed | Show that Play can reuse the selected runtime. |
| 07 Notes loading | Remove earlier notes immediately. A resolved playable version remains actionable. |
| 08 No notes | Provide an explicit empty message and retain Play. |
| 09 Notes error | Show a retry for the notes without blocking a known playable target. |
| 10 Offline ready | Identify cached information, unknown currency and the explicit Play offline action. |
| 11 Offline blocked | Explain missing trusted files and offer retry or import. |
| 12 Unavailable | Keep the missing pin visible, allow a different selection and prevent substitution. |
| 13 Downloading | Show progress and Cancel with selection locked. |
| 14 Verifying | Identify the target, show activity without a fabricated percentage and prevent double starts. |
| 15 Preparing | Keep the window stable and block competing actions during replacement. |
| 16 Starting | Identify the fixed tag and prevent a second launch. |
| 17 Cancelled | Restore the current choice and Play with no automatic retry. |
| 18 Integrity failure | Explain rejection, previous installation safety and retry. |
| 19 Low space | Show shortfall and a way back after freeing space. |
| 20 Launch failure | Explain that files remain installed and offer a retry. |
| 21 Download failure | Identify interruption, retained installation and retry. |
| 22 Game data | Allow folder correction in Settings and keep the selected release visible. |
| 23 Modified assets | Give a non-blocking warning with a clear choice to continue or review settings. |

| Platform | Acceptance for states 01–23 |
| --- | --- |
| Windows | Windows caption controls on the right, labeled dropdown, visible Tab focus, Alt+Down to open and standard action buttons. |
| macOS | Window controls on the left, centered title, system pop-up menu with checked selection, standard default action and Command-comma for Settings. |
| Linux · GNOME | Header bar with Settings and close controls, native selection popover and suggested Play action. |

On all platforms check scrolling with long notes, keyboard traversal, Escape to dismiss the dropdown, readable high-contrast status text and stable layout at 100% and 150%. Confirm that actions remain visible when the window narrows. A changed design requires renewed approval.

**Approved by Almamu on 2027-01-01.** UI revision 01 covers states 01–23 on Windows, macOS and Linux (GNOME).

## Visual review · Revision 02

[Interactive guide](ui/review.html?state=25) · [Republished release comparison](ui/revision-02.png)

**Approved by Almamu on 2027-01-01.** UI revision 02 covers states 24–34 on Windows, macOS and Linux (GNOME). Keep the approved shell and the platform criteria above. Review each row on Windows, macOS and Linux GNOME at both scales.

| State | Expected behavior |
| --- | --- |
| 24 Newer installation | Name both tags. Latest targets the newer installed game. |
| 25 Republished release | Distinguish copies by date, availability and short digest. Block Play until a copy is chosen. |
| 26 Saved copy | Mark the saved copy and show matching cached notes. Play revalidates it without download. |
| 27 Replacement | Show the selected replacement, download size, current notes and retention message. |
| 28 Preference reset | Explain the reset without blocking normal use or starting the game. |
| 29 Offline downgrade | Show both tags and offline status together. Require Play offline. |
| 30 Missing offline pin | Keep the pin, disable Play and offer retry, import or selection. |
| 31 Closing safely | Show safe completion in progress with competing actions disabled. Exit without launching. |
| 32 Cached notes | Identify cached notes while checking for changes. Preserve selection and focus. |
| 33 Checking archive | Show pending validation without claiming the archive is trusted. Keep selection responsive. |
| 34 Published downgrade | Show the explicit choice to replace the newer installation and the required download. |

Record maintainer, date, revision and platform coverage here before continuing planning or implementation of changed views. Any further design change returns the affected views to review immediately.
