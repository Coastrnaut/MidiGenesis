# Research: MG-4935

- **Decision**: a new option `--main`. **Rationale**: the check as it stands opens the seal file and walks the sealed folder, and
  the lead asks to look only at the fixture files. **Alternatives considered**: registering the check unchanged (opens the
  seal file); a CMake-only hash comparison (would leave the existing rules on targets, prose and songs out of the gate).
- **Decision**: a new test name. **Rationale**: the old one was retired on purpose in cf1b87619f and MG-2738 lists it as retired.
- **Decision**: the changed copies are made by the test script and not by the program's own planted cases. **Rationale**: those copy the
  seal file into each tree.
- **Fact**: 74 = 24 briefs + 24 target lists + 24 songs + the seed list + the target schema. The list has one more row, the seal file.
