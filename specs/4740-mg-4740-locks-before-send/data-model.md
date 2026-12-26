# Data model: MG-4740

Nothing new is stored.

## SendReach (in memory)

| Field | Meaning |
|---|---|
| wholeSong | the answer replaces the song; the other fields are not read |
| tracks | the ids of the tracks that may change |
| begin, end | ticks, `[begin, end)` |
| notes | when not empty, only these notes may be changed or removed (Revise) |
| add, remove, pitch, velocity, length, timing, controllers | what the answer may do |

A reach with no track, no time or no permitted kind of change gives no trial, and no trial means "not refused".

## Reach of each request

| Request | Reach |
|---|---|
| AI brief, Write, repair of Write, Create | whole song |
| Section edit | tracks of the lanes, the selected ticks, every kind |
| Global change | every track, the whole length, the permitted fields; no add, no remove |
| Vary, Regenerate | target tracks, target bars; notes only, every kind |
| Revise | as Vary, but only the chosen notes may be changed or removed |
| Ask, offline engines | not asked |

## States of a refused request

- Refused at the preview: no preview, no record.
- Refused at Send of Write or of a verb: no sent record; the preview is taken back.
- Refused before a request of a contextual action: the action ends `failed (ctx.locked)` with 0 requests, or `stored` with the answers it has.
- Repair of Write not sent: the run ends `declined` with the code `proof_e.locked`; the written song stays on its draft.
- Repair of a plan not sent: the attempt ends `refused` with its reasons and kept text, one request, 0 repair turns.
