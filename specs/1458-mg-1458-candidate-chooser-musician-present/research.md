# Research: MG-1458
- Decision: pure check plus a thin service view. Rationale: fixtures can be planted without a store; the service only gathers stored data. Alternative: compute inside `load` (would change the job view of every caller).
- Decision: match notes by music, never by id. Rationale: new notes get their ids in the order a variant wrote them, so the same music in another order, or one more note at the start, read as different. Alternative: stable id first (rejected 2026-12-31 for that reason).
- Decision: range values parsed only in the plain "<Track> <low>-<high>" form; the track name may have spaces and a pitch may be below C0. Rationale: never guess from free text. Alternative: a parser for every phrasing (unbounded).
