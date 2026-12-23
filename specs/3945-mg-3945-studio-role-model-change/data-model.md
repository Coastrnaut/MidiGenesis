# Data model: MG-3945

| Item | Source | Rule |
|------|--------|------|
| Made-by side | `proposalDetail(song, parent)`: providerProfile, model, mock | unreadable: no line, no gate |
| Goes-to side (preview, new request) | the panel's profile, model and mock flag | provider route only |
| Goes-to side (resend) | the saved request (`loadRevisionRequest`): providerProfile, model, mock | every resend |
| Change line | `roleModelChange(detail.role, madeBy, goesTo)->text` | empty when the sides are equal |
| Change area | label `revisionRequestModelChange`, accessible name "Role model change", word wrap | above the preview |
| Shown text | the area's text when the send is asked for, before the send's own preview refresh | compared with the line |
| Gate status | "Not sent yet: the model for role <role> changed. Check the line above, then send again." | nothing saved or sent |
