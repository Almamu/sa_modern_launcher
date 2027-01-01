# Storage and setup verification

On 2027-01-01 the Linux targeted CTest run passed 27/27, including two account
profiles, relocation, mode defaults, source deduplication, picker cancellation,
installed path restrictions and migration. A failing empty-source migration
revealed that reading an absent JSON key mutated the receipt. A const lookup
fixed this. Retry after cancellation and a destination conflict preserved the
original preferences and changed mode only on success.

The publication fixture copied three synthetic archives and a launcher, excluded
a private decoy, rejected a nested or occupied folder and left no executable on
cancellation. Full installed-payload verification and real cross-volume interruption
are separate acceptance checks. The Linux read-only source harness checked 405
required paths on player media, including mixed-case audio paths.
