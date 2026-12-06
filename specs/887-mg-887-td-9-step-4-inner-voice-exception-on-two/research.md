# Research: MG-887

## R1 Deciding text
- TD 9 step 4: "*Inner-voice exception*: no finding when the voice is neither the highest nor the lowest in role order,
  the span starting at tc is I (i), and r.pitch = n.pitch - 4 (scale degree 5)."
- V8 item 3: "TD 9 step 2 (a rest ends the line) and step 4 (inner-voice exception) are unchanged."
- Research recheck (ea165f0f7, docs/lab/eng-support/redteam-verification.md): V8 defines no new r, so r keeps its step-3
  meaning; in 0180 the tenor plays B3 (3840) then G3 (4800) inside V7 and G3 again at tc = 5760 over I; 0183 the same in
  the alto (B#3, G#3, G#3 again at tc over i). n by V8 item 2 is the B3 (B#3); r = G3 (G#3) = n - 4; inner voice; I (i):
  step 4 applies, no finding. Held degree 5 without a re-strike: not decided (version 3).

## R2 Why the reference finds a finding today
- `check_tendency_tones_v2` adds n - 4 as a V8 item 1 target, which requires at most one non-chord tone between n and the
  target onset; G3 at 4800 is a chord tone of V7, so the item 1 test fails and a finding is reported. Step 4 with the
  step-3 r is not tested on its own. Decision: test step 4 (TD 9 step 3 r via `resolution`) first; keep the item 1
  target set unchanged otherwise.
- Effect on the other 156 version 2 passages: measured by `dev` (expected: none change, since every other inner-voice
  degree-5 case already resolved through item 1 or is not over I).

## R3 Generator
- `relabelled()` applies A1 from `LABEL_FIXES_A1`; A2 adds `LABEL_FIXES_A2` = the two ids: skip A1 for them and append
  "A2" to `changes`; the hard-negative branch already leaves the rule in `expected_absent` when no finding is expected.
- Manifest: `amendments.A2` with path and sha256; the version 2 check reports a missing or changed A2 like A1.
