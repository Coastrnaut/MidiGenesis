# Contract: docked finding audition panel (MG-3794)

- Dock `dockFindingAudition` ("Finding audition"), right area, Edit page at the Professional level.
- Command `actionShowFindingAudition`: View > Panels > Finding audition, Ctrl+Alt+F; shows, raises, focuses.
- Panel keys (scope `panel:dockFindingAudition`): `findingAudition.abToggle` Ctrl+T, `findingAudition.abPlay` Ctrl+P,
  `findingAudition.abStop` Ctrl+. ; there is no accept key and no accept button.
- After a new revision: the loaded pair is stale (`ab.stale` on play and switch) and the panel says "The song changed;
  audition the finding again."
- Refusals keep the MG-3779 codes (finding.none, finding.no_location, repair.*).
