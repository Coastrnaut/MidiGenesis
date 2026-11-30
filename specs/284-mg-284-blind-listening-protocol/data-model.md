# Data model: MG-284

- **StudyDesign**: studyId, prompts (1..200; id 1..32 chars, text 1..1000 chars), arms (2..8 unique ids, 1..32 chars), seeds (1..10 unique), raters (1..500 slots), trimSeconds (1..600), targetRmsDbfs (-60..-6), peakCeilingDbfs (-20..0), fadeOutSeconds (0..5, shorter than the trim), randomizationSeed, order (independent | reverse_pairs); at most 2 000 stimuli.
- **PreparedStimulus**: code, arm, promptId, seed, audio, rmsBefore/After, gainDb, peakAfter, peakLimited, seconds, instrumentSet, wavSha256.
- **RaterSchedule**: rater slot id (R001...), trials [position from 1, code, promptId, promptText].
- **StudyPackage**: design, stimuli (sorted by code), schedules, meanPositionByArm, maxArmPositionImbalance.
- **Manifest** (`midigenesis.blind-listening-manifest` v1): no arm, seed, key or participant. **Key** (`midigenesis.blind-listening-key` v1): code to arm, prompt, seed, gain.
- **Rating form CSV**: comment header (study, rater slot, provenance, scale questions), columns rater,position,code,file,prompt,R1,R2.
- **ResponseSet**: provenance (owner-run | synthetic-test), ratings [rater, code, position, R1, R2 in 1..7].
- **DataExport** (`midigenesis.blind-listening-data` v1): provenance (owner-run | synthetic-test | mixed), humanEvidenceEligible, rows (rater, position, code, arm, prompt, seed, R1, R2), analysis plan text.
