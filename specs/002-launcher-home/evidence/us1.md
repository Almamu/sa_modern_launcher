# Default version and Play

The three-target Linux Release checkpoint passed home_catalog, home_workflow and home_replay. The fixtures use synthetic packages and a native child recorder. Counts below are from the Linux x86-64 run on 2027-01-01. Archive byte counts exclude JSON metadata and checksum text.

| Action | Archive bytes | New children | Observed |
| --- | ---: | ---: | --- |
| Open, dismiss Settings and refresh | 0 | 0 | v1.3.0 and notes available. The runtime directory did not exist before Play. |
| Play after remote ID changed | 0 | 0 | Returned to review. |
| Refresh, Play and acknowledge modified source files | 4,556 | 1 | The selected v1.3.0 archive was verified and installed. The recorder used the separate source folder and the launch adapter received the windowed option. |
| Duplicate Play | 0 | 0 | Same attempt could not claim another child. |
| Reopen and check with v1.2.0 as highest published | 0 | 0 | Latest still displayed the verified v1.3.0 installation. |
| Play the newer installation | 0 | 1 | The receipt and running version stayed at v1.3.0. |

The default path takes one Play action. The fixture uses intentionally modified assets so it also requires Continue. The catalog test covers malformed and incomplete pagination, incompatible releases and changed, empty, missing and inert notes. The presentation replay checks long text, progress, keyboard actions and stable geometry. The suite uses synthetic release responses and never starts a real game.
