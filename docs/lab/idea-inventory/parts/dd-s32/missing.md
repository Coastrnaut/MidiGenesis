# dd-s32 missing and partly done

## Generation: sentence lead engine
- R-IDEA-43200 (missing): cross-section theme reuse (opt-in, song-level theme stream). Reuse stops at the section boundary today, so verse 2 never restates verse 1's idea.
- R-IDEA-43204 (partly done): sentence design checked only at unit_bars 2; at unit_bars 4 one sentence fills a 16-bar section, so within-section reuse silently does nothing.

## Analysis and guards
- R-IDEA-43202 (partly done): bar-exact copy and consecutive-copy measures exist only as a test helper; a musician gets no warning when a lead loops one bar.
- R-IDEA-43203 (missing): motif recurrence can be satisfied by wholesale copying; no guard pairs it with a copy-span cap.

## Evidence tooling
- R-IDEA-43205 (partly done): lab-song acceptance for MG-621 lives in external Python; CTest holds synthetic floors only.
- R-IDEA-43206 (missing): no check that flags lab arms with identical outputs.
- R-IDEA-43207 (partly done): lab results record an exe hash but no source commit, commands or per-run project hashes.
