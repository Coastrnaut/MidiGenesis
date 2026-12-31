# Data model

No format changes. A draft of a person's text (`mgl.source`, `composer.brief`, `composer.resume`) has two states: *stored* and *refused* (the panel holds it, the last stored one stays). A stored draft of an earlier version that holds a key is
read as *cleaned* and is stored so by the next checkpoint.

New codes: `ws.draft.key_text`, `ws.plan.key_text`, `mgl.editor.key_text`. A plan with a key uses the existing `orch.plan.invalid_text`, a repaired one `orch.llmplan.repair_text`.
