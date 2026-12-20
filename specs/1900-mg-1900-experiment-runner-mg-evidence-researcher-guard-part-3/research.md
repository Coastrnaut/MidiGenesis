# Research: Composite ranking resists a one-metric hack (MG-1900)

## Ranking rule

- Decision: pairwise robust wins. X beats Y when W+ > W- and W+ - w* > W- (W+ / W-: weight of metrics where X / Y fits
  better; w*: the heaviest metric on X's side). Standing = number of robust wins; winner = unique top standing.
- Rationale: one metric can never carry a win, so a candidate whose only advantage is one inflated metric cannot beat the
  candidate it was copied from, while a candidate better on most metrics still wins.
- Alternatives considered: minimum over leave-one-metric-out composites (rejected: it penalises any high metric, and a
  worked example showed a damaging hack still winning); dropping each candidate's best term (rejected: same symmetry
  problem); capping each term at the pool median (rejected: rewards moves toward the typical value, which owner decision
  271 forbids for CHART-style scores).

## Per-term fit

- Decision: `analysis::termFit` of the chosen profile, the same function the composite uses.
- Rationale: one definition of fit; a target or band profile is compared on its own scale.
- Alternatives considered: raw metric values (wrong for target terms).

## Profiles

- Decision: `--profile NAME` resolves through `analysis::weightProfileFor` (refuses ungated range profiles); a range
  profile's terms get weight 1; `--weights FILE` builds a profile from `mg.evidence.composite_weights/1`.
- Rationale: researchers rank under the same profile every optimiser uses, and the gate on range profiles holds.
- Alternatives considered: the reporting resolver `scoringProfileFor` (would let an ungated range profile choose a winner).

## Ties and thresholds

- Decision: differences of at most 1e-9 are equal; equal standings share a rank; no winner when the top is shared.
- Rationale: deterministic and explainable; avoids float noise deciding a pair.
