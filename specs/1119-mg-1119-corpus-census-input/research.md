# Research: MG-1119

## R1 Topic 5 versus pinned copy
- Decision: pinned byte copy under tests/fixtures.
- Rationale: CC-002 parses a five-column markdown table; research's topic rewrite may change its form; the pin keeps the counts identical by construction.
- Alternatives: parse topic 5 (rejected: coupled to research wording); read the commit object at run time (rejected: child process, shallow clones).

## R2 Proving no paper read
- Decision: CC-002b path-constant self-check.
- Rationale: the corpus evidence is large and local-only, so a second full root is impractical; all paths the program opens come from its three constants.
