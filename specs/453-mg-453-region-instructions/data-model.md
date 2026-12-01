# Data model: MG-453 Region instructions

## RegionInstruction
| Field | Rule |
|---|---|
| text | 1..2000 bytes, UTF-8, newlines/tabs allowed, no other control characters |
| fromBar, toBar | 1-based inclusive, 1 <= fromBar <= toBar <= 100000 |
| tracks | 0..64 names, each must exist in the song version; empty = every track |
| notes | 0..512 stable ids; each must be a note of a scoped track starting inside the bars |
| constraints | 0..16, each 1..500 bytes, single line |
| role | one of the built-in role profile ids (default `revision_specialist`) |

## InstructionScope
fromTick (bar start), toTick (start of bar toBar+1, exclusive), tracks (name, index, stable track id), inScope note ids
(onset inside the range on scoped tracks), soundingInto ids (onset before, still sounding), chosen ids, omittedTracks
(name, note count), omittedNotes total, locked (descriptions), beyondEnd flag, diagnostics (code, field, message).

## Payload `mg.region.instruction.payload/1`
{instruction, constraints[], role, scope {fromBar,toBar,fromTick,toTick,tracks[],chosenNotes[]}, context {tempoBpm,
meter "n/d", key, chords[{symbol,start,duration}], notes[{id,track,pitch,start,duration,velocity,locked}]}, omitted
{tracks, notes}}.

## Record `mg.region.instruction/1` (brief blob) + event `region.instruction` (subject = workspace id)
Event payload: {schema mg.region.instruction.event/1, hash, revision, token, branch, actor "user", summary}.
