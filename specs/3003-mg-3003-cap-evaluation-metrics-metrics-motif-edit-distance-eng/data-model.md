# Data model: MG-3003 (in memory only)

- **MotifReference**
  - `tracks`: names of the melody line's tracks (`melodySource`)
  - `referenceBar`: 1-based bar of the first note of cell 0, or none with `referenceReason` "no full cell" (fewer than 4 intervals)
  - `referenceInIntro`: bool; true when that note starts before the end of the last leading intro section
  - `introEndBar`: 1-based first bar after the leading intro sections, or none when there is no leading intro
  - `themeBar`: 1-based bar of the theme's first note, or none with `themeReason` "no full cell" / "no full cell after the intro"
  - `themeIsReference`: bool (true when there is no leading intro)
  - `laterCells`: full cells after the theme in its cutting (int >= 0)
  - `meanDistance`: mean Levenshtein distance of the later cells' intervals to the theme's intervals, none when `laterCells` is 0
  - `exactRepeats`: later cells whose intervals equal the theme's
  - `note`: fixed sentence that the registered development metrics still measure against cell 0 and a change needs a research or owner ruling
- Rules: when the theme is unknown, `meanDistance` is none (never 0) and `exactRepeats` is 0; `meanDistance` rounded to 4 decimals in JSON only.
