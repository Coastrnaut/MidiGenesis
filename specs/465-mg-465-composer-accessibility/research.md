# Research: MG-465 Composer accessibility

## R1 - Status without moving focus

- **Decision**: Composer outcomes go through the MG-537 alert center (announcement on the status source; polite results,
  assertive refusals/errors) in addition to the panel's status text.
- **Rationale**: S833 (WCAG 2.2 Understanding 4.1.3): results, waiting states, progress and errors must be
  programmatically determinable without focus change; applies through accessibility APIs. MG-537 already implements it.
- **Alternatives**: focus a dialog (rejected: context change); visual only (rejected).

## R2 - Placement

- **Decision**: Tabs of the AI composer dock, lazily created per workspace.
- **Rationale**: One composer place (MG-399 consolidation, S723 reused); no new window commands, so the MG-527 table and
  its live comparison stay valid; F6 reaches the dock, Ctrl+Tab the tabs.
- **Alternatives**: new docks with View-menu commands (rejected for now: many new access keys in an already full View
  menu; noted as a divergence for the lead to decide).

## R3 - Access keys

- **Decision**: No composer access key may equal a menu-bar access key; unique within a tab.
- **Rationale**: S781 (reused, Windows keyboard conventions as cited by MG-539..541): access keys unique in their scope;
  a duplicate Alt+letter is ambiguous and the menu stops opening while the tab is visible.

## Sources

S833 (new). Reused: S781, S723, S310.
