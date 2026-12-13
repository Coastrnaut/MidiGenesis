# Data model

No stored data changes. `SectionOp` gains `Delete` ("delete"), appended so existing values stay. The request uses `section`;
`value` is unused; both content policies must be "follow". The result is a song without the section, with every later bar moved earlier by the section's
length. Kept settings count as moved, the others as removed.
