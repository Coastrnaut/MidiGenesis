# Data model: MG-4140

keyMapOf(c, lane, part) -> map from key to key: for each entry with a word that fits the part's name: emplace(from, to); then each entry without a word: emplace(from, to). Empty when the lane has no note map.
Pressure event of part p: ControlEvent{tick, PolyPressure, a = key, b = value}. Exported: a' = keyMapOf(p)[a] when present, else a; tick and b unchanged.
Other control types: unchanged.
