# Research: MG-4184

- **Decision**: every whole semitone -6..+6 for REGISTER. **Rationale**: the even steps of the other settings skip ±3, and a
  range is read as "every value between was the same". **Alternatives**: the 11 even steps (rejected: claims untried
  moves); -12..+12 (rejected: doubles the compiles; an octave move is rarely the same notes).
- **Decision**: both ends move together. **Rationale**: the research finding is about the register's place, not its span;
  one number per track keeps the 40-number limit meaningful. **Alternatives**: each end its own number (rejected: two numbers
  per track and spans that invert).
- **Decision**: the `not tried` list is fixed in mg_core and the test derives the expected list from the grammar's keyword
  table. **Rationale**: mg_core does no I/O; the test keeps the list and the grammar in step. **Alternatives**: parse the
  grammar at run time (rejected: I/O in core, and the product would read docs).
- **Decision**: a move past MIDI 0..127 is not compiled and ends the range. **Rationale**: such a register cannot be
  written in MGL. **Alternatives**: clamp (rejected: a clamped register is another value than the one named).
