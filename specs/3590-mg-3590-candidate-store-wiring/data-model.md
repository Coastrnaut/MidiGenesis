# Data model: MG-3590

- **mg.candidate/2 record**: MG-3578 fields (id = record hash, parentIds, tool, toolVersion >= 1, parameters sorted, no
  credentials/prompts/transcripts, seed, baseToken, baseHash, resultHash, scope, added[], removed[], approval) plus
  `source` (`ai_verb` | `variant` | `tool` | `autonomy`), `branch`, `createdAt`, `extraProtected[]`.
- **Legacy candidate**: an `mg.candidate/1` record; listed read-only with `legacy: true`; cannot be applied through the
  new flow.
- **Candidate state**: `open` → `reserved` → `approved` (confirmed) → `open` (after undo); `open` → `discarded`;
  `orphan` (base unreachable). Reserved is never saved.
- **Theme clone note**: theme, track, section, clone name; shown in the preview; part of the result.
