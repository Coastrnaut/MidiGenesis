// MG-3538: see include/midigenesis/orchestration/song_layers.h.
#include "midigenesis/orchestration/song_layers.h"

#include <algorithm>
#include <map>

#include "midigenesis/core/text.h"
#include "midigenesis/mgl/semantic.h"
#include "midigenesis/orchestration/prompt_kit.h"
#include "midigenesis/theory/low_tuning.h"

namespace mg::orch {

namespace {

constexpr int kUsualLayers = 8;       // the planner's default answer limit fits this many
constexpr int kTokensPerLayer = 320;  // one more TRACK with its section overrides
constexpr const char* kLowBelow = "C3";
constexpr int kMelodicChannels = 15;  // 16 MIDI channels without the drum channel

bool plays(const mgl::TrackStmt& track, const std::string& section) {
    if (!track.sections.empty() && std::find(track.sections.begin(), track.sections.end(), section) == track.sections.end()) return false;
    for (const auto& change : track.overrides)
        if (change.section == section && change.mute) return false;
    return true;
}

bool isKind(const mgl::SectionStmt& section, const std::string& kind) {
    const std::string known = text::asciiLower(section.type ? *section.type : section.name);
    return known.find(kind) != std::string::npos;
}

// A bass, or a part that holds its notes and whose range starts low.
bool isLowHeldPart(const mgl::TrackStmt& track) {
    const std::string role = text::asciiLower(track.role.value_or(""));
    if (role == "bass") return true;
    const std::vector<std::string> holding = {"pad", "strings", "organ", "brass", "winds"};
    if (std::find(holding.begin(), holding.end(), role) == holding.end() || !track.registerLow) return false;
    const auto low = mgl::pitchToMidi(*track.registerLow), border = mgl::pitchToMidi(kLowBelow);
    return low.ok() && border.ok() && low.value() < border.value();
}

// "GUITAR_2" and "GUITAR2" give "GUITAR".
std::string withoutNumber(std::string name) {
    while (!name.empty() && ((name.back() >= '0' && name.back() <= '9') || name.back() == '_')) name.pop_back();
    return name;
}

}  // namespace

int planTokensForLayers(int layers) {
    return kDefaultLlmPlanMaxTokens + kTokensPerLayer * std::max(0, std::min(layers, kMaxSongLayers) - kUsualLayers);
}

std::string songLayersPrompt(int layers) {
    if (layers < kMinSongLayers) return {};
    auto text = renderPromptById("plan.layers", 1, {{"LAYERS", std::to_string(layers)}});
    if (!text.ok() || layers <= kMelodicChannels) return text.ok() ? text.value() : std::string();
    const PromptEntry* channels = findPrompt("plan.channels", 1);  // MG-3546
    return text.value() + (channels ? "\n\n" + channels->text : std::string());
}

std::string songTuningPrompt(const std::string& tuning) {
    const theory::LowTuning* low = theory::findLowTuning(tuning);
    if (!low) return {};
    auto text = renderPromptById("plan.tuning", 1, {{"TUNING", low->title}, {"BASS", low->bass.name}, {"GUITAR", low->guitar.name},
                                                  {"BASS_LOW", theory::midiPitchName(low->bass.low)}, {"GUITAR_LOW", theory::midiPitchName(low->guitar.low)}});
    return text.ok() ? text.value() : std::string();
}

std::string songLayersLimitText(int layers, int connectionLimit) {
    if (layers < kMinSongLayers) return {};
    const int wanted = planTokensForLayers(layers);
    std::string text = std::to_string(layers) + " layers: the plan may take up to " + std::to_string(wanted) + " answer tokens (our estimate).";
    if (connectionLimit <= 0) return text;
    text += " This connection allows " + std::to_string(connectionLimit) + " for one answer.";
    if (connectionLimit < wanted)
        text += " The plan may be cut off: choose fewer layers or raise the answer limit in the AI settings. The program does not raise it.";
    return text;
}

std::vector<PlanReason> songLayerFindings(const mgl::Document& plan) {
    std::vector<PlanReason> out;

    // Verses thinner than choruses.
    std::string fullVerse, thinChorus;
    int most = 0, fewest = 0;
    for (const auto& section : plan.sections) {
        const bool verse = isKind(section, "verse"), chorus = isKind(section, "chorus") && !isKind(section, "pre");
        if (!verse && !chorus) continue;
        const int playing = static_cast<int>(std::count_if(plan.tracks.begin(), plan.tracks.end(), [&](const mgl::TrackStmt& t) { return plays(t, section.name); }));
        if (verse && (fullVerse.empty() || playing > most)) {
            fullVerse = section.name;
            most = playing;
        }
        if (chorus && (thinChorus.empty() || playing < fewest)) {
            thinChorus = section.name;
            fewest = playing;
        }
    }
    if (!fullVerse.empty() && !thinChorus.empty() && most >= fewest)
        out.push_back({"plan.layers.verse_full", "", "section " + fullVerse + " plays " + std::to_string(most) + " layers, chorus " + thinChorus + " " + std::to_string(fewest),
                       "mute some layers in the verse, so that the chorus is fuller"});

    // One held low part at a time; the first section with more is named.
    for (const auto& section : plan.sections) {
        std::string names;
        int low = 0;
        for (const auto& track : plan.tracks) {
            if (!isLowHeldPart(track) || !plays(track, section.name)) continue;
            names += (names.empty() ? "" : ", ") + track.name;
            ++low;
        }
        if (low < 2) continue;
        out.push_back({"plan.layers.low_held", "", "section " + section.name + " has " + std::to_string(low) + " low parts that may hold long notes: " + names,
                       "let one of them hold the low notes; raise, mute or shorten the others"});
        break;
    }

    // Names that say the job.
    std::map<std::string, std::string> first;
    for (const auto& track : plan.tracks) {
        const std::string base = withoutNumber(track.name);
        if (base.empty()) continue;
        const auto [known, added] = first.emplace(base, track.name);
        if (added) continue;
        out.push_back({"plan.layers.names", "", "tracks " + known->second + " and " + track.name + " differ only by a number",
                       "name each track after its job, for example GUITAR_RHYTHM_LEFT and GUITAR_LEAD"});
        break;
    }
    return out;
}

}  // namespace mg::orch
