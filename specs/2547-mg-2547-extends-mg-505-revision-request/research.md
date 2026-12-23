# Research: MG-2547

## R1 Store on the version vs derive
- Decision: store (spec Clarifications). The metadata event already carries `provider` for any kind and the reader
  accepts it (service.cpp:854-872, 1267); only the write-side kind rule (service.cpp:559) blocks it.
- Alternative: phrase lineage reads the second parent's label for promote steps (rejected: history and search would
  still show no credit; two readers would need the same rule).

## R2 Narrow the rule change
- Decision: allow a provider on kind merge only with a promote decision; ordinary merges of two person branches still
  refuse it, so no merge can claim a model it did not take content from.

## R3 Old versions
- Decision: nothing rewritten; a promote version without `provider` reads as today (no model).
