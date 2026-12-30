# Quickstart: MG-5348

Build `mg_evidence`, `midigenesis_studio_core` and `midigenesis_ws` (Release), then:

```text
ctest --preset agent-ninja-release -R "r6_operator_transcript|r6_studio_client_smoke|r7_op_|r6_operator_replay"
```

Expected: all pass. At the commit "MG-5348 test" governance.r6_operator_transcript_redaction is red with "kept in blobs" for both programs; the lines
for the ordinary title, the equal files and the replay are green before and after, except the one for the missing file, which is red before (the kept
copy was used). See [contracts/kept-bytes.md](contracts/kept-bytes.md). All keys in the test are made up.
