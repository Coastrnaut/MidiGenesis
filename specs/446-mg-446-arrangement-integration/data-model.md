# Data model: MG-446 Arrangement integration

No new data. The gate observes:

- Large fixture: 160 bars of 4/4 at 120 BPM (ppq 480, bar = 1920 ticks); sections intro0, verse1, chorus2, verse3,
  chorus4, bridge5, chorus6, outro7 (20 bars each, energy 0.1..0.8); 20 tracks x 5,000 notes (onsets k x 61 ticks,
  60 ticks long), tick-0 program changes; 40 chords of 4 bars.
- Expected exports: main end tick 307,200 (160 x 1920) = 320.000 s; conductor track without note events, tempo events
  = tempo map entries, metre events >= 1; tracks = composition tracks + 1; notes re-imported = notes exported.
- Alternative: end tick = template total bars x 1920.
- Constraints: `form` (kind form, hard) and `length` (kind duration, "320 seconds").
- Provenance: main versions author `user`; alternative branch kind `alternative`, head author `user`, reason prefix
  "Arrangement template ", fork point set; agent candidate branch kind `draft`, head author `agent:melody`.
