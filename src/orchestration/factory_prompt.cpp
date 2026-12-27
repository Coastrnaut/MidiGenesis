// MG-3654: prompt sheets and request assembly for the song factory. See include/midigenesis/orchestration/factory_prompt.h.
#include "midigenesis/orchestration/factory_prompt.h"

#include <cmath>
#include <map>
#include <set>

#include "midigenesis/core/project.h"
#include "midigenesis/mgl/chart.h"

namespace mg::factory {
namespace detail {
struct EmbeddedGuide {
    const char* id;
    const unsigned char* data;
    std::size_t size;
};
extern const EmbeddedGuide kEmbeddedGuides[];
extern const std::size_t kEmbeddedGuideCount;
}  // namespace detail


namespace {

// ---------------- built-in texts (written for the product; FR-002) ----------------

const char* kSystemText =
    "You write new songs as MG Chart text for MidiGenesis. Reply with one complete chart between the lines BEGIN CHART "
    "and END CHART and nothing else. Use only the lanes in the lane list. Every field of the brief is binding: keep its "
    "tempo, metre, scale, front lanes, pocket, hook, form, surprise and ending. Write original music: never name, quote "
    "or imitate a real artist, band, song or record. If you cannot write the song, reply DECLINE: and the reason.\n";

const char* kTemplate =
    "Write one new song from this brief.\n"
    "\n"
    "BRIEF\n<<BRIEF>>\n"
    "SCALE\n<<SCALE>>\n"
    "METRE\n<<METRE>>\n"
    "TUNING\n<<TUNING>>\n"
    "LANES (number, code, instrument)\n<<LANES>>\n"
    "FORMAT\n<<FORMAT>>\n"
    "EXAMPLE (shows the form only; do not reuse its notes)\n<<EXAMPLE>>\n"
    "Reply with the chart between BEGIN CHART and END CHART.\n";

std::string formatGuide(const std::string& dialect, int chart) {
    std::string g = "MG Chart, ";
    g += chart == 1 ? "legacy form (no CHART line)" : "CHART " + std::to_string(chart);
    g += ", " + dialect + " dialect.\n";
    g += "- One statement per line. A # starts a comment.\n";
    if (chart >= 2) g += "- The first statement is CHART " + std::to_string(chart) + ".\n";
    g += "- Header: SONG \"title\", TEMPO bpm, METRE N/D";
    g += dialect == "funk" ? ", SWING percent (50 is straight)" : "";
    g += ", KEY and the seven scale notes.\n";
    g += "- PAT name LANE opens a pattern for one lane. A G line has one character per sixteenth step, grouped by beat "
         "with spaces: a loudness letter (X O x o g h, strongest first) starts a note, a dot is a rest. After a colon comes "
         "the pitch, or a chord in square brackets, that the hits play.\n";
    g += "- An M line holds one note: @velocity, the note and its length in steps.\n";
    g += "- PAT name KIT holds the drums: one row per drum (kick, snare, ...) with the same step letters.\n";
    g += "- SECTION \"name\" bars=N opens a section. Each following line places patterns: a bar or bar range, then "
         "pattern names separated by commas.\n";
    if (chart >= 2) g += "- Inside a section, CHORDS 1-4 Em names the chord of whole bars (one chord per line).\n";
    if (chart >= 3) g += "- SWING applies to both dialects, and a ramp stops at the end of its pattern.\n";
    g += "- The chart ends with END OF SONG.\n";
    return g;
}

std::string exampleChart(const std::string& dialect, int chart) {
    std::string e;
    if (chart >= 2) e += "CHART " + std::to_string(chart) + "\n";
    if (dialect == "funk") {
        e += "SONG \"Example Groove\"\nTEMPO 98\nMETRE 4/4\nSWING 55\nKEY D E F G A B C\n"
             "PAT low BASS\nG X..x ..x. X... x.x. : D2\n"
             "PAT keys CLAV\nG .x.x .x.. .x.x .x.. : [D4 F4 A4]\n"
             "PAT drums KIT\nkick  X... ..X. X... ....\nsnare .... X... .... X...\n"
             "SECTION \"Groove\" bars=4\n";
        if (chart >= 2) e += "CHORDS 1-4 Dm7\n";
        e += "1-4 low, keys, drums\nSECTION \"Break\" bars=2\n1-2 drums\nEND OF SONG\n";
    } else {
        e += "SONG \"Example Engine\"\nTEMPO 132\nMETRE 4/4\nKEY D E F G A Bb C\n"
             "PAT chug GTL\nG X.x. X.x. X..X .x.. : D2\n"
             "PAT root BASS\nG X... X... X... X... : D1\n"
             "PAT beat KIT\nkick  X.X. ..X. X.X. ..X.\nsnare .... X... .... X...\n"
             "SECTION \"Drive\" bars=4\n";
        if (chart >= 2) e += "CHORDS 1-4 Dm\n";
        e += "1-4 chug, root, beat\nSECTION \"Drop\" bars=2\n1-2 root\nEND OF SONG\n";
    }
    return e;
}

PromptSheet makeBuiltin(const std::string& dialect, int chart) {
    PromptSheet s;
    s.id = dialect + (chart == 1 ? "-legacy" : "-chart" + std::to_string(chart));
    s.version = 1;
    s.dialect = dialect;
    s.chartVersion = chart;
    s.placement = "system";
    s.system = kSystemText;
    s.templ = kTemplate;
    s.format = formatGuide(dialect, chart);
    s.example = exampleChart(dialect, chart);
    return s;
}

// ---------------- helpers ----------------

std::vector<std::string> split(std::string_view s, char sep) {
    std::vector<std::string> out;
    std::size_t at = 0;
    while (true) {
        const auto k = s.find(sep, at);
        out.emplace_back(s.substr(at, k == std::string_view::npos ? std::string_view::npos : k - at));
        if (k == std::string_view::npos) break;
        at = k + 1;
    }
    return out;
}

Status bad(const std::string& code, const std::string& why) { return Status::fail(code, why); }

// Slot tokens in a template, in order of appearance; an unterminated "<<" is an unknown slot "".
std::vector<std::string> slotsIn(std::string_view t) {
    std::vector<std::string> out;
    for (std::size_t at = t.find("<<"); at != std::string_view::npos; at = t.find("<<", at + 2)) {
        const auto end = t.find(">>", at + 2);
        out.emplace_back(end == std::string_view::npos ? std::string_view{} : t.substr(at + 2, end - at - 2));
        if (end == std::string_view::npos) break;
    }
    return out;
}

std::string dialectOfProfile(std::string_view profile) {
    if (profile.rfind("funk@", 0) == 0) return "funk";
    if (profile.rfind("industrial_metal@", 0) == 0) return "industrial";
    return {};
}

// One bar of a count line: beat numbers at the group starts, dots elsewhere, groups split by spaces.
std::string countLine(const std::vector<int>& groups) {
    std::string out;
    int beat = 1;
    for (std::size_t g = 0; g < groups.size(); ++g) {
        if (g) out += ' ';
        out += std::to_string(beat % 10);
        out += std::string(static_cast<std::size_t>(groups[g] - 1), '.');
        ++beat;
    }
    return out;
}

std::string hex(const std::string& text) { return sha256Hex(text); }

}  // namespace

// ---------------- sheets ----------------

const std::vector<std::string>& sheetSlots() {
    static const std::vector<std::string> s = {"BRIEF", "FORMAT", "EXAMPLE", "LANES", "SCALE", "METRE", "TUNING"};
    return s;
}

const std::vector<PromptSheet>& builtinSheets() {
    static const std::vector<PromptSheet> s = {makeBuiltin("funk", 1),       makeBuiltin("funk", 2),
                                               makeBuiltin("funk", 3),       makeBuiltin("industrial", 1),
                                               makeBuiltin("industrial", 2), makeBuiltin("industrial", 3)};
    return s;
}

const std::vector<LegacyGuide>& legacyGuides() {
    static const std::vector<LegacyGuide> g = [] {
        std::vector<LegacyGuide> out;
        for (std::size_t i = 0; i < detail::kEmbeddedGuideCount; ++i) {
            const auto& e = detail::kEmbeddedGuides[i];
            if (std::string_view(e.id).rfind("factory.guide.", 0) != 0) continue;  // harness rows share the table
            LegacyGuide x;
            x.id = e.id;
            std::string text(reinterpret_cast<const char*>(e.data), e.size);
            for (char c : text)
                if (c != '\r') x.text += c;  // a CRLF checkout embeds CR; the fingerprint is over the LF bytes
            const std::string tag = x.id.substr(std::string_view("factory.guide.").size());
            x.dialect = tag.rfind("funk", 0) == 0 ? "funk" : "industrial";
            x.sha256 = hex(x.text);
            out.push_back(std::move(x));
        }
        return out;
    }();
    return g;
}

const std::vector<PromptSheet>& legacyGuideSheets() {
    static const std::vector<PromptSheet> s = [] {
        std::vector<PromptSheet> out;
        for (const auto& g : legacyGuides()) {
            PromptSheet sheet = makeBuiltin(g.dialect, 1);
            const std::string tag = g.id.substr(std::string_view("factory.guide.").size());
            sheet.id = g.dialect + "-guide" + tag.substr(g.dialect.size());
            sheet.format = g.text;
            out.push_back(std::move(sheet));
        }
        return out;
    }();
    return s;
}

std::string embeddedText(std::string_view manifestId) {
    for (std::size_t i = 0; i < detail::kEmbeddedGuideCount; ++i) {
        const auto& e = detail::kEmbeddedGuides[i];
        if (manifestId != e.id) continue;
        std::string text;
        for (std::size_t k = 0; k < e.size; ++k)
            if (e.data[k] != '\r') text += static_cast<char>(e.data[k]);  // a CRLF checkout embeds CR
        return text;
    }
    return {};
}

namespace {
std::string withoutFinalLf(std::string s) {
    if (!s.empty() && s.back() == '\n') s.pop_back();
    return s;
}
PromptSheet makeHarness(const std::string& dialect, const std::string& guideTag, const char* templateRow) {
    PromptSheet s = makeBuiltin(dialect, 1);
    s.id = dialect + "-harness" + guideTag.substr(dialect.size());  // funk-harness-used-001-200, industrial-harness-1212
    s.system = withoutFinalLf(embeddedText("factory.harness." + dialect + "-system"));
    s.templ = embeddedText(templateRow);
    s.format = withoutFinalLf(embeddedText("factory.guide." + guideTag));
    s.example = embeddedText("factory.harness." + dialect + "-example");
    return s;
}
}  // namespace

const std::vector<PromptSheet>& harnessSheets() {
    static const std::vector<PromptSheet> s = [] {
        std::vector<PromptSheet> out;
        // Only when every row is embedded (a build without the guides lists none).
        for (const char* id : {"factory.harness.funk-system", "factory.harness.funk-prompt", "factory.harness.funk-example",
                               "factory.guide.funk-used-001-200", "factory.harness.industrial-system",
                               "factory.harness.industrial-prompt-pool", "factory.harness.industrial-example", "factory.guide.industrial-1212"})
            if (embeddedText(id).empty()) return out;
        out.push_back(makeHarness("funk", "funk-used-001-200", "factory.harness.funk-prompt"));
        out.push_back(makeHarness("industrial", "industrial-1212", "factory.harness.industrial-prompt-pool"));
        return out;
    }();
    return s;
}

bool isHarnessSheet(const PromptSheet& s) {
    for (const auto& h : harnessSheets())
        if (sheetHash(h) == sheetHash(s)) return true;
    return false;
}

Result<std::vector<PromptSheet>> sheetSet(std::string_view name) {
    using R = Result<std::vector<PromptSheet>>;
    if (name == "fresh") return builtinSheets();
    if (name == "legacy") return legacyGuideSheets();
    if (name == "harness") return harnessSheets();
    if (name == "all") {
        auto all = builtinSheets();
        all.insert(all.end(), legacyGuideSheets().begin(), legacyGuideSheets().end());
        return all;
    }
    return R::fail("factory.sheet_set", "'" + std::string(name) + "' is not a sheet set (fresh, legacy, harness or all)");
}

Result<PromptSheet> findSheet(std::string_view name) {
    for (const auto& s : builtinSheets())
        if (s.name() == name) return s;
    for (const auto& s : legacyGuideSheets())
        if (s.name() == name) return s;
    for (const auto& s : harnessSheets())
        if (s.name() == name) return s;
    return Result<PromptSheet>::fail("factory.sheet_schema", "'" + std::string(name) + "' is not a built-in sheet (see factory sheets)");
}

Json sheetToJson(const PromptSheet& s, bool withHash) {
    Json j = Json::object();
    j["schema"] = kSheetSchema;
    j["id"] = s.id;
    j["version"] = s.version;
    j["dialect"] = s.dialect;
    j["chart_version"] = s.chartVersion;
    j["placement"] = s.placement;
    j["system"] = s.system;
    j["template"] = s.templ;
    j["format"] = s.format;
    j["example"] = s.example;
    if (!s.variants.empty() || !s.assign.rule.empty()) {  // MG-3667: absent otherwise, so old sheets keep their bytes
        Json vs = Json::array();
        for (const auto& v : s.variants) {
            Json x = Json::object();
            x["id"] = v.id;
            x["text"] = v.text;
            vs.push(x);
        }
        j["variants"] = vs;
        Json a = Json::object();
        a["rule"] = s.assign.rule;
        if (s.assign.rule == "mod") {
            a["divisor"] = s.assign.divisor;
            Json m = Json::array();
            for (const auto& e : s.assign.map) m.push(e);
            a["map"] = m;
        } else {
            a["none_weight"] = s.assign.noneWeight;
        }
        j["assign"] = a;
    }
    if (withHash) j["sha256"] = sheetHash(s);
    return j;
}

std::string sheetHash(const PromptSheet& s) { return hex(sheetToJson(s, false).dump()); }

Status validateVariants(const PromptSheet& s, int twistSlots);

Status validateSheet(const PromptSheet& s) {
    if (s.id.empty() || s.id.size() > 64) return bad("factory.sheet_schema", "id must be 1-64 characters");
    for (char c : s.id)
        if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-'))
            return bad("factory.sheet_schema", "id '" + s.id + "' may hold only a-z, 0-9 and -");
    if (s.version < 1) return bad("factory.sheet_schema", "version must be 1 or more");
    if (s.dialect != "funk" && s.dialect != "industrial")
        return bad("factory.sheet_dialect", "dialect '" + s.dialect + "' is not funk or industrial");
    if (s.chartVersion < 1 || s.chartVersion > 3)
        return bad("factory.sheet_dialect", "chart version " + std::to_string(s.chartVersion) + " is not 1, 2 or 3");
    if (s.placement != "system" && s.placement != "user")
        return bad("factory.sheet_schema", "placement '" + s.placement + "' is not system or user");
    for (const auto* t : {&s.system, &s.templ, &s.format, &s.example})
        if (t->find('\r') != std::string::npos) return bad("factory.sheet_schema", "a sheet text holds a carriage return; use LF line endings");
    if (s.system.size() > kMaxSystemBytes)
        return bad("factory.sheet_too_long", "the system text is " + std::to_string(s.system.size()) + " bytes, over " +
                                                 std::to_string(kMaxSystemBytes) + "; it is never truncated");
    bool brief = false;
    int twists = 0;
    for (const auto& slot : slotsIn(s.templ)) {
        bool known = slot == "TWIST";
        for (const auto& k : sheetSlots()) known = known || k == slot;
        if (!known) return bad("factory.sheet_slot", "the template has an unknown slot <<" + slot + ">>");
        brief = brief || slot == "BRIEF";
        twists += slot == "TWIST" ? 1 : 0;
    }
    if (!brief) return bad("factory.sheet_slot", "the template has no <<BRIEF>> slot");
    return validateVariants(s, twists);
}

// MG-3667 FR-001..003: the variant table, the rule and the <<TWIST>> slot.
Status validateVariants(const PromptSheet& s, int twistSlots) {
    const char* code = "factory.sheet_variant";
    if (s.variants.empty()) {
        if (!s.assign.rule.empty()) return bad(code, "assign is given but the sheet has no variants");
        if (twistSlots > 0) return bad(code, "the template has a <<TWIST>> slot but the sheet has no variants");
        if (s.system.find("<<TWIST>>") != std::string::npos) return bad(code, "<<TWIST>> may not appear in the system text");
        return okStatus();
    }
    if (twistSlots != 1) return bad(code, "a sheet with variants needs exactly one <<TWIST>> slot in its template (found " + std::to_string(twistSlots) + ")");
    if (s.system.find("<<") != std::string::npos) return bad(code, "<<TWIST>> may not appear in the system text");
    if (s.variants.size() > 64) return bad(code, "at most 64 variants");
    std::set<std::string> ids;
    for (const auto& v : s.variants) {
        if (v.id.empty() || v.id.size() > 32) return bad(code, "variant id '" + v.id + "' must be 1-32 characters");
        for (char c : v.id)
            if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-'))
                return bad(code, "variant id '" + v.id + "' may hold only a-z, 0-9 and -");
        if (v.id == "none") return bad(code, "variant id 'none' is reserved");
        if (!ids.insert(v.id).second) return bad(code, "variant id '" + v.id + "' is used twice");
        if (v.text.empty() || v.text.size() > kMaxVariantBytes)
            return bad(code, "variant '" + v.id + "' text must be 1-" + std::to_string(kMaxVariantBytes) + " bytes");
        if (v.text.find('\r') != std::string::npos) return bad(code, "variant '" + v.id + "' holds a carriage return; use LF line endings");
        if (v.text.find("<<") != std::string::npos || v.text.find(">>") != std::string::npos)
            return bad("factory.sheet_slot", "variant '" + v.id + "' text holds a slot marker");
    }
    if (s.assign.rule == "mod") {
        if (s.assign.divisor < 1 || s.assign.divisor > 64) return bad(code, "assign.divisor must be 1-64");
        if (static_cast<int>(s.assign.map.size()) != s.assign.divisor)
            return bad(code, "assign.map has " + std::to_string(s.assign.map.size()) + " entries; the divisor is " + std::to_string(s.assign.divisor));
        for (const auto& e : s.assign.map)
            if (e != "none" && !ids.count(e)) return bad(code, "assign.map names unknown variant '" + e + "'");
    } else if (s.assign.rule == "seeded") {
        if (s.assign.noneWeight < 0 || s.assign.noneWeight > 64) return bad(code, "assign.none_weight must be 0-64");
    } else {
        return bad(code, "assign.rule must be mod or seeded");
    }
    return okStatus();
}

Result<PromptSheet> sheetFromJson(const Json& j) {
    using R = Result<PromptSheet>;
    if (!j.isObject() || j["schema"].asString() != kSheetSchema) return R::fail("factory.sheet_schema", "schema is not mg.factory.sheet/1");
    for (const char* k : {"id", "dialect", "placement", "system", "template", "format", "example"})
        if (!j[k].isString()) return R::fail("factory.sheet_schema", std::string(k) + " is absent or not a string");
    for (const char* k : {"version", "chart_version"})
        if (!j[k].isInt()) return R::fail("factory.sheet_schema", std::string(k) + " is absent or not a whole number");
    PromptSheet s;
    s.id = j["id"].asString();
    s.version = static_cast<int>(j["version"].asInt());
    s.dialect = j["dialect"].asString();
    s.chartVersion = static_cast<int>(j["chart_version"].asInt());
    s.placement = j["placement"].asString();
    s.system = j["system"].asString();
    s.templ = j["template"].asString();
    s.format = j["format"].asString();
    s.example = j["example"].asString();
    if (j.contains("variants")) {  // MG-3667
        if (!j["variants"].isArray()) return R::fail("factory.sheet_variant", "variants must be a list");
        for (const auto& v : j["variants"].asArray()) {
            if (!v["id"].isString() || !v["text"].isString()) return R::fail("factory.sheet_variant", "each variant needs id and text strings");
            s.variants.push_back({v["id"].asString(), v["text"].asString()});
        }
    }
    if (j.contains("assign")) {
        const Json& a = j["assign"];
        if (!a.isObject() || !a["rule"].isString()) return R::fail("factory.sheet_variant", "assign needs a rule");
        s.assign.rule = a["rule"].asString();
        if (s.assign.rule.empty()) return R::fail("factory.sheet_variant", "assign.rule must be mod or seeded");
        if (s.assign.rule == "mod") {
            if (!a["divisor"].isInt() || !a["map"].isArray()) return R::fail("factory.sheet_variant", "a mod rule needs divisor and map");
            s.assign.divisor = static_cast<int>(a["divisor"].asInt());
            for (const auto& e : a["map"].asArray()) {
                if (!e.isString()) return R::fail("factory.sheet_variant", "assign.map entries must be strings");
                s.assign.map.push_back(e.asString());
            }
        } else if (a.contains("none_weight")) {
            if (!a["none_weight"].isInt()) return R::fail("factory.sheet_variant", "assign.none_weight must be a whole number");
            s.assign.noneWeight = static_cast<int>(a["none_weight"].asInt());
        }
    }
    if (auto st = validateSheet(s); !st) return st.error();
    if (j.contains("sha256") && j["sha256"].asString() != sheetHash(s))
        return R::fail("factory.sheet_schema", "the stored sha256 does not match the sheet");
    return s;
}

// ---------------- generated parts ----------------

std::string briefBlock(const FactoryBrief& b) {
    std::string t = "Every field below is binding.\n";
    t += "Title: " + b.title + "\n";
    t += "Tempo: " + std::to_string(b.tempo) + " bpm (felt)";
    if (b.tempoText == 2)  // MG-4204: the number for the TEMPO line, in every request and not only beside a <<METRE>> slot
        t += ". Write TEMPO " + std::to_string(writtenTempo(b.tempo)) + " (each beat is a dotted quarter: the felt " +
             std::to_string(b.tempo) + " times 1.5)";
    t += "\n";
    t += "Metre: " + b.metre + "\n";
    t += "Swing: " + std::to_string(b.swing) + (b.swing == 50 ? " (straight)\n" : "\n");
    t += "Scale: " + b.tonic + " " + b.mode + "\n";
    t += "Groove family: " + b.family + "\n";
    t += "Front lanes:";
    for (std::size_t i = 0; i < b.frontLanes.size(); ++i) t += (i ? ", " : " ") + b.frontLanes[i];
    t += "\nPocket (kick and bass): " + b.riffGrid + "\n";
    if (!b.hook.text.empty()) {
        t += "Hook: " + b.hook.text + "\n";
    } else {
        t += "Hook: " + b.hook.lane;
        for (const auto& n : b.hook.notes) t += " " + n.note + "/" + std::to_string(n.steps);
        t += ", top note " + b.hook.top + " (lengths in sixteenth steps)\n";
    }
    if (!b.form.text.empty()) {
        t += "Form: " + b.form.text + "\n";
    } else {
        t += "Form: " + b.form.density + " density:";
        for (std::size_t i = 0; i < b.form.sections.size(); ++i)
            t += (i ? ", " : " ") + b.form.sections[i].name + " " + std::to_string(b.form.sections[i].bars) + " bars";
        t += "\n";
    }
    t += "Surprise: " + b.surprise + "\n";
    t += "Ending: " + b.ending + "\n";
    return t;
}

std::optional<AskedTempo> askedTempoOf(std::string_view request) {
    static constexpr std::string_view kTempo = "Tempo: ", kFelt = " bpm (felt)", kMetre = "Metre: ";
    std::optional<AskedTempo> found;
    int felt = 0;  // of the line before, when that was a tempo line
    for (std::size_t at = 0; at < request.size();) {
        const auto end = std::min(request.find('\n', at), request.size());
        std::string_view line = request.substr(at, end - at);
        at = end + 1;
        if (!line.empty() && line.back() == '\r') line.remove_suffix(1);
        if (felt > 0 && line.substr(0, kMetre.size()) == kMetre) {
            const std::string metre(line.substr(kMetre.size()));
            if (found && (found->felt != felt || found->metre != metre)) return std::nullopt;
            found = AskedTempo{felt, metre, {}};
        }
        felt = 0;
        if (line.substr(0, kTempo.size()) != kTempo) continue;
        line.remove_prefix(kTempo.size());
        const auto digits = std::min(line.find_first_not_of("0123456789"), line.size());
        const std::string_view rest = line.substr(digits);
        if (digits == 0 || digits > 3 || rest.substr(0, kFelt.size()) != kFelt) continue;
        if (rest.size() > kFelt.size() && rest[kFelt.size()] != '.') continue;
        for (const char c : line.substr(0, digits)) felt = felt * 10 + (c - '0');
    }
    if (found) found->requestSha256 = sha256Hex(std::string(request));
    return found;
}

std::string laneText(std::string_view dialect) {
    const auto& info = chart::dialectInfo(dialect == "funk" ? chart::Dialect::Funk : chart::Dialect::Industrial);
    std::string t;
    for (const auto& l : info.lanes) {
        const auto sp = l.trackName.find(' ');
        const std::string num = sp == std::string::npos ? std::string{} : l.trackName.substr(0, sp);
        const std::string name = sp == std::string::npos ? l.trackName : l.trackName.substr(sp + 1);
        t += num + " " + l.code + " " + name + "\n";
    }
    return t;
}

std::string scaleText(const FactoryBrief& b) {
    const auto notes = spelledScaleOf(b.tonic, b.mode);
    std::string t = b.tonic + " " + b.mode + ":";
    for (const auto& n : notes) t += " " + n;
    if (notes.empty()) t += " (the notes cannot be spelled with single sharps or flats)";
    t += "\nKEY line: KEY";
    for (const auto& n : notes) t += " " + n;
    return t + "\n";
}

std::string metreText(const FactoryBrief& b) {
    std::string t;
    std::vector<int> groups;
    int total = 0;
    const auto parts = split(b.metre, '+');
    for (const auto& p : parts) {
        const int steps = stepsPerBar(p);
        const auto nd = split(p, '/');
        int num = 0, den = 0;
        if (nd.size() == 2) {
            try {
                num = std::stoi(nd[0]);
                den = std::stoi(nd[1]);
            } catch (...) {
                num = den = 0;
            }
        }
        if (steps <= 0 || num <= 0 || den <= 0) return "Metre " + b.metre + ": cannot be counted\n";
        total += steps;
        if (parts.size() > 1) t += "Part " + p + ": " + std::to_string(steps) + " steps.\n";
        if (isCompoundMetre(p)) {
            for (int k = 0; k < num / 3; ++k) groups.push_back(6);
        } else if (p == "5/4") {
            groups.insert(groups.end(), {12, 8});
        } else if (p == "7/8") {
            groups.insert(groups.end(), {4, 4, 6});
        } else if (den == 4) {
            for (int k = 0; k < num; ++k) groups.push_back(4);
        } else {
            for (int k = 0; k < steps / 2; ++k) groups.push_back(2);
            if (steps % 2) groups.push_back(1);
        }
    }
    t = "Metre " + b.metre + ": " + std::to_string(total) + " sixteenth steps per bar.\n" + t;
    t += "Beats start at steps";
    int at = 1;
    for (std::size_t g = 0; g < groups.size(); ++g) {
        t += (g ? ", " : " ") + std::to_string(at);
        at += groups[g];
    }
    t += ".\n";
    if (isCompoundMetre(b.metre))
        t += "Compound metre: each beat is a dotted quarter of 6 steps. Write TEMPO " +
             std::to_string(writtenTempo(b.tempo)) + " (the felt " + std::to_string(b.tempo) +
             " bpm times 1.5).\n";
    else if (b.metre == "5/4")
        t += "Grouping: 3+2 beats.\n";
    else if (b.metre == "7/8")
        t += "Grouping: 2+2+3 eighths.\n";
    else
        t += "Write TEMPO " + std::to_string(b.tempo) + ".\n";
    t += "One bar counted: " + countLine(groups) + "\n";
    return t;
}

std::string tuningText(const FactoryBrief& b, std::string_view dialect) {
    if (dialect != "industrial") return "Standard tuning; the lowest guitar string is E2.\n";
    const auto pitch = notePitchOf(b.tonic + "4");
    if (!pitch) return "Standard tuning; the lowest guitar string is E2.\n";
    const int pc = *pitch % 12;
    int low = pc + 12 * ((40 - pc) / 12);  // the highest pitch of the tonic at or below E2 (40)
    if (low > 40) low -= 12;
    // The octave belongs to the letter: Cb sits one octave up, B# one octave down.
    int octave = low / 12 - 1;
    if (b.tonic == "Cb") ++octave;
    if (b.tonic == "B#") --octave;
    return "Drop tuning: the lowest guitar string is " + b.tonic + std::to_string(octave) + " (the tonic at or below E2).\n";
}

// ---------------- assembly ----------------

Result<std::string> chooseVariant(const PromptSheet& sheet, const FactoryBrief& brief) {
    using R = Result<std::string>;
    if (sheet.variants.empty()) return std::string{};
    if (sheet.assign.rule == "mod") {
        if (brief.number < 1)
            return R::fail("factory.sheet_variant", "sheet " + sheet.name() + " assigns twists by brief number; give a pool brief (--number N), not a single brief");
        return sheet.assign.map[static_cast<std::size_t>(brief.number % sheet.assign.divisor)];
    }
    // seeded: splitmix64 (the MG-3653 generator) from the brief seed and the sheet hash.
    std::uint64_t z = brief.seed ^ std::stoull(sheetHash(sheet).substr(0, 16), nullptr, 16);
    z += 0x9E3779B97F4A7C15ull;
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    z ^= z >> 31;
    const auto n = static_cast<std::uint64_t>(sheet.variants.size() + static_cast<std::size_t>(sheet.assign.noneWeight));
    const auto k = static_cast<std::size_t>(z % n);
    return k < sheet.variants.size() ? sheet.variants[k].id : std::string("none");
}

namespace {
Result<AssembledPrompt> assembleWith(const PromptSheet& sheet, const FactoryBrief& brief, const ContinuityBrief* x1);
}  // namespace

Result<AssembledPrompt> assemblePrompt(const PromptSheet& sheet, const FactoryBrief& brief) {
    return assembleWith(sheet, brief, nullptr);
}

Result<AssembledPrompt> assembleContinuity(const PromptSheet& sheet, const FactoryBrief& brief, const ContinuityBrief& x1) {
    using R = Result<AssembledPrompt>;
    if (!isHarnessSheet(sheet))
        return R::fail("factory.continuity_brief", "X1 re-assembles only with a harness sheet (factory sheets --set harness)");
    const std::string& want = x1.recordedSha256;
    if (want.size() != 64 || want.find_first_not_of("0123456789abcdef") != std::string::npos)
        return R::fail("factory.continuity_brief", "the recorded brief sha256 must be 64 lower-case hex digits");
    if (x1.twist < 0 || x1.twist > 3) return R::fail("factory.continuity_brief", "the twist type must be 0, 1, 2 or 3");
    if (x1.twist > 0 && (sheet.dialect != "industrial" || embeddedText("factory.harness.industrial-twist-" + std::to_string(x1.twist)).empty()))
        return R::fail("factory.continuity_brief", "only the industrial harness sheet has twist blocks");
    if (hex(x1.text) != want)
        return R::fail("factory.continuity_brief", std::string("the ") + (x1.sent ? "sent" : "regenerated") + " brief hashes to " +
                                                       hex(x1.text) + ", not the recorded " + want + "; X1 takes the brief as it was sent");
    return assembleWith(sheet, brief, &x1);
}

namespace {
Result<AssembledPrompt> assembleWith(const PromptSheet& sheet, const FactoryBrief& brief, const ContinuityBrief* x1) {
    using R = Result<AssembledPrompt>;
    if (auto st = validateSheet(sheet); !st) return st.error();
    const std::string want = dialectOfProfile(brief.profile);
    if (want != sheet.dialect)
        return R::fail("factory.sheet_profile", "the brief's profile " + brief.profile + " does not match the sheet's " +
                                                    sheet.dialect + " dialect");
    std::map<std::string, std::string> parts;
    parts["BRIEF"] = x1 ? x1->text : briefBlock(brief);
    parts["LANES"] = laneText(sheet.dialect);
    parts["SCALE"] = scaleText(brief);
    parts["METRE"] = metreText(brief);
    parts["TUNING"] = tuningText(brief, sheet.dialect);
    parts["FORMAT"] = sheet.format;
    parts["EXAMPLE"] = sheet.example;
    auto variant = chooseVariant(sheet, brief);
    if (!variant) return variant.error();
    if (!sheet.variants.empty()) {
        parts["TWIST"] = "";
        for (const auto& v : sheet.variants)
            if (v.id == variant.value()) parts["TWIST"] = v.text;
    }

    std::string user;
    const std::string& t = sheet.templ;
    std::size_t at = 0;
    while (true) {
        const auto open = t.find("<<", at);
        if (open == std::string::npos) {
            user += t.substr(at);
            break;
        }
        const auto close = t.find(">>", open + 2);
        user += t.substr(at, open - at);
        user += parts.at(t.substr(open + 2, close - open - 2));
        at = close + 2;
    }
    AssembledPrompt out;
    if (sheet.placement == "user") {
        user = sheet.system + "\n" + user;
    } else {
        out.system = sheet.system;
    }
    if (user.empty() || user.size() > kMaxUserBytes)
        return R::fail("factory.sheet_too_long", "the assembled user text is " + std::to_string(user.size()) +
                                                     " bytes; it must be 1-" + std::to_string(kMaxUserBytes));
    // Amendment 005: the twist block, X1 only; a harness sheet sends no twist outside X1.
    std::string twistBlock;
    if (x1 && x1->twist > 0) {
        twistBlock = embeddedText("factory.harness.industrial-twist-" + std::to_string(x1->twist));
        const std::string anchor = "HOW TO WORK";
        const auto howAt = user.find(anchor);
        if (howAt == std::string::npos || user.find(anchor, howAt + 1) != std::string::npos || user.find(kHarnessTwistMarker) != std::string::npos)
            return R::fail("factory.continuity_brief", "the twist goes before the one HOW TO WORK line, and the text must hold exactly one and no twist yet");
        user.insert(howAt, twistBlock);
    } else if (isHarnessSheet(sheet) && user.find(kHarnessTwistMarker) != std::string::npos) {
        return R::fail("factory.harness_twist", "a harness sheet sends no twist block outside X1 (the continuity re-assembly)");
    }
    if (user.size() > kMaxUserBytes)
        return R::fail("factory.sheet_too_long", "the assembled user text is " + std::to_string(user.size()) + " bytes, over " +
                                                     std::to_string(kMaxUserBytes));
    out.user = user;

    Json m = Json::object();
    m["schema"] = kPromptSchema;
    Json s = Json::object();
    s["id"] = sheet.id;
    s["version"] = sheet.version;
    s["dialect"] = sheet.dialect;
    s["chart_version"] = sheet.chartVersion;
    s["placement"] = sheet.placement;
    s["sha256"] = sheetHash(sheet);
    m["sheet"] = s;
    Json sp = Json::object();
    sp["system"] = hex(sheet.system);
    sp["template"] = hex(sheet.templ);
    sp["format"] = hex(sheet.format);
    sp["example"] = hex(sheet.example);
    m["sheet_parts"] = sp;
    Json g = Json::object();
    g["brief"] = hex(parts["BRIEF"]);
    g["lanes"] = hex(parts["LANES"]);
    g["scale"] = hex(parts["SCALE"]);
    g["metre"] = hex(parts["METRE"]);
    g["tuning"] = hex(parts["TUNING"]);
    m["generated"] = g;
    m["brief_sha256"] = brief.sha256.empty() ? briefHash(brief) : brief.sha256;
    if (x1) {
        Json c = Json::object();
        c["mode"] = "x1";
        c["brief_source"] = x1->sent ? "sent" : "regenerated";
        c["brief_sha256"] = x1->recordedSha256;
        c["twist"] = x1->twist;
        c["twist_sha256"] = twistBlock.empty() ? Json() : Json(hex(twistBlock));
        m["continuity"] = c;
    }
    if (!sheet.variants.empty()) {
        Json v = Json::object();
        v["id"] = variant.value();
        v["sha256"] = hex(parts["TWIST"]);
        v["rule"] = sheet.assign.rule == "mod" ? "mod " + std::to_string(sheet.assign.divisor) : std::string("seeded");
        m["variant"] = v;
    }
    Json sy = Json::object();
    sy["sha256"] = hex(out.system);
    sy["bytes"] = static_cast<std::int64_t>(out.system.size());
    m["system"] = sy;
    Json us = Json::object();
    us["sha256"] = hex(out.user);
    us["bytes"] = static_cast<std::int64_t>(out.user.size());
    m["user"] = us;
    m["sha256"] = hex(m.dump());
    out.manifest = m;
    return out;
}
}  // namespace

}  // namespace mg::factory
