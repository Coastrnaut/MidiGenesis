# Data model: MG-405

| Entity | Fields | Rules |
|---|---|---|
| Auxiliary window | kind (editor/analysis), slot (0..1), presentation view id | at most 2 per kind; owns no music; closes with the main window |
| Saved placement | setting `shell/aux/<kind>/<slot>` = rectangle (logical) | restored through placeOnScreens; per user |
| Screen | available rectangle (logical), primary first | from the toolkit |
