# Revision specialist (MG-217)

`include/midigenesis/orchestration/revision_specialist.h` (mg_core, Qt-free). Role id `revision_specialist`.

## Input

A `CriticReport` from the MG-216 independent critic, the current snapshot and a `RevisionRequest`:

- `findings`: finding ids (each must exist), or empty for the most severe findings that have a bar window;
- `maxFindings` 1..16 (default 4), `candidatesPerFinding` 1..8 (default 2);
- `constraints` (`RevisionGuard`): guarded `objectives` (MG-274; default: a Target objective on the registry advisory
  band of every metric the critic evaluated), `maxRegression` >= 0 (default 0.02), `protectTracks`.

## Minimal patches (`proposeRevisions`)

For each selected finding:

1. **Skips** (listed with the reason): track-wide finding (no bar window), region of only locked material, protected
   track, locked track, window crossing a section boundary, locked section, no planned engine in the section. Without
   requested ids, track-wide findings are skipped before the bound applies.
2. **Track**: the track holding most of the finding's supporting notes (score order breaks ties).
3. **Patch**: one MGL `regenerate_phrase` of that track over the finding's bars (mapped to MGL bars through the plan
   section), with the planned engine and seed ctx.seed + 1000 x (the finding's position in the critique) + k,
   k = 0 .. 4 x candidatesPerFinding - 1. The plan is not changed.
4. **Checks** on a private dry run with the MG-202 lock invariant; a patch is rejected (with the reason) when:
   - a note outside (track, window) changed;
   - the window is within Jaccard distance 0.1 of the current material or of a kept variant;
   - the finding's metric, localized again on the same slice, is unknown or |deviation| did not decrease;
   - a guarded objective known before is unknown after, or dropped by more than `maxRegression`
     ("regresses <metric> from a to b (limit t)").
5. **Report**: deviation before and after, objective values before and after, notes added / removed / modified
   (`diffProjects`), and a rationale naming the finding, window, seed and counts.

Kept patches are ranked by MG-274 Pareto fronts over the guarded objective values, then preference score, then
remaining |deviation|. Errors: `orch.revision.bad_request` (limits, unknown finding id, negative or non-finite
tolerance, unregistered objective, bad band or weight, failed critique), `orch.revision.no_findings`,
`orch.revision.infeasible` (nothing kept; every skip and rejection is listed).

`revisionProposal` returns an MG-202 transaction request authored by `revision_specialist`; nothing changes before
user approval.

## What the reviser is, and what it is not

The reviser is **deterministic seeded regeneration** (generate and test), not located repair:

- each patch re-runs the track's own planned engine over the finding's bars with a different seed
  (`ctx.seed + 1000 x position + k`); it does not edit individual notes, does not reason about why the finding
  occurred and does not target the cause (for example a specific interval or rhythm);
- a variant is kept only by testing it afterwards: nothing outside the window changed, it is not a near copy, the
  finding's deviation shrank and no guarded objective regressed. Up to `4 x candidatesPerFinding` seeds are tried;
  when none passes, the finding is reported as infeasible;
- the finding's deviation is measured against the piece's own median for that slice kind (MG-272 localization: the
  bar, track or phrase value minus the median of the same kind), not against a brief or intent constraint. A
  smaller deviation means the window moved towards the rest of the piece, not towards a stated goal;
- the critic lists the intent constraints among its inputs but does not evaluate them; findings come from the
  registered metrics only;
- the same snapshot, critique, request and seed always give the same variants.

## Guarantees

- Locked notes, tracks and sections are never changed (skips plus the lock invariant on every dry run); a locked note
  inside a window survives the patch, staging and approval.
- Score regressions per the user's constraints are rejected, never traded silently.
- Offline, deterministic, bounded; no provider is used.

## Sources

The register records that MG-217 needs no external source (typed MGL transactions defined by the project, MG-159).
Variant comparison uses the MG-274 ranking (S111, Deb et al. 2002, as cited by MG-274).
