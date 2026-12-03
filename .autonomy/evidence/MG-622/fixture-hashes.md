# MG-622 fixture and generated-file hash changes

SHA-256 of the working-tree files before (HEAD d967bd4b) and after MG-622. Only the MCP tool list changed (new optional input fields guards/require_gate, new output fields and the guards block, longer descriptions of evolve.search/rank/refine). No musical fixture, MIDI golden, engine catalog fingerprint or evolution output fixture changed; existing evolution unit cases that exercise budget/lineage/replay/locks now pass guards:false explicitly (legacy behaviour, byte-identical per the golden digests in legacy-golden-prefeature.log).

| file | before | after |
|---|---|---|
| `docs/mcp/tool-catalog.md` | 730162c9b244b33c99034a09cf18a487b84c26a473b6cb355523897cc5947b7f | 5cefddd9610b86104ee164a47d0edb2e437725842c264800830db40ed7a69f54 |
| `tests/fixtures/mcp/interop/legacy_2025-11-25.expected.jsonl` | 44ad8d8f327bb19e773980071e7594aca445c52d20bc22d86d9d8eb362104f8f | 45495f61fc8c49375f7bcdfb6be9aa6f86dc83819a9197c9bc6b294ea292c06e |
| `tests/fixtures/mcp/interop/modern_2026-07-28.expected.jsonl` | a995cf5c72ba94cdba6d1b2422c7e2ee05343af7a93a3c4cc345ebf51a69cd8a | 228ffb477346dad6a68736d1485cd5e356f0b9bbb34fd0ded9defe836071f5cf |
| `tests/fixtures/mcp/interop/noise.expected.jsonl` | c6bb3bd1ba6ec9c2dc0267da2b405d0b9126fbc956b1ef1aabac3f59a4c37e2c | c6bb3bd1ba6ec9c2dc0267da2b405d0b9126fbc956b1ef1aabac3f59a4c37e2c (unchanged) |
| `tests/fixtures/mcp/interop/resources_2026-07-28.expected.jsonl` | ab322a1f520333a624e624ea0654ac9f7e2636ce7eb556e0a3cadcfd4191d06a | ab322a1f520333a624e624ea0654ac9f7e2636ce7eb556e0a3cadcfd4191d06a (unchanged) |
