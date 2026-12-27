# Data Model: MG-4127

## ViewPlace (view state only, never stored)
- existing: activeTrack, zoomNum, zoomDen, rowHeight, scrollX, scrollY (identity of the place)
- new: keptNotes, the ids of notes selected when a finding was opened; empty otherwise; not part of identity.
  The notes remembered with the view being left tell a step whether a held note was brought back or newly chosen
