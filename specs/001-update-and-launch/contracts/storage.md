# Settings, storage and migration

## Resolve locations before work

Build with `-DLAUNCHER_DISTRIBUTION=portable`, `installed` or `package-managed`.
Embed the variant at build time and reject unknown values. Portable defaults to
portable mode. The other two default to installed mode. Only package-managed
builds delegate updates to the package manager. Exports carry the standalone
portable payload. A storage switch never changes the update owner. Use the
launcher distribution location, outside the outer macOS app bundle. Load committed
user selection first. Only a confirmed portable-to-installed migration changes
that choice. Never infer mode from writable permissions or working directory.

| Host | Installed preferences | Persistent user data | Disposable data |
| --- | --- | --- | --- |
| Windows | AppConfigLocation | AppLocalDataLocation | CacheLocation |
| Linux GNOME | XDG_CONFIG_HOME or ~/.config | XDG_DATA_HOME or ~/.local/share | XDG_CACHE_HOME or ~/.cache |
| macOS | Per-user Preferences | Per-user Application Support | Per-user Caches |

Resolve native application-specific directories under stable identity sa_modern,
adding the application component only once. Honor host overrides and ignore relative
XDG values. Never store archives, recovery evidence or settings in disposable cache.

- Installed mode derives Game/Runtime, Archives and state from durable
  user data. Only the original game data source is a configurable path. No picker
  for internal destinations. Import and export selections are operation-local.
- Portable mode resolves settings, Archives, Game and state relative to its
  writable distribution folder. Permit a different Game subdirectory within that
  boundary. Moving it never reuses saved absolute internal paths. Do not write
  into bundles or package-owned locations. V24 reports an unwritable portable
  root when a write is needed. Permit a verified read-only launch when safe.
- Each attempt pins directory identities for authorized roots. Validate containment
  through every mutation. Disallow overlapping source and output trees except
  explicitly reserved launcher subtrees excluded from game discovery. Never
  follow aliases into another account or out of an authorized root.

## Selection and persistence

Check explicit choice first. If missing, use V03 without replacing it. Otherwise
combine existing managed roots, working folder, portable candidates and supported
host installation records. Deduplicate by filesystem identity. Validate required
source assets before any game changes. No matches leads to V03, several to V04,
one to automatic continuation. Never adopt manual executable files.

Settings are a draft of mode, original source, portable-only relative destination,
supported build choice and typed game options. Save validates compatibility and
commits preferences atomically, then rechecks. Reset proposes detected values.
Cancel discards edits. An invalid override cannot replace working preferences.
No free-form shell commands or overrides of controlled data paths. A settings
request blocks handoff until fresh validation. Never change launch options because
a new scan returned different defaults.

## Migration to installed mode

V06 shows resolved roots, scope and required space. Lock affected locations in
stable order, preflight each volume, reject unrelated collisions and preserve
identical verified packages. V07 copies settings (including the selected path), runtime and every
archive to private destination staging. Verify identities and content, then
publish the new installation and preferences before committing the source's
mode selection last. Keep the portable source intact. No cross-volume rename
assumption. On interruption, validate the commit record, resume or reverse
only owned work and leave the old mode selected until success. V08 retries or
cancels without changes to the source files. Repeated recovery must be safe.

Never transfer player assets or legacy data copies. Reconnect absent external paths with V03.

Installed-to-portable [export](transfer.md) never changes the active mode.
