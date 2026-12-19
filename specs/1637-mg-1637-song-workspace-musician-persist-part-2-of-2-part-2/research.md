# Research: MG-1637

## Where the declaration is kept
- Decision: a JSON array text under the metadata key `reference_licences` of the song.
- Rationale: score toJson/fromJson already persist the whole metadata map, so workspace versions, .mgproj, composition
  JSON, the portable archive and the bundle's composition.json carry it without a format or schema change (old files
  open unchanged; songs without the key keep their bytes, SC-003).
- Alternatives: a new envelope field (changes the workspace record format and its hashes; rejected); a side file in the
  project folder (not carried by .mgproj or exports; rejected).

## How it is stored
- Decision: build the next envelope from the read one with only the metadata changed, kind manual_edit, through
  `WorkspaceService::commit` with the read token; the plan state is kept because the music is unchanged.
- Rationale: applyManualEdit would detach an attached plan for a change that touches no note. The service refuses a
  stale base (`ws.service.stale`) and refuses a manual edit from an agent; the function refuses an agent first with
  `ws.licence.not_permitted` so the reason is clear.

## Validation
- reference 1..200, licence 1..300, declared by 1..100 bytes; address starts with `http://` or `https://`, has a host,
  at most 2000 bytes and no spaces; date YYYY-MM-DD and a real calendar date (leap years counted); no control
  characters anywhere. Errors: `ws.licence.field` naming the field; `ws.licence.full` at 64; `ws.licence.unreadable`
  for a damaged stored value.

## Export
- The MIDI file is unchanged (no agreed place for it). The bundle manifest gets `referenceLicences` only when the song
  has declarations, so other bundles keep their bytes.
