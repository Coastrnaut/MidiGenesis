# Contract: MG-424 expression lanes

```cpp
namespace mg::roll {
enum class LaneKind : std::uint8_t { Sustain, Controller, PitchBend, ChannelPressure, Articulation };
struct ExpressionLane { LaneKind kind; int controller; std::string name() const; int minValue() const; int maxValue() const; };
ExpressionLane sustainLane(); ExpressionLane controllerLane(int n); ExpressionLane pitchBendLane();
ExpressionLane pressureLane(); ExpressionLane articulationLane();
Status checkLane(const ExpressionLane&);  // pianoroll.controller_reserved | pianoroll.controller_out_of_range
struct LaneValue { Tick tick; int value; };
std::vector<LaneValue> laneValues(const Track&, const ExpressionLane&);
std::vector<LaneValue> drawLine(const ExpressionLane&, Tick t0, int v0, Tick t1, int v1, const std::function<Tick(Tick)>& next);
struct ExpressionEdit { StableId trackId; ExpressionLane lane; Tick from, to; std::vector<LaneValue> points; std::string scopeToken; };
ExpressionEdit drawEdit(StableId track, const ExpressionLane&, std::vector<LaneValue> points, std::string scopeToken);
ExpressionEdit eraseEdit(StableId track, const ExpressionLane&, Tick from, Tick to, std::string scopeToken);
Status validateExpressionEdit(const Composition&, const ExpressionEdit&, const EditScope&);
Status applyExpressionEdit(Composition&, const ExpressionEdit&, const EditScope&);
bool controlsCanonical(const Track&);
int expressionY(const ExpressionLane&, int value, int height); int expressionValueAt(const ExpressionLane&, std::int64_t y, int height);
// edit.h: EditKind::ArticulationSet + NoteEdit::articulation; EditSink::submitExpression (default refusal)
}
```

Widget `mg::gui::ExpressionLaneWidget`: `attachRoll`, `setLane` (Status), `lane()`, keys `[`/`]`, 1-6, Escape.
