# Research: MG-4615

- Decision: a withheld error on the tool outcome, mapped by the server. Rationale: the tools have no log; the server has the log and the
  private answer already. Alternatives: let the tools write `private.refused` text themselves (rejected: the person would not learn the
  damage); check every stored object at the start (rejected: reads the whole history at each call).
- Decision: the answer is the existing `private.refused`. Rationale: amendment 001 of MG-4114 uses it for the confirmed server; damaged
  marks count as private (MG-4303). The text is MCP tool text in a new path and waits for the owner's yes.
