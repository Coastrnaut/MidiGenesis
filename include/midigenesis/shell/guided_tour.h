#pragma once
// First-run guided tour rules (MG-603). Qt-free, network-free, part of mg_core.
// The tour is opt-in and describe-only (MG-583 R4-D02): it never opens by itself, it is offered once on the first start
// screen, and once declined, skipped or completed it is never offered again automatically; Help > Guided tour...
// restarts it at step 1. This header holds the seven steps, the per-user state codec, the offer and transition rules
// and the step navigation the dialog and its tests share.
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace mg::shell {

inline constexpr std::string_view kTourStateKey = "ui/guidedTour/state";
inline constexpr std::size_t kTourStepCount = 7;
inline constexpr std::size_t kMaxTourStepWords = 60;

enum class TourState { NotSeen, Declined, Skipped, Completed };

// "" and "not_seen" -> NotSeen; "declined", "skipped", "completed"; any other text -> Declined (never show unasked).
TourState parseTourState(std::string_view v);
std::string_view tourStateText(TourState s);  // not_seen | declined | skipped | completed

bool shouldOfferTour(TourState s, bool smoke);                 // s == NotSeen && !smoke
TourState stateAfterStartScreen(TourState s, bool tookTour);   // NotSeen and not taken -> Declined; else unchanged
TourState stateAfterTour(bool finished);                       // Completed | Skipped

struct TourStep {
    std::string id;         // start | compose_ai | connect | generate | edit | panels | review
    std::string title;
    std::string text;       // at most kMaxTourStepWords words
    std::string keys;       // the key or command that reaches the place, in words
    std::string reference;  // MG-605 panel reference anchor of the place described ("ref-...")
};
const std::vector<TourStep>& tourSteps();  // in tour order, kTourStepCount entries

std::string tourPositionText(std::size_t index);  // "Step 1 of 7" (index is 0-based)
std::size_t wordCount(std::string_view text);

// Step navigation: back() is a no-op on the first step; next() on the last step finishes the tour.
class TourSession {
public:
    std::size_t index() const { return index_; }
    bool atFirst() const { return index_ == 0; }
    bool atLast() const { return index_ + 1 == kTourStepCount; }
    bool finished() const { return finished_; }
    bool next();  // true when this call finished the tour
    void back();
    const TourStep& step() const { return tourSteps()[index_]; }

private:
    std::size_t index_ = 0;
    bool finished_ = false;
};

}  // namespace mg::shell
