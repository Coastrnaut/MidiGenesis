# Research: MG-5284

Facts read in the gate-13 join (`feat/mg-4803-4666-g13`, d68b11878c), corrected after the outside reading
`closeout/converge-5284-g15.md` (S1 to S8, M1 to M6) and ruling 508: `src/gui/ai_answer_box.cpp`, `src/gui/ai_verb_panel.cpp`,
`src/gui/ai_new_song_window.cpp`, `src/gui/mainwindow.cpp`, `src/ai/api_verb_route.cpp`, `include/midigenesis/workspace/*.h`.

## R1 A middle state instead of moving the rename after the store

- **Decision**: three names: unused `api-call-<n>.txt`, taken `api-call-<n>.<ms>.taken.txt` (the take time in the name, one rename,
  N9), used `.used.txt`. Take a brought-back answer only when the person presses Apply (`AiAnswerBox::takeForUse`, before
  `flow_->keep` and before `importChart`), a fresh edit answer before its candidate is stored as today (N5), never at the opening
  (S1, ruling 508); the studio marks itself running first and doesn't take when it can't (N1); settle after the
  song holds it; resolve taken files at every opening of a writing window. `answerName` learns the taken name, with or without a
  readable time (V3), so `forgetAnswers`
  (privacy), `answerOnDisk`, `giveBackNeverSent`, `resendRefusal` and `storeAnswer`'s name check (money) see it (M2).
- **Rationale**: the rename before the store is what keeps two windows from applying one answer (MG-5231 FR-017); moving it after the
  store would lose that. A stop now leaves a visible taken file, which the next opening resolves against the song.
- **Alternatives**: a journal of uses (a new file kind, more to keep consistent); marking after the store only (two windows could both
  apply).
- **Limit**: for a song with a folder, a second studio opens it read-only and renames nothing. For a new song (no lock) a taken file
  is given back only when every studio running at its take time has ended, this studio included (V1) (MG-5277's
  `earliestRunningStart`, the take time beside the
  file); when that can't be told it stays taken and is named (S3, ruling 508).

## R2 How the song tells that it holds an answer

- **Decision**: a kept candidate names its request in its details (`call_record`, ai_verb_panel.cpp `d.parameters`); it is held when
  the call **and** the request's sha256 are equal, because call numbers can repeat after a new cost record (S8); a discarded
  candidate still counts. An applied Create doesn't name it: `importChart(..., ProviderRef{"ai_verb.create", model})` has no request
  field. For Create, the song holds the answer when a version of the song's history on the recorded branch (any version, not only the
  newest) holds, as its kept chart text, byte for byte the chart the panel took from the answer.
- **Rationale**: no change to the song's data format or to fixture hashes. Looking at every version on that branch keeps an answer
  from being offered again after a failed mark followed by an edit (S8).
- **Alternatives**: a `request` field in `ProviderRef` (song format change, validation and hashes); a note in the song's audit (no
  general note store for this).

## R3 Request facts

- **Decision**: the opening line records `verb`, `branch`, for edits `base_revision`, for a Section edit `occurrence`, `lanes` (the
  chart's fixed codes) and `ticks`, for a Global change `fields`, for Create `dialect`; the brief part's requests get `brief` (M4). No
  text (MG-4803 FR-008 holds). The panel has these when it sends (S5).
- **Rationale**: without them a brought-back edit can't be checked against the song and branch it was made for: two branches can share
  a head revision, bars alone aren't a Section edit's scope, and the permitted fields and the dialect came from the sentence.
- **Alternatives**: guessing the verb from the answer text (unreliable); facts in the answer file (the file is the answer as it came,
  MG-5231).

## R4 Applying without sending

- **Decision**: at the opening the stored text is only checked and shown: a request is built from the recorded facts and the song at
  the base revision, without a sentence and without a question, and the chart, scope and lock checks run; `AiVerbPanel::reply` is not
  used then, because for an edit it takes the file and calls `flow_->keep` at once (S1). Apply then goes the normal way; the transport
  isn't called. The outcome line (`recordOutcome`) goes to the answer's key (M5), and MG-4803's kept line is written when the answer is
  held, saved or discarded (S4, ruling 498).
- **Rationale**: one path for the chart check, preview, locks and Apply (Constitution IV), and nothing written by an opening.

## R5 New songs

- **Decision**: answers of keys whose opening lines carry `no_stored_song` (ruling 450) and whose `song-stored` mark isn't complete.
  Each answer carries its key; marks, renames and record lines go there. The New song window writes the mark in two steps for the
  key of the answer that went into the stored song and for its own key (N4): "being stored in <id>" before storing, completed after (S2). `writeSongFolder` gives the stored
  song an id of its own, so the mark names that id, and the stored song finds the answers through it.
- **Rationale**: a stop between the folder and the mark is resolved at the next start by looking whether the song <id> exists and holds
  the answer's chart; so the answer is never applied a second time (SC-002). No path stands in the mark.
- **Alternatives**: marking with the window's current id (the wrong key, S2); a path in the mark (privacy reading needed).

## R7 What needs the sentence

- **Decision**: the person's sentence isn't stored anew (ruling 508, S6). Of the checks, `buildVerbRequest` reads tempo, key, fields
  and dialect from it (now from the facts), refuses an empty sentence (not for a brought-back answer) and may ask a question (never for
  a brought-back answer); `checkVerbReply` names the part that was asked for (`namedPart`) and the sentence's musical intent. Those two
  are shown as not checked; an answer whose check can't run without them is only shown, copied, saved or deleted.
- **Rationale**: more text on the disk is what ruling 508 refuses; the facts cover the chart, scope and lock checks.

## R6 F4, F6, F7

- F4: built by MG-5231 (e954205230): a whole answer after Cancel is stored as whole. Here only a guard test (M1).
- F6: `releaseKeptAnswerClaims()` clears every claim at each opening. Decision: a claim ends when its panel lets the answer go.
- F7: built by MG-5231: `offerUnusedApiAnswers` compares the panel's `songId()` (M1).
