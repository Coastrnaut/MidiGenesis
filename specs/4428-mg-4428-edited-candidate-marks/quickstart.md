# Quickstart: MG-4428

1. Open a song in the studio and keep a model's candidate from the AI panel.
2. In the Kept candidates tab choose **Edit as child**, change one note, add another and press **Keep as child**.
3. Apply the child. In the piano roll the two notes have no "AI" before their label; the candidate's other notes do.
4. Export with the AI mark on: the report names the model.
5. The same with a file: `midigenesis_ws candidate export DIR --id ID --out notes.json`, change a note, then
   `midigenesis_ws candidate edit DIR --id ID --from notes.json`, and apply the child in the tab.

Tests: `ctest -R mg_?4428`.
