# Quickstart: MG-5348

Build `mg_evidence`, `midigenesis_studio_core` and `midigenesis_ws` (Release), then:

```text
ctest --preset agent-ninja-release -R "op_transcript_|r6_operator_transcript|r6_studio_client_smoke|r7_op_|r6_operator_replay"
```

Expected: all pass. evidence.op_transcript_redaction (every gate, once joined with check/gate-17-all) runs the `op` half;
governance.r6_operator_transcript_redaction (registered-run suite, needs Python) adds the client and the comparison of both. With the code files as they
were before the commit "MG-5348 code", both are red: "planted key N is kept in blobs/", "the output of planted song N is kept", and "a placed file that is
gone is not named" (the kept copy was used). Before the commit "MG-5348 mends" also: a key in `replay-check/` and `replay-scratch/`, and the client's "did not refuse an
unknown command with a key as a key". The ordinary title, the equal files and the replay are green before and after. See [contracts/kept-bytes.md](contracts/kept-bytes.md). All keys in the test are made up.
