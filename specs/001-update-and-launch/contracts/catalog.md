# Edition and release catalogs

Generate metadata offline from reviewed original PC 1.0 US and PAL SLES-52541
v1.03 trees supplied by their owner. Never use an arbitrary installation as
reference data. Missing references block publication of that profile. Never
invent checksums or redistribute game files.

| File under resources/catalog/ | Contents |
| --- | --- |
| editions.json | Schema, profile ID, platform, revision, dependencies and profile path |
| pc/1.0-us.json | Base assets, identity anchors and eligible original destinations |
| ps2/sles-52541-1.03.json | Optional PS2 assets mapped to game destinations |
| releases/vX.Y.Z.json | Per-architecture archive digest, executable fingerprints, required runtime and managed inventories |

Each file record requires relative source and destination, nonnegative byte size,
64 lowercase hex SHA-256 characters, required flag, group and policy. Copy means
eligible after ownership checks. Validate requires a match. Preserve forbids mutation.
Exclude never authorizes a write. Reject unsafe paths, unknown schema versions and
duplicate destinations within a profile. Sort by profile, architecture and destination.
New editions using these rules require only reviewed records and fixtures.

## Matching and composition

1. Check unaffected PC 1.0 US anchors including data/gta.dat. Match size and digest
   at every required destination against the allowed composition. Folder markers
   alone cannot prove compatibility. Require a co-located sa_modern runtime.
2. Follow the [PS2 rules](https://github.com/Almamu/sa_modern/blob/main/docs/ps2-files.md).
   GTA3.IMG and GTA_INT.IMG must agree with the entire selected map group. Include
   DATA/MAPS except OCCLU*.IPL, TUNNELS.IPL and AUDIOZON.IPL. CUTSCENE.IMG,
   PLAYER.IMG and PLANTS.DAT may vary independently. Retain PC audio, movies,
   text, scripts and other PC-only inputs, subject to official fixes. Select case
   variants by content and active group on case-sensitive hosts. Reject mixed maps.
3. Apply official overlays separately, including the release's ps2/ fixes. Preserve
   active PS2 replacements when their PC counterparts are in an archive. Exclude
   those PC writes from the effective target and verify the resulting composition.
   Never flatten ps2/ into data/. Block ambiguous destination collisions at S16.
4. Identify versions by unique trusted executable and required release fingerprints.
   Unknown builds qualify for S08 only after independent base, runtime and conflict
   checks. Known required-file mismatches block play. For newer releases outside
   the bundled catalog, compare a receipt's archive digest with official release
   evidence and recheck actual files for version comparison. If evidence is
   inconclusive treat the version as unknown. Do not fetch archives for discovery.
5. Derive proposed writes from a verified player archive under approved layout rules.
   Skip identical bytes. Require a trusted prior per-file digest before replacing any
   existing destination, including eligible PC originals. Recheck immediately before
   mutation. Neither local receipts nor incoming bytes confer ownership. Missing
   trusted prior evidence blocks replacement at S16 until catalog refresh. Preserve
   unknown files and user modifications. New release files must pass path and policy
   checks even when the destination is absent.

## Maintenance

Start with v0.4.0 and v0.5.0 where compatible. Regenerate and review profiles from
verified release archives for each new tag before shipping a refreshed launcher
catalog. Retain older supported inventories. Verify reproducible output and fixture
matches. Normal builds use bundled metadata offline. This feature computes file
decisions without importing disc files or performing first installation.
