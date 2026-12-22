# Research: MG-2312

## R1 Where the best changes
- Decision: in `evolve`, `if (b.score > rep.best.score + 1e-12) { rep.best = b; ... }` is the only place the best is
  replaced after the first batch; the trace entry is written there, before `rep.best` is overwritten.

## R2 Rules without changing seeded runs
- Decision: rule checks and repairs run only when `cfg.rules` is not empty, take no random stream, and only change the
  child's composition, score and lineage. With no rules the loop, the random draws and the lineage log are untouched.
- Alternatives: discarding failing children and drawing again (rejected: changes the random sequence and can loop when
  no child passes).

## R3 Score of a rejected song
- Decision: `std::numeric_limits<double>::lowest()`, so `bestOf` (max score) and `select` (score first) put it last.

## R4 Line references (src/evolution/evolution.cpp after this change)
- First batch scored by `generateBatch`: line 313 (rules verified right after it).
- Children scored: line 357. Best replaced and trace entry written: line 365.
- Test note: the trace check uses a rugged hash landscape so the best changes at least twice in 8 generations; the MG-091
  lead-pitch landscape changed the best only once in 12.
