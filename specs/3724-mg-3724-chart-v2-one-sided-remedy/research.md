# Research: MG-3724 round 2

## D1. Where the rule lives
- Decision: in `checkTarget`, after both songs are scored, because R1 and R2 need the parent's families.
- Alternatives: a rules-file option (rejected: §22 says the locked files are used as they are); changing `songJson`
  (rejected: `target score` must stay unchanged).

## D2. Parent-scored family set (R1)
- Decision: families with status `scored` in the parent; unscored in the edit counts 0; edit-only families left out.
- Rationale: closes the missing-data path of §21 (a family turning unscored drops its 0 from the mean).

## D3. Cap (R2)
- Decision: credited = min(edit value or 0, parent value) for hook_development and energy_arc in every genre.
- Rationale: §9's damaging operators raise exactly these families; no rule tells those rises from real improvement.
- Cost: titles low in these families cannot reach 0.90 through them (headroom count reported).

## D4. Round-1 v2 rules
- Decision: withdrawn (no v2 or no-op files in round 2); round-1 record stays in Git and MidiGenesis-tmp.
