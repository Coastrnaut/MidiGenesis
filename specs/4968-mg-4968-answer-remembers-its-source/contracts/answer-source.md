# Contract: source bars of a motif answer (MG-4968)

- Reading: only versions by `agent:arranger` whose scope starts with "answer of bars " and has two whole numbers, first <= last. Anything else is no answer.
- Comparison: notes of the changed part starting in the source bars; start, length, pitch, velocity, articulation.
- Words: `the answer was made from bars 1-2 of "Lead", and bar 1 has changed since`.
- `studio proposals accept`: `ws.proposal.context_stale`, the words, "; make the answer again; nothing was changed". The refusal is recorded as other refusals.
- `studio proposals list`: state `stale`, the code and the words.
- Panel: the words after the notice that the song changed; "Prepare it on the current song" is not offered.
- Promotions: the sentence "The answer was made from bars 1-2 of "Lead", and bar 1 has changed since." in `changed_since_draft`.
