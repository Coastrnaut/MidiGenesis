# Research: MG-3350

- Existing: orchestration/proposal_detail.cpp lists note changes and sets changedRegion only when a note changed; no check asserts false; no per-turn status exists. Decision: a separate analysis function; proposal detail is unchanged.
- Decision: notes are compared as tuples (track name, start, duration, pitch, velocity) so a tempo-only edit with identical tuples reads "notes changed: no".
- Decision: tempo read with TimeMap::bpmAt(barToTick(bar - 1)); tolerance 0.01 BPM.
- Decision: pitch and dynamics use the mean over notes starting in the bars of the part's tracks (by role).
