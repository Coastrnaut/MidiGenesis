// MG-3538: see include/midigenesis/orchestration/song_layers.h.
#include "midigenesis/orchestration/song_layers.h"

#include <algorithm>
#include <map>
#include <utility>

#include "midigenesis/core/text.h"
#include "midigenesis/mgl/arrangement.h"
#include "midigenesis/mgl/lexer.h"
#include "midigenesis/mgl/lint.h"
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

// "12-string guitar" gives STRING_GUITAR_12.
std::string trackNameFor(const std::string& instrument) {
    constexpr std::size_t kLongest = 40;
    std::string name;
    for (char c : instrument) {
        const bool letter = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'), digit = c >= '0' && c <= '9';
        if (letter) name += static_cast<char>(c >= 'a' ? c - 'a' + 'A' : c);
        else if (digit) name += c;
        else if (!name.empty() && name.back() != '_') name += '_';
    }
    if (name.size() > kLongest) name.resize(kLongest);
    while (!name.empty() && name.back() == '_') name.pop_back();
    const std::size_t digits = std::min(name.find_first_not_of("0123456789"), name.size());
    if (digits > 0) {  // a name starts with a letter
        std::string rest = name.substr(digits);
        while (!rest.empty() && rest.front() == '_') rest.erase(0, 1);
        name = (rest.empty() ? std::string("PART") : rest) + "_" + name.substr(0, digits);
    }
    if (name.empty()) return "PART";
    return mgl::isKeyword(name) ? name + "_PART" : name;
}

// The track with this written ROLE in a low tuning: the instrument it needs, or nullptr.
const theory::InstrumentProfile* tunedFor(const theory::LowTuning* tuning, const mgl::TrackStmt& track) {
    const std::string role = text::asciiLower(track.role.value_or(""));
    if (!tuning) return nullptr;
    return role == "bass" ? &tuning->bass : role == "guitar" ? &tuning->guitar : nullptr;
}

}  // namespace

std::vector<std::string> layerTrackNames(const std::vector<std::string>& instruments) {
    std::vector<std::string> names;
    const auto taken = [&names](const std::string& name) { return std::find(names.begin(), names.end(), name) != names.end(); };
    for (const auto& instrument : instruments) {
        const std::string base = trackNameFor(instrument);
        std::string name = base;
        for (char letter = 'B'; taken(name) && letter <= 'Z'; ++letter) name = base + "_" + letter;
        for (int number = 27; taken(name); ++number) name = base + "_" + std::to_string(number);
        names.push_back(name);
    }
    return names;
}

std::string layerNamesText(const PlanBrief& brief) {
    if (brief.layers < kMinSongLayers || brief.instruments.empty()) return {};
    const auto names = layerTrackNames(brief.instruments);
    std::string text = "Track names for the listed instruments:";
    for (std::size_t i = 0; i < names.size(); ++i) text += "\n- " + brief.instruments[i] + ": " + names[i];
    return text;
}

std::string lowNotesHint(const mgl::Document& plan, const std::string& trackName, const PlanBrief& brief) {
    const theory::LowTuning* tuning = theory::findLowTuning(brief.tuning);
    if (!tuning || mgl::planTuning(plan)) return {};
    for (const auto& track : plan.tracks)
        if (const auto* needed = track.name == trackName ? tunedFor(tuning, track) : nullptr)
            return "write INSTRUMENT " + needed->name + " on this track, because the song is tuned to " + tuning->title;
    return {};
}

std::vector<PlanPart> sharedChannelRows(const mgl::Document& plan) {
    if (!plan.repeatChannels) return {};
    for (const auto& d : mgl::assignChannels(plan).diagnostics)
        if (d.code == "mgl.arr.channel_conflict")
            return {{"shared channels", "", "In the MIDI file " + d.message + ": play it in a DAW, where each track has its own instrument", kPartShared}};
    return {};
}

AddedLines addForgottenLines(const std::string& mgl, const mgl::Document& plan, const PlanBrief& brief) {
    AddedLines out{mgl, {}};
    std::vector<std::pair<std::size_t, std::string>> inserts;  // place in the text, text

    const theory::LowTuning* tuning = theory::findLowTuning(brief.tuning);
    if (tuning && !mgl::planTuning(plan)) {
        const auto findings = mgl::lintPlan(plan).findings;
        for (const auto& track : plan.tracks) {
            const auto* needed = tunedFor(tuning, track);
            const bool outside = std::any_of(findings.begin(), findings.end(), [&](const mgl::LintFinding& f) { return f.rule == "lint.range.role_gate" && f.track == track.name; });
            if (!needed || track.instrument || !outside || !track.loc.known()) continue;
            const std::size_t brace = mgl.find('{', track.loc.offset);
            if (brace == std::string::npos) continue;
            inserts.push_back({brace + 1, " INSTRUMENT " + needed->name + ";"});
            out.said.push_back({"tuning", tuning->title, "INSTRUMENT " + needed->name + " to track " + track.name, kPartAdded});
        }
    }

    const auto channels = mgl::assignChannels(plan).diagnostics;
    if (std::any_of(channels.begin(), channels.end(), [](const mgl::Diagnostic& d) { return d.code == "mgl.arr.too_many_tracks"; })) {
        const std::size_t header = mgl.find("MGL");
        const std::size_t version = header == std::string::npos ? header : mgl.find_first_of("0123456789", header);
        if (version != std::string::npos) {
            inserts.push_back({std::min(mgl.find_first_not_of("0123456789.", version), mgl.size()), " CHANNELS REPEAT"});
            out.said.push_back({"channels", "", "CHANNELS REPEAT, because more than 15 melodic tracks have to share MIDI channels", kPartAdded});
        }
    }

    std::sort(inserts.begin(), inserts.end());
    for (auto it = inserts.rbegin(); it != inserts.rend(); ++it) out.mgl.insert(it->first, it->second);  // from the end, so that places stay right
    return out;
}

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
