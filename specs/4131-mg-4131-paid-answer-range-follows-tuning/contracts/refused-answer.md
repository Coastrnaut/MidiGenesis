# Contract: refused answers

1. `noteRangeInSong(song, role, program)` gives equal results to `instrumentForTrack` for every song without tuning that was not
   opened from a file. In every other song it is never narrower.
2. The code of a refusal stays `ingest.instrument_range`. Its message: `pitch P (NAME) is outside INSTRUMENT LOW..HIGH (l..h)`.
3. Order in `ContextActionService::create`: judge, store (candidate or `answer.refused`), then return to the seam. A store error is
   returned to the seam and ends the action.
4. Order in a revision: `answer.refused`, then `revision.result`. If the second write fails, the request stays "uncertain" and the
   answer is already kept.
5. Texts for the person:
   - reason: `TRACK, bar B, beat N: MESSAGE`; without a known place only the message;
   - several: the first three, then `and N more`;
   - place: `The answer is kept: AI activity, Refused AI answers. Nothing was sent again.`
     without readable notes: `The reason is kept: AI activity, Refused AI answers; no notes could be read. Nothing was sent again.`
6. The AI activity view lists the newest 20 under "Refused AI answers (N)"; a row's children are the notes in words.
7. No text of the model is in the record. A test puts a sentence in the answer's summary and searches the stored bytes.
