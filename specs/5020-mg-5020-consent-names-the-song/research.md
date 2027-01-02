# Research

**R1 Is the consent compared with the shown name?** No. `wordingOf` hashes the question with an empty name and without the request's cost. So a title can't end or give a consent.

**R2 Where does the title come from?** `AiVerbPanel` hands `info().title` over just before each send (MG-4776). Both the question and the title file use it.

**R3 Text format.** The question box guesses whether its text is markup. A title with markup in the first line could then change the whole question. Decision: plain text. Alternative: remove such characters from the title. Refused: the person would read another title than their own.

**R4 Length.** The song's title has no limit that this window could rely on. Decision: 120 characters. The lines about model, key and cost stay on the screen.
