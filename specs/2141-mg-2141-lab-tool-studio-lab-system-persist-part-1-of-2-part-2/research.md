# Research: The tool-safety fuzz run ends without a stack overflow

## Where the recursion was unbounded

- **Decision**: bound `TextParser` in `studio_toolsafety_oracle.cpp`.
- **Rationale**: every other reader on this path has a limit: the message reader stops at 64 levels, the general JSON reader at
  128, the schema check at 16. `TextParser` stopped at 100,000. The fuzz gives it 2,000 levels per deeply nested input. With
  500 bytes per level, which a build without optimisation can need, that fills the 1 MB stack. The slot note of 2026-12-07 in
  e15.md records exit 0xC00000FD on such a build.
- **Alternatives considered**: a parser without recursion. Rejected: more code for text that is refused anyway.

## Which bound

- **Decision**: 128 levels: the number of lists and objects that are open at the same time.
- **Rationale**: above the 64 of the message reader, so no message that the product accepts is refused by the judgement for its
  depth. Equal to the general reader, so both agree there too.
- **Alternatives considered**: 64. Rejected: the arguments sit inside a message, and a bound below the product's could show
  false disagreements.

## Showing the failure on Release

- **Decision**: the test text has 90,000 levels, below the former limit.
- **Rationale**: with the former limit the parser would go 90,000 levels deep, which no default stack holds, on any build. So the
  test fails on Release as well, and not only on Debug.
- **Alternatives considered**: 2,000 levels as in the fuzz. Rejected: an optimised build survives that, so the test would pass
  with the fault present.
