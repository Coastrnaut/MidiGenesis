# Data model: MG-564

No stored data changes.

| Entity (test) | Fields | Rules |
|---|---|---|
| Truth | per-version canonical music, main history order, canonical table dump | taken from the undamaged file through read-only connections |
| DamagedCopy | family (page, blob, backup-db, backup-manifest, archive, journal), position or cut, seed | one change per copy |
| Verdict | detected (first reason) / harmless / silent (difference) | silent count must be 0 |
| JournalCase | name (cut after k frames, cut inside frame k, damaged frame k) | head must be an acknowledged version with the exact prefix history |
