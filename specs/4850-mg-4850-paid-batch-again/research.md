# Research: MG-4850

- **Decision**: go on through `runFactory` on the same folder. **Rationale**: it already sends only songs with no attempt and checks plan,
  requests, approval and login before each send. **Alternatives considered**: a second "continue" path (two rules for one thing).
- **Decision**: write `arm.json` when planning, and for an older Claude Code batch derive the description from the plan. **Rationale**: the
  plan holds every field and its label proves the result. **Alternatives considered**: use the AI chosen now (could be another model).
- **Decision**: approving again records only. **Rationale**: the runner would send by itself otherwise. **Alternatives considered**: record
  and go on in one press (an approval would then also be a start).
- **Decision**: keep the window alive while its batch is unfinished and show a status bar button. **Rationale**: the status bar is there in
  every page and level. **Alternatives considered**: a button on the Compose page (hidden on other pages).
- **Decision**: closing the window asks each time while songs are being made (ruling 315). **Rationale**: the batch goes on costing, so the
  person chooses. **Alternatives considered**: closing without a question and only a message (the first design, replaced).
- **Decision**: one question and one kind of status bar buttons for the batch window and the Run page (ruling 319). **Rationale**: it is the same
  paid work. **Alternatives considered**: the Run page's own Yes/No question (Enter could stop the batch).
- **Decision**: closing the studio asks. **Rationale**: it stops paid work; today it stops without a word.
