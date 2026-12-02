# MG-581 Handoff and next steps: research notes

No new external source. The handoff collects the repository's own records: ledger states, real-validation notes and
divergence notes; Round 3 evidence READMEs and research notes (limitations); the MG-551 gate manifest and report;
the MG-568 failure register; the MG-570 CI verification; the MG-571, MG-579 and MG-580 outputs; the CLAUDE.md resume
procedure and the existing checkpoint format.

| Decision | Basis | Alternative rejected | Test |
|---|---|---|---|
| Completeness checked against the live ledger | "no active task lost" while the lead keeps recording | frozen list (stale after the next record) | `governance.handoff_negative` (dropped open item, new pending feature, passed-since is info) |
| Every limitation cites existing evidence | constitution VI | free-text limitations | missing path, missing topic |
| Later checkpoints only need a "Next action" line | keeps the lead's checkpoint format valid | require every checkpoint to repeat the handoff | stale checkpoint, unlinked handoff checkpoint |
| Resume block plus one-shot prompt without attribution | CLAUDE.md resume procedure; no-attribution rule | prose instructions | missing command, attribution in prompt |

Limitations:

- The handoff's numbers are a snapshot (2026-12-01); the ledger and generated reports are authoritative.
- Items in progress in other sessions (MG-375 full, MG-286, MG-552..MG-557) are described from their ledger notes and
  the lead's brief only.
