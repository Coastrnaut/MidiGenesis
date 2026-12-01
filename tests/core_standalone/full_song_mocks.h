#pragma once
// MG-375 scripted mock providers (tests only). Both variants answer every window request from the offline engine's
// material for that window (orch::windowPatch on the reference), so the two variants work on identical musical input;
// both inject the same deterministic first-attempt error (one extra note on another track, outside the task scope) for windows whose index is a multiple of 5, so repair turns are exercised identically. The tool-use mock first
// asks for one read-only evaluation tool (evaluate_metrics) and answers after its result. Usage is reported per call.
// These are scripts: they say nothing about the behaviour of a real model.
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/orchestration/full_song_workflow.h"

namespace full_song_mocks {

using namespace mg;
using namespace mg::orch;

class WindowMock final : public ai::ModelProvider {
public:
    // `stubbornKey`: a window that stays invalid after every repair (convergence check of the quarantine path).
    WindowMock(const Composition& reference, const std::vector<StudyWindow>& windows, bool toolUse, std::string stubbornKey = {})
        : reference_(reference), windows_(windows), toolUse_(toolUse), stubbornKey_(std::move(stubbornKey)) {}
    std::string name() const override { return toolUse_ ? "mock-tool-use" : "mock-plan-only"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override {
        auto c = ai::claudeCapabilities();
        c.kind = ai::ProviderKind::Mock;
        c.remote = false;
        c.requiresConsent = false;
        c.requiresCredential = false;
        return c;
    }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        ai::StructuredResponse r;
        r.ok = true;
        r.isMock = true;
        r.providerName = name();
        r.usage.inputTokens = 1000;
        r.usage.outputTokens = 500;
        r.usage.reported = true;
        const auto& lastTurn = req.turns.back();
        if (toolUse_ && lastTurn.toolResults.empty()) {
            r.stopReason = ai::StopReason::ToolUse;
            r.toolCalls = {{"tool-1", "evaluate_metrics", Json::parse(R"({"family":"pitch"})").take()}};
            return r;
        }
        // The window request is the first user turn.
        auto request = Json::parse(req.turns.front().text);
        const std::string key = request.ok() ? request.value()["task"].asString() : std::string();
        const bool repair = request.ok() && request.value().contains("repair");
        const StudyWindow* w = nullptr;
        for (const auto& x : windows_)
            if (x.key == key) w = &x;
        if (!w) {
            r.text = "{}";
            r.stopReason = ai::StopReason::EndTurn;
            return r;
        }
        NotePatch p = windowPatch(reference_, *w);
        if ((!repair && w->index % 5 == 0) || w->key == stubbornKey_) {
            // A note on another track: always outside the task scope.
            const std::string other = reference_.tracks.front().name == w->track ? reference_.tracks.back().name : reference_.tracks.front().name;
            p.add.push_back(NoteAdd{other, 60, reference_.timeMap.barToTick(w->fromBar - 1), 120, 90});
        }
        r.text = roleResultDocument("scripted mock answer", {}, p).dump();
        r.stopReason = ai::StopReason::EndTurn;
        return r;
    }

private:
    const Composition& reference_;
    const std::vector<StudyWindow>& windows_;
    bool toolUse_;
    std::string stubbornKey_;
};

// Number of windows the error schedule hits (one repair each).
inline std::size_t errorWindows(const std::vector<StudyWindow>& windows) {
    std::size_t n = 0;
    for (const auto& w : windows) n += w.index % 5 == 0 ? 1 : 0;
    return n;
}

}  // namespace full_song_mocks
