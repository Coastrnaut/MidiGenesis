# Data model: MG-2135

Start state (a `Composition`): title = briefTitle(prompt) or "Untitled"; timeMap tempo (brief, else 120 qpm) and meter
(brief, else 4/4); keyDeclared false; tempoDeclared = brief gives a tempo; sections = [] or [{label "song", type "custom",
startBar 0, bars N}]; tracks, chords, motifs = []; seed 0.

Fixture `empty-start.json`: {"brief": <SongBrief JSON>, "sha256": "<hex>"}.
