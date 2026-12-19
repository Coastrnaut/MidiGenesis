# Contract: boundary cadence labels and punch joins (Qt-free)

```cpp
namespace mg::analysis {
BoundaryCadenceReport boundaryCadenceLabels(const Composition& c);
Json boundaryCadenceJson(const BoundaryCadenceReport& r);   // schema mg.boundary_cadence/1
PunchJoinReport punchJoins(const Track& t, Tick begin, Tick end);
std::string punchJoinText(const PunchJoinReport& r);         // the join view's text
}
```

Join text, one line per join and side, e.g. `In join: outside E4 (64), inside G4 (67), leap +3` and
`Out join: inside C5 (72), outside A4 (69), leap -3`; a missing leap reads `leap undefined (empty scope)` or
`leap undefined (no neighbour)`. In join leap = inside - outside; out join leap = outside - inside.

Studio panels: `BoundaryCadencePanel(StudioDocument*)` with `selectBoundary(int)`, `detailText()`, `rowCount()`, signal
`barRequested(int bar)` (1-based); `PunchJoinPanel(StudioDocument*)` with `setScope(StableId track, Tick begin, Tick end)`,
`joinText()`.
