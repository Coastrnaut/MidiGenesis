# Quickstart: MG-737 validation

Prerequisite: a Release build (studio hosts in build/windows-msvc-ninja/Release or build/windows-msvc/Release).

```text
ctest --preset agent-ninja-release -R "^governance\.r6_operator_transcript_(schema|chain|redaction)$" --output-on-failure
ctest --preset agent-ninja-release -R "r6_operator_(wrapper|exit)" --output-on-failure
```

Expected: `r6_operator_transcript_schema: OK`, `r6_operator_transcript_chain: OK (... tamper cases)`,
`r6_operator_transcript_redaction: OK (... shapes)`; the MG-729 tests keep passing.

By hand: `python -I scripts/experiments/studio.py op studio info --input song.json --session demo --sessions out/tmp
--bin <bin>` then `op verify --session demo --sessions out/tmp --chain` -> `verified`; delete a line of
transcript.jsonl -> `chain_broken` at that line. See contracts/transcript-v1.md.
