# Research: op new-experiment/freeze (MG-959)

## R1 Text files
- Decision: studio.py writes prereg.md, run.py and fixtures.json with Path.write_text, which turns "
" into the
  platform line end (CRLF on Windows, LF elsewhere). The port writes the same text with the same translation, so the
  files and the hashes in the lock agree with the oracle on each platform.
- Alternatives: always LF (rejected: the Windows locks would differ from studio.py's).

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
