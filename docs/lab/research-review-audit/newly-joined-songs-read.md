# Are the 60 newly joined songs whole? (group R84, 2026-12-23)

## Plan, written before any cut was read

- Songs: the 60 in `MidiGenesis-tmp/research-r/u751/newly-joined.tsv`. Each came in two parts and was joined for the first time by build 751711186f.
- For every song the script takes the parts from `stream.jsonl` and the joined text, and shows the 12 lines before and after the cut. It also lists: beats per bar in the lines at the cut, patterns used but not defined or defined but never used, SECTION or header lines that stand twice, and lanes that neighbouring sections have and one section lacks. The verdict comes from reading, not from the script.
- Verdicts: whole; line or part missing; something doubled; cannot tell.
- Check of the method, done first and blind. The brief asks for 6 whole songs with one line removed and 6 untouched ones. If I read the songs first I would remember them, so the order is turned round: a fixed seed (84) picks 12 of the 60 songs and 6 of these lose one line within 12 lines of the cut, in a copy. I judge the 12 without the key, open the key, and only then read the true cuts of these 12. A song that turns out not to be whole itself is taken out of the count and named.
- The removed line is never empty and never a comment only; which kind of line it was is reported with each hit or miss.
