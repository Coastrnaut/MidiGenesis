# Research: MG-3122

## R1 Already implemented?
Yes (MG-2211): Alt+Left restores the full ViewPlace. The existing test compares track, zoom and horizontal scroll only. Decision: add the source's exact sequence and compare row height and vertical scroll too. Alternative: close as covered (rejected: the source's "zoom and scroll" includes the vertical scroll the test never compares).

## R2 Planted fault
Decision: four temporary plants in `stepView`, each skipping one restored value (scrollX, zoom, rowHeight, scrollY), must each fail the new slot (tasks PF-1..PF-4). Row heights 12 and 6 are on the ladder (src/pianoroll/navigation.cpp:35).
