# Quickstart: operator replay (MG-958)

`ctest --test-dir build/windows-msvc-ninja -C Release -R "^(evidence\.r7_op_replay)$"`: expected `r7_op_replay: OK
(...)`: each dev session replays identically through both tools with byte-equal reports; the planted divergence is a
mismatch at the same record and field; tampered copies are refused before any child. Contract:
contracts/op-replay-cli.md.
