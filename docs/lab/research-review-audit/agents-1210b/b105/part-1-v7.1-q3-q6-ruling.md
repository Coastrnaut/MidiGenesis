# Ruling on Q3, Q6 and Q8 of design v7.1 (research, 2026-12-21)
Made before any lock and before any study song exists. Q1-Q8 read the same in v6.9 and v7.1. The next design version must carry this text; until then this file governs the checker (MG-2134). Where it differs from §6.1 or b98 part 4 §4, this file wins.

**Why.** The product's normal export puts a title, the key, section markers and sometimes a text line on the conductor track, and a name on every track (src/midi/smf.cpp). §6.1 lets the conductor hold only tempo and meter and has no list of expected meta events. Read literally, every song of both arms would score 0, whatever its music. Q4 already says key and markers are ignored, so the text also contradicts itself.

| Row | Reading |
|---|---|
| Q3 meta events | Expected: text (01), copyright (02), track name (03), marker (06), end of track (2F), tempo (51), time signature (58), key signature (59), and any type the sealed table lists. Any other type fails Q3. |
| Q6 conductor track | May hold only the expected meta events above. A note or any other channel event on it fails Q6. Names, text and markers are never scored and never used to find a role. |
| Q3 and Q8, on before off at one tick | The off ends the note begun at an earlier tick, the earliest one if several are open. With none open, the start and end at that tick are a zero-length note and Q8 fails, drums included. A later off with nothing open is an orphan: reported, passes. |
| Q3, unreadable file | Q3 to Q8 are 0 and the report says "unreadable". Q1 and Q2 are judged on their own. |

**Independence.** One author wrote both implementations. Research holds eight hand-judged cases that engineering has not seen (sha256 281dc69738a941a1a96c57621bafe143fb253652a905f0e3956c4bc46bbc0513) and runs them on the built checker before any run of record. Those cases must all give the expected result.
