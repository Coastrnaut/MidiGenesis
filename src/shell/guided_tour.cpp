// MG-603 guided tour rules. See include/midigenesis/shell/guided_tour.h.
#include "midigenesis/shell/guided_tour.h"

namespace mg::shell {

TourState parseTourState(std::string_view v) {
    if (v.empty() || v == "not_seen") return TourState::NotSeen;
    if (v == "skipped") return TourState::Skipped;
    if (v == "completed") return TourState::Completed;
    return TourState::Declined;  // "declined" and anything unknown: never offer unasked
}

std::string_view tourStateText(TourState s) {
    switch (s) {
        case TourState::NotSeen: return "not_seen";
        case TourState::Declined: return "declined";
        case TourState::Skipped: return "skipped";
        case TourState::Completed: return "completed";
    }
    return "declined";
}

bool shouldOfferTour(TourState s, bool smoke) { return s == TourState::NotSeen && !smoke; }

TourState stateAfterStartScreen(TourState s, bool tookTour) {
    return (s == TourState::NotSeen && !tookTour) ? TourState::Declined : s;
}

TourState stateAfterTour(bool finished) { return finished ? TourState::Completed : TourState::Skipped; }

const std::vector<TourStep>& tourSteps() {
    static const std::vector<TourStep> steps = {
        {"start", "The start screen",
         "When no song is open, the studio starts here. Compose with AI is recommended; Compose offline uses the built-in "
         "engines with no setup; your recent songs are listed below. Nothing connects to a provider until you choose AI "
         "and agree.",
         "File > Start screen...", "ref-page-start"},
        {"compose_ai", "Compose with AI",
         "Describe the song you want in your own words. The AI drafts MIDI parts that you review and approve; it can be "
         "wrong, and nothing reaches your accepted music without your approval. You can switch to offline at any time.",
         "File > Compose with AI", "ref-tab-dockcomposer-ai-song"},
        {"connect", "Connect Claude or a local model",
         "For Claude, paste your Anthropic API key: the studio checks it, keeps it in Windows Credential Manager and "
         "picks the newest Opus model. Use is billed to your key. A model running in LM Studio on this computer is "
         "detected and offered instead.",
         "File > Connect AI...", "ref-tab-dockproviders-setup"},
        {"generate", "Brief, plan and generate",
         "Write a short brief: style, mood, length and key. The AI proposes a plan you can edit before anything is "
         "generated. The roles then write the parts; progress shows real task states only. Each result arrives as a "
         "candidate for you to approve.",
         "Ctrl+1 (Create page)", "ref-dock-dockcomposer"},
        {"edit", "Edit notes and chords",
         "The Edit page shows every track in the piano roll, each in its own colour; only the active track is edited. "
         "Change notes yourself, or select some and ask the AI from the context menu. Locked notes never change, and "
         "Undo takes back any step.",
         "Ctrl+2 (Edit page)", "ref-page-edit"},
        {"panels", "Every panel in the Panels tab",
         "Beside the Studio tab, the Panels tab lists every panel by task with what it is for and when you need it. "
         "Use it to find a panel you do not see on a page. Switching tabs keeps your song, selection and playback as "
         "they are.",
         "Ctrl+Tab switches between Studio and Panels", "ref-area-studiopanelstabs"},
        {"review", "Review, approve and export",
         "Review gathers the AI's proposals, candidate comparisons, quality checks and history. Approve or reject each "
         "proposal. When you are happy with the song, export MIDI files from the File menu. Help > Guided tour... shows "
         "this tour again.",
         "Ctrl+4 (Review page); File > Guided export...", "ref-tab-dockcomposer-approvals"},
    };
    return steps;
}

std::string tourPositionText(std::size_t index) {
    return "Step " + std::to_string(index + 1) + " of " + std::to_string(kTourStepCount);
}

std::size_t wordCount(std::string_view text) {
    std::size_t n = 0;
    bool in = false;
    for (char c : text) {
        const bool space = c == ' ' || c == '\t' || c == '\n' || c == '\r';
        if (!space && !in) ++n;
        in = !space;
    }
    return n;
}

bool TourSession::next() {
    if (finished_) return false;
    if (atLast()) {
        finished_ = true;
        return true;
    }
    ++index_;
    return false;
}

void TourSession::back() {
    if (!finished_ && index_ > 0) --index_;
}

}  // namespace mg::shell
