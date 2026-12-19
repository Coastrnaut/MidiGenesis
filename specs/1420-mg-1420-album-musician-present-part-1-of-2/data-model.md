# Data model: MG-1420

- `BoundaryCadenceLabel`: `index`, `section` (label), `bar` (1-based boundary bar = section last bar + 2), `songEnd`,
  `subtype`, `key` (text, "" unknown), `label` (`closing` | `open` | `unknown`), `reason`, `today` (seam subtype, ""
  unknown or not compared), `compared` (bool: a seam boundary exists at this bar).
- `BoundaryCadenceReport`: `labels`, `todayUnknown`, `newUnknown` (over compared rows).
- `PunchJoin`: `side` (`in` | `out`), `outside`, `inside` (pitch or nullopt), `leap` (nullopt when undefined), `reason`
  (`empty_scope` | `no_neighbour` | "").
- `PunchJoinReport`: `valid` (begin < end), `in`, `out`.
