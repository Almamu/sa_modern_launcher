# Player data and edition catalog

Generate metadata offline from reviewed original PC 1.0 US and PAL SLES-52541
v1.03 trees supplied by their owner. Never use an arbitrary installation as
reference data. Missing references block publication of that profile. Never
invent checksums or redistribute game files.

| File under resources/catalog/ | Contents |
| --- | --- |
| editions.json | Schema, profile ID, platform, revision, dependencies and profile path |
| pc/1.0-us.json | Base assets, identity anchors and required game paths |
| ps2/sles-52541-1.03.json | Optional PS2 assets at game-relative paths |

Only these edition resources ship with the launcher. Each entry supplies safe
paths relative to the game folder, reference size and SHA-256, requirement,
group and policy. Reject unknown schema versions and ambiguous required paths within
one selected tree. Reference digests describe clean assets. Live observations describe the selected folder only.

## Eligibility

1. Require readable, nonempty regular files for the PC data paths marked required.
   Exclude the retail executable, runtime libraries, private settings, saves and the launcher
   state directory. Never import an unmanaged executable as a launch candidate.
   A changed size or digest alone does not disqualify an input. Keep observations read-only. Never restore clean bytes over mods.
2. Follow the [PS2 rules](https://github.com/Almamu/sa_modern/blob/main/docs/ps2-files.md).
   GTA3.IMG and GTA_INT.IMG must agree with the entire selected map group. Include
   DATA/MAPS except OCCLU*.IPL, TUNNELS.IPL and AUDIOZON.IPL. CUTSCENE.IMG,
   PLAYER.IMG and PLANTS.DAT may vary independently. Retain PC audio, movies,
   text, scripts and other PC-only inputs, in their original form. Select case
   variants by content and active group on case-sensitive hosts. Reject
   demonstrably mixed or incomplete map groups. Unknown checksums alone do not
   establish a mixed map. Never infer a PS2 installation from a modified PC file.

3. Leave extra game data and mods entirely to sa_modern. Do not enumerate
   additional files for import, select plugins, or enforce a mod format list.
   Never execute a discovered binary as the managed game.

## Direct handoff

Inspect required paths in place. Pass the selected root through the
[launch contract](release.md). Recheck folder identity and required assets
before spawn, including after Settings, repair or an explicit offline choice.
A missing folder leads to V03. Missing required data or a proven incompatible
group leads to S10. Preserve the installation until the player reconnects it.

Switching folders invalidates prior observations. Never create a managed data
tree, synchronize, link, retire, back up or export player assets. Keep legacy
copies untouched. An overlapping runtime path is resolved by sa_modern.

## Maintenance

Generate reproducible edition profiles only when adding or correcting supported
base media. Test clean and modified fixtures independently. New game release tags
require no catalog generation. The [package contract](release.md) governs them.
