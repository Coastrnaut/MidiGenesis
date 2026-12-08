old: tests/scripts/mcp_adversarial_fixture.py assertions: 0 new: tests/scripts/mcp_adversarial_fixture.cmake
guard: old=none (developer generator, no CTest) new=none (new CTest mcp.adversarial_fixture_fresh in tests/mcp/CMakeLists.txt, cmake -P, every preset)

Counting rule (research R6): the old file is a generator with no assertion site (no check, assert, raise or failing
exit); its output is the committed fixture tests/fixtures/mcp/fuzz/adversarial.jsonl. The conversion adds one
assertion, the freshness comparison (FR-006), listed below against the old write loop so the group has an
inverted-condition case. Subject: the committed fixture (pinned in fixture-pins.txt) and the old generator's output.

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 55 | (no check) each case written as json.dumps(c, ensure_ascii=True) + "\n"; the committed fixture is that output | fresh | AFX-001 | equivalent |

Equivalent row: the new script writes the same 28 lines from the same templates (only ids, names and generated
payloads substituted: 100/30 nested brackets, 262,145 x, 600,000 y, k0..k199, 0..19999, the escaped Study A plan) and
the freshness mode compares the regenerated LF bytes with the committed fixture (`cmake -E compare_files --ignore-eol`
plus SHA-256 of the CRLF-as-LF text, since a core.autocrlf checkout holds the LF blob with CRLF line ends),
printing `adversarial fixture fresh: OK lines=28` only on equality and stopping with `FAIL [AFX-001] ...` otherwise.
Developer mode `-DOUT=<file>` prints `28 cases` like the old generator. Checked during conversion: the new
generator's output equals the old generator's output byte for byte (LF, 1,004,417 bytes, sha256 d7755d80...b6f9, the
committed blob content); the CRLF working-tree copy (1,004,445 bytes, c166b9aa...360f) matches with line ends ignored.
