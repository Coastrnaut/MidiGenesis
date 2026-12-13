// MG-3539 DAW lane layout: the strict JSON form, its check and the two shipped layouts. See core/daw_layout.h.
#include "midigenesis/core/daw_layout.h"

#include <algorithm>
#include <cctype>
#include <map>
#include <set>

#include "midigenesis/core/articulation_names.h"

namespace mg::exporter {

namespace {

// ---------------- shipped layouts ----------------
// One row per lane; lists are written with '|' between the entries.
struct ShippedLane {
    const char* name;
    const char* roles;
    const char* drums;
    const char* words;
    const char* color;
    const char* description = "";
};

// The lanes of a full industrial set. Names and roles only: which instrument sits on a lane is the person's choice.
constexpr ShippedLane kIndustrial[] = {
    {"Kick", "", "kick", "kick|bass drum", "#B03A2E"},
    {"Snare", "", "snare", "snare|clap", "#B03A2E"},
    {"Hats", "", "hats", "hats|hat", "#B03A2E"},
    {"Cymbals", "", "cymbals", "cymbal|cymbals|crash|ride", "#B03A2E"},
    {"Toms", "", "toms", "tom|toms", "#B03A2E"},
    {"Machine percussion", "percussion", "percussion", "percussion|machine percussion", "#CA6F1E"},
    {"Metal hits", "", "", "metal hit|metal hits|anvil|anvils", "#CA6F1E"},
    {"Big impacts", "", "", "boom|slam|impact|impacts|big hits", "#CA6F1E"},
    {"Picked bass", "bass", "", "bass|picked bass", "#7D6608"},
    {"Sub bass", "", "", "sub|sub bass", "#7D6608"},
    {"Sequenced synth bass", "", "", "synth bass|bass synth|sequencer|sequence", "#7D6608"},
    {"Guitar left chug", "guitar", "", "gtr l|gtr left|guitar l|guitar left|gl", "#1E8449"},
    {"Guitar right chug", "", "", "gtr r|gtr right|guitar r|guitar right|gr", "#1E8449"},
    {"Guitar wide chords", "", "", "gtr wide|guitar wide|rhythm guitar|guitar chords", "#1E8449"},
    {"Guitar lead and squeals", "", "", "lead guitar|lead gtr|solo guitar|squeal|squeals", "#1E8449"},
    {"Clean guitar", "", "", "clean gtr|clean guitar|acoustic guitar", "#1E8449"},
    {"Lead synth", "lead", "", "lead|lead synth|melody", "#1F618D"},
    {"Lead double or harmony", "winds", "", "harmony|counter|lead 2|lead 2 guitar|lead double|second lead|hook|vocal hook|vocal guide|voice line", "#1F618D",
     "Harmony, double or vocal hook"},
    {"Arpeggio", "arpeggio", "", "arp|arpeggio", "#1F618D"},
    {"Stabs", "chords|brass", "", "stab|stabs|brass", "#1F618D"},
    {"Dark pad", "pad", "", "pad", "#6C3483"},
    {"Choir", "", "", "choir", "#6C3483"},
    {"Strings", "strings", "", "strings|string", "#6C3483"},
    {"Piano and bells", "piano", "", "piano|bell|bells|vibes|glass|mallet", "#6C3483"},
    {"Drone", "", "", "drone", "#566573"},
    {"Risers and reverse effects", "", "", "riser|risers|reverse|sweep|fx|effect|effects|steam", "#566573"},
};

// A small set for any style.
constexpr ShippedLane kGeneral[] = {
    {"Kick", "", "kick", "kick|bass drum", "#B03A2E"},
    {"Snare", "", "snare", "snare|clap", "#B03A2E"},
    {"Hats and cymbals", "", "hats|cymbals", "hats|hat|cymbal|cymbals", "#B03A2E"},
    {"Toms and percussion", "percussion", "toms|percussion", "toms|percussion", "#CA6F1E"},
    {"Bass", "bass", "", "bass", "#7D6608"},
    {"Guitar", "guitar", "", "guitar|gtr", "#1E8449"},
    {"Piano", "piano", "", "piano", "#6C3483"},
    {"Chords", "chords", "", "chords|stab|stabs", "#1F618D"},
    {"Pad", "pad", "", "pad|choir", "#6C3483"},
    {"Strings", "strings", "", "strings|string", "#6C3483"},
    {"Brass and winds", "brass|winds", "", "brass|winds", "#CA6F1E"},
    {"Arpeggio", "arpeggio", "", "arp|arpeggio", "#1F618D"},
    {"Lead", "lead", "", "lead|melody", "#1F618D"},
    {"Other", "other", "", "fx|effect|effects", "#566573"},
};

std::vector<std::string> splitBar(const std::string& text) {
    std::vector<std::string> out;
    std::size_t from = 0;
    while (from < text.size()) {
        const std::size_t to = std::min(text.find('|', from), text.size());
        out.push_back(text.substr(from, to - from));
        from = to + 1;
    }
    return out;
}

template <std::size_t N>
LaneLayout shipped(const std::string& name, const std::string& title, const ShippedLane (&rows)[N]) {
    LaneLayout l;
    l.name = name;
    l.title = title;
    for (std::size_t i = 0; i < N; ++i) {
        Lane lane;
        lane.number = static_cast<int>(i) + 1;
        lane.name = rows[i].name;
        for (const auto& r : splitBar(rows[i].roles)) lane.roles.push_back(roleFromName(r).value());
        lane.drums = splitBar(rows[i].drums);
        lane.words = splitBar(rows[i].words);
        lane.color = rows[i].color;
        lane.description = rows[i].description;
        l.lanes.push_back(std::move(lane));
    }
    return l;
}

// ---------------- checks ----------------
bool plainText(const std::string& s, std::size_t maxBytes) {
    if (s.empty() || s.size() > maxBytes || s.front() == ' ' || s.back() == ' ') return false;
    return std::none_of(s.begin(), s.end(), [](unsigned char c) { return c < 0x20 || c == 0x7F; });
}
bool isKey(int k) { return k >= 0 && k <= 127; }

Status refuse(const Lane& lane, const std::string& field, const std::string& what) {
    return Status::fail("layout." + field, "lane " + std::to_string(lane.number) + " \"" + lane.name + "\", " + field + ": " + what);
}

Status checkKeySwitches(const Lane& lane) {
    if (lane.keySwitches.size() > 32) return refuse(lane, "key_switches", "at most 32 key switches are allowed");
    std::set<std::string> chosenBy;
    for (const auto& k : lane.keySwitches) {
        if (!isKey(k.key)) return refuse(lane, "key_switches", "keys run from 0 to 127");
        if (!plainText(k.name, kMaxLaneNameBytes)) return refuse(lane, "key_switches", "a key switch needs a name of 1 to 48 characters");
        if (k.articulation.has_value() == !k.word.empty()) return refuse(lane, "key_switches", "\"" + k.name + "\" needs either an articulation or a word");
        if (!k.word.empty() && nameWords(k.word).empty()) return refuse(lane, "key_switches", "the word of \"" + k.name + "\" has no letter or digit");
        const std::string reason = k.articulation ? "articulation " + articulationName(*k.articulation) : "word " + k.word;
        if (!chosenBy.insert(reason).second) return refuse(lane, "key_switches", "two key switches are chosen by the " + reason);
    }
    return okStatus();
}

Status checkLane(const Lane& lane) {
    if (lane.number < 1 || lane.number > kMaxLaneNumber) return refuse(lane, "number", "a whole number from 1 to 99 is needed");
    if (!plainText(lane.name, kMaxLaneNameBytes)) return refuse(lane, "name", "1 to 48 characters are needed, without control characters or outer spaces");
    if (!lane.description.empty() && !plainText(lane.description, kMaxLaneDescriptionBytes))
        return refuse(lane, "description", "at most 120 characters are allowed, without control characters or outer spaces");
    if (std::set<TrackRole>(lane.roles.begin(), lane.roles.end()).size() != lane.roles.size()) return refuse(lane, "roles", "a role is listed twice");
    const auto& groups = drumGroupNames();
    for (const auto& d : lane.drums)
        if (std::find(groups.begin(), groups.end(), d) == groups.end())
            return refuse(lane, "drums", "unknown group '" + d + "' (allowed: kick, snare, hats, cymbals, toms, percussion)");
    if (lane.words.size() > kMaxLaneWords) return refuse(lane, "words", "at most 24 phrases are allowed");
    for (const auto& w : lane.words)
        if (!plainText(w, kMaxLaneNameBytes) || nameWords(w).empty()) return refuse(lane, "words", "a phrase needs 1 to 48 characters with at least one letter or digit");
    if (!lane.color.empty()) {
        const bool ok = lane.color.size() == 7 && lane.color[0] == '#' && lane.color.find_first_not_of("0123456789ABCDEFabcdef", 1) == std::string::npos;
        if (!ok) return refuse(lane, "color", "'" + lane.color + "' is not a colour such as #1E8449");
    }
    if (lane.range && (!isKey(lane.range->first) || !isKey(lane.range->second) || lane.range->first > lane.range->second))
        return refuse(lane, "range", "two keys from 0 to 127 are needed, the lower one first");
    std::set<std::pair<int, std::string>> from;
    for (const auto& m : lane.noteMap) {
        if (!isKey(m.from) || !isKey(m.to)) return refuse(lane, "note_map", "keys run from 0 to 127");
        if (!m.word.empty() && nameWords(m.word).empty()) return refuse(lane, "note_map", "the word of key " + std::to_string(m.from) + " has no letter or digit");
        if (!from.insert({m.from, m.word}).second) return refuse(lane, "note_map", "key " + std::to_string(m.from) + " is mapped twice");
    }
    return checkKeySwitches(lane);
}

// ---------------- reading ----------------
// Reads one JSON object field by field and keeps the first problem; done() also refuses fields nobody asked for.
class Fields {
public:
    Fields(const Json& j, std::string where) : j_(j), where_(std::move(where)) {
        if (!j.isObject()) fail("must be an object");
    }
    const Json* get(const std::string& key, bool required) {
        seen_.insert(key);
        if (j_.isObject() && j_.contains(key)) return &j_[std::string_view(key)];
        if (required) fail("field '" + key + "' is missing");
        return nullptr;
    }
    std::string text(const std::string& key, bool required) {
        const Json* v = get(key, required);
        if (!v) return {};
        if (!v->isString()) fail("field '" + key + "' must be text");
        return v->asString();
    }
    int number(const std::string& key) {
        const Json* v = get(key, true);
        if (!v) return -1;
        const std::int64_t n = v->isInt() ? v->asInt() : -1;
        if (n < 0 || n > 127) {
            fail("field '" + key + "' must be a whole number from 0 to 127");
            return -1;
        }
        return static_cast<int>(n);
    }
    const JsonArray& list(const std::string& key) {
        static const JsonArray none;
        const Json* v = get(key, false);
        if (!v) return none;
        if (!v->isArray()) {
            fail("field '" + key + "' must be a list");
            return none;
        }
        return v->asArray();
    }
    std::vector<std::string> texts(const std::string& key) {
        std::vector<std::string> out;
        for (const auto& v : list(key)) {
            if (!v.isString()) fail("field '" + key + "' must be a list of texts");
            out.push_back(v.asString());
        }
        return out;
    }
    void fail(const std::string& what) {
        if (problem_.empty()) problem_ = where_ + ": " + what;
    }
    Status done() {
        if (j_.isObject())
            for (const auto& [key, value] : j_.asObject())
                if (!seen_.count(key)) fail("unknown field '" + key + "'");
        return problem_.empty() ? okStatus() : Status::fail("layout.field", problem_);
    }

private:
    const Json& j_;
    std::string where_, problem_;
    std::set<std::string> seen_;
};

std::optional<Articulation> articulationFromName(const std::string& s) {
    for (int i = 0; i < kArticulationCount; ++i)
        if (articulationName(static_cast<Articulation>(i)) == s) return static_cast<Articulation>(i);
    return std::nullopt;
}

Result<Lane> laneFromJson(const Json& j, std::size_t index) {
    const std::string where = "lanes[" + std::to_string(index) + "]";
    Fields f(j, where);
    Lane lane;
    lane.number = f.number("number");
    lane.name = f.text("name", true);
    lane.description = f.text("description", false);
    for (const auto& r : f.texts("roles")) {
        auto role = roleFromName(r);
        if (role.ok()) lane.roles.push_back(role.value());
        else f.fail("roles: " + unknownLaneRole(r));
    }
    lane.drums = f.texts("drums");
    lane.words = f.texts("words");
    lane.color = f.text("color", false);
    if (const Json* range = f.get("range", false)) {
        Fields r(*range, where + ".range");
        const int low = r.number("low"), high = r.number("high");
        lane.range = std::pair{low, high};
        if (auto st = r.done(); !st.ok()) return st.error();
    }
    for (const auto& m : f.list("note_map")) {
        Fields pair(m, where + ".note_map");
        const int from = pair.number("from"), to = pair.number("to");
        lane.noteMap.push_back({from, to, pair.text("word", false)});
        if (auto st = pair.done(); !st.ok()) return st.error();
    }
    for (const auto& s : f.list("key_switches")) {
        Fields k(s, where + ".key_switches");
        LaneKeySwitch sw;
        sw.key = k.number("key");
        sw.name = k.text("name", true);
        sw.word = k.text("word", false);
        const std::string art = k.text("articulation", false);
        if (!art.empty()) {
            sw.articulation = articulationFromName(art);
            if (!sw.articulation) k.fail("unknown articulation '" + art + "'");
        }
        if (auto st = k.done(); !st.ok()) return st.error();
        lane.keySwitches.push_back(std::move(sw));
    }
    if (auto st = f.done(); !st.ok()) return st.error();
    return lane;
}

// ---------------- writing ----------------
Json laneToJson(const Lane& lane) {
    Json e = Json::object();
    e["number"] = Json(lane.number);
    e["name"] = Json(lane.name);
    if (!lane.description.empty()) e["description"] = Json(lane.description);
    Json roles = Json::array(), drums = Json::array(), words = Json::array(), map = Json::array(), switches = Json::array();
    for (const TrackRole r : lane.roles) roles.push(Json(roleName(r)));
    for (const auto& d : lane.drums) drums.push(Json(d));
    for (const auto& w : lane.words) words.push(Json(w));
    for (const auto& k : lane.noteMap) {
        Json m = Json::object();
        m["from"] = Json(k.from);
        m["to"] = Json(k.to);
        if (!k.word.empty()) m["word"] = Json(k.word);
        map.push(std::move(m));
    }
    for (const auto& k : lane.keySwitches) {
        Json s = Json::object();
        s["key"] = Json(k.key);
        s["name"] = Json(k.name);
        if (k.articulation) s["articulation"] = Json(articulationName(*k.articulation));
        if (!k.word.empty()) s["word"] = Json(k.word);
        switches.push(std::move(s));
    }
    // An empty value is not written, so a layout has one written form.
    auto put = [&e](const std::string& key, Json list) { if (list.size() > 0) e[key] = std::move(list); };
    put("roles", std::move(roles));
    put("drums", std::move(drums));
    put("words", std::move(words));
    put("note_map", std::move(map));
    put("key_switches", std::move(switches));
    if (!lane.color.empty()) e["color"] = Json(lane.color);
    if (lane.range) {
        Json r = Json::object();
        r["low"] = Json(lane.range->first);
        r["high"] = Json(lane.range->second);
        e["range"] = std::move(r);
    }
    return e;
}

}  // namespace

const Lane* LaneLayout::find(int number) const {
    for (const auto& l : lanes)
        if (l.number == number) return &l;
    return nullptr;
}

const std::vector<std::string>& drumGroupNames() {
    static const std::vector<std::string> names = {"kick", "snare", "hats", "cymbals", "toms", "percussion"};
    return names;
}

std::string drumGroup(int key) {
    switch (key) {
        case 35: case 36: return "kick";
        case 37: case 38: case 39: case 40: return "snare";  // side stick, the two snares, clap
        case 42: case 44: case 46: return "hats";
        case 49: case 51: case 52: case 53: case 55: case 57: case 59: return "cymbals";
        case 41: case 43: case 45: case 47: case 48: case 50: return "toms";
        default: return "percussion";
    }
}

std::string unknownLaneRole(const std::string& role) {
    std::string names;
    for (int i = 0; i <= static_cast<int>(TrackRole::Other); ++i) names += (i ? ", " : "") + roleName(static_cast<TrackRole>(i));
    return "unknown role '" + role + "' (allowed: " + names + ")";
}

Status checkLayout(const LaneLayout& l) {
    const bool nameOk = !l.name.empty() && l.name.size() <= 40 && l.name.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789-") == std::string::npos;
    if (!nameOk) return Status::fail("layout.name", "the layout's name '" + l.name + "' must be 1 to 40 of a-z, 0-9 and '-'");
    if (!plainText(l.title, 80)) return Status::fail("layout.title", "the layout's title needs 1 to 80 characters");
    if (l.lanes.empty() || l.lanes.size() > kMaxLayoutLanes) return Status::fail("layout.lanes", "a layout has 1 to 64 lanes");
    std::map<std::string, const Lane*> names, groups;
    const Lane* before = nullptr;
    for (const auto& lane : l.lanes) {
        if (auto st = checkLane(lane); !st.ok()) return st;
        if (before && before->number == lane.number) return refuse(lane, "number", "lane \"" + before->name + "\" has the same number");
        if (before && before->number > lane.number) return refuse(lane, "number", "the lanes must be in number order");
        const auto [sameName, isNew] = names.emplace(lane.name, &lane);
        if (!isNew) return refuse(lane, "name", "lane " + std::to_string(sameName->second->number) + " has the same name");
        for (const auto& d : lane.drums) {
            const auto [other, free] = groups.emplace(d, &lane);
            if (!free) return refuse(lane, "drums", "group '" + d + "' already belongs to lane " + std::to_string(other->second->number));
        }
        before = &lane;
    }
    return okStatus();
}

std::vector<std::string> layoutWarnings(const LaneLayout& l) {
    std::vector<std::string> out;
    for (const auto& lane : l.lanes)
        for (const auto& k : lane.keySwitches)
            if (lane.range && k.key >= lane.range->first && k.key <= lane.range->second)
                out.push_back("lane " + std::to_string(lane.number) + " \"" + lane.name + "\": the key switch " + keyName(k.key, 4) + " \"" + k.name +
                              "\" lies inside the lane's range, so a note of the part may switch the sound");
    return out;
}

Json layoutToJson(const LaneLayout& l) {
    Json j = Json::object();
    j["schema"] = Json(kLayoutSchema);
    j["version"] = Json(kLayoutVersion);
    j["name"] = Json(l.name);
    j["title"] = Json(l.title);
    Json lanes = Json::array();
    for (const auto& lane : l.lanes) lanes.push(laneToJson(lane));
    j["lanes"] = std::move(lanes);
    return j;
}

std::string layoutText(const LaneLayout& l) { return layoutToJson(l).dump(2) + "\n"; }

Result<LaneLayout> layoutFromJson(const Json& j) {
    using R = Result<LaneLayout>;
    Fields f(j, "layout");
    LaneLayout l;
    if (f.text("schema", true) != kLayoutSchema) f.fail("field 'schema' must be \"mg.daw_layout\"");
    if (f.number("version") != kLayoutVersion) f.fail("field 'version' must be 1");
    l.name = f.text("name", true);
    l.title = f.text("title", true);
    f.get("lanes", true);
    const JsonArray& lanes = f.list("lanes");
    if (auto st = f.done(); !st.ok()) return st.error();
    if (lanes.size() > kMaxLayoutLanes) return R::fail("layout.lanes", "a layout has 1 to 64 lanes");
    for (std::size_t i = 0; i < lanes.size(); ++i) {
        auto lane = laneFromJson(lanes[i], i);
        if (!lane.ok()) return lane.error();
        l.lanes.push_back(lane.value());
    }
    std::stable_sort(l.lanes.begin(), l.lanes.end(), [](const Lane& a, const Lane& b) { return a.number < b.number; });
    if (auto st = checkLayout(l); !st.ok()) return st.error();
    return l;
}

Result<LaneLayout> parseLayout(const std::string& text) {
    using R = Result<LaneLayout>;
    if (text.size() > kMaxLayoutBytes) return R::fail("layout.json", "the layout file is larger than 1 MiB");
    auto j = Json::parseStrict(text);
    if (!j.ok()) return R::fail("layout.json", "the layout file is not valid JSON: " + j.error().message);
    return layoutFromJson(j.value());
}

std::vector<std::string> shippedLayoutNames() { return {"industrial-26", "general-14"}; }

Result<LaneLayout> shippedLayout(const std::string& name) {
    if (name == "industrial-26") return shipped(name, "Industrial, 26 lanes", kIndustrial);
    if (name == "general-14") return shipped(name, "General, 14 lanes", kGeneral);
    return Result<LaneLayout>::fail("layout.unknown", "there is no layout named '" + name + "' (shipped: industrial-26, general-14; or give a layout file)");
}

std::optional<int> parseKey(const std::string& text) {
    if (text.empty() || text.size() > 5) return std::nullopt;
    const auto allDigits = [](const std::string& s) { return !s.empty() && s.find_first_not_of("0123456789") == std::string::npos; };
    const auto inRange = [](int k) { return isKey(k) ? std::optional<int>(k) : std::nullopt; };
    if (allDigits(text)) return inRange(std::stoi(text));
    static const std::map<char, int> steps = {{'c', 0}, {'d', 2}, {'e', 4}, {'f', 5}, {'g', 7}, {'a', 9}, {'b', 11}};
    const auto step = steps.find(static_cast<char>(std::tolower(static_cast<unsigned char>(text[0]))));
    if (step == steps.end()) return std::nullopt;
    int key = step->second;
    std::size_t i = 1;
    if (i < text.size() && text[i] == '#') { ++key; ++i; }
    else if (i < text.size() && text[i] == 'b') { --key; ++i; }
    const bool below = i < text.size() && text[i] == '-';
    if (below) ++i;
    const std::string octave = text.substr(i);
    if (!allDigits(octave) || octave.size() > 2) return std::nullopt;
    return inRange(key + 12 * ((below ? -1 : 1) * std::stoi(octave) + 1));
}

std::optional<std::pair<int, int>> parseKeyRange(const std::string& text) {
    // "C-1-G4" holds two dashes, so every dash is tried as the separator.
    for (std::size_t i = text.find('-'); i != std::string::npos; i = text.find('-', i + 1)) {
        const auto low = parseKey(text.substr(0, i)), high = parseKey(text.substr(i + 1));
        if (low && high) return std::pair{*low, *high};
    }
    return std::nullopt;
}

std::vector<std::string> nameWords(const std::string& text) {
    std::vector<std::string> out(1);
    for (const char ch : text) {
        const auto c = static_cast<unsigned char>(ch);
        const bool ascii = c < 0x80;  // the bytes of other letters belong to the word as they are
        if (!ascii || std::isalnum(c) != 0) out.back() += ascii ? static_cast<char>(std::tolower(c)) : ch;
        else if (!out.back().empty()) out.emplace_back();
    }
    if (out.back().empty()) out.pop_back();
    return out;
}

bool sameWord(const std::string& a, const std::string& b) {
    const auto singular = [](const std::string& w) {
        const bool plural = w.size() > 3 && w.back() == 's' && w[w.size() - 2] != 's';  // not "bass", "brass", "glass"
        return plural ? w.substr(0, w.size() - 1) : w;
    };
    return singular(a) == singular(b);
}

bool phraseFits(const std::string& phrase, const std::string& name) {
    const auto have = nameWords(name), need = nameWords(phrase);
    return !need.empty() && std::all_of(need.begin(), need.end(), [&](const std::string& w) {
        return std::any_of(have.begin(), have.end(), [&](const std::string& h) { return sameWord(w, h); });
    });
}

std::string laneTrackName(int number, const std::string& name) { return (number < 10 ? "0" : "") + std::to_string(number) + " " + name; }

}  // namespace mg::exporter
