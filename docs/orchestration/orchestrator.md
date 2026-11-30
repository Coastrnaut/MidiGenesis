# Orchestrator (MG-211)

`include/midigenesis/orchestration/orchestrator.h` (mg_core, Qt-free). Role id `orchestrator`.

## Instruments and layers

Each track's instrument comes from the MG-030 instrument table (`theory::instruments`). The first rule that applies
wins:

1. The plan's `INSTRUMENT`, when that instrument's program equals the track's program. Source: `plan`.
2. The first instrument with the track's role and program. Source: `program`.
3. The default instrument for the role. Source: `role_default`.

Drum and percussion tracks, and any track on MIDI channel 10, are in the rhythm layer. They are not range-checked;
the percussion specialist reviews GM keys.

| Layer | Roles |
|---|---|
| foreground | lead, winds, brass |
| harmony | piano, pad, chords, strings, guitar, arpeggio, other |
| bass | bass |
| rhythm | drums, percussion, channel 10 |

## Review (`analyseOrchestration`)

| Code | Severity | Meaning |
|---|---|---|
| `orc.range` | warning | a note outside the instrument's playable range |
| `orc.polyphony` | warning | more simultaneous notes than the instrument can play |
| `orc.articulation` | warning | an articulation the instrument does not support |
| `orc.crowded_foreground` | warning | more than 2 active foreground tracks in a section |
| `orc.no_foreground` | info | at least 2 active pitched tracks and no foreground |
| `orc.masking` | warning | a harmony or bass track whose median section pitch is within 3 semitones of a foreground track's |
| `orc.doubling` | info | at least 75% of the notes of the smaller part (at least 4 notes) start with a note of the same pitch class in the other part |

Every section also gets a profile:

- the active tracks (those with a note starting in the section);
- the count in each layer (its role balance);
- the most pitched notes sounding at once;
- its lowest and highest pitch.

Instrument findings are linked to the note's bar. Section findings are linked to the section's first bar. A score
without pitched tracks returns `orch.orc.no_tracks`.

## Candidates (`proposeOrchestration`)

A request names:

- a track;
- a plan section;
- an optional instrument, which must belong to the track's role family (a trumpet for a strings track is refused);
- `allowDoubling`;
- a candidate count (1..8);
- optional strategies.

The strategies are the registered `orchestration` (`ot_*`), `idiom` (`ii_*`) and `voice_leading` (`vl_*`) strategies
that support the track role. They run in catalog order, rotated by the seed.

Each attempt is one MGL transaction, dry-run on a private copy with the MG-202 lock invariant:

1. `adjust_track` sets the engine and, with a new instrument, its GM program;
2. `regenerate_phrase` regenerates the section.

An attempt is kept only when all of these hold:

- the track's section part has no range, polyphony or articulation finding for the target instrument;
- no masking or crowding warning involves the track;
- it does not double a foreground track, unless `allowDoubling` is set;
- it is at least 0.1 away (Jaccard over (tick, pitch)) from the current part and from every kept candidate.

Roles never change, so each section keeps its role balance. Every dropped attempt is listed with its reason. When
none is kept, the result is `orch.orc.infeasible`.

Ranking: score = 0.5 x separation + 0.5 x centrality.

- **Separation** is min(1, |median - foreground median| / 12).
- **Centrality** is 1 - |median - range centre| / half range.

Each candidate also reports the registry metrics `arrangement.register_collisions` and `texture.register_occupancy`
of its dry-run score. These are descriptive only.

The plan's `INSTRUMENT` name is not rewritten, because transactions cannot rewrite it. After a recolouring, the review
resolves the new instrument by its program (rule 2).

## Locks, proposals, provider

- A locked track or section is refused with `orch.orc.locked`. Locked notes survive every dry run and approval.
- `orchestrationProposal(snapshot, candidate)` returns an MG-202 transaction request authored by `orchestrator`.
- An enabled provider may add a short commentary over the symbolic findings (MG-203 policy). Mock providers are
  labelled.

## Sources and limitations

- S060 (McAdams et al., orchestral grouping effects): coincident onsets fuse parts; register proximity groups them.
- S002 (Huron): auditory streaming.

The masking and doubling thresholds are original symbolic defaults, not perceptual measurements. Instrument values are
the MG-030 table's playable estimates. Audio timbre, mixing and panning are out of scope, and so is dynamic balance,
which MG-212 covers. No recordings or artist styles are used.
