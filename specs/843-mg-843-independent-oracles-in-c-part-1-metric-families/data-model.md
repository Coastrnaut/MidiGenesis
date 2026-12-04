# Data model: MG-843 (R6-267)

- **Fixture dump** (product output of `metric_tool dump <fx>`): fixture, ticks_per_beat, ticks_per_bar, key{tonic,scale},
  tracks[{role, channel, notes[{start,duration,pitch,velocity}]}], sections[{start_tick,end_tick,start_bar,bars,tension}],
  ppq, meters[{bar,numerator,denominator}], key_changes[{bar,tonic,scale}], metadata{string:string},
  tempos[{tick,micros}], chords[{start,duration,root,pitch_classes[]}], metrics[{id,raw,value,confidence,unknown}].
- **Oracle value**: metric id -> number or unknown. Comparison: unknown/known must agree; known values within tolerance.
- **Work directory**: plan.txt (steps), fixtures.txt, pcm/*.wav (analytic clips), dump/*.json, audio/*.json,
  preview/*.wav, diversity.json, adherence/*.json, localize/*.json.
- **Oracle target record** (`<build>/oracles/<list>.targets`): target, links (configure-time closure), includes
  (transitive include directories), sources (absolute), source_dir. Validation: no `mg_*` link, no product include
  directory, no `midigenesis/` include in sources; list not empty.
- **Parity baseline** (`tests/oracles/metric_family/parity-baseline.json`): {"checked": N, "fixtures": 7, "source": ...}.
