# MG-3619 plan

Technical context: C++20, Qt-free (src/mgl/chart_writer.cpp, the MG-3605 writer, with chart_reader.cpp and chart_expand.cpp beside it). Offline fixtures under tests/fixtures/chart.

Add an identity block to the write request: parent digest, authorized byte spans, section occurrence, lane, original event indices and the protection manifest. Validation computes it; the writer recomputes it from the parent on disk immediately before writing and compares field by field, so a change between validation and write is caught with the field that differs as the cause. Spans are sorted and checked for overlap first. Attack identity is checked event by event against the original indices, so a same-count substitution fails. Protected events of other lanes and returns outside the declared occurrence are compared as ordered events after expansion.

Each accepted write emits a source receipt: parent digest, output source digest, MIDI digest and the identity block. Two revisions that differ only in comments or blank lines get two receipts with the same MIDI digest. The CLI and MCP surfaces of MG-3605 pass the new block through; a request without it is refused with the missing fields named. Rule 8: MG-3605 stays passed; its archival tests must pass unchanged. Check overlap with MG-1102 before starting and record the result in the ledger notes.

Constitution check: Principle II (deterministic offline core), IV (verified MIDI correctness), VII (provenance). Qt-free. Pass.

Tests: `core.chart_identity` (each FR refusal), `cli.chart_write_identity` (mid-write mutations, receipts), `mcp.chart_write_identity`, and the unchanged `cli.chart_write` and `cli.chart_midi_analysis`.
