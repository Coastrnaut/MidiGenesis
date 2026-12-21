# Research: MG-2796

- **Decision**: change the repeats only. **Rationale**: the first statement is what the musician wrote for these
  chords; a repeat over other chords was never written. **Alternative**: snap every statement; rejected, it changes
  written notes and equals `FOLLOW HARMONY`.
- **Decision**: only themes that do not fit the loop. **Rationale**: a theme that fits meets the same chords each time.
  **Alternative**: every theme; rejected, it changes most songs without need.
- **Decision**: use the strong-beat snap of MG-620. **Rationale**: tested, keeps passing notes. **Alternative**:
  transposing each repeat to the chord root; rejected, it moves every note.
- **Decision**: default on, under sound rules 2. **Rationale**: the acceptance says a theme must not loop blindly; an
  option that nobody sets would leave it so. Old songs replay through the MG-3487 rule. Reversible: `--sound-rules 1`.
