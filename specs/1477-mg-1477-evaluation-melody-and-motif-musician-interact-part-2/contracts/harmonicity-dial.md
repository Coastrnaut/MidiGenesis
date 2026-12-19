# Contract: harmonicity dial (MG-1477)

Engine `chord_tone_weighted`, parameter `harmonicity` (opt-in, 1..16, default 4). MGL: `PARAM harmonicity = X` on a track
with `ENGINE chord_tone_weighted`. Out of range: the registry refuses the run (existing parameter range error). Not set:
identical to 4. Metric read by the test: `harmony.chord_tone_ratio` (unchanged).
