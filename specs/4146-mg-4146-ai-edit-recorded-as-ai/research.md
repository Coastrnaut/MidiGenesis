# Research: MG-4146

- **Decision**: name the model through the existing approval provider field. **Rationale**: the workspace allows a
  provider on approvals (service.cpp, MG-378/MG-2887); the roll (authorship.cpp) and the export mark (ai_provenance.cpp)
  already read it as model work; `studio revision show` already prints it. **Alternatives**: commit as the agent (rejected:
  the approval must stay the person's, service.cpp refuses approvals by a non-user); a new metadata field (rejected:
  schema change, every reader to update).
- **Decision**: AI work = a candidate whose parameters name a provider, or any `ai_verb` candidate. **Rationale**: the AI
  panel writes `parameters["provider"]` (ai_verb_panel.cpp); chart patch over MCP and chart repair stage `ai_verb` without
  one; offline variants and tools are `variant`/`tool`. **Alternatives**: the tool name prefix `ai.verb.` (rejected: misses
  chart.patch / chart.repair).
- **Decision**: `unknown-model` as the stored label when none is known. **Rationale**: the provider model must be non-empty
  (validateProviderRef); the export shows it as "unknown model", the words it already uses. **Alternatives**: leaving the
  provider out (rejected: the version would read as the person's).
- **Decision**: old versions through a read-only lookup passed by the callers. **Rationale**: the workspace and the roll
  must not depend on orchestration; the lookup reads the candidate events only. **Alternatives**: a migration that rewrites
  the old approvals (rejected by the brief: stored records are never rewritten).
- **Decision**: Create as an approval with a provider. **Rationale**: the Create result is the model's text, applied by the
  person; an approval needs a user caller and an approve decision, both present. **Alternatives**: an agent manual edit
  (rejected: the person is the approver).
