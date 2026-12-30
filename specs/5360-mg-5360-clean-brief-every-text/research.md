# Research: MG-5360

- **Decision**: one combined review for the question and the guard. **Why**: `checkSend`, `rowRecord`, `summaryLine` and `questionText` of MG-3450 work
  unchanged. **Other ways**: a list of reviews, one per text (every caller and the prepared send would change; a detail would be asked about twice).
- **Decision**: the copied intent is made again from the cleaned sentence. **Why**: it is cut at 300 bytes; half an e-mail address or phone number is no longer
  recognised by the scan and would stay. **Other ways**: scan the intent only (leaves the half detail); drop the intent (the writer loses a line it had).
- **Decision**: found words are replaced wherever they stand. **Why**: an AI's intent can say "Song for Maren" without a cue word, which the scan can't see.
  **Other ways**: a wider scan (false alarms on musical briefs, MG-3450 user story 2).
- **Decision**: no second question for words kept in the sentence. **Why**: MG-3450 settled one question per sentence and run; a repeated question teaches people to
  press Keep. **Other ways**: ask again at Write (today's test counts one).
- **Finding**: `sanitiseBeforeWrite` in `tests/gui/test_brief_personal_gui.cpp` (written 2026-12-29, not run before this feature) already looks for the words in the whole
  writer request, so it should be red on the code before this feature. The run is recorded in tasks.md.
- **Finding**: the default feels, tunings, roles and section names of both profiles hold no cue of the scan (read in `src/ai/brief_profiles.cpp`).
