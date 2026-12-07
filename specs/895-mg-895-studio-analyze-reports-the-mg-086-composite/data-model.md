# Data model: MG-895

- CompositeChoice: profile (string, a weight profile name), source (explicit | project | default), note (string, empty unless default).
- Composite block (JSON, only with --composite): profile, score (number 0..1), coverage (number 0..1), basis (authored | derived | neutral), source, excluded (array of metric ids), interpretation ("explained estimate, not a judgement of quality"), note (string, present only when source is default).
