# Research: MG-3070

- **R1 Driver**. Decision: run the workspace command line in-process (`mg::wscli::run`), as `test_ws_cli` does.
  Rationale: the guide's steps are command-line steps; in-process runs are fast and need no executable path.
  Alternatives: a CMake script calling `midigenesis_ws`; rejected because hashing folders and parsing JSON in CMake is
  long and hard to read.
- **R2 Damage**. Decision: overwrite 4 KiB at offset 8192 of the database, the damage the MG-335 health test uses.
  Rationale: it is known to be reported as damaged (exit 5) while the file still opens. Alternatives: truncation;
  rejected because the file may not open at all and later steps would have nothing to read.
- **R3 Backup location**. Decision: the default backups folder inside the song folder. Rationale: it is what the guide
  and the studio use, and it makes the "keep the folder" check cover the backup too. Alternatives: a separate root;
  rejected as less faithful to the guide.
- **R4 Library identity**. Decision: build the library over r1 before the damage; resolve over r1 and r2. Rationale: it
  is the situation the guide describes (two copies with one identity). Alternatives: `library opened`; rejected because
  it needs a studio session record.
- **R5 Guide drift**. Decision: read the guide file given as the program argument and check the restore section names
  each command run. Rationale: FR-008, without adding a docs check. Alternatives: an `mg-verify` block; rejected because
  damaging a file is not expressible there.
