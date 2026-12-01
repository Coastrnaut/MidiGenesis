# Data model: MG-442 Arrangement templates

No schema change. Transient types are in contracts/template-adapt.md.

Rules:
- Song bar length: every `timeMap.meters()` entry must have the same numerator/denominator (otherwise `template.meter_varies`); B = ticksPerBar(0).
- Source sections: the song's sections sorted by startBar; a song without sections has one source "whole song" covering bars [0, ceil(endTick / B)) (at least 1).
- Ownership: an item (note start, controller tick, chord start, key change bar) belongs to the first source section (in startBar order) whose bars contain it; others are "outside" (counted in a notice). Program changes at tick 0 are track setup and always stay at tick 0.
- Matching for template section i with type T: song sections whose type (lower case; empty type = label without trailing digits) equals T, used cyclically in order of appearance; else the section with minimal |energy - template energy|, earliest on ties (`match = "energy"`); whole-song source: `match = "whole"`.
- Target placement: target start bar S = sum of previous template bars; for repetition r = 0.. while r x sourceBars < targetBars, an item at offset o (ticks from source start) is placed at S x B + r x sourceBars x B + o when that is before the target end; its duration is clipped to the target end. repeats = ceil(targetBars / sourceBars), cutBars = repeats x sourceBars - targetBars.
- Role filter (applyRoles, default on): a template section with a non-empty role list silences tracks whose role is not in it (notes and non-setup controls).
- Ids: first placement of a source note keeps its id; other placements get ids from `nextId` upward. Chords: first placement keeps the lock flag, copies unlocked; notes likewise.
- Sections of the result: template sections (label, type, startBar, bars, energy; tension 0.5; unlocked).
- Tempo/meter: TimeMap(ppq) with the song's tempo at tick 0 and the song's meter at bar 0; later tempo changes dropped (notice).
- Key: result.key = song key at bar 0; key changes in source bars placed in repetition 0; a key change added at a target start when the key in force differs.
- Locks: violations = `orch::lockViolations(song, result)` plus every key of `lockSummaryOf(song)` missing from `lockSummaryOf(result)` and vice versa; non-empty list refuses storing (`template.locked`).
- Metadata, title, motifs, seed: copied; metadata["arrangement.template"] = template id.
