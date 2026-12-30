# Data model: MG-5360

- **Finding** (MG-3450) gets `field`: empty for the sentence, else `intent`, `tuning`, `feel`, `sections`, `lanes` or `parent`. `offset` and `length` count in that text.
- **Review of a brief**: a `Review`. `findings`: those of the sentence, sorted by offset, then the added ones in the order of the list of free texts.
  `sentenceSha256`: the sentence's checksum when nothing was added, else sha256 of `mg.brief-personal/1\n` and for each free text
  `<name> <bytes>\n<text>\n`.
- **Keep**: that checksum in `Run.personalKept`, as today. Nothing is stored beyond the run's counts.
