# Research: MG-2561

## R1 Report versioning
- Decision: new schema `mg.studio.baseline.v2`; the checker dispatches on schema.
- Rationale: the two recorded MG-542 baselines and the r6-276 parity record stay valid byte for byte.
- Alternatives: optional fields in v1 (rejected: a v1 report without growth could not be refused, so AC-1's planted reversion would pass).

## R2 Memory figure
- Decision: `platform::processMemory().workingSet` and `.privateBytes` (current, not peak).
- Rationale: peaks never fall, so they hide trimming and inflate early growth; the seam exists on Windows, Linux and macOS.

## R3 Durable edits
- Decision: apply + flushAutosave per edit in one session, deterministic velocity rule; the final song hash is the output hash.
- Rationale: matches the "many edits" journey a person makes; the hash proves the edits happened.

## R4 Claim
- Decision: `claim.status` measured|withheld from `loaded_host`; reason names both load figures; `--baseline` refuses withheld.
- Rationale: AC-2 asks for an explicit mark plus refusal of claims from a loaded run; generic metadata alone was judged insufficient.

## R5 Test boundedness
- Decision: ac01 runs one child (edit_growth only, 6 edits step 2) and asserts structure; checker cases use planted files.
- Rationale: no timing or memory amount is asserted, so the test cannot flake on a loaded host.
