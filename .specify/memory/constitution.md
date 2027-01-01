<!--
Sync Impact Report
Version change: 4.0.0 → 5.0.0
Modified principles: III and XI. Player data remains in place.
Approved by Almamu on 2027-01-01. Direct use avoids stale mods and duplicate storage.
Existing installations retain their selected source and all previous files.
Migration transfers the reference only. Reconnect unavailable sources.
Affected UI 05 views require separate review before planning resumes.
-->

# sa_modern Launcher Constitution

## Core Principles

### I. Guided Installation

On first startup, the launcher MUST attempt to detect the game directory, any existing
sa_modern installation, and applicable launch settings. Users MUST be able to review and
edit every detected setting during setup and at any later time. If detection finds no
match or multiple candidates, the launcher MUST allow manual entry or selection.
The launcher MUST preserve user choices across restarts, updates, and subsequent scans
until the user changes or resets them.

The launcher MUST validate the selected game directory and required prerequisites before
changing game files. Starting from a supported base game, users MUST be able to install
sa_modern without manually copying files or editing configuration. If a prerequisite is
missing, the launcher MUST identify it and explain how to proceed.

### II. Repeatable Game Updates

The launcher MUST default to official sa_modern GitHub Releases. Release checks, prebuilt
downloads, and release source builds MUST use only releases and their assets from the
official sa_modern repository. Reusing an authenticated copy of an official release
asset under Principle XI keeps the same source. The launcher MUST distinguish the
latest locally available version from the latest published version when offline.

Wherever source builds are supported, users MUST be able to opt into building from the
official repository's `main` branch to run changes before a release. For each such build,
the launcher MUST resolve the latest `main` commit, build that exact revision, and record
the installed commit ID. Update checks for this mode MUST compare the installed commit
with the current tip of `main` independently of release publication.

Only the user may switch between releases and `main`. If the selected source is unavailable,
the launcher MUST report the failure without switching sources or trying a mirror.

The launcher MUST determine which managed files differ from the target build and apply
updates without requiring a fresh installation. Reapplying the same build to an intact
installation MUST leave game files and settings unchanged. A version label alone MUST NOT
count as proof that an installation is complete.

### III. User Data Protection

The launcher MUST check player assets in place and pass the selected game folder
directly to sa_modern using the supported launch convention. The launcher MUST
NOT copy, link, synchronize, modify, remove or redistribute player assets, even
during recovery, migration or export. Only the game resolves overlapping paths.
Protect existing legacy copies and never silently substitute them for a missing
source. This boundary governs launcher operations independently of game writes.

The launcher MUST preserve saves, user settings, and unrelated mods during installation,
updates, and repair. It MUST distinguish files it manages from unfamiliar or locally
modified files. If a conflict requires replacing or moving a user's file, the launcher MUST
explain the change, obtain consent, and provide a way to restore the original.

### IV. Clean Launch Environment

Before starting the game, the launcher MUST check the files, working directory, and runtime
settings required by the selected build. It MUST isolate known conflicts or block launch
and explain how to resolve them. Launch-specific environment changes MUST stay scoped to
the game process and its children so other applications and game installations are unaffected.

### V. Recoverable Failures

An interrupted or failed operation MUST leave the previous working installation usable
or provide a safe retry or repair path before launch. The launcher MUST identify the failed
step, report whether the game can still run, and give the user a concrete next action.
It MUST NOT report success while required files remain missing or invalid.

### VI. Platform Support and Conventions

Windows, Linux, and macOS are primary targets. Users MUST be able to complete first-run
setup, install, update, repair, and launch sa_modern on each platform.

The launcher MUST follow the host platform's conventions for menus, keyboard shortcuts,
file dialogs, and window behavior. It MUST honor filesystem permissions and path
semantics, use the storage policy for the selected mode in Principle XI and select
a compatible executable for the host, whether downloaded or built locally.

### VII. Unattended Linux Builds

Linux distributions differ in their available libraries and toolchains. The launcher MUST
let Linux users build sa_modern locally for installation and updates, even when a prebuilt
executable is available. The same unattended workflow MUST support both official release
sources and the user's explicit choice of `main` under Principle II.

Once the user starts a local build, the launcher MUST check dependencies, fetch the source,
configure and compile the game, verify the result, and install it without further input.
The only permitted manual step is installing missing build dependencies. The launcher MUST
identify those dependencies, explain how to install them, and resume automatically when
they become available. If installation would overwrite a protected file without consent,
the launcher MUST stop safely under Principles III and V.

