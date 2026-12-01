# Research: MG-540 Manual accessibility review

## Decision 1: Scripts with expected announcements checked against the live studio
- **Decision**: Each Narrator step names the control's role and accessible name from a table that a test compares with
  the running studio.
- **Rationale**: Narrator reads a control's name, role and state from UI Automation (S411); a stale script would make
  the owner's observation ambiguous.
- **Alternatives**: Free-text expectations (rejected: drift silently).

## Decision 2: Both the studio theme and a Windows contrast theme
- **Decision**: HC1 uses View > High contrast; HC2 uses Settings > Accessibility > Contrast themes (or left Alt + left
  Shift + Print Screen) with the studio running.
- **Rationale**: Microsoft guidance asks to test all four built-in contrast themes while the app runs and not to rely
  on hard-coded colours (S783, S784).
- **Alternatives**: In-app theme only (rejected: misses the Windows setting people actually use).

## Decision 3: Results only through records
- **Decision**: Status changes only through a record file with owner role, date and revision; a checker enforces it.
- **Rationale**: MG-315 evidence classes and OD-E3; constitution VI.
