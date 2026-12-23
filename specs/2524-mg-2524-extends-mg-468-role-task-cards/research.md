# Research: MG-2524

- **Decision**: degrade per task at the candidate read only. **Rationale**: the session and attempt reads describe every card; a failure there cannot be confined to one card. **Alternatives**: degrade every read (would show cards with wrong budgets).
- **Decision**: when the task's candidate list fails, retry the task's candidates one at a time to keep readable ones. **Rationale**: AC-1 scenario 2 needs older readable results listed. **Alternatives**: mark the whole task unreadable (loses readable history).
- **Decision**: group by the section containing the region's start bar, using the main head's sections. **Rationale**: task regions store label and bars; labels may repeat, bars do not. **Alternatives**: group by label text (merges two "Chorus" sections).
- **Decision**: grouping is computed, never stored. **Rationale**: replay unchanged (FR-008).
