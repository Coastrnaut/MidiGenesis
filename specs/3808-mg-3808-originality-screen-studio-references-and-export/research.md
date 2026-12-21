# Research: MG-3808

1. **Place** - Decision: a tab of the Evaluation panel. Rationale: the page belongs to the checks of a song, and another
   agent works on the window's menus. Alternative: a dialog with a menu entry; rejected.
2. **Reader** - Decision: one function in the workspace library for the command and the page. Rationale: the same file
   gives the same lines, name and sha256 in both. Alternative: a second reader; rejected.
3. **Running** - Decision: `runOffUiThread` with a copy of the song and of the references. Rationale: the helper exists
   and keeps the window painting. Alternative: run in the window's thread; rejected, a long song would freeze it.
4. **Export** - Decision: the window passes its references in `BundleOptions::screenSources`; the writer does the rest.
   Rationale: equal bytes by construction. Alternative: write the file from the page's result; rejected, its mode and
   state may differ.
5. **Approval** - Decision: "Approved" needs a name and gives the provenance `approved:<name>`. Rationale: the ledger asks
   that the record shows who approved.
