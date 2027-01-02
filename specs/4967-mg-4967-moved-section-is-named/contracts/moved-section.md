# Contract: moved sections (MG-4967)

- Words for neighbouring bars with the same pair: "sections bars 9-12: was C, is B"; one bar: "sections bar 9: was C, is B"; no section now:
  "sections bars 9-12: was C, is none". Without sections: "the music of bars 9-12 stands in bars 5-8 now".
- Refusals: `ws.proposal.context_stale`, the words in the list of changes, after "sections bars N" for changed borders if there are any.
- Inbox and tasks: reason kind `section`; no replacement is stored. The text is "section " and the words above.
- Promotions: a sentence before "Look at these parts again", in all reports of MG-4737: "Other sections stand where this draft writes: sections
  bars 9-12: was C, is B." Field `moved_sections`, an array with the words of each place, only when there is one.
- No moved section: every answer as before, without the field.
