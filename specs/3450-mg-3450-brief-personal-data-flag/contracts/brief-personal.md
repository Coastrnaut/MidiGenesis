# Contract: brief personal details (MG-3450)

Header `include/midigenesis/ai/brief_personal.h`, namespace `mg::ai::personal`, mg_core (no Qt, no network, no file).

- `Review scan(std::string_view sentence)`: findings per data-model; deterministic; placeholders and musical words
  are never findings.
- `std::string sanitise(std::string_view sentence, const Review&)`: every flagged span replaced by its suggestion; all
  other bytes unchanged.
- `Status checkSend(const Review&, const std::vector<std::string>& keptSha256)`: ok when not flagged, or when
  `review.sentenceSha256` is in the kept list; else `brief.personal_unreviewed` (`kUnreviewedCode`).
- `std::string summaryLine(const Review&, std::string_view choice)`: "N personal detail(s): name a, health b, place
  c, contact d; <choice>" listing only non-zero kinds; never the words.
- `Json rowRecord(const Review&, std::string_view choice)`: the step row object of data-model.
- `std::string questionText(const Review&)`: shown to the person only: each finding as "- <kind>: \"<words>\" ->
  <suggestion>", then the four choices and the note that the check can miss details.

Proof E (`orchestration/sentence_song.h`):
- `PreparedSend.personal` (Review of the sentence; set by `prepareBrief` and `prepareWrite`).
- `Run.personalKept` (sha256 list).
- `sendOnce` (brief and write): `checkSend` first; refusal: no sent event, no transport call, no `sends` change; a
  flagged send that passes adds `row["personal"] = rowRecord(review, "kept")`.

GUI (`ProofEPanel`):
- `setPersonalChoice(std::function<ai::personal::Choice(const QString& question)>)`; unset: a question box with Keep,
  Sanitise, Edit, Cancel (default and Escape Cancel, accessible name "Personal details in the brief").
- At `prepareAiBrief` and `write` (AI path): flagged and not kept → ask. Keep: sha into the run's kept list, prepare.
  Sanitise: sentence replaced (box, or the brief's sentence for Write), prepare again. Edit: nothing prepared, focus on
  the sentence. Cancel: nothing prepared. The status names the choice and counts only.