### VIII. Launcher Self-Updates

Standalone launcher installations MUST check for and install updates exclusively through
GitHub Releases in the official `sa_modern_launcher` repository. The launcher MUST use a
compatible asset from a stable release tagged on its `main` branch. The game source selected
under Principle II MUST have no effect on launcher updates.

If the release or compatible asset is unavailable, the launcher MUST report the problem
and keep the installed version usable. It MUST NOT fall back to branch builds, workflow
artifacts, mirrors, or the game's repository.

### IX. Linux Package Manager Support

The project MUST support launcher installation and upgrades through the native package
manager of each approved Linux distribution. Before work begins, project developers MUST
approve and record the specific distribution and package source. Approval does not extend
to other distributions that share a package manager or derive from the approved one.
An Ubuntu PPA is an example of a possible source and requires its own approval.

For package-managed installations, the launcher MUST leave upgrades to the package manager
and MUST NOT replace package-owned files through its self-updater. This preserves the
package manager's record of installed files and versions. Game updates and local builds
remain governed by Principles II and VII.

### X. User Interface Specification and Validation

During `$speckit-specify`, every new or changed user interface MUST be designed and
visually reviewed, including individual controls, messages, and transient states. The spec MUST
include or link to labeled mockups or prototypes for each affected operating system. Shared
interfaces require Windows, Linux, and macOS views. Linux views MUST identify the desktop
environment shown so reviewers can assess its conventions.

The guides MUST show each affected state with representative text, layout, controls, and
available actions, including progress, warnings, errors, and recovery where applicable.
The specification MUST define acceptance criteria for each state and platform. A project
maintainer MUST validate the guides against those criteria and platform conventions,
then record approval in the specification with the reviewer's name, date, and approved
design revision.

Until every affected state and platform has recorded approval, the specification MUST
remain pending UI review. Contributors MUST NOT mark it ready for planning, invoke
`$speckit-plan`, or start planning by other means. If the design changes, contributors
MUST update the specification and obtain fresh approval for the affected views before
planning or implementation continues.

### XI. Portable and Installed Operation

The launcher MUST support both modes on Windows, Linux and macOS. A standalone
portable distribution MUST default to portable operation. Conventional installers
and package-managed distributions MUST default to installed operation. The launcher
MUST identify the active mode and MUST NOT silently change it because a path is
unwritable, an update runs or the working directory changes.

- **Portable** — Keep launcher-owned settings, archives, managed runtime
  and recovery state in a movable writable folder beside the launcher, outside
  signed application bundles. Store internal paths relative to that folder. Moving
  it MUST preserve usable settings and files. Allow the user to locate unavailable
  external sources again without losing the installation.
- **Installed** — Use platform-standard per-user configuration, persistent data and
  disposable cache locations. Keep the managed runtime in standard per-user storage.
  Only the external game data path is configurable in installed mode. Never require runtime writes to the application bundle,
  package-owned directories or another user's profile.

Both modes MUST preserve every successfully verified sa_modern release archive
downloaded by the launcher, including older versions and other host architectures.
Keep the exact asset identity, release metadata and corresponding checksum evidence
with each archive. Retained archives are persistent data. Only the user may remove
them. Updates, migration, rollback, cleanup and low disk space MUST NOT evict them.
Cleanup may remove incomplete transfers and transaction-owned temporary files when
recovery no longer needs them. On insufficient space, explain the shortfall.

Users MUST be able to transfer the archive collection between installations and
modes independently of player-owned game files, preferences, credentials and saves.
Before reuse, verify the package against the exact entry in the official release's
`SHA256SUMS`. On a new machine the expected digest MUST be independently trusted,
for example through a separately verified official checksum or authenticated
release metadata. A copied archive and checksum file alone cannot prove origin.
If verification is unavailable, preserve the files and explain how to establish
trust without executing unverified content.

Prefer a matching verified local package before downloading it again. With no
network, users MUST be able to install the newest compatible locally verified
stable release, repair the installed version from its matching package and play
a verified installation after acknowledging that updates could not be checked.
Never downgrade automatically or switch the selected source. If no eligible
package exists, identify what the user must supply or download. These rules
allow offline use while preserving official-only release sourcing.

## Installation and Launch Criteria

