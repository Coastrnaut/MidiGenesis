# Research: MG-2516

## R1 Where the changed notes are known
- Decision: proposalDetail (src/orchestration/proposal_detail.cpp) already maps notes by stable id for both versions and
  builds every NoteChange; the touched (track, bar) set is collected in the same loops (added: after; removed: before;
  modified: before and after), using each version's own `timeMap.tickToBar`.
- Alternatives: recompute from `changes` (rejected: NoteChange keeps only the onset bar, not the bars a long note spans).

## R2 Text compatibility
- Decision: text lines only for unsupported items. The MG-455 check (tests/core_standalone/proposal_detail_check.cpp) uses
  a bar-1 Bass finding on a bar-1 Bass change, so its text is unchanged. The studio panel (src/gui/proposal_detail_panel.cpp)
  builds its own rationale text and is not changed (split for slot 8).
