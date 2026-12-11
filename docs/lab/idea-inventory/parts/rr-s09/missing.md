# rr-s09 missing and partly done ideas (pin f91f77541)

Slice: manuscript.md, novelty-matrix.md, preregistration.json, protocol.md, redteam-register.md, researchquestions.md.
Most rows repeat earlier inventory rows (dup-of notes in ideas.tsv); the status was re-checked against the ledgers and code at the pin.

## Generate (what the plan and engines produce)

- R-IDEA-30902 (partly done): engines still emit same-pitch overlapping notes on one track. Export counts them and decompile keeps them in overflow lanes, but nothing stops them at the source.
- R-IDEA-30905 (partly done): lead engines follow the chords only when asked (FOLLOW HARMONY). By default they stay chord-blind.
- R-IDEA-30918 (partly done): the product's repair turn sends codes and locations without the rejected plan or hints, and allows one turn where the benchmark allowed two. No id aligns the two or records which applied.
- R-IDEA-30919 (missing): no grammar-constrained decoding of MGL, which could prevent syntax and unknown-name failures, mainly for local Qwen.
- R-IDEA-30922 (missing): no tuning table or microtonal engine. Everything is twelve-tone equal temperament.
- R-IDEA-30923 (partly done): novelty metrics exist, but no rule balances the pull of guards and ranking toward typical output, and nothing measures that pull.
- R-IDEA-30940 (missing): MGL has no genre field, so a plan's genre cannot be checked or used by analyze.
- R-IDEA-30941 (partly done): the validator does not check engine preconditions, so a validated plan can still fail at compile.
- R-IDEA-30949 (missing): structured `generate` has no `--metre` or `--duration`, so a brief's metre and length can be given only in prose.
- R-IDEA-30933 (missing): nobody has tested whether the local Qwen path repeats under fixed settings.

## Edit and recover (workspace, locks, provenance)

- R-IDEA-30906 (partly done): locks bind roles, not authenticated callers. Any CLI or GUI caller acts as the person and can unlock.
- R-IDEA-30953 (partly done): declared scope refuses edits outside the target, but no edit-locality number is reported per edit.
- R-IDEA-30957 (partly done): provenance is per revision. Notes carry no author, and the history is not tamper-evident.

## Export (what leaves the program)

- R-IDEA-30909 (partly done): MusicXML losses (percussion, later tempos and keys, duplicate pitches, chord durations) are reported, not fixed.
- R-IDEA-30910 (partly done): MIDI export keeps the exact key (mg:key) but drops the chord map, motif tags, section energy and tension, so re-import uses defaults.
- R-IDEA-30911 (missing): exported MIDI and MusicXML carry no provenance, AI-involvement or licence mark.

## Hear and measure (metrics, adherence)

- R-IDEA-30936 (partly done): the key is now judged from the notes, but the sections and chords a brief requests are not scored on the notes.
- R-IDEA-30952 (partly done): tokens and spend are recorded, but there is no per-song, per-stage resource summary and no energy estimate.

## Study tooling and process

- R-IDEA-30929 (partly done): operator logs repeated a stale concurrency field, and nothing refuses a write into an existing run folder.
- R-IDEA-30931 (partly done): no general readiness check runs every arm end to end or proves that registered arms differ before sealing. E31's arms B and C were equal by construction.
- R-IDEA-30950 (partly done): of the blocked provider arms, only arm C against arm D ran. Direct notes was rejected for the 400 USD study. A matched Claude-Qwen comparison and tool-grounded diagnosis have no id.

## Literature

- R-IDEA-30948 (missing): the SeraEdit and M6(GPT)3 numbers have not been checked against their versions of record.
- R-IDEA-30956 (partly done): 13 contrary entries are still "unreviewed" and 55 are "awaiting re-review" in the red-team register.
