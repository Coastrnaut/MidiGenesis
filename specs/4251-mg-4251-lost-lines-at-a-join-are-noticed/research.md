# Research: MG-4251

Source: docs/lab/research-review-audit/seam-damage-test.md (branch research/paper), sections "Results 1", "Results 2" and "Repeated by the research lead". The
script `checks.py` was read, not copied.

## Which checks

**Decision**: research's five: length (its X together with P), an unplaced part away from the cut (U3), drum rows (Y), an empty `BAR` line (Z), a line
twice (T).

**Rationale**: the set found 56% of the wrong songs, 55% on 24 songs that weren't used to choose it, and objected to 0 of 3,200 undamaged cuts, to
0.4% of 6,600 on other songs (with the bar rule), and to 1 of 158 real joins.

**Alternatives considered**: the last 8 characters come again (3 points more, 2 more real songs held), left out by research. A value that no other song
uses (V): only against lost characters, and it needs a table of ranges.

## Who counts the bars

**Decision**: the program's chart reader, as in MG-4250. Parts with `BARS`, an own metre or unit, or `=` are left out of the length check.

**Rationale**: a second count could disagree with the export. The left-out parts are those that research's figures leave out too.

## Named or held

**Decision**: named always; held only when the plan of the lane lists the check.

**Rationale**: AC-5 asks for research's repeat before anything holds by default. A list also gives "each can be switched off alone" (AC-1). The list is part
of the plan's hash, so an approved plan can't change its meaning.

**Alternatives considered**: a switch of `factory run`: not part of what the person approved. Holding by default with a switch to turn it off: against AC-5.

## Where the joined text of a held song goes

**Decision**: `joined-held.txt` in the attempt's folder; its hash stands in the record.

**Rationale**: `accept-join` puts the raw answers together. For a cut that was read with a line break this would be another text than the one that was
checked. `joined.txt` stays the name of a text that counts as the song.
