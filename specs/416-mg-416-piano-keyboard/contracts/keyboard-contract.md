# Contract: MG-416 piano keyboard (mg_core, Qt-free)

```cpp
namespace mg::roll {
enum class MiddleC : std::uint8_t { C3, C4, C5 };
int middleCOctave(MiddleC mc);                       // 3, 4, 5
bool isBlackKey(int pitch);                          // pitch class 1,3,6,8,10
std::string keyLabel(int pitch, MiddleC mc = MiddleC::C4);  // "C4", "C#4"; "" outside 0..127
enum class LabelPolicy : std::uint8_t { None, COnly, All };
LabelPolicy labelPolicy(int rowHeight);              // <7 None, 7..11 COnly, >=12 All
struct KeyRow { int pitch; bool black; bool octaveStart; std::int64_t y, h; bool labelled; std::string label; };
struct KeyboardLayout { std::vector<KeyRow> keys; LabelPolicy policy; MiddleC middleC; };
KeyboardLayout keyboardLayout(const Viewport& vp, MiddleC mc = MiddleC::C4);  // visible rows only, pitch descending
int keyAtY(const Viewport& vp, std::int64_t y);      // -1 outside 0..127
std::string keyDescription(int pitch, MiddleC mc);   // "Piano key C4 (60), white key"

class AuditionOutput { public: virtual ~AuditionOutput() = default;
    virtual void noteOn(int pitch, int velocity) = 0; virtual void noteOff(int pitch) = 0; };
class RecordingAudition : public AuditionOutput { /* events(): {On|Off, pitch, velocity} */ };
class KeyAudition {
public:
    static constexpr int kVelocity = 100;
    ~KeyAudition();                                   // stops
    void setOutput(AuditionOutput* out);              // stops on the old output first
    Status press(int pitch);   // pianoroll.audition_unavailable | pianoroll.pitch_out_of_range; stops a sounding note first
    void moveTo(int pitch);    // while sounding: other key -> off then on; out of range -> off
    void release();            // off
    void cancel();             // off (Escape, focus loss, hide)
    int sounding() const;      // -1 when silent
};
}
```

Widget (`mg::gui::PianoKeyboardWidget`, object name "pianoKeyboard", accessible name "Piano keyboard"):
`attachRoll(LayeredRollWidget*)`, `setMiddleC(MiddleC)`, `setAuditionOutput(AuditionOutput*)`, `focusedPitch()`,
`statusText()`. Signal `LayeredRollWidget::viewportChanged()` added.
