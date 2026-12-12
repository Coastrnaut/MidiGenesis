# Research: MG-1139

## R1 Where the limit is hit
- Deepest staging files: `verify/renders/rev_<36-char uuid>.notes.json` (51 chars name) and `verify/assets/<asset
  name up to 100>`; the snapshot `<20-char stamp>-<8 hex>/backup.sqlite` plus SQLite's `-journal`.
- With `.mgarchive-staging-XXXXXXXX` (27 chars) the render path adds 1+27+1+6+1+7+1+51 = 95 characters to the folder:
  155 + 95 = 250 plus a drive-relative difference; the e057 parity folder in deep worktrees passes 260.

## R2 Options
- Decision: temporary-folder staging only when needed (Windows). Rationale: no change for short paths; no long-path
  prefix handling in SQLite, Qt or std::fstream.
- Rejected: `\\?\` prefixes everywhere (many call sites, the store opener and reports would see prefixed paths);
  shorter staging names only (gains ~20 characters, not enough for 200-character folders).

## R3 Budget
- Decision: suffix = 1 + staging name + max("/verify/assets/" + longest asset name, renders ? "/verify/renders/" + 51
  : 0, "/" + 25-char snapshot folder + "/backup.sqlite-journal"); switch when absolute(staging) + suffix >= 259.

## R4 Partial file name (found in implement)
- Finding: with the staging folder moved, a 232-character folder still failed with ws.archive.io at "the archive file
  cannot be created": the partial `.<name>.partial-XXXXXXXX` beside the target adds 17 characters to the target name.
- Decision: on Windows, when the usual partial path reaches 259 characters, the partial takes the short name
  `.mga-XXXXXXXX` in the same folder (same volume for the hard link or rename). Short paths keep the old name.
