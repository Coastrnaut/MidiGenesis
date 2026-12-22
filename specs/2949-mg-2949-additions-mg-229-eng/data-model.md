# Data model: MG-2949

- **Coverage row**: `form` (AC-1 wording), `id` (catalogue id), `proof` (test name). Nine rows, fixed in the test.
- **Note key**: (start, duration, pitch) of a rendered note; velocity and channel are ignored by the oracles.
- **Oracle**: (context input, notes) -> pass/fail with the first reason (unpaired note, wrong image).
- **Planted mutation**: a correct output with one follower note's pitch + 1, or one follower note removed.
