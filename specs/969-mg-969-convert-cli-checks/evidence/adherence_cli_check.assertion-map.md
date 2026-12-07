old: tests/scripts/adherence_cli_check.py assertions: 28 new: tests/scripts/adherence_cli_check.cpp
guard: old=if(Python3_EXECUTABLE) new=none (tests/brief_adherence.cmake; TIMEOUT 300 kept; runs in every preset, core-only included, as core.brief_adherence does)

Counting rule (research R6): one site per `fail(` call (16 sites: lines 32, 46, 54, 57, 59, 61, 67, 70, 73, 77, 84,
87, 102, 104, 107, 109), with line 102 counted once per entry of the planted refusal list (lines 92-97: `102.1`..
`102.6`), plus the raising steps of the old check: the project read (47), the three `json.loads` of a brief result
(55, 68, 85), the `json.loads` of the prompt form (76) and the `doc[...]` / `part["items"]` lookups (KeyError, counted
once at line 29). Line 77 holds one `fail` on a two-part
condition; the new program checks the parts in the same order (`77.1` exit code, `77.2` hard violations). The old check
stopped at the first failure (`fail` exits); the new program does the same (first failure prints
`adherence_cli_check: FAIL <message>`, exit 1). Subject: the real `midigenesis adherence` and `generate` (processes
only); the project hash uses the test-only sha256. Per-call timeout 240 s kept.

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 29 | `part["items"]`, `doc[...]`, `ex["region"][...]` lookups (KeyError / TypeError raised) | structure | ADH-022 | equivalent |
| 32 | "no item " + constraint | good | ADH-001 | exact |
| 46 | "generate rc=%d %s" | generate | ADH-002 | exact |
| 47 | `proj.read_bytes()` before the briefs (raised when the project is missing) | generate | ADH-023 | equivalent |
| 54 | "good brief rc=%d %s" | good | ADH-003 | exact |
| 55 | `json.loads(out)` of the good brief result (raised on non-JSON) | good | ADH-019 | equivalent |
| 57 | "schema/source " + out[:200] | good | ADH-004 | exact |
| 59 | "matching brief reported a hard violation" | good | ADH-005 | exact |
| 61 | "tempo not satisfied" | good | ADH-006 | exact |
| 67 | "bad brief rc=%d %s" | bad | ADH-007 | exact |
| 68 | `json.loads(out)` of the bad brief result | bad | ADH-020 | equivalent |
| 70 | "mismatching tempo not reported" | bad | ADH-008 | exact |
| 73 | "excluded role without region" | bad | ADH-009 | exact |
| 76 | `json.loads(out)` of the prompt form (raised on non-JSON) | prompt | ADH-024 | equivalent |
| 77.1 | "prompt form rc=%d" (rc != 0) | prompt | ADH-010 | exact |
| 77.2 | "prompt form rc=%d" (`["prompt"]["hard_violations"]` truthy) | prompt | ADH-025 | exact |
| 84 | "mgl brief rc=%d %s" | mgl | ADH-011 | exact |
| 85 | `json.loads(out)` of the MGL brief result | mgl | ADH-021 | equivalent |
| 87 | "mgl brief " + out[:300] | mgl | ADH-012 | exact |
| 102.1 | "args %r rc=%d expected %d (%s)": `()` -> 2 | refusal | ADH-013.1 | exact |
| 102.2 | `(proj,)` -> 2 | refusal | ADH-013.2 | exact |
| 102.3 | `(proj, --brief, good, --prompt, x)` -> 2 | refusal | ADH-013.3 | exact |
| 102.4 | `(proj, --brief, missing.json)` -> 3 | refusal | ADH-013.4 | exact |
| 102.5 | `(missing.mgproj, --brief, good)` -> 3 | refusal | ADH-013.5 | exact |
| 102.6 | `(proj, --brief, unknown.json)` -> 5 | refusal | ADH-013.6 | exact |
| 104 | "unknown field not named" (stderr names adherence.brief.field) | refusal | ADH-014 | exact |
| 107 | "usage does not list the adherence verb" | refusal | ADH-015 | exact |
| 109 | "the project changed" (sha256 before == after) | unchanged | ADH-016 | exact |

Equivalent rows: the old check raised (traceback, exit 1, no OK line) on a non-JSON result, a missing field, a field of
the wrong type or an unreadable project; the new program prints one `adherence_cli_check: FAIL <message>` line at the
same step and exits 1. Brief files keep the old bytes: `json.dumps` spelling of the two JSON briefs (", " and ": ")
and the MGL brief written as a text file (CRLF on Windows, as Python's write_text wrote it). Python truthiness is kept
for `hard_violations` (a number or a list), `satisfied` and `note_ids`.
