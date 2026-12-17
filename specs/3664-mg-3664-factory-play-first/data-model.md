# Data model: MG-3664

`mg.factory.picks/1`: schema; rule ("farthest first: start from the lowest number, then the song farthest from all
chosen ones"); weights {tempo_per: 30, tempo_cap: 2, family: 1, metre: 1, tuning: 0.4}; count; delivered; made_at (the
milestone or the delivered count); songs [{number, title, folder, tempo, family, metre, tuning, midi_sha256, copy}];
skipped [folder]; not_moved [name]; label "inputs of the pick, not a judgement of the songs".
