# Contract: optional novelty guard (MG-1256)

## Library (mg_core)
- `ArchiveSettings::noveltyGuard` (default false).
- Order with the guard on: satisfied desc, guard violations asc, Chebyshev asc, **novelty desc (known before unknown)**,
  incumbent first, revision asc, index asc. Guard off: the MG-764 order exactly.
- `ArchiveSelector::select` with the guard on: stages the archive's best when it is a pool candidate and either strictly
  better by the loop objective (reason `better`) or equal with strictly higher known novelty than the current song
  (reason `better_novelty`); else `guard` / `not_better` as before.
- Each kept entry: `novelty`, `novelty_decided` (serialised only with the guard on).

## CLI: `studio auto run ... [--novelty-guard on|off]`
- Absent: result unchanged. `on`/`off`: result adds `novelty_guard`, `archive` (one row per kept archive entry: revision,
  satisfied, hard_total, chebyshev, novelty, novelty_decided) and `selection_decided_by_novelty`.
- Other values: exit 2, `studio.usage.novelty_guard`, nothing written.
- Offline/mock only (unchanged): no provider contact, 0 USD.
