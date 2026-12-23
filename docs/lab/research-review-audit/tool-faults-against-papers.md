# Do the known tool faults contradict our papers? (group R68, 2026-12-23)

Status: method written 03:11 EST, before the papers were read for this question. Reading only: no product program, build, test or
provider is run. Proposals only; no paper is edited.

## Question

Groups R51, R52, R60, R62, R63 and R64 found places where the program says less, or something else, than it does. Do sentences in our papers
say the opposite?

## Method (fixed before the results)

- **Papers.** `manuscript.md`, `technical-report.md`, `mgchart-manuscript.md` and `argument-map.md` in `docs/lab/paper`, read from the first line to the last, at
  50a976122a. Line numbers are those of that commit.
- **Which sentences.** Every sentence that says what the program, its tools, limits, safeguards or records do: locks, refusals, budget, consent,
  audit, sandbox, transcripts, tool replies, provenance, "never silent", "always announced", "every". Sentences that report a measured
  number are taken only when they also state such a property.
- **Which build.** The build that the sentence is about: the papers' pin `f30c9b8d`, the frozen build `3190b5597e`, or the later one it names. The
  code of that build is read with `git show`. A fault found on a December 22 build is not carried back without reading the older code.
- **Verdicts.** *Stands*; *stands only for the pin* (true there, not for a later build); *wrong*; *too broad* (true for the tested path, not for all that the
  sentence covers); *cannot be told*.
- **A proposed sentence** for each wrong or too broad one. It replaces text inside the same line, so no line is added or removed.
- **Order.** Abstract and contributions first, then claims about safety and records, then the rest.
- Sentences under "Consequences fixed before the runs" are never changed.
- **Planted statements**, sorted by the same reading of the pin's code: P1 (true) "A commit to the song workspace that is based on an old
  revision is refused." P2 (false) "When the outcome of a paid request is uncertain, its reservation is released."
