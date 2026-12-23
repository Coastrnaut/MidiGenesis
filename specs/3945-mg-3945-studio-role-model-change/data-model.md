# Data model: MG-3945

| Item | Source | Rule |
|------|--------|------|
| Made-by side | `proposalDetail(song, parent)`: providerProfile, model, mock | unreadable: no line |
| Goes-to side (preview) | the panel's profile, model and mock flag | provider route only |
| Goes-to side (send) | the saved request: providerProfile, model, mock | every provider send |
| Change line | `roleModelChange(detail.role, madeBy, goesTo)->text` | empty when the sides are equal |
| Change area | label `revisionRequestModelChange`, accessible name "Role model change", word wrap | above the preview |
| Gate status | "Not sent yet: the model for role <role> changed. Check the line above, then send again." | nothing sent |
