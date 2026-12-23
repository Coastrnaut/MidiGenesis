# Does every instruction in the song sheet do what it says? (group R30)

Status: plan, written 2026-12-22 19:50 EST, before the first run. Exploratory. Nothing was listened to.

## Question

The song sheet (the text the model gets, `system.txt` and `request.txt`) teaches a text format. For each rule, mark, option,
lane name, value and limit in it: does the program do what the sentence says? Two known cases started this: the mark `'` on G
lines and an `@` loudness that should last both work only when the chart begins with `CHART 3`, which the sheet never asks for.

## Inputs

- Sheet: `f200/w315-funk/run/cells/001/` (`request.txt`, 177 lines, and `system.txt`, 12 lines; hashes below). 15,751 cells hold a
  request. They use one `system.txt` and three versions of `request.txt`; the versions differ only in the brief (THE IDEA)
  and in HOW TO WORK, lines 172 to 177. The format part, lines 27 to 170, is the same in all.
- Program: `midigenesis.exe` of `build-proto-37b6567bed`, copied and checked against its SHA256SUMS.
- Reference: `docs/mgl/chart.md` on origin/main at 6ca0f40392.
- Songs for the counts: every cell of `f200/[cwg]*-funk` with state `replied`, text from `joined.txt` or `reply.txt`.

## Method

1. Each promise gets the smallest made-up chart with the mark and one without it. Both are exported and the MIDI is read back.
   A check in `cases.py` says yes or no to the promise. One step is 120 ticks.
2. Each case runs twice over: as used now (no version line) and with `CHART 3` in front.
3. Mostly the lane is SYNB, KICK or both: they have no random timing. The allowed error is 1 tick and the random loudness of the
   lane (1 on SYNB, 3 elsewhere), unless the sheet says "exact".
4. Planted failure: the same check is asked about the chart without the mark (or another wrong chart). It must say no. A case whose
   check says yes there is void.
5. The whole set runs a second time in a new folder. Any difference in a MIDI file or a message voids the case.

**Verdicts.** Works as written: the check says yes. Works otherwise: the mark changes the MIDI, but not as promised. No effect: the
MIDI is the same with and without it. Refused: the export stops. Cannot be tested: advice on taste, or a promise about
something outside the export. Cases of the kind "how" only describe behaviour where the sheet says little; they get no verdict.

**Advice, not tested** (request.txt): instrument ranges (lines 51 to 64), starting loudness ranges (70, 71), the playing advice in
74 to 77 apart from the marks and lengths, everything in lines 1 to 26, song length and text size (172 to 177), all of `system.txt`.
Line 72 (a flat line is refused by the factory) is a promise about another program; it is read in the source, not run.

**Counts.** For a case that does not work as written: the number of finished songs whose text uses it, and where possible the
number in which it changes something. Songs 922 to 941 count in totals and are not named. No song text is shown.

**The other way round.** Read chart.md for features the sheet never mentions; test each one listed in the same way.

Not planned beforehand: three made-up charts were exported while reading the command's help (19:44 EST). They showed the two known
cases and nothing else.

## Scripts (in the work folder `MidiGenesis-tmp/research-r/runs-30/`)

- `engine.py` c79a51dae875ff3dc48be316dac750a02c660575e3f5e938cd6b20d1cb738d33
- `cases.py` ca4eb77a6dca148b43113d06e893fbffa62217302b61a431dc9f6d01ed9c6717
- `run.py` c17988e7d2404bffa83570a89ea0b8c1fee6d0978f70d2104c91bfb6be263060
- `lib.py` cdc7f699e6d38fc5f85993e32e6953662e610b59800b9a2941a1c0bc12d58957
- `request.txt` da5de4335489b842e8748b13042a3029b625137aeb9bfcebc478d912612f6154
- `system.txt` 157e40269d663e8ab6140e735e6e1e521cc1a198141fc34dc125b9e86d176bd1
