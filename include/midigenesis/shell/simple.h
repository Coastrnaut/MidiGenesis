#pragma once
// Studio 2.0 Simple mode (MG-394): AI-first first-song flow. Qt-free, network-free.
// The brief (prompt plus optional musical settings) is compiled by the existing offline prompt compiler and planner
// (MG-064/MG-065) into one compose request; explicit settings override what the prompt says. FirstSongFlow is the
// state machine behind the Simple Compose page: it reports the actual job state (never an invented percentage) and
// names exactly one next action for every state.
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/generators/preset_alias.h"
#include "midigenesis/generators/song.h"

namespace mg::shell {

inline constexpr std::size_t kMaxPromptChars = 4000;  // same limit as the composition wizard
inline constexpr int kMinTempo = 40, kMaxTempo = 200;  // wizard validation range
inline constexpr int kMinSeconds = 60, kMaxSeconds = 1200;

// Optional explicit settings; an unset field is taken from the prompt (or the planner default).
struct SimpleSettings {
    std::optional<std::string> genre;  // preset id (gen::genrePresets)
    std::optional<int> tempo;          // BPM
    std::optional<int> seconds;        // target length
    std::optional<KeySignature> key;
    std::uint64_t seed = 1;
};

// The compiled brief. Errors: shell.simple.empty_brief (no prompt text and no setting), shell.simple.prompt_too_long,
// shell.simple.genre (unknown preset), shell.simple.tempo, shell.simple.length, shell.simple.key (tonic or scale),
// shell.simple.plan (planner failure, with its message).
// MG-634: `resolution` (optional) receives how the description's genre words chose the preset, or the announced
// fallback; when a style is chosen explicitly it names that style and is never a fallback.
Result<gen::ComposeRequest> simpleRequest(std::string_view prompt, const SimpleSettings& settings, gen::PresetResolution* resolution = nullptr);

enum class FlowState : std::uint8_t { Empty, Ready, Creating, Created, Listened, Failed, Cancelled, Kept };
// "empty", "ready", "creating", "created", "listened", "failed", "cancelled", "kept"
std::string_view flowStateId(FlowState s);

struct NextAction {
    std::string id;     // describe | create | cancel | listen | edit | retry | use
    std::string label;  // button text, e.g. "Create song"
    bool primary = true;
    // MG-539: a second way forward shown next to the primary one (empty when none). Listening is never the only way
    // on: Created offers Open in Edit next to Listen; after playback did not start, Listen is the alternative.
    std::string altId;
    std::string altLabel;
};

class FirstSongFlow {
public:
    // Brief edited: Empty when the prompt is blank and no setting is chosen, else Ready. Ignored while Creating.
    void setBrief(bool hasPrompt, bool hasSettings);
    // A compose job was started. Errors: shell.flow.busy (already creating), shell.flow.empty (nothing to create).
    Status start(int jobId);
    // The job ended with its actual state ("done", "failed", "cancelled" or another job state text). Ignored for
    // another job id. `detail` is the job's message for failures.
    void finished(int jobId, std::string_view jobState, std::string_view detail = {});
    void listened();  // playback of the created song started
    // MG-539: Listen was chosen but playback did not start (no output device, nothing audible). Only in Created; the
    // state stays Created (listening is never required), Open in Edit becomes primary and the status text says why
    // in words. Cleared by start() and listened().
    void playbackUnavailable(std::string_view reason = {});
    bool playbackIsUnavailable() const { return noPlayback_; }
    // MG-1684: the song has no notes any more (a new empty song, undo to empty). Created and Listened, whose actions need
    // notes, go back to Ready (a brief is typed) or Empty; the playback note is cleared. Every other state is unchanged.
    void songEmptied();
    // MG-3935: the song was composed but not put in place, and it is kept: neither listening nor export, but "Use the composed
    // song". For the job that this page started, or for a later one while a song is kept; ignored otherwise.
    void kept(int jobId, std::string_view reason);
    void keptUsed();  // a composed song is in place after all: Kept -> Created

    FlowState state() const { return state_; }
    int jobId() const { return job_; }
    NextAction next() const;
    std::string statusText() const;  // actual state in words; no percentage, no time estimate
    // MG-1074: a created song can be exported as MIDI (Created or Listened, also after playback was unavailable).
    bool exportAvailable() const { return state_ == FlowState::Created || state_ == FlowState::Listened; }

private:
    FlowState state_ = FlowState::Empty;
    bool hasBrief_ = false;
    int job_ = -1;
    std::string detail_;
    bool noPlayback_ = false;
    std::string playbackReason_;
};

// MG-539 keyboard guide for the first-song page: describe, create, export (MG-1074), save and help steps. Keys are
// portable key texts from the live key map (e.g. "Ctrl+Enter", "Ctrl+S", "F1", "Alt+X"); an empty key gives the Tab
// or menu path instead, so the guide never names an unbound key combination.
struct GuideStep {
    std::string id;    // describe | create | export | save | help
    std::string text;  // one sentence
    std::string key;   // empty when the step has no key combination
};
std::vector<GuideStep> keyboardGuide(std::string_view createKey, std::string_view saveKey, std::string_view helpKey,
                                     std::string_view exportKey = {});
std::string guideText(const std::vector<GuideStep>& steps);  // the sentences joined with spaces

// MG-539: a first run has no stored workspace choice (an unrecognised stored value is still a choice).
bool isFirstRun(std::string_view storedWorkspace);

}  // namespace mg::shell
