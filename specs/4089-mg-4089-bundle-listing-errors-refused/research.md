# Research: An evidence bundle is never called complete when a folder could not be read

- **Fault, reproduced by research on the gated build** (R297): 13 files, E-02 not listable: exit 0, `bundled`, 5 files, then `verified`; the good bundle from before was replaced.
- **Cause**: the walk ends at the first error, and the error is not looked at after it. The error of a single entry's kind is also ignored.
- **Decision**: an own walk with one iterator for each folder. **Rationale**: after an error the standard recursive iterator is at its end, so the folder can't be named. **Alternatives considered**: the
  recursive iterator with the last name remembered (names the folder before the fault, not always the one at fault); skipping folders without the right (that is the fault).
- **Decision**: refuse before writing. **Rationale**: nothing has to be taken back, and an earlier bundle can't be lost. **Alternatives considered**: write, then delete (loses the earlier bundle).
- **Decision**: tests with fixed results. **Rationale**: the old evidence.py has the same fault, so a comparison with it would call the fault right.
- **Open for research**: the content of folders behind links is left out without a word, as before.
