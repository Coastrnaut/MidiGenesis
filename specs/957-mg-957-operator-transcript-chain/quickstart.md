# Quickstart: operator transcript (MG-957)

`ctest --test-dir build/windows-msvc-ninja -C Release -R "^(evidence\.r7_op_transcript)$"`: expected
`r7_op_transcript: OK (...)`: the synthetic and dev sessions are byte-identical between the tools, and the verdicts on
the flipped-byte, reordered, dropped and appended copies are equal. Contract: contracts/transcript-files.md.
