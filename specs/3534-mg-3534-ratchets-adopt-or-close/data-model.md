# Data model: MG-3534

- **Disposition row**: `#`, item (with source row id), state (`done`, `not adopted`, `record only`, `not carried`,
  `open`), evidence, home or reason; P3 and P7 also carry a look-again condition.
- Rule: a `done` row names a test in `ctest -N` of the current Release tree or a gate step; an `open` row also has a
  row in "Unallocated and held items".
