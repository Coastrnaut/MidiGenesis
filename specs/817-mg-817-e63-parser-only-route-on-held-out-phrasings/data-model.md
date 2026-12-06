# Data model: E63

- **Unit**: set (`heldout` | `tuning`), source (`committed` | `sealed` | `tuning`), id (P031, brief-07, P001),
  text (never written for sealed units), attrs (key_tonic {value, pc, source}, mode {value, source}, tempo {value,
  source}, metre {value, source}).
- **Seed row**: seed, status (`ok` | `excluded` | `refused`), grammar, defaulted, realised {key, tempo, metre},
  verdicts {key_tonic, mode, tempo, metre: true | false | null}, value (met / stated), misses.
- **Prompt row**: unit fields without text, seeds, value (mean over ok seeds; null when none or no stated attribute),
  status (`ok` | `no_text_attribute` | `no_seed`), deranged_value, partner.
- **Primary**: heldout_rate, tuning_rate, estimate, interval95, lower95_one_sided, margin -0.15, p_raw, n_heldout,
  n_tuning, mde, grammar.
- Validation: a sealed source not verified gives zero units and a not_estimable source; derangement has no fixed
  point; values lie in [0, 1].
