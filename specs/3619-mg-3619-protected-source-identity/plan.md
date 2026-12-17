# Implementation plan: MG-3619 (F12) protected source identity

**Spec**: [spec.md](spec.md) · **Branch**: `feat/mg-3607-identity-check` (group branch)

## Technical context
C++20, Qt-free core (`mg_core`). One file changes: `src/mgl/chart_writer.cpp`. The write request gains an optional
`protection` object; without it the writer is unchanged. MCP and CLI pass the request through; the MCP input schema
of `chart.write` is untouched (F25 owns parity). No new dependencies, no I/O.

## Constitution check
Qt-free core: yes. Offline, no provider calls: yes. Deterministic output (receipt from digests only): yes. No history
rewrite, no fixture hash change: yes (existing writer outputs are byte-identical without `protection`).

## Design
1. Parse `protection` (closed object) before any work; verify its own SHA-256 over the canonical JSON without
   `sha256`; compare the parent digest with the request's source bytes; compare section and lane; refuse overlapping
   spans and protected target-lane events inside a span.
2. After the parent compiles: check each original index against the target lane's section notes in start order and
   each protected event against its lane in the parent.
3. After the candidate is built and read back: protected events present unchanged; every removed or added note inside
   one span; same-count substitution (a kept slot gains a copy while another loses one) refused.
4. Receipt on success: parent and candidate source digests, MIDI digest, protection digest, section, lane, branch.

## Tests
`tests/mgl/chart_protection_check.cpp`, CTest `core.chart_protection`: one synthetic two-bar funk chart built by the
writer itself; one passing edit with receipt and byte-identical repeat, one case per refusal code, a comment-only
parent giving the same MIDI and a different receipt.

## Divergence note
F03 (fault pack) and F09 (contracts) are not merged on this branch; the reason codes follow MGCHART-TAKEOVER F12 and
can be mapped into F09's catalogue when it lands.
