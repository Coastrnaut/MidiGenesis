# Contract: set a lyric onto a melody (MG-1476)

`Result<LyricSetting> gen::setLyricOnMelody(const Lyric& lyric, const TimeMap& timeMap, const std::vector<Note>& melody)`

- Melody notes are read only. Onsets: distinct `start` values in ascending order (zero-duration notes ignored).
- More than 4,096 onsets: error `composer.brief.lyrics` ("the melody has more than 4096 onsets").
- S syllables, N onsets: set = min(S, N); leftOut = S − set. When set == 0, groups is empty.
- Grouping rule: spec FR-002/FR-003; strong rule: FR-004.
- `share` = stressedOnStrong / stressed (over set syllables), absent when no set syllable is stressed.
