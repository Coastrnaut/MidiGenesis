# Research: MG-4858

- **Decision**: Qt's generic data location with the fixed name `MidiGenesis/MidiGenesis Studio`. **Rationale**: on Windows it is asked from the system, not from an
  environment variable, and the studio keeps its key record there. **Alternatives**: the application's own location (different for the command line), the roaming folder
  (would carry one computer's locks to another).
- **Decision**: hash of the old record instead of a plain "done" mark. **Rationale**: an earlier version may still run and write a new hold.
  **Alternatives**: once for ever (loses that hold); merge at every look (a stop cleared by the person would come back).
- **Decision**: one mark per old folder. **Rationale**: two programs with different temporary folders would otherwise replace each other's mark.
- **Decision**: a used mark beside the folder, not in it. **Rationale**: it must outlive the folder being emptied.
- **Decision**: an allowed figure in the old place is not taken. **Rationale**: on Linux the temporary folder is shared with other users.
