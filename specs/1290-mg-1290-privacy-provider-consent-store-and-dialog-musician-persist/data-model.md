# Data model: MG-1290
RightsAnswer {project:string, anchor:string, origin:string (non-empty, the song's metadata source), answer:"yes"|"no",
              statement:"send-rights-v1", actor:"cli"|"studio", recorded_at:UTC text}
Unique by (project, anchor, origin). Stored in consent-store.json `rights_answers` (written only when not empty).
Lifecycle: absent -> yes|no (record) -> yes|no (replace) -> absent (clear). Not removed by revokeAll or revokeProvider.
