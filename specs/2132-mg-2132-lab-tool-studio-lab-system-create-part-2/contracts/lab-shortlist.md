# Contract: lab shortlist (runLabCycle, report JSON/Markdown) and the role-guard check

- Ranking: per rank class when a cycle holds drum fills and drum grooves; otherwise one ranking as before.
- Shortlist (cap 5): class rankings interleaved by rank (non-drum, drum_groove, drum_fill on a tie); skip MG-1232
  near-duplicates; skip a candidate whose strategy already holds a slot with equal values.
- Report: `rankClass` per candidate (when set); `deadZones` (when any).
- `lab_tool role-guard ROOT`: prints `role guard: <n> cycles checked, 3/3 planted reports refused, 0 problems`; exit 0
  only then.
