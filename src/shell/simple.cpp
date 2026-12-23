#include "midigenesis/shell/simple.h"

#include <cctype>

#include "midigenesis/ai/ai.h"
#include "midigenesis/theory/theory.h"

namespace mg::shell {

namespace {
bool blank(std::string_view s) {
    for (char c : s)
        if (!std::isspace(static_cast<unsigned char>(c))) return false;
    return true;
}
}  // namespace

Result<gen::ComposeRequest> simpleRequest(std::string_view prompt, const SimpleSettings& s, gen::PresetResolution* resolution) {
    const bool anySetting = s.genre || s.tempo || s.seconds || s.key;
    if (blank(prompt) && !anySetting)
        return Result<gen::ComposeRequest>::fail("shell.simple.empty_brief", "describe the song or choose at least one musical setting");
    if (prompt.size() > kMaxPromptChars)
        return Result<gen::ComposeRequest>::fail("shell.simple.prompt_too_long", "the description is longer than 4000 characters");
    ai::ConstraintSet c = ai::compileNewPrompt(std::string(prompt));  // MG-3948: a new request
    if (s.genre) {
        if (!gen::findPreset(*s.genre)) return Result<gen::ComposeRequest>::fail("shell.simple.genre", "unknown style " + *s.genre);
        c.genre = *s.genre;
        c.presetResolution = gen::PresetResolution{*s.genre, "", 0, false, {}, *s.genre + " (chosen style)"};
    }
    if (s.tempo) {
        if (*s.tempo < kMinTempo || *s.tempo > kMaxTempo)
            return Result<gen::ComposeRequest>::fail("shell.simple.tempo", "tempo must be between 40 and 200 BPM");
        c.tempo = *s.tempo;
    }
    if (s.seconds) {
        if (*s.seconds < kMinSeconds || *s.seconds > kMaxSeconds)
            return Result<gen::ComposeRequest>::fail("shell.simple.length", "length must be between 1 and 20 minutes");
        c.durationSeconds = *s.seconds;
    }
    if (s.key) {
        if (s.key->tonic < 0 || s.key->tonic > 11 || !theory::findScale(s.key->scale))
            return Result<gen::ComposeRequest>::fail("shell.simple.key", "unknown key");
        c.key = *s.key;
    }
    auto plan = ai::planFromConstraints(c, s.seed);
    if (!plan) return Result<gen::ComposeRequest>::fail("shell.simple.plan", plan.error().message);
    if (resolution) *resolution = c.presetResolution;
    gen::ComposeRequest req = ai::requestFromPlan(plan.value(), s.seed);
    std::string title(prompt.substr(0, 60));
    while (!title.empty() && std::isspace(static_cast<unsigned char>(title.back()))) title.pop_back();
    req.title = blank(title) ? "Untitled" : title;
    return req;
}

std::string_view flowStateId(FlowState s) {
    switch (s) {
        case FlowState::Empty: return "empty";
        case FlowState::Ready: return "ready";
        case FlowState::Creating: return "creating";
        case FlowState::Created: return "created";
        case FlowState::Listened: return "listened";
        case FlowState::Failed: return "failed";
        case FlowState::Cancelled: return "cancelled";
        case FlowState::Kept: return "kept";
    }
    return "empty";
}

void FirstSongFlow::setBrief(bool hasPrompt, bool hasSettings) {
    hasBrief_ = hasPrompt || hasSettings;
    if (state_ == FlowState::Creating) return;
    // A new brief after a result keeps the result state (the next action is still Listen / Edit); only an empty or a
    // fresh brief before any result changes Empty <-> Ready.
    if (state_ == FlowState::Empty || state_ == FlowState::Ready) state_ = hasBrief_ ? FlowState::Ready : FlowState::Empty;
}

Status FirstSongFlow::start(int jobId) {
    if (state_ == FlowState::Creating) return Status::fail("shell.flow.busy", "a song is already being created");
    if (!hasBrief_) return Status::fail("shell.flow.empty", "describe the song first");
    if (jobId < 0) return Status::fail("shell.flow.no_job", "the song could not be started");
    job_ = jobId;
    detail_.clear();
    noPlayback_ = false;
    playbackReason_.clear();
    state_ = FlowState::Creating;
    return okStatus();
}

void FirstSongFlow::finished(int jobId, std::string_view jobState, std::string_view detail) {
    if (state_ != FlowState::Creating || jobId != job_) return;
    detail_ = std::string(detail);
    if (jobState == "done") state_ = FlowState::Created;
    else if (jobState == "cancelled") state_ = FlowState::Cancelled;
    else {
        state_ = FlowState::Failed;
        if (detail_.empty()) detail_ = std::string(jobState);
    }
}

void FirstSongFlow::listened() {
    if (state_ != FlowState::Created) return;
    state_ = FlowState::Listened;
    noPlayback_ = false;
    playbackReason_.clear();
}

void FirstSongFlow::playbackUnavailable(std::string_view reason) {
    if (state_ != FlowState::Created) return;
    noPlayback_ = true;
    playbackReason_ = std::string(reason);
}

void FirstSongFlow::kept(int jobId, std::string_view reason) {
    const bool ownJob = jobId == job_ && (state_ == FlowState::Creating || state_ == FlowState::Created || state_ == FlowState::Listened);
    if (!ownJob && state_ != FlowState::Kept) return;
    job_ = jobId;
    detail_ = std::string(reason);
    state_ = FlowState::Kept;
}

void FirstSongFlow::keptUsed() {
    if (state_ != FlowState::Kept) return;
    detail_.clear();
    state_ = FlowState::Created;
}

void FirstSongFlow::songEmptied() {  // MG-1684
    if (state_ != FlowState::Created && state_ != FlowState::Listened) return;
    state_ = hasBrief_ ? FlowState::Ready : FlowState::Empty;
    noPlayback_ = false;
    playbackReason_.clear();
}

NextAction FirstSongFlow::next() const {
    switch (state_) {
        case FlowState::Empty: return {"describe", "Describe your song", false};
        case FlowState::Ready: return {"create", "Create song", true};
        case FlowState::Creating: return {"cancel", "Cancel", false};
        case FlowState::Created:
            if (noPlayback_) return {"edit", "Open in Edit", true, "listen", "Try listening again"};
            return {"listen", "Listen", true, "edit", "Open in Edit"};
        case FlowState::Listened: return {"edit", "Open in Edit", true};
        case FlowState::Failed:
        case FlowState::Cancelled: return {"retry", "Try again", true};
        case FlowState::Kept: return {"use", "Use the composed song", true, "retry", "Compose again"};
    }
    return {"describe", "Describe your song", false};
}

std::string FirstSongFlow::statusText() const {
    switch (state_) {
        case FlowState::Empty: return "The song is empty. Describe it in your own words, or choose a style, tempo, length or key.";
        case FlowState::Ready: return "Ready to create. The song is made on this computer; nothing is sent anywhere.";
        case FlowState::Creating: return "Creating the song (job running). You can keep working or cancel.";
        case FlowState::Created:
            if (noPlayback_)
                return "Playback did not start" + (playbackReason_.empty() ? std::string() : " (" + playbackReason_ + ")") +
                       ". The song is created: open it in Edit to change notes, or save it.";
            return "Song created. Listen to it, open it in Edit to change notes, or save it.";
        case FlowState::Listened: return "Playing the song. Open it in Edit to change notes, or describe a new one.";
        case FlowState::Failed: return "The song was not created: " + detail_ + ". Nothing in the song changed.";
        case FlowState::Cancelled: return "Creation was cancelled. Nothing in the song changed.";
        case FlowState::Kept: return "The composed song is kept, but not in place: " + detail_;
    }
    return {};
}

std::vector<GuideStep> keyboardGuide(std::string_view createKey, std::string_view saveKey, std::string_view helpKey,
                                     std::string_view exportKey) {
    std::vector<GuideStep> g;
    g.push_back({"describe", "Type a description of the song in the description field; Enter starts a new line.", ""});
    g.push_back({"create",
                 createKey.empty() ? "Then Tab to Create song and press Space." : "Press " + std::string(createKey) + " to create it on this computer.",
                 std::string(createKey)});
    // MG-1074: the Compose page's Export MIDI button (and its page key when bound); listening is never required.
    g.push_back({"export",
                 exportKey.empty() ? "Then Tab to Export MIDI and press Space to write a MIDI file; listening is optional."
                                   : "Press " + std::string(exportKey) + " (or Tab to Export MIDI and press Space) to write a MIDI file; listening is optional.",
                 std::string(exportKey)});
    g.push_back({"save", saveKey.empty() ? "Save with File > Save." : "Press " + std::string(saveKey) + " to save; listening is optional.",
                 std::string(saveKey)});
    g.push_back({"help", helpKey.empty() ? "Every key is listed under Help > Keyboard reference." : "Press " + std::string(helpKey) + " for every key.",
                 std::string(helpKey)});
    return g;
}

std::string guideText(const std::vector<GuideStep>& steps) {
    std::string t;
    for (const auto& s : steps) {
        if (!t.empty()) t += ' ';
        t += s.text;
    }
    return t;
}

bool isFirstRun(std::string_view storedWorkspace) { return storedWorkspace.empty(); }

}  // namespace mg::shell
