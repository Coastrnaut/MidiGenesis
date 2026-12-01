# Contract: MG-423 velocity lane

```cpp
namespace mg::roll {
// edit.h
enum class EditKind : std::uint8_t { Move, Resize, Delete, Velocity, Timing, Create, ResizeStart, VelocityValues };
struct NoteVelocity { StableId noteId; int velocity; };  // NoteEdit::velocities, paired with targets
// errors: pianoroll.edit_velocity_mismatch, pianoroll.velocity_out_of_range, pianoroll.edit_noop

// velocity.h
int laneY(int velocity, int height);
int laneValueAt(std::int64_t y, int height);
struct VelocityBar { StableId noteId, trackId; std::int64_t x; int velocity; bool editable, selected, context; };
std::vector<VelocityBar> velocityBars(const Scene&, const LayerOrder&, const Viewport&, const EditScope&,
                                      const std::vector<StableId>& selected);
const VelocityBar* velocityBarAt(const std::vector<VelocityBar>&, std::int64_t x);
std::vector<NoteVelocity> velocityDelta(const Scene&, const std::vector<NoteTarget>&, int delta, bool perNote);
std::vector<NoteVelocity> rampVelocities(const Scene&, const std::vector<NoteTarget>&, Tick t0, int v0, Tick t1, int v1);
NoteEdit velocityEdit(const Scene&, const std::vector<NoteTarget>&, const std::vector<NoteVelocity>&, const std::string& scopeToken);
class VelocityLaneGesture { /* beginDrag, beginRamp, move, release, cancel, preview, describe */ };
class VelocityAudition { /* setOutput, play(pitch, velocity), stop, sounding */ };
}
```

Widget `mg::gui::VelocityLaneWidget`: `attachRoll(LayeredRollWidget*)`, `setAuditionOutput(AuditionOutput*)`,
keys Up/Down (Shift), R, Home/End, Escape; Alt = per-note clamp; Shift-drag on empty lane = ramp line.
`LayeredRollWidget::submitEdit(const NoteEdit&)` submits through the roll's edit path.
