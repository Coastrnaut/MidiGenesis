# Data model: MG-1041
- **BundleOptions.replace**: bool, default false.
- **Errors**: `bundle.exists` (target exists, no replace), `bundle.unsafe_name` (`..` segment), `bundle.no_parent`,
  `bundle.io`, `bundle.swap` (restore message).
- **manifest.json `identity`**: byte_identical [patterns], build_dependent [file#field], audio (text).
- **Helper folders**: `<safe>.partial-<token>`, `<safe>.previous-<token>`; only the creating call removes them.
- **BundleRecovery**: restored (bool), note (sentence, empty when there was nothing to do).
- **BundleResult.notes**: sentences about leftovers of an interrupted replace; empty for a normal export.
- **Errors of amendment 001**: `bundle.interrupted` (several or incomplete previous folders, target missing),
  `bundle.busy` (the lock was not free within the wait).
- **States of a replace** (T = token):

| On disk | Meaning | Next export to the target |
|---|---|---|
| target old, maybe partial-T | stopped before the first move | normal; partial-T stays |
| no target, one complete previous-T | stopped between the moves | old bundle put back, then normal |
| target new, previous-T (whole or partly deleted) | stopped after the second move | normal; previous-T stays and is named |
| no target, several previous or an incomplete one | cannot be decided | `bundle.interrupted`, nothing changed |
| no target, only partial-T | a first export was stopped | normal; partial-T stays |
