# Numbers in the running text of the MGChart paper (R120, 2026-12-23): stopped early

**Answer.** No wrong number was found among the 55 checked. The work is not finished: 321 numbers in digits and 281 number words still have no row.
It was stopped at 13:25 EST on the coordinator's instruction, to save usage.

## Count

The list covers the paper from its title to the appendices, without the HTML comments and the reference list. It holds 1,850 numbers:

| Group | Numbers |
|---|---|
| With a row in `rp289-number-lineage.tsv` (585 in digits and 4 words before, 55 new) | 644 |
| Left out by form: dates, section and table numbers, ids, songs, hashes, versions, cited years | 604 |
| No row, in digits | 321 |
| No row, as words ("one", "two", "none", ...) | 281 |

The form groups come from text patterns and were not read one by one. Many of the 321 are not results: the "400" as the name of the cohort, song ids
in Table 2, the threshold 90, seed numbers. They were not separated, so 321 is an upper limit for the numbers in digits still to check.

## Done

The 55 new rows are in Sections 2.2, 3.1, 3.2, 3.6, 4.1, 4.6, 4.7, 4.8, 5.1, 5.2, 5.4, 5.5 and 6. **No section is complete.** The check ends with
"match 586, mismatch 7, failures 0"; the 7 are the known "17 of 50".

- 28 of the 55 rows read a report, protocol or printed output of ours, not data. They show that the paper copied it correctly, not that it is right.
- Also computed again, without a row: line 412, about 2 h 24 min from the protocol's file time to the first send (21:21:32 to 23:45:31 EST);
  line 436, the largest change of 0.025 without the three songs.

## Wrong or without a source

None so far. One wording to look at, line 578: "a strict pass needs a value above 0.90", while Section 2.4 gives the score from 0 to 100 and the
same paragraph says 90. Proposed: "a strict pass needs a value above 90".

## Not done

- The planted-fault trial was not run by the helper; the research lead ran it afterwards (last section).
- The 321 and the 281 above. `number_lineage.py` knows only five number words, so most words cannot have a row until its list `WORDS` is longer.
- Numbers quoted from other papers in Section 8.
- The row for "29 of its 50 entries" (line 989) did not evaluate and was left out. The source page does say 29.

**Files:** `C:/GIT/MidiGenesis-tmp/research-r/runs120/`: `120-list.py` (the list and its count), `120-list.tsv` (state "open" = still to check),
`120-rows.py` (the new rows).

## Trial of planted faults, by the research lead (2026-12-23, 13:26 EST)

Eleven of the 55 new rows (every fifth) got a wrong last digit in a copy of the paper. The check reported all eleven; without them it ends with "failures 0".
