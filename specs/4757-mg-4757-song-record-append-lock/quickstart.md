# Quickstart: MG-4757

Build the test runner and the command line (see CLAUDE.md for the wrappers): targets `mg_core_tests` and `midigenesis`.

```text
ctest --preset agent-ninja-release -R "^(core.record_append|core.factory_record|core.factory_record_v2|cli.factory_record|core.factory_rebuild|core.factory_notes)$"
```

Expected: all pass; `core.record_append` prints `record_append_check: OK`.

By hand: in two terminals run `midigenesis factory decision add RUN --rule r --value v --author-kind person --author me --reason test` in a loop on a scratch folder, then
`midigenesis factory decision check RUN`. Expected: 0 problems, and as many decisions as were reported. See [contracts/record-append.md](contracts/record-append.md).
