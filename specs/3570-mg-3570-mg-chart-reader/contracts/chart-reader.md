# Contract: readChart

```cpp
namespace mg::chart {
enum class Dialect { Industrial, Funk };
ChartDocument readChart(std::string_view utf8Text, Dialect dialect);   // never throws, never fails
std::optional<Dialect> dialectFromName(std::string_view);            // "industrial" | "funk"
}
```

- Input: the bytes of a `.mgchart` file (any encoding errors replaced as Python's `errors="replace"`).
- Output: a document; reading problems are in `problems`, never thrown.
- Statement set and refusal wording: exactly the reading half of the reference builder of the dialect (research R1, R5).
- Comments: `#` lines, and `//`, `;`, `# ` tails after whitespace or at line start; ```` ``` ```` lines skipped.
- `END OF SONG` (any case) ends reading; without it the song-level problem "no END OF SONG line: the text may be cut off".
- IDs: research R4. Spans: line from 1, byte columns from 1, exclusive end, over the decoded UTF-8 line.
- Purity: no I/O of any kind; deterministic.
