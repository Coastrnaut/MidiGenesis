# Quickstart: MG-5347

Build `mg_core_tests` and `midigenesis_ws` (Release), then:

```text
ctest --preset agent-ninja-release -R "core\.mg4123\.cli|r6_studio_repeat_identity|r6_parity|r6_studio_catalog"
```

Expected: all pass. At the commit "MG-5347 tests" core.mg4123.cli is red (no content_hash in the dry run; the words the part has already are not
refused) and the repeat test is red for lyric fit only; its lines for private add, remove and settle are green before and after. See
[contracts/dry-run-answer.md](contracts/dry-run-answer.md).
