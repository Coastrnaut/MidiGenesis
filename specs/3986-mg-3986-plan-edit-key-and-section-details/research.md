# Research: MG-3986

All findings are from reading the code on 2026-12-23; no outside source was needed.

## How a key text is read

- **Decision**: today's reading first (`TONIC MODE`), then the prompt reader over the whole text.
- **Rationale**: the prompt reader knows all common ways to write a key and is tested. Today's reading also knows modes that the prompt reader
  doesn't, for example `minor_pentatonic`, and it guarantees the same bytes for every text that works today.
- **Alternatives considered**: a third reader (there are two already, the prompt's and the strict one for measuring); extending the strict one (it
  is used by registered measurements and must not change).

The prompt reader takes a lone note only as a capital after "in" or "key". The function puts "in " before the text and writes the first letter
as a capital. The field holds nothing but a key, so the reason for that caution, the article "a", doesn't exist here.

## How a row knows its section

- **Decision**: the row stores the section's name in the AI's plan, and only if it differs from the row's name.
- **Rationale**: section names are unique in a valid plan, and the AI's plan is stored unchanged, so the name is a safe reference. An unedited
  plan keeps its stored bytes and its fingerprint.
- **Alternatives considered**: the row's position (wrong after a move or an added row); a number for each section (would change every stored
  plan); comparing details (a plan can have two equal sections).

## Tracks that name a section

- **Decision**: rename the references together with the section.
- **Rationale**: today a rename of such a section is refused with `mgl.sem.unknown_reference`, so the edit isn't used. References are in two
  places: `TrackStmt::sections` and `SectionOverride::section`. No other part of the plan names a section.
- **Alternatives considered**: only a clearer refusal (the person could never rename a section that a track names).

## Older programs

`planDraftFromJson` ignores unknown fields, but the stored fingerprint is computed from the known ones, so an older program reports a plan
with `from` as damaged. The fields for layers and tuning (MG-3538) have the same limit. Only plans with a renamed section are concerned.

## Not changed, but seen

- `planTranslation` (the comparison of brief and plan) shows a brief key `E` and a plan key `E major` as different. This is a display of its own
  and is reported to the lead.
