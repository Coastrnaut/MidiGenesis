# Contract: shorten preview (MG-3778)

`int songLengthBars(const Composition&)` - max(end of last section, bar holding the end of the last note), at least 1.
`std::optional<std::size_t> defaultPeak(const Composition&)` - highest energy, first on a tie; none without sections.
`Result<ShortenPreview> previewShorten(const Composition&, const ShortenRequest&)` - the song is never changed.
Errors: shorten.no_sections, shorten.bad_peak, shorten.bad_target (targetBars < 1), shorten.already_short,
shorten.cannot_reach (message names the shortest reachable length), section.* from the section delete.
`Status commitShorten(Composition&, const ShortenRequest&, const std::string& expectedFingerprint)` -
shorten.stale_preview when the fingerprint differs; otherwise the song equals previewShorten(song, r)->result.

`ShortenPreview::text()`:
```
Shorten from 48 to 32 bars (peak: chorus, bars 17-24).
Removed bars: 25-32, 41-48.
Removed sections: verse 2 (bars 25-32), outro (bars 41-48).
Notes removed: Lead (melody): 12, Bass (bass): 8.
```
Panel: "Preview shorten" fills the summary with text(); "Accept shorten" enabled only then; accept = one undo step.
