# MG-3631 · MGChart replay cache (F22)

Programme row F22. Owner decision 115, 2026-12-16. Builds on the experiment controller (MG-3629).

## Scenarios

1. (P1) A reviewer reruns an experiment. Every comparison whose material inputs are unchanged is served from the cache; the cold, warm and resumed runs reach the same decision record.
2. (P1) Any material input changes (source, reference MIDI, plan, effective settings, protection policy, toolchain, reader or a relevant host digest). The cached result is not used and the comparison runs again.
3. (P2) A cache entry is damaged, lacks part of its context, or no longer matches its key. It is quarantined with its reason and never served or promoted.
4. (P2) Two different sources export identical credited MIDI (the 001 case). A MIDI-only calculation may be shared, but each source keeps its own comparison record; the wrong source never receives the other source's result, even with the right MIDI and score.

Edge cases: a failed or partial record (kept and visible, never served as a result); a transient failed write (the previous entry stays as it was and the error names the file and the failing step); a file renamed to look like a valid entry (no hit); equal scores from different exports (never merged).

## Requirements

- FR-1. Results are reused only at the layer whose inputs match: a comparison layer keyed by source, reference MIDI, plan, effective settings, protection policy, toolchain, reader, verified parent and relevant host digests; a MIDI-only layer keyed by candidate MIDI, reference MIDI, analysis settings, toolchain and reader, with no source, plan, protection or parent field.
- FR-2. A key with any required field missing is refused and is never a hit (lost context).
- FR-3. A hit needs the stored key to equal the requested key field by field and the entry's own digest to verify. A filename alone never yields a hit.
- FR-4. Complete entries are immutable. Storing a different result under a complete entry is refused and the original kept.
- FR-5. Failed and partial records are stored with their error, are distinguishable from complete ones, are never served as results, and are preserved when a later complete result replaces them.
- FR-6. Damaged or mismatching entries are moved to quarantine with a written reason and are never read again as entries.
- FR-7. A failed write leaves the previous entry unchanged and reports the file and the failing step.
- FR-8. Offline only; the core stays Qt-free; the scoring rule and the 0.90 gate are unchanged.

## Success criteria

- SC-1. A cold run, a warm rerun and an interrupted-then-resumed run of the same plan give byte-identical decision records; the warm run evaluates nothing new.
- SC-2. Changing each material key field in turn produces a miss in 100% of cases.
- SC-3. The F14 cases rerun: a damaged entry (damaged memory) and a renamed or mismatching entry are quarantined; a key without its context is refused; a changed toolchain or plan (drift) misses.
- SC-4. In the 001 case the wrong source never hits, while the shared MIDI-only calculation is reused.
- SC-5. An injected write failure keeps the original entry byte-identical and names the file and the step.

## Assumptions

Dependencies: MG-3629 (controller). The F14 harness (MG-3621) supplies the real fault cases later; here they are synthetic fixtures with the same shape. The SQLite index (MG-3632) indexes these records later and is out of scope.