For supported releases and builds from `main`, the project MUST document the compatible
base game, required files and integrity checks, launch settings, and known conflicts.
Installation, update, repair, and launch checks MUST use the same criteria so a successful
update cannot leave the launcher applying obsolete requirements.

Existing installations MUST remain discoverable when the launcher is upgraded.
Before changing storage modes, explain which files will be copied or moved and
require explicit user selection. Preserve the original installation and archive
collection until the destination is verified. A failed migration MUST allow retry
without loss of settings, saves, modified files or retained packages.

## Verification

- On each platform, switch between two game folders and launch with a modified
  asset. Verify the child uses the selected path and the launcher performs no
  player asset writes or copies during installation, repair or transfer.

Changes to setup, builds, installation, update, repair, launch, or platform integration MUST include
reproducible checks for the affected workflows. Run them on each affected platform and
record the operating system, starting state, expected outcome, and observed result.

- Before accepting any UI change, reviewers MUST compare screenshots of the running
  interface on each affected platform with the approved guides. Verify legibility,
  layout at supported display scales, keyboard navigation, visible focus, and platform
  conventions. Record evidence and results for each state and platform in the pull request.
  Acceptance MUST wait until failed checks pass and any design deviations receive approval.
- On all three platforms, move a portable copy to a different path, start it from
  another working directory and test an installed copy under two user accounts.
  Verify per-user isolation, persistence, read-only application directories and
  an actionable error for an unwritable portable folder.
- Transfer multiple versions and architectures between modes without player files.
  Test offline first installation with independently verified evidence, same-version
  repair and explicit offline play. Reject a substituted package and checksum pair.
  Verify no repeated download for matching assets and no archive loss after update,
  rollback, interrupted migration, cleanup or insufficient space.
- Before each launcher release, verify setup, installation, update, repair, and launch on
  Windows, Linux, and macOS. Check asset selection, executable permissions, storage locations,
  and desktop interactions against each platform's conventions.
- On each primary platform, verify that an older standalone launcher updates from an official
  launcher release in both game update modes where supported. Verify that a tag without a published
  release, a prerelease, and a missing platform asset cannot trigger an unsupported update.
- For each Linux package source, verify prior developer approval for that distribution.
  Test installation and upgrade through its package manager and confirm that the launcher
  leaves package-owned files untouched when a newer GitHub Release is available.
- On Linux, verify that a local install and update produce a launchable game without prompts.
  Repeat with a missing build dependency and verify that installing it alone resumes the build.
  Simulate a compilation failure and verify that the previous installation remains usable.
- For first startup, check detection with zero, one, and multiple matches. Verify that
  users can override detected settings and that their choices survive a restart and an update.
- For installation, check a supported game directory and an invalid target. Verify that
  rejection leaves the invalid target untouched.
- For updates, check an older release, a repeated update, and an interrupted update followed
  by recovery. Verify that saves and user settings survive each case.
- Verify that release mode uses only official sa_modern GitHub Releases. Simulate an
  unavailable release, a missing asset, and an unreachable `main` branch in their respective
  modes. Verify that none triggers a fallback.
- Opt into the game's `main`, build and launch the game, then advance it without publishing a
  release. Verify that the launcher detects the change, builds and launches the new
  revision, and records the correct commit ID. On Linux, verify both builds run unattended.
- For launch, check a working installation and a known conflict. Verify that the game starts
  in the expected environment and that resolving the conflict preserves unrelated files.

## Governance

This constitution governs project decisions. Feature plans MUST identify applicable
principles and how they will be verified. Before merging a change, reviewers MUST check
the evidence against those principles and resolve any violations.

The launcher repository MUST follow Gitflow. The `develop` branch integrates all changes,
and `main` holds stable releases. Contributors MUST start each change on a separate branch
from `develop` and submit it by pull request to `develop`. Direct commits to `develop` or
`main` are prohibited.

For each stable release, maintainers MUST promote verified changes from `develop` to `main`
through a release pull request, tag the resulting commit on `main`, and publish the
launcher assets in a GitHub Release for that tag.

Amendments MUST document the proposed rule, rationale, and impact on existing installations
and workflows. A project maintainer MUST approve the amendment before adoption. Record the
new version and amendment date upon adoption and retain the original ratification date.

Use a major version for incompatible changes to principles or governance, a minor version
for new principles or materially expanded guidance, and a patch version for clarifications
that leave obligations unchanged.

**Version**: 5.0.0 | **Ratified**: 2026-12-31 | **Last Amended**: 2027-01-01
