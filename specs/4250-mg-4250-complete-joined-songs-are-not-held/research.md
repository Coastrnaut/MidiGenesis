# Research: MG-4250

## R1: where the bar count comes from

**Decision**: read the song, from its `CHART` or `SONG` line to the line before the one in question, with the program's chart reader, and take the
number of bars of the last pattern. `BARS` lines of that pattern are left out of the text that is read.

**Rationale**: the reader already knows the bar length for every metre, a pattern's own `metre=` and `unit=`, repeats in a grid, and how each kind
of line moves on. MG-4182's count (one bar for note lines, the number of "|" for drum lines) was a second, simpler reading of the same text, and it
was wrong for the three real songs. `BARS n` sets the number of bars by itself, so it must not count as written bars.

**Alternatives considered**: a small count in the join file (a second table of metres; research's has no 9/8, and `unit=` and repeats would be
missing); the events of the notes (rests at the end of a line would be missed).

## R2: a pattern line that cannot be read

**Decision**: when the reader's last pattern is not the pattern in question, the count is at most one bar, as in the rule before.

**Rationale**: the rule stays strict where the program cannot read the text. Such a song mostly doesn't export and is held anyway.

## R3: the dialect

**Decision**: the run's dialect; for `mixed` or no dialect both are tried, and the larger count is taken.

**Rationale**: a lane name decides whether a dialect can read the pattern. Where both can, `M`, `G`, `S`, `N` and drum lines count alike.

## R4: a step back

**Decision**: only `BAR` numbers are compared with `BAR` numbers. The same number again is fine when only blank lines and comments stand between.

**Rationale**: in one of the real songs four `M` lines are followed by `BAR 4`, which adds notes to the fourth bar. In another `BAR 3` stands twice.
Research's proposal B5 does the same (0 of 158 real joins held, 53 of 61 damaged cuts kept, with 5 further checks 59).

**Limit**: 2 of the 61 damaged cuts that only the bar rule holds are lost even with the five further checks, which this feature doesn't build.
Without them it is 8 of 61.

## R5: the version

**Decision**: the number 2 in `joined.bar_rule_version`, for a taken and a held song; `bar_rule` stays as it is.

**Rationale**: `bar_rule` is read as true or false by several commands. A record without the number was judged by an earlier rule.

**Alternatives considered**: `bar_rule: 2` (older programs would read it as false).
