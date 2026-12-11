# Data model: RP-230

> **PARKED until rc.2.** Nothing in this file is carried out before rc.2 and the owner's Wave 0 activation; this
> feature is never deleted or archived in a documentation restructure (owner 2026-12-10 18:11 and 18:19 EST).

| Entity | Fields | Rule |
|---|---|---|
| Input row | id, kind (need, limit, obligation), text, sources (path and commit), target layer | at least one source |
| Disposition | obligation id, kind (carried, superseded, dropped), target or record, owner words if dropped | exactly one per obligation |
| Wave audit | wave id, obligations checked, result | before the wave is signed |

Life cycle: parked, then drafted, disposed, reviewed, audited per wave.
