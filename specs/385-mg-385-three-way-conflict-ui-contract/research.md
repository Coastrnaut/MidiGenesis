# Research: MG-385 Three-way conflict UI contract

Sources: S733 (new; VS Code 3-way merge editor documentation), S300-series Amershi et al. guidelines already registered
(human control). Notes: docs/round3/research/mg-385-three-way-conflict-ui-contract.md.

| Decision | Rationale | Alternatives |
|---|---|---|
| Show base, current and incoming per conflict | A common editor shows incoming and current with the result and lets the base be shown; per-conflict accept of either side or a manual edit, with a remaining-conflict count (S733) | Two-way view without the base (rejected) |
| Keep current is the default choice | No automatic overwrite (plan, section 5) | Incoming by default (rejected) |
| Plan and lock rows allow keep current only | Plans are never merged; locks change only by an explicit unlock | Allow taking the incoming plan (rejected by the plan) |
| Text table first, piano-roll overlay later | Accessible text with keyboard access now; visual merge editor is later work | Visual editor only (rejected: colour/pointer dependent) |
| Resolution is pure (nothing written) | The commit stays the single compare-and-commit | Persist partial resolutions (rejected: no requirement; adds state) |
