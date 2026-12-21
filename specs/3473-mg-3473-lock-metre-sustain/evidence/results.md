# Results

Tested on 2026-12-21 at 6767fce2e5 (Release, windows-msvc-ninja). The four faults of MG-3473, 3083, 3113 and 3128 were planted
together in one temporary build, never committed, and removed before the last run. Clean before: 23 of 23 passed. With the
faults: 6 of 23 failed. Clean after: 23 of 23 passed.

| Fault | Test | Failing line |
|---|---|---|
| the regeneration cuts kept notes at the metre change (tick 7680) in src/generators/edit.cpp | core.lock_metre_sustain | regen.lock_violation: a protected note on track 'Lead' changed at T0:4.4.0 [7200,8160); nothing was changed |

The product's own lock check refused the damaged regeneration, so it stopped before a file was written. The comparison of
the files is proven by planted.mid, which every run cuts and must reject. The fault also failed core.regen_scope_standalone and
core.regen_scope_oracle (regen.outside_scope).

Two mistakes in the test itself were corrected on the way: deleting a note that has its own lock is refused as
ws.service.lock_change_content, and two equal notes on one channel cannot be told apart in a MIDI file. No lock was broken and no product code
was changed.
