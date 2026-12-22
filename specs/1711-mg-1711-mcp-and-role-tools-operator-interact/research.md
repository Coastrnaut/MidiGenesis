# Research: MG-1711

- Decision: hide at listing time, keep dispatch. Rationale: WSCLI-020 and FR-003 need the permission refusal; removing
  the tool would turn it into "unknown tool". Alternative: register song.propose only with the grant (rejected for that reason).
- Decision: the decision lives in an mg_mcp helper used by the host, so an in-process check exercises the host's rule
  without Qt. Alternative: process test through the Qt host (heavier; the MG-1710 process test already covers launch).
