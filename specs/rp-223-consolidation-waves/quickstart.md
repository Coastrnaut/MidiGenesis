# Quickstart: check a wave

1. Each source in `docs/lab/research-review-audit/rp-223/wave-1.txt` has exactly one line, and that line links to its
   target (`wc -l` and a look).
2. Each target has a "Merged from <source>" heading for each of its sources.
3. Code-reader check: `git grep -l -F <source path> -- src tools tests scripts cmake .github` prints nothing for each
   source.
4. Protected check: no changed file (from `git status --short`) is in rp-189/registration-paths.txt, in an inventory row
   with a protected reason, or in the rp-233 allow-list kept set.
5. Link check: for each changed markdown file, every relative link target exists on disk.
6. Reader check: `git grep -n -F <source file name> -- docs/lab` shows only pointer lines, the wave files, or mentions
   listed in wave-1-record.md as not updated.
7. Research lead: governance/docs ctest through the build token before recording.
