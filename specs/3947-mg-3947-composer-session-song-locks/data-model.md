# Data model: MG-3947

Nothing is stored in a new form.

| Thing | Where | Rule |
| --- | --- | --- |
| Starting score | `mgl::Project::score` of the session's first snapshot | has the locked music and locks of the open song |
| Lock text | end of `StructuredRequest::system` of a role request | 1 to 1500 characters, only when the score has locks |
| Song at session start or last approval | `docBaseScore_` in the studio's session service | compared with the open song at approval |

## States of an approval

| Open song against that version | Result |
| --- | --- |
| same version | the change is put to the song |
| only locks differ | the change takes over the locks and is put to the song |
| anything else | `ws.service.stale`, as today |
| the song refuses | the change keeps waiting (MG-3932) |
