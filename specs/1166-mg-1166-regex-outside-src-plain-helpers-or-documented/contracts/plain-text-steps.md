# Contract: `mg::text` plain steps (`include/midigenesis/core/plain_text.h`)

| Step | Meaning | Example |
|---|---|---|
| `starts_with(s, p)` | s begins with p | `starts_with("MG-1166", "MG-")` true |
| `ends_with(s, p)` | s ends with p | `ends_with("a.md", ".md")` true |
| `split_on(s, c)` | parts between each c | `split_on("a.b", '.')` -> a, b |
| `trim(s)` | drop leading and trailing spaces and tabs | `" x "` -> `x` |
| `all_digits(s)` | non-empty, every char 0-9 | `"1166"` true |
| `all_hex(s)` | non-empty, every char 0-9 a-f A-F | `"6e97dd06"` true |
| `equals(s, t)` | exact match | |
| `is_one_of(s, list)` | s equals one entry | |
| `between(s, open, close)` | text after the first open up to the next close | `between("x=\"v\"", "\"", "\"")` -> v |

Standard library only; no Qt; unit tests `core.plain_text`.
