# Contract: harmonic interference on staged promotion (MG-1240)

Extends specs/388-mg-388-candidate-promotion/contracts/candidate-promotion.md.

- `harmonicInterference(base, current, incoming)` is pure and never fails.
- `stagePromotion(service, target, candidate, hash, scope, options)` fills `interference` unless
  `options.checkHarmony` is false; it writes nothing. Additional error: reading the base may fail with ws.blob.*,
  ws.envelope.*, ws.store.* (same family as staging).
- JSON: `{"kind":"harmonic_interference","key":...,"track":id,"track_name":...,"bars":[...],
  "draft_chords":[[...]],"main_chords":[[...]]}`.
- commitPromotion is unchanged (advisory finding).
