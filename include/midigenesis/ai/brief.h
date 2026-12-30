#pragma once
// MG-3602 (proof E): the editable brief between the person's sentence and the AI's notes, Qt-free (mg_core).
// A brief holds Brief v1 of Codex steer d40c4f92a section 2 (sentence, intent, profile id@version, explicit, inferred and
// unresolved values, tempo, metre map, key, tuning, sections, lanes, groove, checks, kit reference, locks), shown to the
// person as Band, Feel, Form and Sound. Genre profiles are data (brief_profiles.cpp): their lanes and kit come from the
// MG Chart dialects. localBrief reads a sentence without any send; interpreterText and readBriefReply are the one AI
// interpreter call (reply: one mg.brief/1 object, at most 64 KiB); writerBriefBlock is the BRIEF section of the writer
// request (MG-3589 Create); compareBrief says which brief values the written chart kept. Nothing here sends, reads a
// file or writes a song.
// Contract: specs/3602-mg-3602-proof-e-sentence-to-song-core/contracts/proof-e.md.
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/mgl/chart.h"
#include "midigenesis/generators/song.h"

namespace mg::ai::brief {

inline constexpr const char* kBriefSchema = "mg.brief/1";
inline constexpr std::size_t kMaxSentenceChars = 4000;
inline constexpr std::size_t kMaxReplyBytes = 64u * 1024u;
inline constexpr std::size_t kMaxIntentChars = 400;
inline constexpr std::size_t kMaxSections = 64;
inline constexpr int kMaxSectionBars = 256;
inline constexpr std::size_t kMaxLanes = 32;

// The brief's markable fields, in the order the person sees them (Band, Feel, Form, Sound) after profile and intent.
const std::vector<std::string>& briefFields();  // profile intent lanes locks tempo metre_map key groove sections tuning kit_ref checks

struct ProfileLane {
    std::string id;    // dialect lane code ("BASS")
    std::string role;  // "bass", "horn", "drums", ...
    int low = 0, high = 127;
    std::vector<std::string> articulations;  // the articulations the profile knows for the lane
};

struct Profile {
    std::string id;  // "funk", "industrial_metal"
    int version = 1;
    chart::Dialect dialect = chart::Dialect::Funk;
    std::string name;                    // "Funk"
    std::vector<std::string> genreWords;  // lower-case words that name the genre ("funk", "funky")
    std::string kit;                     // kit reference "funk-gm@1"
    std::vector<ProfileLane> band;       // the default band, in dialect lane order
    std::vector<ProfileLane> lanes;      // every lane the profile can play (the dialect's), ranges where known
    std::vector<std::pair<std::string, std::vector<std::string>>> laneWords;  // sentence word -> lane codes
    std::vector<std::string> modes;      // key modes the profile accepts
    double tempo = 120;
    int metreNum = 4, metreDen = 4;
    std::string keyTonic = "C", keyMode = "minor";
    std::string tuning = "standard";
    double swing = 50;
    std::string feel;
    std::vector<std::pair<std::string, int>> sections;  // default form
    std::vector<std::string> checks;                    // "chart.check"
    std::string offlinePreset;                          // the local engines' preset
    bool offlineStandIn = false;                        // the preset stands in for the genre (no engine preset of its own)
    std::string text;    // the profile document as stored (data)
    std::string sha256;  // of `text`
    std::string idAtVersion() const { return id + "@" + std::to_string(version); }
    const ProfileLane* lane(std::string_view code) const;
};

const std::vector<Profile>& profiles();
// Errors: brief.unknown_profile.
Result<Profile> findProfile(std::string_view idAtVersion);

struct MetreRow {
    int bar = 1;  // from 1
    int num = 4, den = 4;
    bool operator==(const MetreRow&) const = default;
};
struct SectionRow {
    std::string name;
    int bars = 4;
    bool operator==(const SectionRow&) const = default;
};
struct LaneRow {
    std::string id, role;
    int low = 0, high = 127;
    std::vector<std::string> articulations;
    bool operator==(const LaneRow&) const = default;
};
struct Unresolved {
    std::string field, reason;
    bool operator==(const Unresolved&) const = default;
};

struct Brief {
    std::string sentence;
    std::string intent;
    std::string profile;  // "id@version"; "" = none chosen
    double tempo = 120;   // bpm
    std::vector<MetreRow> metreMap;
    std::string keyTonic, keyMode;  // "A", "dorian"
    std::string tuning;
    std::vector<SectionRow> sections;
    std::vector<LaneRow> lanes;
    double swing = 50;
    std::string feel;
    std::vector<std::string> checks;
    std::string kitRef;
    std::vector<std::string> locks;  // lanes the writer must leave empty
    std::vector<std::string> explicitFields, inferredFields;
    std::vector<Unresolved> unresolved;
    std::string parent;  // the hash of the brief this one was edited from ("" for a first brief)
};

// Canonical JSON (sorted keys, no spaces) and its SHA-256.
Json briefToJson(const Brief& b);
std::string briefJson(const Brief& b);
std::string briefHash(const Brief& b);
// Reads an mg.brief/1 object. Errors: brief.reply_invalid (wrong schema, a missing field or a field of the wrong type).
Result<Brief> briefFromJson(const Json& j);

// The profile check: every value the profile cannot play, plus the brief's own unresolved rows. Fills nothing.
std::vector<Unresolved> checkBrief(const Brief& b);
// Sets b.unresolved to checkBrief(b) (rows the AI itself left unresolved are kept).
void recheck(Brief& b);

// No send: the words the studio can read in the sentence (genre, "<n> bpm", "<a>/<b>", "<tonic> <mode>", "drop <note>",
// lane words) are explicit, the rest comes from the profile's defaults and is inferred. A sentence that names no profile
// or two leaves profile unresolved and the profile's fields empty. Errors: brief.sentence (empty or above 4000 chars).
Result<Brief> localBrief(std::string_view sentence);
// The person picks a profile for a brief without one: fills every field that is not explicit from its defaults.
Status chooseProfile(Brief& b, std::string_view idAtVersion);
// The intent both of them fill in when the person gave none: the profile's name and the start of the sentence.
std::string localIntent(const Profile& p, std::string_view sentence);

// The interpreter request: the sentence, the profiles (id@version, lanes, kit, modes, defaults) and the mg.brief/1 form.
std::string interpreterText(std::string_view sentence);
// The interpreter reply: exactly one mg.brief/1 object (surrounding white space only), at most 64 KiB, for `sentence`.
// Values the profile cannot play become unresolved. Errors: brief.reply_invalid.
Result<Brief> readBriefReply(std::string_view reply, std::string_view sentence);

// The BRIEF section of the writer request: Band, Feel, Form and Sound in plain lines, then the brief's canonical JSON.
std::string writerBriefBlock(const Brief& b);
// The scale of the brief's key as sorted pitch classes (empty when the tonic or mode is unknown).
std::vector<int> scaleOf(std::string_view tonic, std::string_view mode);

struct Comparison {
    struct Row {
        std::string field;   // tempo | metre_map | key | sections | lane | lock | kit | tuning
        std::string brief;   // the brief's value
        std::string song;    // the chart's value
        std::string status;  // ok | mismatch | not_checked
    };
    std::vector<Row> rows;
    int mismatches() const;
    Json toJson() const;
};
// What the written chart kept of the brief: tempo (within 0.5 BPM), metre map, key (the chart's KEY scale against the
// brief's), sections (names and bars in order), each brief lane plays notes, each locked lane is empty, the kit (the
// chart's dialect is the profile's), tuning ("not_checked": a chart has no tuning).
Comparison compareBrief(const Brief& b, std::string_view chartText, chart::Dialect dialect);

// MG-3603 (FR-015): the announced offline Write. The local engines' request from the brief: the profile's offline
// preset, tempo, key, the first metre row and the sections. `notes` names every value the engines stand in for (the
// industrial profile's "rock" preset). Errors: brief.unresolved (no profile or unresolved values), the profile's code.
struct OfflinePlan {
    gen::ComposeRequest request;
    std::vector<std::string> notes;
};
Result<OfflinePlan> offlineRequest(const Brief& b);
// MG-4310: the one rule of the paid and the offline Write: no open row and nothing checkBrief finds. Error: brief.unresolved with
// the first field and its reason.
Status readyToWrite(const Brief& b);

}  // namespace mg::ai::brief
