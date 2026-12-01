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

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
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
Result<gen::ComposeRequest> simpleRequest(std::string_view prompt, const SimpleSettings& settings);

enum class FlowState : std::uint8_t { Empty, Ready, Creating, Created, Listened, Failed, Cancelled };
std::string_view flowStateId(FlowState s);  // "empty", "ready", "creating", "created", "listened", "failed", "cancelled"

struct NextAction {
    std::string id;     // describe | create | cancel | listen | edit | retry
    std::string label;  // button text, e.g. "Create song"
    bool primary = true;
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

    FlowState state() const { return state_; }
    int jobId() const { return job_; }
    NextAction next() const;
    std::string statusText() const;  // actual state in words; no percentage, no time estimate

private:
    FlowState state_ = FlowState::Empty;
    bool hasBrief_ = false;
    int job_ = -1;
    std::string detail_;
};

}  // namespace mg::shell
