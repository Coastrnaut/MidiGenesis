# Contract: guided tour interfaces

## Core (`include/midigenesis/shell/guided_tour.h`, namespace `mg::shell`)

```cpp
inline constexpr std::string_view kTourStateKey = "ui/guidedTour/state";
inline constexpr std::size_t kTourStepCount = 7;
inline constexpr std::size_t kMaxTourStepWords = 60;
enum class TourState { NotSeen, Declined, Skipped, Completed };
TourState parseTourState(std::string_view v);      // "", "not_seen" -> NotSeen; known words; other -> Declined
std::string_view tourStateText(TourState s);
bool shouldOfferTour(TourState s, bool smoke);     // s == NotSeen && !smoke
TourState stateAfterStartScreen(TourState s, bool tookTour);  // NotSeen && !tookTour -> Declined
TourState stateAfterTour(bool finished);           // Completed | Skipped
struct TourStep { std::string id, title, text, keys, reference; };
const std::vector<TourStep>& tourSteps();
std::string tourPositionText(std::size_t index);   // "Step 1 of 7"
class TourSession { index(), atFirst(), atLast(), next() -> bool finished, back(), finished() };
```

## GUI

- `mg::gui::GuidedTourDialog(QWidget* parent, std::function<void(TourState)> store)`: object name `guidedTour`;
  children `guidedTourPosition`, `guidedTourTitle`, `guidedTourText`, `guidedTourKeys`, `guidedTourBack` (&Back),
  `guidedTourNext` (Ne&xt / F&inish, default; mnemonics avoid the menu-bar access keys), `guidedTourSkip` (&Skip tour). Escape or close = skipped. Accessors for tests.
- `StudioShell::openGuidedTour()` returns the open tour or a new one at step 1; `StudioShell::guidedTour()`.
- Help menu command `actionGuidedTour` "&Guided tour..." (Studio 2.0 shell).
- Start screen button `startTour` "Start a short &tour" visible only when `shouldOfferTour`; activating it closes the
  start screen (no start-screen choice recorded) and opens the tour; closing the start screen any other way stores
  `stateAfterStartScreen(state, false)`.
