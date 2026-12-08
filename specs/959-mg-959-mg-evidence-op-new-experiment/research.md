# Research: op new-experiment/freeze (MG-959)

## R1 Text files
- Decision: prereg.md, run.py and fixtures.json are written with LF line ends and UTF-8 (Python write_text on Windows
  would write CRLF? No: studio.py uses Path.write_text, which translates "\n" to os.linesep on Windows). Therefore the
  port writes CRLF on Windows and LF elsewhere, exactly as Python's text mode, so the hashes in the lock agree.
- Rationale: byte identity with the oracle on each platform.

## R2 Lock
- Decision: `json.dumps(lock, indent=2, sort_keys=True) + "\n"` through Path.write_text: canonjson Pretty with the
  platform line end applied (CRLF on Windows).

## R3 fixtures.json
- Decision: `json.dumps({"fixtures": []}, indent=2) + "\n"` = `{\n  "fixtures": []\n}\n` with the platform line end.

## R4 Lint seam
- Decision: `lintExperiment` returns an empty array; MG-959b replaces its body (tasks named in tasks.md as MG-959b).

## R5 Skill
- Decision: steps 1 and 5 of .claude/skills/r6-new-experiment/SKILL.md call `mg_evidence op new-experiment|freeze`;
  the skills checks (tests/r6/operator/skills) are run to confirm they still pass.
