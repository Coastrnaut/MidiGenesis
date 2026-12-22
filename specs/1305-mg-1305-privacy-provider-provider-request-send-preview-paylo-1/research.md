# Research: MG-1305

- **Decision**: derive the categories from the same policy and redaction report that build the body. **Rationale**:
  FR-002 needs the list and the bytes to come from one decision; the report already counts what was redacted.
  **Alternatives**: parse the body afterwards to guess categories (could disagree with the policy; a second decision).
- **Decision**: keep the MG-487 digest gate as the mismatch guard. **Rationale**: a preview built with other choices has
  another digest; `consume` already refuses it. **Alternatives**: a second comparison (duplicate rule).
- **Decision**: the handoff is an MG-392 command run by the notice action. **Rationale**: one command for every entry
  point (FR-005) and the dispatcher's refusals make an unreachable command visible. **Alternatives**: a direct slot from
  the banner (a second path; the command search would not reach it).
- **Decision**: keep the last request per session in memory only. **Rationale**: FR-006 and the Round 3 rule that raw
  transcripts are opt-in. **Alternatives**: store it in the song (forbidden; requests can carry personal text before
  redaction).
- **Decision**: put the new source file for the categories beside `RedactionReport`. Locate it at implement time with
  `git grep -n "RedactionReport& RedactionReport::operator+="`; the plan names src/ai/privacy/privacy.cpp as the likely home.
