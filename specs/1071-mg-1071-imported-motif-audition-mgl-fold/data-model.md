# Data model: MG-1071

- **VoiceChoice**: `unset` | `highest` | `lowest` | `range` (with low, high).
- **VoiceOption** (in the ambiguity refusal): name (`highest`, `lowest`), low, high, count.
- **ConflictRefusal**: code `motif.conflict`, chord symbol and start tick, requested degree, landing tick.
- **AuditionPair**: a, b (Compositions), order (`repetition_first` | `variation_first`), seed, lengthTicks.
- **AuditionFiles**: listen/A.mid, listen/B.mid, listen/form.txt, key/key.json {order, seed, a, b}.
- **MelodyRelation**: kept, changed, added, removed (int >= 0), contour_kept (bool), inside_span (bool).
- **FoldWarning**: code `mgl.compile.development_fold`, theme, statement (1-based), development, folded (int > 0),
  location (theme source location).
