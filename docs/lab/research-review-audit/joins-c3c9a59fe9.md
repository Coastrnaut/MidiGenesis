# Check of build c3c9a59fe9: the new rule for joined songs (2026-12-23)

Run by the research lead on an own copy of `build-proto-c3c9a59fe9` (hashes checked; ungated). A stand-in took the place of Claude Code; nothing was sent.

**Result: the new rule (MG-4250, version 3) does what it promises, and no real song changes. From the side of the joins, Music may switch when the lead says so.**

| What | Result |
|---|---|
| All 228 funk songs that came in several parts, sent through again | 208 joined, each with the same MIDI as under version 2; the same 20 as before not joined |
| 17 industrial songs that came in several parts | 17 joined, same MIDI as filed |
| Cut right after a `PAT` line, nothing lost (12 places) | 12 right on both versions |
| The same, first bar lost | 12 held on both |
| The same, first bar lost, and the next reply writes the `PAT` line again | **12 held; version 2 joined all 12 wrongly** |
| The same, with the last three lines written again | 11 held, 1 not judged; **version 2 joined 11 of 12 wrongly** |
| The next reply writes the `PAT` line again, nothing lost | 12 right on both |
| One whole line lost anywhere (20 cases) | 8 wrong, 10 held, 2 right; the same on both versions |
| One whole line repeated (20 cases) | 18 right, 2 held; the same on both versions |

**Did version 2 harm a real song this way?** No: version 3 joins all 208 funk songs without holding one, and with the same notes.

**One dialect per folder (MG-4210) works:** a folder planned as funk refused 17 songs that I started by mistake with `--dialect industrial`. The message named both and nothing was sent.

**What it does not show**
- A lost line that isn't a first bar still often goes unnoticed (8 of 20). That is MG-4251, which is not in this build.
- The case "not judged": the stand-in hung in its own start, as once before (`joins-751711186f.md`), and I stopped it after nine minutes. Version 2 joined that case wrongly.
- The known limit in the build's README (the same empty `BAR` line twice with a `BARS` line between) was not tried. The ten electronic songs were not in the set.
- The damage is planted; no such loss has been seen in a real song.

Scripts and results: `C:/GIT/MidiGenesis-tmp/research-r/u4250` (`jr.py`, `jrind.py`, `cmp4.py`, `bar1.py`, `dml.py`, the `.log` files and each `out.json`).
