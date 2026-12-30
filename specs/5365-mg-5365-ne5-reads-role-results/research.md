# Research: MG-5365

Sources: q10-rule-v2.md (the copy in tests/oracles/ne5/q10/inputs), MG-1134 (spec, data-model, contract, research R10 and R12), MG-1342 (contract, data-model), MG-362
data-model, MG-173 FR-004, MG-1038 FR-001, MG-4717 (stand-in track names), and the hand-written expected rows in tests/core_standalone/fullsong_records_check.cpp.

## R1 How a role result is recognised
- Decision: the first JSON object in the text that parses. If it has a `patch` object it is a role result. Otherwise the line reader reads the text.
- Rationale: MG-173 takes the first JSON object of a free reply. No statement of NE5's line language is a JSON object, so no planted case changes its reader.
- Alternatives: the file name or a field of the record (MG-1134 names no format).

## R2 The format name
- Decision: `mg.role.result/1` and `/2`, or none. Another name: no notes.
- Rationale: format 2 only adds claims (MG-2216). A missing name is a fault of the answer that the product judged already; the notes are clear without it.

## R3 The track of a note
- Decision: the song's track of that name; else, when the window names its track, the window's; else no note.
- Rationale: a request can hold a stand-in for the name (MG-4717), and a window is one track (MG-375 FR-003).
- Alternatives: no note for an unknown name (would fail true folders).

## R4 Copied tool notes
- Decision: the latest receipt in file order of the same window, song and arm, `current` and delivered before the answer, that offers the identical note. No counting.
- Rationale: MG-1134 FR-012 and R12. File order is call order. The attempt number isn't used: `current` already means the accepted attempt.

## R5 Check-built answers
- Decision: the four proofs of the spec. The receipt's argument hash isn't compared.
- Rationale: MG-1342 stores the draft byte for byte, and MG-1134 gives the answer the id of the attempt's last request, whose reply has another hash. The argument hash is taken over
  all arguments of the call in the product's own JSON form; NE5' knows neither the other arguments nor that form for sure.
- Limit: a draft swapped together with its answer record isn't found. The same limit holds for product-written records in rule section 10(3).

## R6 The overlap rule
- Decision, per track and pitch, notes in order of start and then of the answer: when a note ends after the next one starts, it ends one tick before that start, but lasts at least one
  tick; if the next one starts at or before the new end, it starts one tick after it and keeps its own end, but lasts at least one tick.
- Rationale: MG-1038 FR-001 word for word, with its two worked examples (0-480 and 240-720 give 0-239 and 240-720; 0-480 and 0-240 give 0-1 and 2-240).
- Open in the text, chosen here: see spec, Assumptions. Folder R-24 holds the point "one tick apart", which follows the
  export's code after the reader's finding F1 (reads-5365.md). The chain of three depends on the order shift before trim; its README row says so.
- Order of notes with one start: "stored id". Ids are given in the order of the answer (MG-362 FR-006), and two windows never share a start on one track.

## R7 What takes part in the overlap step
- Decision: accepted model notes, `offline_window` notes, and the exported notes of set-aside windows as fixed neighbours.
- Rationale: the export sees the whole track. A neighbour from an offline or a set-aside window can shorten a good note. Exported notes are already in their final form, so they
  only shorten others.

## R8 Origin after the step
- Decision: unchanged. Rule section 4(2) treats export rules (rounding, track map) apart from the expansions of section 2.
- Alternatives: `deterministic_expansion` as for the declared clamp (MG-1134 writes `model_direct` with the transform's name, so every such note would be a wrong cause).

## R9 Two notes with one start in the answer
- Decision: both are read. If the product refuses such an answer, it is never accepted and never reaches this step.

## R10 A window's track
- Decision: the text before `@` in the window's `key`; the second window with the very same key is the role with `-2`, and so on. A window without a key holds every track, as before.
- Rationale: MG-1134 data-model, "A role is the track's part of the window key … Two tracks with the same key part get `-2`, `-3`".
- Limit (reads-5365.md, F3): today's writer numbers windows by their key, so two such tracks get one window number and NE5' reports `duplicate_record`. That is the writer's side; the
  `-2` rule here can't help. Named in the field map.
