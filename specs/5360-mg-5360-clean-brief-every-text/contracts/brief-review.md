# Contract: the review of a whole brief (MG-5360)

`include/midigenesis/ai/brief_personal.h`, `mg_core`, no Qt, no network, no file:

- `Review reviewBrief(const brief::Brief&)`: the details of every free text, each once (data-model.md). Without a detail outside the sentence it equals
  `scan(brief.sentence)`.
- `std::string cleanSentence(std::string_view)`: `sanitise` with its own scan, and the repeats as whole words.
- `brief::Brief cleanBrief(brief::Brief)`: the brief with every found detail, and its repeats as whole words, replaced by the suggestions. A brief
  without a detail comes back unchanged. The result's `reviewBrief` holds none of the replaced words.
- `sanitise(sentence, review)`: findings of other texts are skipped.

`include/midigenesis/ai/brief.h`: `std::string localIntent(const Profile&, std::string_view sentence)`: the intent of a brief read here.

`prepareWrite`: `PreparedSend.personal = reviewBrief(approved)`. `checkSend` refuses with `brief.personal_unreviewed`, 0 calls.

Window, at Write with an AI: one question with the words of MG-3450. Keep: prepare as written. Sanitise: the cleaned brief is shown and prepared. Edit and
Cancel: nothing is prepared. Edit with no detail in the sentence says (%1 = counts and kinds, "; edit"):

**W1**, all details in section names, focus there: "Nothing was sent. The details are in the section names, not in your sentence. Change them there, then press
Write again (%1)."

**W2**, else, focus on the sentence: "Nothing was sent. The details are in a text of the brief that can't be changed here, not in your sentence. Press Write
again and choose Sanitise, or press Brief for a new brief from your sentence (%1)."

At the AI brief step the question is the one of MG-3450; Sanitise puts `cleanSentence(sentence)` into the box and the request.
