# Research: MG-5284

Facts read in the gate-13 join (`feat/mg-4803-4666-g13`, d68b11878c): `src/gui/ai_answer_box.cpp`, `src/gui/ai_verb_panel.cpp`,
`src/gui/ai_new_song_window.cpp`, `src/gui/mainwindow.cpp`, `src/ai/api_verb_route.cpp`, `include/midigenesis/workspace/*.h`.

## R1 A middle state instead of moving the rename after the store

- **Decision**: three names: unused `api-call-<n>.txt`, taken `.taken.txt`, used `.used.txt`. Take where MG-5231 takes for use today
  (`AiAnswerBox::takeForUse`, before `flow_->keep` and before `importChart`); settle after the song holds it; resolve taken files at
  every opening of a writing window.
- **Rationale**: the rename before the store is what keeps two windows from applying one answer (MG-5231 FR-017); moving it after the
  store would lose that. A stop now leaves a visible taken file, which the next opening resolves against the song.
- **Alternatives**: a journal of uses (a new file kind, more to keep consistent); marking after the store only (two windows could both
  apply).
- **Limit**: another studio that opens the same song while a first one is between its take and its store sees the taken file as not
  held and gives it back; the first one's store still lands, and a second apply of it is refused by FR-005's test.

## R2 How the song tells that it holds an answer

- **Decision**: a kept candidate names its request in its details (`call_record`, ai_verb_panel.cpp `d.parameters`). An applied
  Create doesn't: `importChart(..., ProviderRef{"ai_verb.create", model})` has no request field. For Create, the song holds the answer
  when its newest kept chart text (the chart project's kept source of the head) is byte for byte the chart the panel took from the
  answer (the text it gives `importChart`).
- **Rationale**: no change to the song's data format or to fixture hashes. The stop in question comes right after the commit, so the
  head is that commit; if another edit came between, the answer is offered again (safe), and applying it then goes through
  Create's question before replacing the song.
- **Alternatives**: a `request` field in `ProviderRef` (song format change, validation and hashes); a note in the song's audit (no
  general note store for this).

## R3 Request facts

- **Decision**: the opening line records `verb`, and for edits `base_revision` and `bars`; no text (MG-4803 FR-008 holds). The panel
  already has `input_.baseRevision` and the section's bars when it sends.
- **Rationale**: without them a brought-back edit can't be checked against the song it was made for.
- **Alternatives**: guessing the verb from the answer text (unreliable); facts in the answer file (the file is the answer as it came,
  MG-5231).

## R4 Applying without sending

- **Decision**: a reply built from the stored file (text, call id, file path, `broughtBack` true) goes into `AiVerbPanel::reply`;
  the transport isn't called; the outcome line (`recordOutcome`) is written as for a fresh answer.
- **Rationale**: one path for the chart check, preview, locks and Apply (Constitution IV).

## R5 New songs

- **Decision**: answers of keys whose opening lines carry `no_stored_song` (ruling 450) and that hold no `song-stored` mark;
  `markSongStored` is written by the New song window when its song is stored in a folder (a write at store time, never at opening).
- **Limitation**: a stop between storing the new song's folder and writing its mark leaves the answer listed in the New song window as
  well as in the stored song; applying it in the New song window makes another new song, not the same song twice. Named in the
  contract.

## R6 F4, F6, F7

- F4: `storeAnswer` sets `cut_off` when `!r.ok || MaxTokens`; after a Cancel `r.ok` is false although the text may have ended with
  the model's own stop. Decision: `whole` when the stop reason is the model's end of turn and the text is complete, whatever the
  Cancel. Checked first against the chain's result for a Cancel that came after the last byte.
- F6: `releaseKeptAnswerClaims()` clears every claim at each opening. Decision: a claim ends when its panel lets the answer go.
- F7: `offerUnusedApiAnswers` already compares `songId()`; a panel of a song in memory is skipped explicitly as well.
