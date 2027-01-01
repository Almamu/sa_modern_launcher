# Release library and independent transfers

## Package identity and provenance

Use a versioned manifest carrying the official repository, stable tag, release
and asset IDs, host, CPU, exact filename, length, SHA-256 and exact SHA256SUMS
evidence. Reject malformed, conflicting or unknown schemas. Import metadata
is descriptive only. Reconstruct official lookup requests from validated
identity. Never follow URLs or execute instructions supplied in a manifest.

1. Rehash actual bytes. Require exactly one matching checksum row and equality
   with the independently trusted digest and any supplied official asset digest.
2. On the originating host, compare against protected evidence established at
   verified acquisition. Otherwise use V13 and independently fetch the exact
   official stable release or accept the user’s separately obtained 64-hex-digit
   official SHA-256 for the displayed release, platform and filename. Never prefill
   it from transferred metadata. Verify confirms the user compared the
   stable tag, host, CPU and exact filename against the official published stable
   release. Reject inconsistent tag/filename/host combinations. Do not trust
   transferred IDs or stability flags. Until confirmed online resolve by verified
   tag and filename, then pin official IDs. Keep unconfirmed items out of offline
   selection. Independent offline confirmation requires no network. Mismatch leads to V14. Cancel preserves the input.
3. Before trusting runtime contents, derive a canonical inventory from this
   verified archive. Bind stable identity and sorted file records including
   types, modes, targets and digests to an independent local protected reference.
   Windows uses current-user local-machine credential persistence, macOS a
   non-synchronizing device-local Keychain item and Linux a host-bound user
   secret store. Require an authenticated host binding. Never assume a portable
   file, machine name or synchronized secret proves local trust.
4. If protection is unavailable or locked, use independently verified archive
   evidence for this session only. Recheck on subsequent runs. Block play when neither independent proof nor a verified
   archive establishes integrity. Apply the following rules after base checks. Never authorize
   changes to foreign files based on an inventory or receipt alone.

| Package | Runtime | Decision |
| --- | --- | --- |
| Verified | Matches derived inventory | Normal startup subject to lookup outcome |
| Verified | Missing managed files | Repair safely, recheck, preserve edits and block unresolved conflicts |
| Missing or damaged | Complete scan matches protected proof | Explicit play or retrieve the original package |
| Missing or damaged | Proof absent or scan fails | Block play. Offer original package retrieval or import |
| Present without trust | No independent runtime proof | Require V13 verification or block play |

A verified archive establishes expectations only. Always check actual runtime
files before execution. A failed online check always requires explicit play.

Select the highest compatible locally verified stable numeric version only for
offline first install. For an existing installation repair only its exact identity.
Check retained bytes before fetching anything. Store packages by unique asset
identity and digest, with original name preserved. Exact verified duplicates
are no-ops. Reject substitutions for a pinned identity. Rehash existing bytes before classifying a collision.
If damaged, verify a staged replacement against the independently pinned original
identity and digest. Preserve damaged bytes separately. Journal the move and
publication so retry or rollback preserves both evidence and recoverable files.
Never let conflicting input redefine a pinned identity. Record a successfully
verified package durably before runtime activation. Neither rollback nor cleanup
may delete verified packages, including unselected architectures or old versions.

## Archive-only transfer (V09–V15)

Export selected verified packages, their manifests and sums into a user-selected
folder. Import checked regular files without path escapes or overwrites. Validate
each package independently and report added, rejected and skipped counts. Preserve
already completed transfers on cancellation. Exclude the launcher, player files,
personal paths, preferences, credentials, protected references and saves.

## Portable export from installed Settings (V26–V28)

Keep the installed mode, source contents and package-manager ownership intact.
Choose a fresh empty writable destination outside all source trees. Show space
for all components and verify the destination identity again before publishing.

| Component | Boundary |
| --- | --- |
| Launcher | Trusted standalone distribution for the current host with declared dependencies. Verify against the packaging manifest. |
| Runtime | Only files verified against the installed package inventory. Exclude unrelated additions even inside runtime. |
| Archives | Every retained verified version and architecture with evidence. Stop and identify unverified entries before claiming complete export. |
| Portable state | Fresh portable defaults and relative paths. No player data, personal settings, saves, machine-specific paths, credential records or transferred trust. |

Windows includes the Qt platform plugin, deployment tree and dependent DLLs.
macOS preserves the complete signed app, internal framework links and signatures.
Linux uses a relocatable launcher with documented system ABI prerequisites and
relative private-library lookup. Reject developer-only runtime references.
Package-managed distributions must provide a redistributable standalone payload
during packaging. Never sweep system directories or convert the installed binary
into a self-updater. Missing payload is a packaging failure.

Stage privately on the destination volume. Keep the executable entry point
unpublished until all other files and portable mode metadata pass readback checks.
Publish with a guarded no-replace operation. Reject unexpected destination changes.
Failure leaves no runnable partial copy. Cleanup may remove only incomplete owned
staging. Retry validates existing completed work. On first start resolve local
player assets and reestablish trust independently before executing the game.
