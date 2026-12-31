# Research

- **Where the words stand** (read in the code): the brief's draft (`composer.brief`), every revision of a saved plan (`planDraftToJson`, `brief.prompt`), and the configuration of a session started from a plan
  (`PlanEditor::start`, `planBriefText`). An archive is a copy of the whole song, without transcripts and exchange records only.
- **Decision**: say it, don't delete it. **Rationale**: plans and sessions are stored as records whose fingerprint is their name; changing one makes the plan "damaged". **Alternative**: erase markers for these
  records, as the history table has; a change of the stored format.
- **Decision**: one fixed sentence. **Rationale**: see Clarifications.
