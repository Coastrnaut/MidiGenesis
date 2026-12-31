# Contract: the shared rule "early first note"

`include/midigenesis/core/early_note.h`, no Qt, header only.

```cpp
inline constexpr int kMaxEarlyTicks = 20;
constexpr bool startsEarlyFor(Tick start, Tick end, Tick line, Tick reach = kMaxEarlyTicks);
```

True when `start < line`, `line - start <= reach` and `end > line`.

| start | end | line | reach | answer |
|---|---|---|---|---|
| 15340 | 15361 | 15360 | 20 | true |
| 15339 | 19000 | 15360 | 20 | false |
| 15359 | 15360 | 15360 | 20 | false |
| 15360 | 19000 | 15360 | 20 | false |
| 15330 | 19000 | 15360 | 30 | true |

Used by MG-5403 (parts of the composer). To be used by MG-5404 (a rewritten bar) and MG-4346 (a paid section edit, with the reach of the
chart lane). A second function for the same question is a fault.
