# RP-224 plain-English checklist

Use this list on one target doc at a time. Answer each check yes or no by reading. A doc passes when every answer is
yes. Quotes of the owner's words, of frozen records and of literature keep their exact text; checks 1-6 do not apply
inside them, but an explanation may follow them.

1. **Terms defined at first use.** Is every term that a reader with basic programming skills might not know explained
   the first time it appears, in the same sentence or the next one, or linked to its glossary entry?
2. **No unexplained abbreviation.** Is every short form (capital letters, or letters with digits, for example RC1,
   MGL, X06, C01) spelled out or linked at its first use in the doc? Common words of the field (MIDI, PDF, URL) still
   get one glossary link.
3. **No regex.** Is the doc free of regular-expression patterns that a reader must read or type? A pattern quoted from
   a frozen record may stay, with a sentence saying in words what it matches.
4. **Named commands.** Is every command a reader is asked to run written as a named command or preset, with no
   pattern argument to type?
5. **Short sentences.** Are all sentences at most 30 words long? Tables, quotes and reference entries are exempt.
6. **One idea per paragraph.** Does each paragraph or list item make one point, with its evidence next to it?
7. **Numbers unchanged.** After a rewrite, does every number of the old text appear in the new text with the same
   value and the same meaning? (Answered by the diff review in review-form.md.)
8. **Claims unchanged.** After a rewrite, does every claim keep its strength: no stronger verb ("shows" for
   "suggests"), no dropped limitation, no dropped evidence label? (Answered by the diff review.)
9. **Links work.** Does every link in the doc point to a file or heading that exists?
10. **Plain words.** Where a plain word exists (use, show, about), is it used instead of a rarer one (utilise,
    evince, circa)?
