#pragma once
// MG-3657 (owner decision 195, song factory post-step): the factory judge, likeness fingerprints and catalogue comparison
// as product code. A port of the numbers-only checks of the funk and industrial factory judges (judge.py, 2026-12-16
// strict) and their riff/hook likeness, measured on the product's own score of an MG Chart (the notes the MG-3571 writer
// puts in the MIDI). Every check is a guard with a named code and a per-profile threshold, or a read-back metric that
// reports pass, inspect or not_measured and never holds. Qt-free, no I/O. Spec: specs/3657-mg-3657-factory-post/.
#include <map>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/mgl/chart.h"

namespace mg::analysis::factory {

inline constexpr const char* kJudgeRules = "mg.factory.judge/1";  // a change of a check or threshold gets a new version

struct JNote {
    long long start = 0, dur = 0;
    int pitch = 0, vel = 0;
};
struct JSection {
    std::string name;
    long long start = 0, end = 0;
};
struct JMetre {
    long long tick = 0;
    int num = 4, den = 4;
};

// What the judge reads: one song, lanes by the dialect's codes.
struct SongView {
    int ppq = 480;
    std::vector<std::string> laneCodes;      // the dialect's codes in track order
    std::vector<std::string> expectedNames;  // the dialect's track names in order
    std::vector<std::string> trackNames;     // the names the song really has, in order
    std::map<std::string, std::vector<JNote>> lanes;  // code -> notes sorted by start, pitch
    std::vector<JMetre> metres{{0, 4, 4}};
    std::vector<std::pair<long long, double>> tempos{{0, 120.0}};  // tick, quarter notes per minute
    std::vector<JSection> sections;
    double swing = 50.0;
    std::set<double> swings;  // every swing value the chart uses (header, sections, patterns)
    bool finished = true;     // END OF SONG seen
    std::vector<std::string> comments;  // the chart's comment lines (starting with #)
    double seconds(long long tick) const;
};

// The thresholds of one profile (research R3).
struct JudgeProfile {
    std::string name;  // funk | industrial
    int minLanes = 3;
    double minSeconds = 90, maxSeconds = 300;
    double copiedHold = 0.60, copiedRemark = 0.35;
    int chorusHold = 16, chorusRemark = 8;
    std::vector<std::string> chorusLanes{"BASS", "GTL", "KICK"};
    std::optional<int> clashHold;  // none: never holds
    int clashRemark = 40;
    std::vector<std::string> clashLanes;
    bool machineOff = false;
    bool ownParts = false;
    std::vector<std::string> roleFirst;  // lanes judged first when finding doubles
    std::vector<std::string> roleSkip;   // lanes never a double nor doubled (effects)
    std::vector<std::string> flatHold, flatRemark;
    std::map<std::string, std::pair<int, int>> ranges;  // playable range per lane (funk)
    bool stuckGuard = false;
    std::vector<std::string> pads;       // lanes allowed long notes
    std::vector<std::string> drumLanes;
    std::vector<std::string> riffLanes;  // first with notes gives the riff
    std::vector<std::string> hookLanes;  // first with 6 onsets in the first chorus gives the hook
};
const JudgeProfile& profileFor(chart::Dialect d);
// Every threshold of the profile and the likeness constants as canonical JSON; its sha256 is the judge constants hash.
Json profileConstantsJson(const JudgeProfile& p);

// MG-3670: the two delivered rule sets. They differ only in the unreadable-line rule: judge-400 (the 400 as delivered)
// holds over 4 chart check errors and remarks 1-4; judge-strict (2026-12-16) holds on any. Warnings never hold.
enum class RuleSet { Judge400, Strict };
const char* ruleSetName(RuleSet r);                              // "judge-400" | "judge-strict"
std::optional<RuleSet> ruleSetFromName(const std::string& name);
// The chart check's findings as the judge reads them (error and warning texts, "<code>@<line>: message").
struct ChartFindings {
    std::vector<std::string> errors, warnings;
    std::vector<int> errorLines, warningLines;  // MG-4577: the chart line of each text, from 1; 0 or missing: no line
};

// MG-4577: where a finding is. The sentence stays as it is; the place stands beside it.
inline constexpr const char* kPlacesRules = "mg.factory.places/1";  // the mark of a judge result with places
inline constexpr std::size_t kPlacesListed = 6;
struct FindingSpot {
    std::vector<std::string> lanes;  // in track order; "ALL" for a silence; empty when no lane is meant
    std::string section;             // "" in a song without sections
    int sectionBar = 0;              // from 1; 0 without a section
    int songBar = 0, lastSongBar = 0;  // from 1
    int equalsSongBar = 0;           // copied bars: the first bar of the model
    int line = 0;                    // a place in the chart has only this
};
struct FindingPlace {
    std::string kind;             // bars | chart_lines | whole_song; "" when there is no finding
    std::vector<FindingSpot> at;  // at most kPlacesListed, in song order
    int places = 0;               // all places found (copied bars: the number of copied bars)
    std::string where;            // the place in words
};
// The sha256 of profileConstantsJson plus the rule set: the judge constants hash recorded per song.
std::string judgeConstantsSha256(const JudgeProfile& p, RuleSet r);
// Industrial tuning from the lowest guitar note (33-40), else empty.
std::string tuningOf(int lowestGuitarNote);

// One guard: verdict pass | hold | remark | not_applicable; value is the measured number.
struct GuardResult {
    std::string code;
    std::string verdict;
    double value = 0;
    std::string message;
    FindingPlace place;  // of a hold or a remark
};
// One read-back metric: verdict pass | inspect | not_measured.
struct ReadbackResult {
    std::string code;
    std::string verdict;
    std::string message;
    FindingPlace place;  // of an inspect
};
struct Judgement {
    std::string profile;
    std::vector<GuardResult> guards;
    std::vector<ReadbackResult> readback;
    int bars = 0, lanesUsed = 0, own = 0, doubles = 0;
    double seconds = 0;
    std::map<std::string, std::string> roles;  // lane -> empty | split of the drum kit | own part | deliberate double of X
    std::string tuning;                        // industrial only (MG-3670)
    RuleSet ruleSet = RuleSet::Strict;
    std::string constantsSha256;
    std::vector<const GuardResult*> holds() const;
};
// The rule set's unreadable and warnings guards come first (from `findings`), then the song's guards and read-back.
Judgement judgeSong(const SongView& song, const JudgeProfile& profile, RuleSet rules = RuleSet::Strict,
                    const ChartFindings& findings = {});
// `places` false: the result as it was before MG-4577, for a record that was made without them.
Json judgementJson(const Judgement& j, bool places = true);

// The product score of a built chart as a SongView (notes after the writer's same-pitch trim).
SongView songViewFromChart(const chart::BuiltSong& song, const chart::ChartDocument& doc);

// ---------------- likeness ----------------
struct Riff {
    int size = 0;                              // sixteenths in one bar
    std::vector<std::pair<int, int>> points;   // (step in the two bars, pitch step from the first note)
};
struct Fingerprint {
    std::vector<Riff> riffs;                   // the three most common two-bar riffs
    std::vector<std::pair<int, int>> hook;     // (pitch step, time step), at most 40
};
Fingerprint fingerprintOf(const SongView& song, const JudgeProfile& profile);
Json fingerprintJson(const Fingerprint& f);
Result<Fingerprint> fingerprintFromJson(const Json& j);  // factory.catalogue.bad
double riffLikeness(const Riff& a, const Riff& b);       // 1 = same rhythm and steps, any rotation or key
int hookLikeness(const std::vector<std::pair<int, int>>& a, const std::vector<std::pair<int, int>>& b);

inline constexpr double kRiffHold = 0.85;
inline constexpr int kHookHold = 8;
struct LikenessMatch {
    std::string kind;    // riff | hook
    std::string number;  // the catalogue song
    double value = 0;
};
// Every catalogue song too close to `me`, in catalogue order, riff before hook; entries numbered `self` are skipped.
std::vector<LikenessMatch> compareCatalogue(const Fingerprint& me, const std::vector<std::pair<std::string, Fingerprint>>& catalogue,
                                            const std::string& self);

}  // namespace mg::analysis::factory
