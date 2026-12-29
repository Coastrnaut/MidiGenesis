#pragma once
// A short song and a scripted provider for the song outcome checks. The script decides per bar range and try what the
// provider answers; the default answer is the offline engine's material for the range. Nothing is sent anywhere.
#include <algorithm>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/orchestration/full_song_workflow.h"
#include "midigenesis/workspace/workbench_bridge.h"

namespace song_outcome_mocks {

using namespace mg;
using namespace mg::orch;

// Two sections of 16 and 8 bars: three 8-bar ranges per track. `keyboards` = number of harmony tracks.
inline gen::ComposeRequest shortSong(int keyboards = 1) {
    gen::ComposeRequest q;
    q.title = "Short song";
    q.preset = "progressive_trance";
    q.form = "A:16,B:8";
    q.seed = 11;
    const auto preset = gen::findPreset(q.preset);
    const auto spec = [&](TrackRole role, const std::string& name) {
        gen::RoleSpec out;
        for (const auto& r : preset->roles)
            if (r.role == role) out = r;
        out.role = role;
        out.name = name;
        out.minEnergy = 0.0;
        return out;
    };
    const char* names[] = {"Piano", "Organ"};
    for (int i = 0; i < keyboards; ++i) q.roleSpecs.push_back(spec(TrackRole::Piano, names[i]));
    q.roleSpecs.push_back(spec(TrackRole::Lead, "Lead"));
    q.roleSpecs.push_back(spec(TrackRole::Bass, "Bass"));
    q.roleSpecs.push_back(spec(TrackRole::Drums, "Drums"));
    return q;
}

struct Song {
    gen::ComposeRequest request;
    Composition reference;
    std::vector<StudyWindow> windows;
    explicit Song(int keyboards = 1) : request(shortSong(keyboards)), reference(gen::composeSong(request).take()), windows(studyWindows(reference)) {}
    const StudyWindow* asked(const std::string& task) const { return windowOfSentTask(reference, windows, task); }  // MG-4717: the sent task
    const StudyWindow* find(const std::string& key) const {
        for (const auto& w : windows)
            if (w.key == key) return &w;
        return nullptr;
    }
    bool planned(const StudyWindow& w) const { return !windowPatch(reference, w).add.empty(); }
    std::size_t plannedNotes(const std::string& track) const {
        std::size_t n = 0;
        for (const auto& w : windows)
            if (w.track == track) n += windowPatch(reference, w).add.size();
        return n;
    }
};

inline ai::StructuredResponse answer(const std::string& text, ai::StopReason stop = ai::StopReason::EndTurn) {
    ai::StructuredResponse r;
    r.ok = true;
    r.isMock = true;
    r.text = text;
    r.stopReason = stop;
    r.usage.inputTokens = 10;
    r.usage.outputTokens = 5;
    r.usage.reported = true;
    return r;
}
inline ai::StructuredResponse failure(ai::FailureKind kind, const std::string& code) {
    ai::StructuredResponse r;
    r.ok = false;
    r.isMock = true;
    r.failure = ai::makeFailure(kind, code, "scripted failure");
    return r;
}
inline std::string emptyAnswer() { return roleResultDocument("nothing to add here", {}, {}).dump(); }

// What was asked, in order: "<window key>#<try>".
struct Sent {
    std::mutex mutex;
    std::vector<std::string> asked;
    std::size_t count() {
        std::lock_guard<std::mutex> lock(mutex);
        return asked.size();
    }
};

// Returns the planned answer, or nothing for the default one. `attempt` is 0 for the first request of a range.
using Script = std::function<std::optional<ai::StructuredResponse>(const StudyWindow& window, int attempt)>;

class ScriptProvider final : public ai::ModelProvider {
public:
    ScriptProvider(const Song& song, Script script, std::shared_ptr<Sent> sent) : song_(song), script_(std::move(script)), sent_(std::move(sent)) {}
    std::string name() const override { return "song-outcome-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override {
        auto c = ai::claudeCapabilities();
        c.kind = ai::ProviderKind::Mock;
        c.remote = c.requiresConsent = c.requiresCredential = false;
        return c;
    }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        const auto asked = Json::parse(req.turns.front().text);
        const StudyWindow* w = asked.ok() ? song_.asked(asked.value()["task"].asString()) : nullptr;
        if (!w) return failure(ai::FailureKind::InvalidRequest, "mock.unknown_task");
        const int attempt = asked.value().contains("repair") ? static_cast<int>(asked.value()["repair"].asInt()) : 0;
        {
            std::lock_guard<std::mutex> lock(sent_->mutex);
            sent_->asked.push_back(w->key + "#" + std::to_string(attempt));
        }
        if (script_)
            if (auto planned = script_(*w, attempt)) return *planned;
        return answer(roleResultDocument("scripted answer", {}, windowPatch(song_.reference, *w)).dump());
    }

private:
    const Song& song_;
    Script script_;
    std::shared_ptr<Sent> sent_;
};

struct Run {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    std::shared_ptr<Sent> sent = std::make_shared<Sent>();
    std::string mainBefore;
    FullSongOptions options;
    Run(const Song& song, Script script) {
        svc.emplace(ws::WorkspaceService::create(store, "song").take());
        mainBefore = svc->snapshot("main").take().token.str();
        options.variant = WorkflowVariant::PlanOnly;
        options.request = song.request;
        options.critiqueRounds = 0;
        options.workers = 1;
        options.providers = [&song, script = std::move(script), log = sent]() -> std::unique_ptr<ai::ModelProvider> {
            return std::make_unique<ScriptProvider>(song, script, log);
        };
    }
    Result<FullSongReport> go() { return runFullSongWorkflow(*svc, options); }
    bool mainUnchanged() { return svc->snapshot("main").take().token.str() == mainBefore; }
};

inline std::size_t notesOf(const Composition& c, const std::string& track) {
    for (const auto& t : c.tracks)
        if (t.name == track) return t.notes.size();
    return 0;
}

}  // namespace song_outcome_mocks
