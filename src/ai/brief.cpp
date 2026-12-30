// MG-3602 (proof E): the brief (see include/midigenesis/ai/brief.h).
#include "midigenesis/ai/brief.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <set>
#include <sstream>

#include "midigenesis/ai/ai.h"
#include "midigenesis/core/project.h"
#include "midigenesis/generators/generators.h"
#include "midigenesis/mgl/chart_check.h"

namespace mg::ai::brief {

namespace {

Error invalid(const std::string& what) { return Error{"brief.reply_invalid", what}; }

std::size_t utf8Chars(std::string_view s) {
    std::size_t n = 0;
    for (unsigned char c : s)
        if ((c & 0xC0) != 0x80) ++n;
    return n;
}

std::string lower(std::string_view s) {
    std::string out(s);
    for (auto& c : out)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return out;
}

bool contains(const std::vector<std::string>& v, std::string_view x) { return std::find(v.begin(), v.end(), x) != v.end(); }

std::string fmtNumber(double v) {
    if (std::floor(v) == v && std::fabs(v) < 1e9) return std::to_string(static_cast<long long>(v));
    std::ostringstream o;
    o << v;
    return o.str();
}

// ---------------- keys ----------------

std::optional<int> tonicPc(std::string_view t) {
    if (t.empty()) return std::nullopt;
    static const int base[] = {9, 11, 0, 2, 4, 5, 7};  // A B C D E F G
    const char c = static_cast<char>(t[0] >= 'a' && t[0] <= 'z' ? t[0] - 'a' + 'A' : t[0]);
    if (c < 'A' || c > 'G') return std::nullopt;
    int pc = base[c - 'A'];
    if (t.size() == 2) {
        if (t[1] == '#') ++pc;
        else if (t[1] == 'b') --pc;
        else return std::nullopt;
    } else if (t.size() > 2) {
        return std::nullopt;
    }
    return (pc + 12) % 12;
}

struct ModeRow {
    const char* name;
    int steps[7];
    int fromMajor;  // the degree of the relative major scale the mode starts on, in semitones
};
const ModeRow kModes[] = {{"major", {0, 2, 4, 5, 7, 9, 11}, 0},       {"ionian", {0, 2, 4, 5, 7, 9, 11}, 0},
                          {"dorian", {0, 2, 3, 5, 7, 9, 10}, 2},      {"phrygian", {0, 1, 3, 5, 7, 8, 10}, 4},
                          {"lydian", {0, 2, 4, 6, 7, 9, 11}, 5},      {"mixolydian", {0, 2, 4, 5, 7, 9, 10}, 7},
                          {"minor", {0, 2, 3, 5, 7, 8, 10}, 9},       {"aeolian", {0, 2, 3, 5, 7, 8, 10}, 9},
                          {"locrian", {0, 1, 3, 5, 6, 8, 10}, 11},    {"harmonic_minor", {0, 2, 3, 5, 7, 8, 11}, 9}};
const ModeRow* modeRow(std::string_view m) {
    for (const auto& r : kModes)
        if (m == r.name) return &r;
    return nullptr;
}

std::vector<std::string> scaleNames(std::string_view tonic, std::string_view mode) {
    const auto pc = tonicPc(tonic);
    const ModeRow* r = modeRow(mode);
    if (!pc || !r) return {};
    static const char* sharp[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    static const char* flat[] = {"C", "Db", "D", "Eb", "E", "F", "Gb", "G", "Ab", "A", "Bb", "B"};
    const int relMajor = ((*pc - r->fromMajor) % 12 + 12) % 12;
    const bool flats = tonic.find('b') != std::string_view::npos || relMajor == 5 || relMajor == 10 || relMajor == 3 ||
                       relMajor == 8 || relMajor == 1 || relMajor == 6;
    const char* const* names = flats ? flat : sharp;  // a named pointer: GCC 15 reads "(a ? b : c)[i]" as a comma expression
    std::vector<std::string> out;
    for (int s : r->steps) out.push_back(names[(*pc + s) % 12]);
    return out;
}

std::string pcsText(const std::vector<int>& pcs) {
    std::string s;
    for (std::size_t i = 0; i < pcs.size(); ++i) s += (i ? " " : "") + std::to_string(pcs[i]);
    return s;
}

// ---------------- JSON ----------------

Json strArray(const std::vector<std::string>& v) {
    Json a = Json::array();
    for (const auto& s : v) a.push(Json(s));
    return a;
}

Result<std::vector<std::string>> readStrings(const Json& j, const char* field) {
    if (!j.isArray()) return invalid(std::string(field) + " is not a list of strings");
    std::vector<std::string> out;
    for (const auto& x : j.asArray()) {
        if (!x.isString()) return invalid(std::string(field) + " is not a list of strings");
        out.push_back(x.asString());
    }
    return out;
}

Result<int> readInt(const Json& j, const std::string& field) {
    if (!j.isInt()) return invalid(field + " is not a whole number");
    return static_cast<int>(j.asInt());
}

// ---------------- the sentence ----------------

std::vector<std::string> tokens(std::string_view sentence) {
    std::vector<std::string> out;
    std::string cur;
    for (char ch : sentence) {
        const unsigned char c = static_cast<unsigned char>(ch);
        const bool keep = std::isalnum(c) || ch == '#' || ch == '/' || c >= 0x80;
        if (keep) {
            cur += ch;
        } else if (!cur.empty()) {
            out.push_back(cur);
            cur.clear();
        }
    }
    if (!cur.empty()) out.push_back(cur);
    return out;
}

bool allDigits(std::string_view s) { return !s.empty() && std::all_of(s.begin(), s.end(), [](char c) { return c >= '0' && c <= '9'; }); }

std::string tonicText(std::string_view t) {  // "f#" -> "F#", "bb" -> "Bb"
    std::string s(t);
    if (!s.empty() && s[0] >= 'a' && s[0] <= 'g') s[0] = static_cast<char>(s[0] - 'a' + 'A');
    return s;
}

void fillFromProfile(Brief& b, const Profile& p, const std::set<std::string>& said) {
    b.profile = p.idAtVersion();
    if (!said.count("tempo")) b.tempo = p.tempo;
    if (!said.count("metre_map")) b.metreMap = {MetreRow{1, p.metreNum, p.metreDen}};
    if (!said.count("key")) {
        b.keyTonic = p.keyTonic;
        b.keyMode = p.keyMode;
    }
    if (!said.count("tuning")) b.tuning = p.tuning;
    if (!said.count("sections")) {
        b.sections.clear();
        for (const auto& [name, bars] : p.sections) b.sections.push_back(SectionRow{name, bars});
    }
    if (!said.count("lanes")) {
        b.lanes.clear();
        for (const auto& l : p.band) b.lanes.push_back(LaneRow{l.id, l.role, l.low, l.high, {}});
    }
    if (!said.count("groove")) {
        b.swing = p.swing;
        b.feel = p.feel;
    }
    if (!said.count("checks")) b.checks = p.checks;
    if (!said.count("kit_ref")) b.kitRef = p.kit;
    if (!said.count("locks")) b.locks.clear();
    if (!said.count("intent")) b.intent = localIntent(p, b.sentence);
    b.explicitFields.clear();
    b.inferredFields.clear();
    for (const auto& f : briefFields()) (said.count(f) ? b.explicitFields : b.inferredFields).push_back(f);
}

}  // namespace

std::string localIntent(const Profile& p, std::string_view sentence) { return p.name + " song: " + std::string(sentence.substr(0, 300)); }

const std::vector<std::string>& briefFields() {
    static const std::vector<std::string> f = {"profile", "intent", "lanes", "locks", "tempo", "metre_map",
                                               "key",     "groove", "sections", "tuning", "kit_ref", "checks"};
    return f;
}

std::vector<int> scaleOf(std::string_view tonic, std::string_view mode) {
    const auto pc = tonicPc(tonic);
    const ModeRow* r = modeRow(mode);
    if (!pc || !r) return {};
    std::vector<int> out;
    for (int s : r->steps) out.push_back((*pc + s) % 12);
    std::sort(out.begin(), out.end());
    return out;
}

// ---------------- JSON form ----------------

Json briefToJson(const Brief& b) {
    Json j = Json::object();
    j["schema"] = Json(kBriefSchema);
    j["sentence"] = Json(b.sentence);
    j["intent"] = Json(b.intent);
    j["profile"] = Json(b.profile);
    Json t = Json::object();
    t["value"] = Json(b.tempo);
    t["unit"] = Json("bpm");
    j["tempo"] = t;
    Json mm = Json::array();
    for (const auto& m : b.metreMap) {
        Json r = Json::object();
        r["bar"] = Json(m.bar);
        r["num"] = Json(m.num);
        r["den"] = Json(m.den);
        mm.push(r);
    }
    j["metre_map"] = mm;
    Json k = Json::object();
    k["tonic"] = Json(b.keyTonic);
    k["mode"] = Json(b.keyMode);
    j["key"] = k;
    j["tuning"] = Json(b.tuning);
    Json secs = Json::array();
    for (const auto& s : b.sections) {
        Json r = Json::object();
        r["name"] = Json(s.name);
        r["bars"] = Json(s.bars);
        secs.push(r);
    }
    j["sections"] = secs;
    Json lanes = Json::array();
    for (const auto& l : b.lanes) {
        Json r = Json::object();
        r["id"] = Json(l.id);
        r["role"] = Json(l.role);
        Json range = Json::object();
        range["low"] = Json(l.low);
        range["high"] = Json(l.high);
        r["range"] = range;
        r["articulations"] = strArray(l.articulations);
        lanes.push(r);
    }
    j["lanes"] = lanes;
    Json g = Json::object();
    g["swing"] = Json(b.swing);
    g["feel"] = Json(b.feel);
    j["groove"] = g;
    j["checks"] = strArray(b.checks);
    j["kit_ref"] = Json(b.kitRef);
    j["locks"] = strArray(b.locks);
    j["explicit"] = strArray(b.explicitFields);
    j["inferred"] = strArray(b.inferredFields);
    Json un = Json::array();
    for (const auto& u : b.unresolved) {
        Json r = Json::object();
        r["field"] = Json(u.field);
        r["reason"] = Json(u.reason);
        un.push(r);
    }
    j["unresolved"] = un;
    if (!b.parent.empty()) j["parent"] = Json(b.parent);
    return j;
}

std::string briefJson(const Brief& b) { return briefToJson(b).dump(); }
std::string briefHash(const Brief& b) { return sha256Hex(briefJson(b)); }

Result<Brief> briefFromJson(const Json& j) {
    using R = Result<Brief>;
    if (!j.isObject()) return invalid("the reply is not one JSON object");
    if (j["schema"].asString() != kBriefSchema) return invalid("the schema is not mg.brief/1");
    static const std::set<std::string> known = {"schema", "sentence", "intent",   "profile", "tempo",    "metre_map", "key",     "tuning",
                                                "sections", "lanes",  "groove",   "checks",  "kit_ref",  "locks",     "explicit", "inferred",
                                                "unresolved", "parent"};
    for (const auto& [key, value] : j.asObject())
        if (!known.count(key)) return invalid("unknown field " + key);
    for (const char* f : {"sentence", "intent", "profile", "tuning", "kit_ref"})
        if (!j[f].isString()) return invalid(std::string(f) + " is not a string");
    for (const char* f : {"tempo", "key", "groove"})
        if (!j[f].isObject()) return invalid(std::string(f) + " is not an object");
    for (const char* f : {"metre_map", "sections", "lanes", "checks", "locks", "explicit", "inferred", "unresolved"})
        if (!j[f].isArray()) return invalid(std::string(f) + " is not a list");
    Brief b;
    b.sentence = j["sentence"].asString();
    b.intent = j["intent"].asString();
    b.profile = j["profile"].asString();
    if (!j["tempo"]["value"].isNumber() || j["tempo"]["unit"].asString() != "bpm") return invalid("tempo is not {value, unit: bpm}");
    b.tempo = j["tempo"]["value"].asDouble();
    for (const auto& m : j["metre_map"].asArray()) {
        if (!m.isObject()) return invalid("a metre_map row is not an object");
        auto bar = readInt(m["bar"], "metre_map.bar");
        auto num = readInt(m["num"], "metre_map.num");
        auto den = readInt(m["den"], "metre_map.den");
        if (!bar.ok()) return bar.error();
        if (!num.ok()) return num.error();
        if (!den.ok()) return den.error();
        b.metreMap.push_back(MetreRow{bar.value(), num.value(), den.value()});
    }
    if (!j["key"]["tonic"].isString() || !j["key"]["mode"].isString()) return invalid("key is not {tonic, mode}");
    b.keyTonic = j["key"]["tonic"].asString();
    b.keyMode = j["key"]["mode"].asString();
    b.tuning = j["tuning"].asString();
    for (const auto& s : j["sections"].asArray()) {
        if (!s.isObject() || !s["name"].isString()) return invalid("a section is not {name, bars}");
        auto bars = readInt(s["bars"], "sections.bars");
        if (!bars.ok()) return bars.error();
        b.sections.push_back(SectionRow{s["name"].asString(), bars.value()});
    }
    for (const auto& l : j["lanes"].asArray()) {
        if (!l.isObject() || !l["id"].isString() || !l["role"].isString() || !l["range"].isObject())
            return invalid("a lane is not {id, role, range, articulations}");
        auto low = readInt(l["range"]["low"], "lanes.range.low");
        auto high = readInt(l["range"]["high"], "lanes.range.high");
        auto arts = readStrings(l["articulations"], "lanes.articulations");
        if (!low.ok()) return low.error();
        if (!high.ok()) return high.error();
        if (!arts.ok()) return arts.error();
        b.lanes.push_back(LaneRow{l["id"].asString(), l["role"].asString(), low.value(), high.value(), arts.value()});
    }
    if (!j["groove"]["swing"].isNumber() || !j["groove"]["feel"].isString()) return invalid("groove is not {swing, feel}");
    b.swing = j["groove"]["swing"].asDouble();
    b.feel = j["groove"]["feel"].asString();
    auto checks = readStrings(j["checks"], "checks");
    auto locks = readStrings(j["locks"], "locks");
    auto ex = readStrings(j["explicit"], "explicit");
    auto in = readStrings(j["inferred"], "inferred");
    if (!checks.ok()) return checks.error();
    if (!locks.ok()) return locks.error();
    if (!ex.ok()) return ex.error();
    if (!in.ok()) return in.error();
    b.checks = checks.value();
    b.kitRef = j["kit_ref"].asString();
    b.locks = locks.value();
    b.explicitFields = ex.value();
    b.inferredFields = in.value();
    // Every field is marked exactly once: said by the person (explicit) or filled in (inferred).
    std::set<std::string> marked;
    for (const auto& f : b.explicitFields)
        if (!contains(briefFields(), f) || !marked.insert(f).second) return invalid("explicit names an unknown or repeated field " + f);
    for (const auto& f : b.inferredFields)
        if (!contains(briefFields(), f) || !marked.insert(f).second) return invalid("inferred names an unknown or repeated field " + f);
    if (marked.size() != briefFields().size()) return invalid("every field must be marked explicit or inferred");
    for (const auto& u : j["unresolved"].asArray()) {
        if (!u.isObject() || !u["field"].isString() || !u["reason"].isString()) return invalid("an unresolved row is not {field, reason}");
        b.unresolved.push_back(Unresolved{u["field"].asString(), u["reason"].asString()});
    }
    if (j.contains("parent")) {
        if (!j["parent"].isString()) return invalid("parent is not a string");
        b.parent = j["parent"].asString();
    }
    return R(std::move(b));
}

// ---------------- the profile check ----------------

std::vector<Unresolved> checkBrief(const Brief& b) {
    std::vector<Unresolved> out;
    auto add = [&](std::string f, std::string why) { out.push_back(Unresolved{std::move(f), std::move(why)}); };
    if (b.sentence.empty() || utf8Chars(b.sentence) > kMaxSentenceChars) add("sentence", "the sentence must have 1 to 4000 characters");
    auto prof = findProfile(b.profile);
    if (!prof.ok()) {
        add("profile", b.profile.empty() ? "no genre profile is chosen (funk@1 or industrial_metal@1)" : "there is no profile " + b.profile);
        return out;
    }
    const Profile& p = prof.value();
    if (utf8Chars(b.intent) > kMaxIntentChars || b.intent.find('\n') != std::string::npos) add("intent", "the intent is one line of at most 400 characters");
    if (!(b.tempo >= 20 && b.tempo <= 300)) add("tempo", "the tempo must be 20 to 300 BPM");
    if (b.metreMap.empty() || b.metreMap.front().bar != 1) add("metre_map", "the metre map must start at bar 1");
    for (std::size_t i = 0; i < b.metreMap.size(); ++i) {
        const auto& m = b.metreMap[i];
        if (m.num < 1 || m.num > 32 || !(m.den == 1 || m.den == 2 || m.den == 4 || m.den == 8 || m.den == 16))
            add("metre_map", "metre " + std::to_string(m.num) + "/" + std::to_string(m.den) + " is not playable");
        if (i > 0 && m.bar <= b.metreMap[i - 1].bar) add("metre_map", "metre rows must have ascending bars");
    }
    if (!tonicPc(b.keyTonic)) add("key", "the tonic " + b.keyTonic + " is not a note name");
    if (!contains(p.modes, b.keyMode)) add("key", "the " + p.name + " profile plays the modes " + [&] {
        std::string s;
        for (std::size_t i = 0; i < p.modes.size(); ++i) s += (i ? ", " : "") + p.modes[i];
        return s;
    }() + ", not " + b.keyMode);
    if (b.sections.empty() || b.sections.size() > kMaxSections) add("sections", "the form needs 1 to 64 sections");
    for (const auto& s : b.sections) {
        if (s.name.empty() || s.name.find('"') != std::string::npos || s.name.find('\n') != std::string::npos)
            add("sections", "a section needs a name without quotes");
        if (s.bars < 1 || s.bars > kMaxSectionBars) add("sections", "section " + s.name + " must have 1 to 256 bars");
    }
    if (b.lanes.empty() || b.lanes.size() > kMaxLanes) add("lanes", "the band needs 1 to 32 lanes");
    std::set<std::string> seen;
    for (const auto& l : b.lanes) {
        const ProfileLane* pl = p.lane(l.id);
        if (!pl) {
            add("lanes", "lane " + l.id + " is not a lane of the " + p.name + " profile");
            continue;
        }
        if (!seen.insert(l.id).second) add("lanes", "lane " + l.id + " is listed twice");
        if (l.low > l.high || l.low < pl->low || l.high > pl->high)
            add("lanes", "lane " + l.id + " range " + std::to_string(l.low) + "-" + std::to_string(l.high) + " is outside " +
                             std::to_string(pl->low) + "-" + std::to_string(pl->high));
        for (const auto& a : l.articulations)
            if (!contains(pl->articulations, a)) add("lanes", "lane " + l.id + " has no articulation " + a + " in this profile");
    }
    for (const auto& lock : b.locks) {
        if (!p.lane(lock)) add("locks", "locked lane " + lock + " is not a lane of the " + p.name + " profile");
        if (seen.count(lock)) add("locks", "lane " + lock + " is both in the band and locked empty");
    }
    if (!(b.swing >= 50 && b.swing <= 75)) add("groove", "swing must be 50 to 75");
    for (const auto& c : b.checks)
        if (!contains(p.checks, c)) add("checks", "the profile has no check " + c);
    if (b.kitRef != p.kit) add("kit_ref", "the " + p.name + " profile plays the kit " + p.kit + ", not " + b.kitRef);
    return out;
}

void recheck(Brief& b) {
    std::vector<Unresolved> rows = checkBrief(b);
    std::set<std::string> covered;
    for (const auto& r : rows) covered.insert(r.field);
    for (const auto& u : b.unresolved)
        if (!covered.count(u.field) && !contains(b.explicitFields, u.field) && std::find(rows.begin(), rows.end(), u) == rows.end()) rows.push_back(u);
    b.unresolved = std::move(rows);
}

// ---------------- the local brief ----------------

Result<Brief> localBrief(std::string_view sentence) {
    using R = Result<Brief>;
    if (sentence.empty() || utf8Chars(sentence) > kMaxSentenceChars)
        return R::fail("brief.sentence", "write a sentence of 1 to 4000 characters");
    Brief b;
    b.sentence = std::string(sentence);
    const auto toks = tokens(lower(sentence));
    // The profile: the one whose genre words the sentence uses.
    std::vector<const Profile*> named;
    for (const auto& p : profiles())
        for (const auto& w : p.genreWords)
            if (contains(toks, w)) {
                named.push_back(&p);
                break;
            }
    std::set<std::string> said;
    // Tempo: "<n> bpm" or "<n>bpm".
    for (std::size_t i = 0; i < toks.size(); ++i) {
        std::string num;
        if (allDigits(toks[i]) && i + 1 < toks.size() && toks[i + 1] == "bpm") num = toks[i];
        else if (toks[i].size() > 3 && toks[i].substr(toks[i].size() - 3) == "bpm" && allDigits(toks[i].substr(0, toks[i].size() - 3)))
            num = toks[i].substr(0, toks[i].size() - 3);
        if (!num.empty() && num.size() <= 4) {
            b.tempo = std::stod(num);
            said.insert("tempo");
            break;
        }
    }
    // Metre (MG-4310): the one rule of every route. Words that give no metre stand as an open row until the person sets it.
    const auto stated = statedMeterInPrompt(b.sentence, kNewestRequestReading);
    if (stated.meter) {
        b.metreMap = {MetreRow{1, stated.meter->first, stated.meter->second}};
        said.insert("metre_map");
    } else if (!stated.conflicts.empty() && !stated.refused) {
        b.unresolved.push_back(Unresolved{"metre_map", stated.conflicts.front()});
    }
    // Key: "<tonic> <mode>"; tuning: "drop <note>".
    for (std::size_t i = 0; i + 1 < toks.size(); ++i) {
        if (toks[i] == "drop" && tonicPc(toks[i + 1])) {
            b.tuning = "drop " + tonicText(toks[i + 1]);
            said.insert("tuning");
        } else if (tonicPc(toks[i]) && modeRow(toks[i + 1]) && !said.count("key")) {
            b.keyTonic = tonicText(toks[i]);
            b.keyMode = toks[i + 1];
            said.insert("key");
        }
    }
    if (named.size() != 1) {
        b.profile.clear();
        b.unresolved.push_back(Unresolved{"profile", named.empty() ? "the sentence names no genre the studio has a profile for (funk, industrial metal); pick one"
                                                                   : "the sentence names more than one genre; pick one profile"});
        for (const auto& f : said) b.explicitFields.push_back(f);
        return R(std::move(b));
    }
    const Profile& p = *named.front();
    said.insert("profile");
    // Lanes: the default band plus the lanes the sentence names (with an articulation where the word gives one).
    std::vector<LaneRow> extra;
    std::vector<std::pair<std::string, std::string>> arts;
    for (const auto& [word, codes] : p.laneWords) {
        if (!contains(toks, word)) continue;
        for (const auto& c : codes) {
            const auto colon = c.find(':');
            const std::string code = c.substr(0, colon);
            if (colon != std::string::npos) arts.emplace_back(code, c.substr(colon + 1));
            const ProfileLane* pl = p.lane(code);
            if (pl && std::none_of(extra.begin(), extra.end(), [&](const LaneRow& l) { return l.id == code; }))
                extra.push_back(LaneRow{pl->id, pl->role, pl->low, pl->high, {}});
        }
    }
    if (!extra.empty()) said.insert("lanes");
    // Drop D with no key said: the key follows the open low string, in the profile's mode.
    const bool keyFromTuning = !said.count("key") && b.tuning.rfind("drop ", 0) == 0;
    fillFromProfile(b, p, said);
    if (keyFromTuning) b.keyTonic = b.tuning.substr(5);
    if (said.count("lanes")) {
        b.lanes.clear();
        for (const auto& pl : p.lanes) {  // the band and the named lanes, in the dialect's track order
            const bool inBand = std::any_of(p.band.begin(), p.band.end(), [&](const ProfileLane& x) { return x.id == pl.id; });
            const bool isNamed = std::any_of(extra.begin(), extra.end(), [&](const LaneRow& x) { return x.id == pl.id; });
            if (!inBand && !isNamed) continue;
            LaneRow row{pl.id, pl.role, pl.low, pl.high, {}};
            for (const auto& [code, art] : arts)
                if (code == pl.id && !contains(row.articulations, art)) row.articulations.push_back(art);
            b.lanes.push_back(row);
        }
    }
    recheck(b);
    return R(std::move(b));
}

Status chooseProfile(Brief& b, std::string_view idAtVersion) {
    auto p = findProfile(idAtVersion);
    if (!p.ok()) return p.error();
    std::set<std::string> said(b.explicitFields.begin(), b.explicitFields.end());
    said.insert("profile");
    said.erase("lanes");  // lanes of another profile do not carry over
    said.erase("kit_ref");
    fillFromProfile(b, p.value(), said);
    std::vector<Unresolved> keep;
    for (const auto& u : b.unresolved)
        if (u.field != "profile") keep.push_back(u);
    b.unresolved = keep;
    recheck(b);
    return okStatus();
}

// ---------------- the interpreter call ----------------

std::string interpreterText(std::string_view sentence) {
    std::string t = "MG brief request (" + std::string(kBriefSchema) + "). Read the person's sentence and fill one brief for the "
                    "MG Chart writer. Use only a profile below; mark every field as said in the sentence (explicit) or filled in "
                    "by you (inferred); list what you cannot settle as unresolved.\n";
    t += "SENTENCE\n" + std::string(sentence) + "\nEND SENTENCE\n";
    t += "PROFILES\n";
    for (const auto& p : profiles()) {
        t += "profile " + p.idAtVersion() + " name=\"" + p.name + "\" dialect=" + chart::dialectName(p.dialect) + " kit=" + p.kit + "\n";
        t += "  modes:";
        for (const auto& m : p.modes) t += " " + m;
        t += "\n  defaults: tempo " + fmtNumber(p.tempo) + " bpm; metre " + std::to_string(p.metreNum) + "/" + std::to_string(p.metreDen) +
             "; key " + p.keyTonic + " " + p.keyMode + "; tuning " + p.tuning + "; swing " + fmtNumber(p.swing) + "; feel " + p.feel + "\n";
        t += "  form:";
        for (const auto& [name, bars] : p.sections) t += " " + name + " " + std::to_string(bars) + ";";
        t += "\n  band:";
        for (const auto& l : p.band) t += " " + l.id;
        t += "\n  lanes (id role low-high articulations):\n";
        for (const auto& l : p.lanes) {
            t += "    " + l.id + " " + l.role + " " + std::to_string(l.low) + "-" + std::to_string(l.high);
            for (const auto& a : l.articulations) t += " " + a;
            t += "\n";
        }
        t += "  checks:";
        for (const auto& c : p.checks) t += " " + c;
        t += "\n";
    }
    t += "END PROFILES\n";
    t += "FORMAT\nReply with exactly one JSON object and nothing else (no prose, no code fence), with these fields:\n"
         "schema \"mg.brief/1\"; sentence (the sentence above, unchanged); intent (one line); profile (\"id@version\"); "
         "tempo {value, unit \"bpm\"}; metre_map [{bar, num, den}] from bar 1; key {tonic, mode}; tuning; "
         "sections [{name, bars}]; lanes [{id, role, range {low, high}, articulations []}] (lane ids and ranges of the profile); "
         "groove {swing 50-75, feel}; checks []; kit_ref (the profile's kit); locks [] (lane ids to leave empty); "
         "explicit [] and inferred [] (each of profile intent lanes locks tempo metre_map key groove sections tuning kit_ref "
         "checks exactly once); unresolved [{field, reason}].\n";
    return t;
}

Result<Brief> readBriefReply(std::string_view reply, std::string_view sentence) {
    using R = Result<Brief>;
    if (reply.size() > kMaxReplyBytes)
        return invalid("the reply is " + std::to_string(reply.size()) + " bytes, above the brief limit of " + std::to_string(kMaxReplyBytes));
    std::size_t a = 0, e = reply.size();
    while (a < e && std::isspace(static_cast<unsigned char>(reply[a]))) ++a;
    while (e > a && std::isspace(static_cast<unsigned char>(reply[e - 1]))) --e;
    const std::string_view body = reply.substr(a, e - a);
    if (body.empty() || body.front() != '{' || body.back() != '}') return invalid("the reply is not one JSON object and nothing else");
    auto j = Json::parseStrict(body);
    if (!j.ok()) return invalid("the reply does not read as JSON (" + j.error().code + ")");
    auto b = briefFromJson(j.value());
    if (!b.ok()) return b.error();
    Brief out = std::move(b).take();
    if (out.sentence != sentence) return invalid("the brief is for another sentence");
    recheck(out);
    return R(std::move(out));
}

// ---------------- the writer request ----------------

std::string writerBriefBlock(const Brief& b) {
    std::string t = "Band:";
    for (std::size_t i = 0; i < b.lanes.size(); ++i) {
        const auto& l = b.lanes[i];
        t += (i ? "; " : " ") + l.id + " " + l.role + " " + std::to_string(l.low) + "-" + std::to_string(l.high);
        for (const auto& a : l.articulations) t += " " + a;
    }
    t += "\nLocked lanes (leave empty):";
    if (b.locks.empty()) t += " none";
    for (const auto& l : b.locks) t += " " + l;
    t += "\nFeel: " + fmtNumber(b.tempo) + " BPM; metre";
    for (const auto& m : b.metreMap) t += " " + std::to_string(m.num) + "/" + std::to_string(m.den) + " from bar " + std::to_string(m.bar);
    t += "; key " + b.keyTonic + " " + b.keyMode + " (";
    const auto names = scaleNames(b.keyTonic, b.keyMode);
    for (std::size_t i = 0; i < names.size(); ++i) t += (i ? " " : "") + names[i];
    t += "); swing " + fmtNumber(b.swing) + "; " + b.feel + "\nForm:";
    int bars = 0;
    for (std::size_t i = 0; i < b.sections.size(); ++i) {
        t += (i ? ", " : " ") + b.sections[i].name + " " + std::to_string(b.sections[i].bars);
        bars += b.sections[i].bars;
    }
    t += " (" + std::to_string(bars) + " bars)\nSound: kit " + b.kitRef + "; tuning " + b.tuning + "; profile " + b.profile + "\n";
    t += "Write TEMPO, METRE and KEY (the scale's notes) as above and the sections in this order with these bar counts. Play "
         "only the band's lanes, inside their ranges, and leave the locked lanes empty.\n";
    t += "JSON " + briefJson(b) + "\n";
    return t;
}

// ---------------- the comparison ----------------

int Comparison::mismatches() const {
    return static_cast<int>(std::count_if(rows.begin(), rows.end(), [](const Row& r) { return r.status == "mismatch"; }));
}

Json Comparison::toJson() const {
    Json a = Json::array();
    for (const auto& r : rows) {
        Json o = Json::object();
        o["field"] = Json(r.field);
        o["brief"] = Json(r.brief);
        o["song"] = Json(r.song);
        o["status"] = Json(r.status);
        a.push(o);
    }
    return a;
}

Comparison compareBrief(const Brief& b, std::string_view chartText, chart::Dialect dialect) {
    Comparison c;
    auto row = [&](std::string field, std::string want, std::string got, bool ok) {
        c.rows.push_back(Comparison::Row{std::move(field), std::move(want), std::move(got), ok ? "ok" : "mismatch"});
    };
    const auto doc = chart::readChart(chartText, dialect);
    row("tempo", fmtNumber(b.tempo), fmtNumber(doc.tempo), std::fabs(doc.tempo - b.tempo) <= 0.5);
    // Metre map: one row per change, from the sections' bars.
    std::vector<MetreRow> mm;
    int bar = 1;
    for (const auto& s : doc.sections)
        for (int i = 0; i < s.bars; ++i, ++bar) {
            const chart::Metre m = i < static_cast<int>(s.metres.size()) ? s.metres[static_cast<std::size_t>(i)] : doc.metre;
            if (mm.empty() || mm.back().num != m.num || mm.back().den != m.den) mm.push_back(MetreRow{bar, m.num, m.den});
        }
    if (mm.empty()) mm.push_back(MetreRow{1, doc.metre.num, doc.metre.den});
    auto mmText = [](const std::vector<MetreRow>& v) {
        std::string s;
        for (std::size_t i = 0; i < v.size(); ++i) s += (i ? ", " : "") + std::to_string(v[i].num) + "/" + std::to_string(v[i].den) + "@" + std::to_string(v[i].bar);
        return s;
    };
    row("metre_map", mmText(b.metreMap), mmText(mm), mm == b.metreMap);
    const auto want = scaleOf(b.keyTonic, b.keyMode);
    const std::vector<int> got = doc.scale.value_or(std::vector<int>{});
    row("key", b.keyTonic + " " + b.keyMode + " [" + pcsText(want) + "]", doc.scale ? "[" + pcsText(got) + "]" : "no KEY line", doc.scale && got == want);
    auto secText = [](const std::vector<SectionRow>& v) {
        std::string s;
        for (std::size_t i = 0; i < v.size(); ++i) s += (i ? ", " : "") + v[i].name + " " + std::to_string(v[i].bars);
        return s;
    };
    std::vector<SectionRow> secs;
    for (const auto& s : doc.sections) secs.push_back(SectionRow{s.name, s.bars});
    row("sections", secText(b.sections), secText(secs), secs == b.sections);
    const auto used = chart::checkChart(chartText, dialect).summary.lanesUsed;
    for (const auto& l : b.lanes) row("lane", l.id + " plays", contains(used, l.id) ? "plays" : "empty", contains(used, l.id));
    for (const auto& l : b.locks) row("lock", l + " empty", contains(used, l) ? "plays" : "empty", !contains(used, l));
    auto prof = findProfile(b.profile);
    const bool kitOk = prof.ok() && prof.value().dialect == dialect && b.kitRef == prof.value().kit;
    row("kit", b.kitRef, std::string(chart::dialectName(dialect)) + " kit", kitOk);
    c.rows.push_back(Comparison::Row{"tuning", b.tuning, "", "not_checked"});
    return c;
}

Status readyToWrite(const Brief& b) {
    const auto rows = checkBrief(b);
    if (rows.empty() && b.unresolved.empty()) return okStatus();
    const auto& first = rows.empty() ? b.unresolved.front() : rows.front();
    return Status::fail("brief.unresolved", "the brief has unresolved values (" + first.field + ": " + first.reason + "); resolve them before Write");
}

Result<OfflinePlan> offlineRequest(const Brief& b) {
    using R = Result<OfflinePlan>;
    if (b.profile.empty()) return R::fail("brief.unresolved", "the brief names no profile; pick one first");
    if (auto st = readyToWrite(b); !st.ok()) return st.error();
    auto prof = findProfile(b.profile);
    if (!prof.ok()) return prof.error();
    const Profile& p = prof.value();
    OfflinePlan out;
    auto& r = out.request;
    r.title = "Offline: " + b.sentence.substr(0, 60);
    r.preset = p.offlinePreset;
    r.tempo = b.tempo;
    if (auto pc = tonicPc(b.keyTonic); pc && !b.keyMode.empty()) r.key = KeySignature{*pc, b.keyMode};
    if (!b.metreMap.empty()) {
        r.meterNumerator = b.metreMap.front().num;
        r.meterDenominator = b.metreMap.front().den;
        if (b.metreMap.size() > 1) out.notes.push_back("metre map: the local engines play " + std::to_string(r.meterNumerator) + "/" +
                                                       std::to_string(r.meterDenominator) + " throughout (the brief changes metre)");
    }
    std::string form;
    for (const auto& s : b.sections) {
        if (!form.empty()) form += ",";
        form += s.name + ":" + std::to_string(s.bars);
    }
    if (!form.empty()) {
        auto parsed = gen::parseForm(form);
        if (!parsed.ok()) return parsed.error();
        r.sections = std::move(parsed).take();
    }
    if (p.offlineStandIn)
        out.notes.push_back("preset: the local engines have no " + p.name + " preset; \"" + p.offlinePreset + "\" stands in for it");
    if (!b.locks.empty()) out.notes.push_back("locks: the local engines' preset tracks do not follow the brief's locked lanes");
    return out;
}

}  // namespace mg::ai::brief
