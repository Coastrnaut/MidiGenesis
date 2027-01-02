# Research: Asking for help never does anything else

- **Decision**: the question is asked at the start of each program, not in each parser. **Rationale**: a new parser can't forget it. **Alternative**: a rule in every
  parser; that is what failed in `lifecycle`.
- **Decision**: `--help` is never a value. **Rationale**: `parseOptions` refuses values that begin with `--` already; in the other parsers the word would be stored or passed on. Research's
  sentence AC-4 keeps a word after a value option as its value; this holds for `-h`, which `parseOptions` accepts as a value.
- **Decision**: a table with function pointers replaces the chain of comparisons in the dispatcher. **Rationale**: a command that isn't in the table can't run, and a command in the
  table is always in the help (AC-1).
- **Decision**: the exit codes of a bare call stay (`lanes`, `memory` and others print their usage with exit 2). **Rationale**: AC-5; scripts may read them.
- **Decision**: a JSON result that fits into 4096 bytes keeps its one line. **Rationale**: scripts that read short results by line go on working.
  **Alternative**: always indented; it changes more output than the acceptance asks for.
- **Decision**: files written with `--out` keep one line. **Rationale**: AC-3 asks for the same bytes.
