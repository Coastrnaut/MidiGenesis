# Research: operator transcript (MG-957)

## R1 Byte identity
- Decision: records use canonjson CompactAscii (studio.py `canonical`: sort_keys, (",", ":"), ensure_ascii); session.json
  uses Pretty without its final newline; catalog.json and scratch-state.json use Spaced; chain-head.txt is ASCII with no
  newline. Files studio.py writes with Path.write_text (session.json, catalog.json, scratch-state.json) get the platform
  line end for every "
" (CRLF on Windows: session.json is multi-line); write_bytes files (transcript, plan.json,
  blobs, inputs.jsonl, rejected.jsonl) stay LF.
- Rationale: the head hash and every link depend on exact bytes.

## R2 Changed-file detection
- Decision: a file counts as written by the child when its (size, last write time) pair changed or is new, comparing
  snapshots before and after the child (studio.py `files_in` with st_mtime_ns); the time uses the file clock's count,
  only compared for equality.

## R3 Sorted scratch listing
- Decision: inputs.jsonl lists placed files in Python's sorted Path order (part by part, case-folded on Windows);
  scratch-state.json keys are sorted by the JSON writer.

## R4 Verify
- Decision: `op verify` calls `verifyTranscript(<session dir>, {repo}/<schema file>, --chain or --schema)`, the MG-908
  port already proven against studio.py (evidence.r7_transcript); the operator adds the session checks (name, exists).

## R5 Dev sessions
- Decision: recorded by the test (no committed dev transcripts): studio info, snapshot to scratch/x.mid, a failing info,
  an unknown command (rejected), an operator-placed scratch file before a studio call, and the E93 plan and run on the
  planted runner root; clock 2026-01-01T00:00:00Z, seed 7.
