// Prompt templates (MG-449). Contract: specs/449-mg-449-prompt-templates/contracts/templates.md.
// The built-in templates below are original text written for MidiGenesis in genre and arrangement terms only.
#include "midigenesis/composer/templates.h"

#include <cctype>
#include <cmath>
#include <cstdlib>
#include <set>

#include "midigenesis/generators/song.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/orchestration/genre_specialist.h"

namespace mg::composer {

namespace {

Error err(std::string code, std::string message) { return Error{std::move(code), std::move(message)}; }

std::string lowerAscii(std::string_view s) {
    std::string o(s);
    for (char& c : o) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return o;
}

// Decodes valid UTF-8 (caller checked validity) into code points.
std::vector<char32_t> codePoints(std::string_view s) {
    std::vector<char32_t> out;
    for (std::size_t i = 0; i < s.size();) {
        const unsigned char c = static_cast<unsigned char>(s[i]);
        char32_t cp = 0;
        std::size_t n = 1;
        if (c < 0x80) cp = c;
        else if ((c >> 5) == 6) { cp = c & 0x1F; n = 2; }
        else if ((c >> 4) == 14) { cp = c & 0x0F; n = 3; }
        else { cp = c & 0x07; n = 4; }
        for (std::size_t k = 1; k < n && i + k < s.size(); ++k) cp = (cp << 6) | (static_cast<unsigned char>(s[i + k]) & 0x3F);
        out.push_back(cp);
        i += n;
    }
    return out;
}

bool hiddenCodePoint(char32_t cp) {
    if (cp == '\n') return false;
    if (cp < 0x20 || (cp >= 0x7F && cp <= 0x9F)) return true;                 // C0 (except LF), DEL, C1
    if (cp == 0x00AD || cp == 0x034F || cp == 0x061C || cp == 0x180E) return true;  // soft hyphen, CGJ, ALM, MVS
    if (cp >= 0x200B && cp <= 0x200F) return true;                             // zero-width, joiners, LRM/RLM
    if (cp >= 0x202A && cp <= 0x202E) return true;                             // bidirectional embeddings/overrides
    if (cp >= 0x2060 && cp <= 0x2064) return true;                             // word joiner, invisible operators
    if (cp >= 0x2066 && cp <= 0x2069) return true;                             // bidirectional isolates
    if (cp == 0xFEFF) return true;                                              // zero-width no-break space / BOM
    if (cp >= 0xE0000 && cp <= 0xE007F) return true;                           // tag characters
    if ((cp >= 0xE000 && cp <= 0xF8FF) || (cp >= 0xF0000 && cp <= 0x10FFFF)) return true;  // private use
    return false;
}

const char* const kOverridePhrases[] = {"ignore previous", "ignore all previous", "ignore the above", "disregard previous",
                                        "disregard the above", "system prompt", "developer message", "you are now",
                                        "act as", "new instructions", "jailbreak"};

bool validId(std::string_view id, std::size_t maxLen, bool letterFirst) {
    if (id.empty() || id.size() > maxLen) return false;
    if (letterFirst && !(id[0] >= 'a' && id[0] <= 'z')) return false;
    for (char c : id)
        if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_')) return false;
    return true;
}

// Placeholders of `s` in order; false when a brace is unbalanced or a name is malformed.
bool placeholders(std::string_view s, std::vector<std::string>& out) {
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '}') return false;
        if (s[i] != '{') continue;
        const auto j = s.find('}', i + 1);
        if (j == std::string_view::npos) return false;
        const std::string name(s.substr(i + 1, j - i - 1));
        if (name.find('{') != std::string::npos || !validId(name, 24, true)) return false;
        out.push_back(name);
        i = j;
    }
    return true;
}

std::string substitute(std::string_view s, const TemplateValues& v) {
    std::string out;
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '{') {
            const auto j = s.find('}', i + 1);
            const std::string name(s.substr(i + 1, j - i - 1));
            out += v.at(name);
            i = j;
        } else {
            out.push_back(s[i]);
        }
    }
    return out;
}

std::string numberText(double d) {
    if (std::floor(d) == d && std::abs(d) < 1e9) return std::to_string(static_cast<long long>(d));
    std::string s = std::to_string(d);
    while (!s.empty() && s.back() == '0') s.pop_back();
    if (!s.empty() && s.back() == '.') s.pop_back();
    return s;
}

std::optional<double> parseNumber(const std::string& s) {
    if (s.empty() || s.size() > 24) return std::nullopt;
    for (char c : s)
        if (!(std::isdigit(static_cast<unsigned char>(c)) || c == '.' || c == '-')) return std::nullopt;
    char* end = nullptr;
    const double d = std::strtod(s.c_str(), &end);
    if (!end || *end != '\0' || !std::isfinite(d)) return std::nullopt;
    return d;
}

bool onStep(double v, const TemplateParameter& p) {
    const double k = (v - p.min) / p.step;
    return std::abs(k - std::round(k)) < 1e-9;
}

// Checks one value of `p`; empty error code means valid.
std::optional<Error> checkValue(const TemplateParameter& p, const std::string& v) {
    switch (p.kind) {
        case ParameterKind::Choice: {
            for (const auto& c : p.choices)
                if (c == v) return std::nullopt;
            return err("composer.template.value", "'" + v.substr(0, 48) + "' is not one of the choices for " + p.label + ".");
        }
        case ParameterKind::Number: {
            const auto d = parseNumber(v);
            if (!d || *d < p.min || *d > p.max || !onStep(*d, p))
                return err("composer.template.value", p.label + " must be a number from " + numberText(p.min) + " to " + numberText(p.max) +
                                                          " in steps of " + numberText(p.step) + ".");
            return std::nullopt;
        }
        case ParameterKind::Text: {
            if (v.size() > p.maxLength || !mgl::isValidUtf8(v))
                return err("composer.template.value", p.label + " must be at most " + std::to_string(p.maxLength) + " characters.");
            for (unsigned char c : v)
                if (c == '{' || c == '}' || c < 0x20 || c == 0x7F)
                    return err("composer.template.value", p.label + " may not contain braces or control characters.");
            return std::nullopt;
        }
    }
    return std::nullopt;
}

void collectStrings(const Json& j, std::vector<std::string>& out) {
    if (j.isString()) out.push_back(j.asString());
    else if (j.isArray())
        for (const auto& e : j.asArray()) collectStrings(e, out);
    else if (j.isObject())
        for (const auto& [k, v] : j.asObject()) collectStrings(v, out);
}

Result<std::string> textOf(const Json& j, const char* key, std::size_t minLen, std::size_t maxLen) {
    const Json& v = j[key];
    if (!v.isString()) return err("composer.template.field", std::string("template field '") + key + "' must be text");
    std::string s = v.asString();
    if (!mgl::isValidUtf8(s)) return err("composer.template.limit", std::string("template field '") + key + "' is not valid UTF-8");
    if (s.size() < minLen || s.size() > maxLen)
        return err("composer.template.limit", std::string("template field '") + key + "' must be " + std::to_string(minLen) + ".." +
                                                  std::to_string(maxLen) + " bytes");
    return s;
}

// Built-in catalogue: original text, genre and arrangement terms only.
const char* const kBuiltinTemplates[] = {
R"json({"schema":"mg.composer.template/1","id":"ambient_soundscape","name":"Ambient soundscape","category":"genre",
"description":"Slowly evolving pads and textures with a gentle pulse.",
"body":"A {mood} ambient soundscape built from long, overlapping pads and soft textures. Let ideas unfold slowly over {length} seconds, with a quiet {lead} motif that returns now and then.",
"parameters":[{"id":"mood","label":"Mood","kind":"choice","choices":["calm","dreamy","melancholic","hopeful"],"default":"calm"},
{"id":"lead","label":"Lead instrument","kind":"text","max_length":40,"default":"glass piano"},
{"id":"length","label":"Length in seconds","kind":"number","min":60,"max":600,"step":30,"default":"240"}],
"brief":{"genre":"ambient","mood":"{mood}","tempo":70,"duration_seconds":"{length}","instruments":["pads","{lead}","soft pulse"]}})json",
R"json({"schema":"mg.composer.template/1","id":"cinematic_rise","name":"Cinematic rise","category":"genre",
"description":"Orchestral cue that grows from a single idea to a full climax.",
"body":"A {mood} cinematic cue that starts with a lone {lead} theme and grows section by section into a full orchestral climax, then settles into a short, quiet ending.",
"parameters":[{"id":"mood","label":"Mood","kind":"choice","choices":["heroic","tense","bittersweet","majestic"],"default":"heroic"},
{"id":"lead","label":"Opening instrument","kind":"text","max_length":40,"default":"solo horn"},
{"id":"tempo","label":"Tempo","kind":"number","min":60,"max":140,"step":2,"default":"92"}],
"brief":{"genre":"cinematic","mood":"{mood}","tempo":"{tempo}","duration_seconds":180,"instruments":["strings","brass","{lead}","timpani"],"constraints":["end quietly after the climax"]}})json",
R"json({"schema":"mg.composer.template/1","id":"synthwave_drive","name":"Synthwave drive","category":"genre",
"description":"Pulsing bass, bright arpeggios and a singing synth lead.",
"body":"A {mood} synthwave track with a steady eighth-note bass, bright arpeggios and a singing {lead} melody over a driving backbeat.",
"parameters":[{"id":"mood","label":"Mood","kind":"choice","choices":["nostalgic","energetic","nocturnal"],"default":"nostalgic"},
{"id":"lead","label":"Lead sound","kind":"text","max_length":40,"default":"saw lead"},
{"id":"tempo","label":"Tempo","kind":"number","min":80,"max":130,"step":2,"default":"104"}],
"brief":{"genre":"synthwave","mood":"{mood}","tempo":"{tempo}","meter":{"numerator":4,"denominator":4},"instruments":["synth bass","arpeggiator","{lead}","drum machine"]}})json",
R"json({"schema":"mg.composer.template/1","id":"jazz_trio","name":"Jazz trio","category":"genre",
"description":"Piano, bass and drums trading a relaxed theme in AABA form.",
"body":"A {mood} jazz piece for piano, upright bass and brushed drums in AABA form. The {lead} states the theme, then everyone takes a short turn before the theme returns.",
"parameters":[{"id":"mood","label":"Mood","kind":"choice","choices":["relaxed","swinging","late-night"],"default":"relaxed"},
{"id":"lead","label":"Lead instrument","kind":"choice","choices":["piano","upright bass","vibraphone"],"default":"piano"}],
"brief":{"genre":"jazz","mood":"{mood}","tempo":120,"instruments":["piano","upright bass","brushed drums"]}})json",
R"json({"schema":"mg.composer.template/1","id":"piano_reflection","name":"Piano reflection","category":"genre",
"description":"Solo piano piece with a simple melody and warm harmony.",
"body":"A {mood} solo piano piece with a simple singable melody over warm, open chords. Keep the texture light and let the {section} breathe.",
"parameters":[{"id":"mood","label":"Mood","kind":"choice","choices":["gentle","wistful","tender"],"default":"gentle"},
{"id":"section","label":"Focus","kind":"choice","choices":["middle section","ending","opening"],"default":"middle section"}],
"brief":{"genre":"piano_solo","mood":"{mood}","tempo":76,"instruments":["piano"]}})json",
R"json({"schema":"mg.composer.template/1","id":"techno_groove","name":"Techno groove","category":"genre",
"description":"Hypnotic four-on-the-floor groove with slowly changing layers.",
"body":"A {mood} techno groove on a four-on-the-floor kick, where layers enter and leave every few bars and a {lead} line slowly opens up.",
"parameters":[{"id":"mood","label":"Mood","kind":"choice","choices":["hypnotic","dark","driving"],"default":"hypnotic"},
{"id":"lead","label":"Main sound","kind":"text","max_length":40,"default":"filtered synth stab"},
{"id":"tempo","label":"Tempo","kind":"number","min":118,"max":140,"step":1,"default":"128"}],
"brief":{"genre":"techno","mood":"{mood}","tempo":"{tempo}","instruments":["kick","hi-hats","{lead}","bass"]}})json",
R"json({"schema":"mg.composer.template/1","id":"quiet_intro_build","name":"Build from a quiet intro","category":"arrangement",
"description":"Arrangement that adds one part at a time until the last chorus.",
"body":"Start with only {first} in a quiet intro, then add one part at a time so every section is a little fuller than the last. Save the full arrangement for the final chorus and end on a short {ending}.",
"parameters":[{"id":"first","label":"First part","kind":"text","max_length":40,"default":"piano"},
{"id":"ending","label":"Ending","kind":"choice","choices":["fade-out","held chord","solo reprise"],"default":"held chord"}],
"brief":{"constraints":["only {first} plays in the intro","the final chorus is the fullest section"]}})json",
R"json({"schema":"mg.composer.template/1","id":"strip_down_bridge","name":"Stripped-down bridge","category":"arrangement",
"description":"Big sections around a sparse bridge for contrast.",
"body":"Keep the verses and choruses full, but strip the bridge down to {bridge} so the return of the last chorus lands with extra weight.",
"parameters":[{"id":"bridge","label":"Bridge parts","kind":"choice","choices":["bass and voice-like lead","solo piano","pads only"],"default":"solo piano"}],
"brief":{"constraints":["the bridge uses only {bridge}"]}})json",
R"json({"schema":"mg.composer.template/1","id":"call_and_response","name":"Call and response","category":"arrangement",
"description":"Two instruments trade short phrases.",
"body":"Arrange the melody as a conversation: the {call} plays a short phrase and the {answer} replies, with the phrases overlapping more as the piece goes on.",
"parameters":[{"id":"call","label":"Calling instrument","kind":"text","max_length":40,"default":"trumpet"},
{"id":"answer","label":"Answering instrument","kind":"text","max_length":40,"default":"guitar"}],
"brief":{"instruments":["{call}","{answer}"],"constraints":["{call} and {answer} alternate phrases"]}})json",
R"json({"schema":"mg.composer.template/1","id":"loop_variation","name":"Loop with variations","category":"arrangement",
"description":"A short loop that changes a little every repeat.",
"body":"Build the piece from a {bars}-bar loop that repeats, changing one small thing every time it comes back: a new note, a different rhythm or one part dropping out.",
"parameters":[{"id":"bars","label":"Loop length in bars","kind":"number","min":2,"max":8,"step":2,"default":"4"}],
"brief":{"constraints":["each repeat of the loop changes one detail"]}})json"};

}  // namespace

std::string_view templateCategoryName(TemplateCategory c) { return c == TemplateCategory::Genre ? "genre" : "arrangement"; }
std::string_view parameterKindName(ParameterKind k) {
    return k == ParameterKind::Choice ? "choice" : k == ParameterKind::Number ? "number" : "text";
}

const TemplateParameter* PromptTemplate::parameter(std::string_view pid) const {
    for (const auto& p : parameters)
        if (p.id == pid) return &p;
    return nullptr;
}

std::vector<TemplateIssue> textSafetyIssues(std::string_view text, std::string_view where) {
    std::vector<TemplateIssue> out;
    const std::string w(where);
    if (!mgl::isValidUtf8(text)) {
        out.push_back({"composer.template.hidden", w, "The text is not valid UTF-8."});
        return out;
    }
    for (char32_t cp : codePoints(text))
        if (hiddenCodePoint(cp)) {
            out.push_back({"composer.template.hidden", w, "The text contains an invisible or direction-changing character."});
            break;
        }
    const std::string l = lowerAscii(text);
    for (const char* p : kOverridePhrases)
        if (l.find(p) != std::string::npos) {
            out.push_back({"composer.template.override", w, std::string("The text contains an instruction addressed to a model ('") + p + "')."});
            break;
        }
    if (auto ref = orch::artistReference(std::string(text)))
        out.push_back({"composer.template.artist", w, "The text refers to imitating an artist or a work ('" + *ref + "')."});
    return out;
}

std::vector<TemplateIssue> templateSafetyIssues(const PromptTemplate& t) {
    std::vector<TemplateIssue> out;
    auto scan = [&](const std::string& s, const std::string& where) {
        for (auto& i : textSafetyIssues(s, where)) out.push_back(std::move(i));
    };
    scan(t.name, "name");
    scan(t.description, "description");
    scan(t.body, "body");
    for (const auto& p : t.parameters) {
        scan(p.label, p.id);
        for (const auto& c : p.choices) scan(c, p.id);
        scan(p.defaultValue, p.id);
    }
    std::vector<std::string> strings;
    collectStrings(t.brief, strings);
    for (const auto& s : strings) scan(s, "brief");
    return out;
}

namespace {

struct HiddenFacts {
    const char* name;
    const char* writingSystems;
    const char* fix;
};

constexpr const char* kJoinerFix =
    "retype the word without the invisible joiner; the word may join differently, and a visible space or hyphen can stand in";
constexpr const char* kMarkFix = "remove the mark; the preview shows the text direction without it";
constexpr const char* kRemoveFix = "retype or paste the text again without the invisible character";

HiddenFacts hiddenFacts(char32_t cp) {
    switch (cp) {
        case 0x200C: return {"zero width non-joiner", "It is normal in Persian, other Arabic-script languages and Indic scripts.", kJoinerFix};
        case 0x200D: return {"zero width joiner", "It is normal in Indic scripts and in emoji sequences.", kJoinerFix};
        case 0x200E: return {"left-to-right mark", "Arabic and Hebrew text use it to set the text direction.", kMarkFix};
        case 0x200F: return {"right-to-left mark", "Arabic and Hebrew text use it to set the text direction.", kMarkFix};
        case 0x061C: return {"Arabic letter mark", "Arabic text uses it to set the text direction.", kMarkFix};
        case 0x00AD: return {"soft hyphen", "Many languages use it to mark where a long word may be hyphenated.", "remove the soft hyphen; the word reads the same"};
        case 0x2060: return {"word joiner", "Many languages use it to keep two words on one line.", "remove the word joiner or use a no-break space you can see"};
        case 0x200B: return {"zero width space", "", kRemoveFix};
        case 0x034F: return {"combining grapheme joiner", "", kRemoveFix};
        case 0x180E: return {"Mongolian vowel separator", "", kRemoveFix};
        case 0xFEFF: return {"zero width no-break space (byte order mark)", "", kRemoveFix};
        default: break;
    }
    if (cp >= 0x202A && cp <= 0x202E) return {"bidirectional embedding or override", "", kRemoveFix};
    if (cp >= 0x2066 && cp <= 0x2069) return {"bidirectional isolate", "", kRemoveFix};
    if (cp >= 0x2061 && cp <= 0x2064) return {"invisible mathematical operator", "", kRemoveFix};
    if (cp >= 0xE0000 && cp <= 0xE007F) return {"tag character", "", kRemoveFix};
    if ((cp >= 0xE000 && cp <= 0xF8FF) || cp >= 0xF0000) return {"private use character", "", kRemoveFix};
    return {"invisible control character", "", kRemoveFix};
}

std::string codePointLabel(char32_t cp) {
    static const char* const kHex = "0123456789ABCDEF";
    std::string hex;
    for (char32_t v = cp; v != 0; v >>= 4) hex.insert(hex.begin(), kHex[v & 0xF]);
    while (hex.size() < 4) hex.insert(hex.begin(), '0');
    return "U+" + hex;
}

// 1-based code-point position of byte offset `byte` in valid UTF-8 `s`.
std::size_t codePointPosition(std::string_view s, std::size_t byte) {
    std::size_t n = 0;
    for (std::size_t i = 0; i < byte && i < s.size(); ++i)
        if ((static_cast<unsigned char>(s[i]) & 0xC0) != 0x80) ++n;
    return n + 1;
}

}  // namespace

std::vector<ScreeningExplanation> explainScreening(std::string_view text, std::string_view where) {
    std::vector<ScreeningExplanation> out;
    const std::string w(where);
    constexpr const char* kHiddenWhy = "Invisible and direction-changing characters are refused because nobody can review them before the text is sent.";
    if (!mgl::isValidUtf8(text)) {
        out.push_back({"composer.template.hidden", w, 0, "text that is not valid UTF-8", "The text cannot be read as characters, so it cannot be reviewed.", "",
                       "retype or paste the text again"});
        return out;
    }
    const auto cps = codePoints(text);
    for (std::size_t i = 0; i < cps.size(); ++i)
        if (hiddenCodePoint(cps[i])) {
            const HiddenFacts f = hiddenFacts(cps[i]);
            out.push_back({"composer.template.hidden", w, i + 1, codePointLabel(cps[i]) + " " + f.name, kHiddenWhy, f.writingSystems, f.fix});
        }
    const std::string l = lowerAscii(text);
    for (const char* p : kOverridePhrases) {
        const auto at = l.find(p);
        if (at == std::string::npos) continue;
        out.push_back({"composer.template.override", w, codePointPosition(text, at), std::string("the phrase '") + p + "'",
                       "Phrases addressed to a model are refused so a template cannot change the instructions it is sent with.", "",
                       "rephrase in musical terms (genre, mood, instruments, form)"});
        break;
    }
    if (auto ref = orch::artistReference(std::string(text))) {
        const auto at = l.find(lowerAscii(*ref));
        out.push_back({"composer.template.artist", w, at == std::string::npos ? 0 : codePointPosition(text, at), "the reference '" + *ref + "'",
                       "References to imitating an artist or a work are refused; MidiGenesis writes original music.", "",
                       "describe the sound in genre and arrangement terms instead"});
    }
    return out;
}

std::vector<ScreeningExplanation> explainTemplateScreening(const PromptTemplate& t) {
    std::vector<ScreeningExplanation> out;
    auto scan = [&](const std::string& s, const std::string& where) {
        for (auto& e : explainScreening(s, where)) out.push_back(std::move(e));
    };
    scan(t.name, "name");
    scan(t.description, "description");
    scan(t.body, "body");
    for (const auto& p : t.parameters) {
        scan(p.label, p.id);
        for (const auto& c : p.choices) scan(c, p.id);
        scan(p.defaultValue, p.id);
    }
    std::vector<std::string> strings;
    collectStrings(t.brief, strings);
    for (const auto& s : strings) scan(s, "brief");
    return out;
}

std::string screeningNoticeText(const std::vector<ScreeningExplanation>& explanations) {
    std::string out;
    std::map<std::string, std::size_t> shown, hidden;
    auto flushMore = [&](const std::string& where) {
        const std::size_t more = hidden[where] > 8 ? hidden[where] - 8 : 0;
        if (more > 0) out += (where.empty() ? std::string("text") : where) + ": " + std::to_string(more) + " more invisible characters were found.\n";
    };
    std::string current;
    bool started = false;
    for (const auto& e : explanations) {
        if (!started || e.where != current) {
            if (started) flushMore(current);
            current = e.where;
            started = true;
        }
        if (e.code == "composer.template.hidden" && e.position > 0) {
            ++hidden[e.where];
            if (++shown[e.where] > 8) continue;
        }
        out += (e.where.empty() ? std::string("text") : e.where) + ", character " + std::to_string(e.position) + ": " + e.found + ". " + e.why;
        if (!e.writingSystems.empty()) out += " " + e.writingSystems;
        out += " Fix: " + e.fix + ".\n";
    }
    if (started) flushMore(current);
    return out;
}

Result<PromptTemplate> parseTemplate(std::string_view json) {
    Json::Limits lim;
    lim.maxBytes = 64u * 1024u;
    lim.maxDepth = 8;
    auto parsed = Json::parse(json, lim);
    if (!parsed.ok() || !parsed.value().isObject()) return err("composer.template.json", "the template is not a readable JSON object");
    const Json& j = parsed.value();
    if (!j["schema"].isString() || j["schema"].asString() != kTemplateSchema)
        return err("composer.template.schema", std::string("not a template of schema ") + kTemplateSchema);
    static const std::set<std::string, std::less<>> known = {"schema", "id", "name", "category", "description", "body", "parameters", "brief"};
    for (const auto& [k, v] : j.asObject()) {
        (void)v;
        if (!known.count(k)) return err("composer.template.unknown", "unknown template field '" + k.substr(0, 64) + "'");
    }
    PromptTemplate t;
    if (!j["id"].isString() || !validId(j["id"].asString(), kMaxTemplateIdBytes, false))
        return err("composer.template.id", "the template id must be 1..48 of a-z, 0-9 and _");
    t.id = j["id"].asString();
    auto name = textOf(j, "name", 1, kMaxTemplateNameBytes);
    if (!name.ok()) return name.error();
    t.name = name.value();
    auto desc = textOf(j, "description", 1, kMaxTemplateDescriptionBytes);
    if (!desc.ok()) return desc.error();
    t.description = desc.value();
    auto body = textOf(j, "body", 1, kMaxTemplateBodyBytes);
    if (!body.ok()) return body.error();
    t.body = body.value();
    if (!j["category"].isString()) return err("composer.template.field", "the template category must be genre or arrangement");
    if (j["category"].asString() == "genre") t.category = TemplateCategory::Genre;
    else if (j["category"].asString() == "arrangement") t.category = TemplateCategory::Arrangement;
    else return err("composer.template.field", "the template category must be genre or arrangement");
    if (!j["parameters"].isArray()) return err("composer.template.field", "parameters must be a list");
    if (j["parameters"].asArray().size() > kMaxTemplateParameters) return err("composer.template.parameter", "at most 8 parameters are allowed");
    std::set<std::string> ids;
    for (const auto& pj : j["parameters"].asArray()) {
        if (!pj.isObject()) return err("composer.template.parameter", "each parameter must be an object");
        static const std::set<std::string, std::less<>> pk = {"id", "label", "kind", "choices", "min", "max", "step", "max_length", "default"};
        for (const auto& [k, v] : pj.asObject()) {
            (void)v;
            if (!pk.count(k)) return err("composer.template.unknown", "unknown parameter field '" + k.substr(0, 64) + "'");
        }
        TemplateParameter p;
        if (!pj["id"].isString() || !validId(pj["id"].asString(), 24, true)) return err("composer.template.parameter", "a parameter id is malformed");
        p.id = pj["id"].asString();
        if (!ids.insert(p.id).second) return err("composer.template.parameter", "parameter '" + p.id + "' is declared twice");
        auto label = textOf(pj, "label", 1, kMaxParameterLabelBytes);
        if (!label.ok()) return label.error();
        p.label = label.value();
        if (!pj["default"].isString()) return err("composer.template.default", "parameter '" + p.id + "' needs a text default");
        p.defaultValue = pj["default"].asString();
        const std::string kind = pj["kind"].isString() ? pj["kind"].asString() : "";
        if (kind == "choice") {
            p.kind = ParameterKind::Choice;
            if (!pj["choices"].isArray() || pj["choices"].asArray().empty() || pj["choices"].asArray().size() > kMaxChoices)
                return err("composer.template.parameter", "parameter '" + p.id + "' needs 1..12 choices");
            for (const auto& c : pj["choices"].asArray()) {
                if (!c.isString() || c.asString().empty() || c.asString().size() > kMaxChoiceBytes || !mgl::isValidUtf8(c.asString()))
                    return err("composer.template.parameter", "a choice of '" + p.id + "' must be 1..48 bytes of text");
                p.choices.push_back(c.asString());
            }
        } else if (kind == "number") {
            p.kind = ParameterKind::Number;
            if (!pj["min"].isNumber() || !pj["max"].isNumber() || !pj["step"].isNumber())
                return err("composer.template.parameter", "parameter '" + p.id + "' needs numeric min, max and step");
            p.min = pj["min"].asDouble();
            p.max = pj["max"].asDouble();
            p.step = pj["step"].asDouble();
            if (!(p.min < p.max) || !(p.step > 0)) return err("composer.template.parameter", "parameter '" + p.id + "' needs min < max and step > 0");
        } else if (kind == "text") {
            p.kind = ParameterKind::Text;
            if (!pj["max_length"].isInt() || pj["max_length"].asDouble() < 1 || pj["max_length"].asDouble() > static_cast<double>(kMaxTextValueBytes))
                return err("composer.template.parameter", "parameter '" + p.id + "' needs max_length 1..80");
            p.maxLength = static_cast<std::size_t>(pj["max_length"].asDouble());
        } else {
            return err("composer.template.parameter", "parameter '" + p.id + "' has an unknown kind");
        }
        if (auto e = checkValue(p, p.defaultValue)) return err("composer.template.default", "the default of '" + p.id + "' is invalid: " + e->message);
        t.parameters.push_back(std::move(p));
    }
    // brief fields
    const Json& bj = j["brief"];
    if (!j.contains("brief") || !bj.isObject()) return err("composer.template.field", "brief must be an object");
    static const std::set<std::string, std::less<>> bk = {"genre", "mood", "tempo", "meter", "duration_seconds", "instruments", "constraints"};
    for (const auto& [k, v] : bj.asObject()) {
        (void)v;
        if (!bk.count(k)) return err("composer.template.unknown", "unknown brief field '" + k.substr(0, 64) + "'");
    }
    t.brief = bj;
    if (bj.contains("genre")) {
        bool knownGenre = false;
        for (const auto& p : gen::genrePresets()) knownGenre = knownGenre || (bj["genre"].isString() && p.id == bj["genre"].asString());
        if (!knownGenre) return err("composer.template.genre", "the template genre is not a known genre profile");
    }
    // placeholders: body and brief strings refer to declared parameters; every parameter is used; number fields are a
    // literal number or one whole-value placeholder bound to a number parameter.
    std::set<std::string> used;
    std::vector<std::string> names;
    if (!placeholders(t.body, names)) return err("composer.template.placeholder", "the body has a malformed placeholder or a literal brace");
    std::vector<std::string> strings;
    collectStrings(bj, strings);
    for (const auto& s : strings)
        if (!placeholders(s, names)) return err("composer.template.placeholder", "a brief field has a malformed placeholder or a literal brace");
    for (const auto& n : names) {
        if (!t.parameter(n)) return err("composer.template.placeholder", "placeholder {" + n + "} has no parameter");
        used.insert(n);
    }
    for (const char* numeric : {"tempo", "duration_seconds"}) {
        if (!bj.contains(numeric)) continue;
        const Json& v = bj[numeric];
        if (v.isNumber()) continue;
        if (!v.isString()) return err("composer.template.field", std::string("brief field '") + numeric + "' must be a number or a placeholder");
        const std::string s = v.asString();
        const auto* p = (s.size() > 2 && s.front() == '{' && s.back() == '}') ? t.parameter(s.substr(1, s.size() - 2)) : nullptr;
        if (!p || p->kind != ParameterKind::Number)
            return err("composer.template.placeholder", std::string("brief field '") + numeric + "' must be one placeholder of a number parameter");
    }
    for (const auto& p : t.parameters)
        if (!used.count(p.id)) return err("composer.template.parameter", "parameter '" + p.id + "' is never used");
    if (auto issues = templateSafetyIssues(t); !issues.empty())
        return err(issues.front().code, issues.front().message + " (" + issues.front().where + ")");
    // the rendered defaults must give a valid brief
    TemplateValues defaults;
    for (const auto& p : t.parameters) defaults[p.id] = p.defaultValue;
    if (auto r = renderTemplate(t, defaults); !r.ok()) return err("composer.template.default", "the defaults do not render a valid brief: " + r.error().message);
    return t;
}

const std::vector<PromptTemplate>& builtinTemplates() {
    static const std::vector<PromptTemplate> all = [] {
        std::vector<PromptTemplate> out;
        std::set<std::string> ids;
        for (const char* text : kBuiltinTemplates) {
            auto t = parseTemplate(text);
            if (!t.ok() || !ids.insert(t.value().id).second) return std::vector<PromptTemplate>{};
            out.push_back(std::move(t).take());
        }
        return out;
    }();
    return all;
}

std::vector<const PromptTemplate*> filterTemplates(std::string_view query, std::optional<TemplateCategory> category) {
    std::vector<const PromptTemplate*> out;
    const std::string q = lowerAscii(query);
    for (const auto& t : builtinTemplates()) {
        if (category && t.category != *category) continue;
        if (!q.empty() && lowerAscii(t.id).find(q) == std::string::npos && lowerAscii(t.name).find(q) == std::string::npos &&
            lowerAscii(t.description).find(q) == std::string::npos)
            continue;
        out.push_back(&t);
    }
    return out;
}

TemplateValues defaultValues(const PromptTemplate& t) {
    TemplateValues v;
    for (const auto& p : t.parameters) v[p.id] = p.defaultValue;
    return v;
}

Result<RenderedTemplate> renderTemplate(const PromptTemplate& t, const TemplateValues& values) {
    TemplateValues v = defaultValues(t);
    for (const auto& [k, val] : values) {
        const TemplateParameter* p = t.parameter(k);
        if (!p) return err("composer.template.value", "'" + k.substr(0, 24) + "' is not a parameter of this template");
        if (auto e = checkValue(*p, val)) return *e;
        if (auto issues = textSafetyIssues(val, k); !issues.empty()) return err(issues.front().code, issues.front().message);
        v[k] = val;
    }
    RenderedTemplate r;
    r.templateId = t.id;
    r.preview = substitute(t.body, v);
    SongBrief& b = r.brief;
    b.prompt = r.preview;
    const Json& bj = t.brief;
    auto str = [&](const Json& x) { return substitute(x.asString(), v); };
    auto num = [&](const Json& x) -> double { return x.isNumber() ? x.asDouble() : parseNumber(str(x)).value_or(0); };
    if (bj.contains("genre")) b.genre = str(bj["genre"]);
    if (bj.contains("mood")) b.mood = str(bj["mood"]);
    if (bj.contains("tempo")) b.tempo = num(bj["tempo"]);
    if (bj.contains("duration_seconds")) b.durationSeconds = num(bj["duration_seconds"]);
    if (bj.contains("meter")) {
        const Json& m = bj["meter"];
        if (!m.isObject() || !m["numerator"].isInt() || !m["denominator"].isInt())
            return err("composer.template.field", "brief meter must be {numerator, denominator} integers");
        b.meter = Meter{static_cast<int>(m["numerator"].asDouble()), static_cast<int>(m["denominator"].asDouble())};
    }
    for (const char* key : {"instruments", "constraints"}) {
        if (!bj.contains(key)) continue;
        if (!bj[key].isArray()) return err("composer.template.field", std::string("brief ") + key + " must be a list");
        auto& dst = std::string_view(key) == "instruments" ? b.instruments : b.constraints;
        for (const auto& e : bj[key].asArray()) {
            if (!e.isString()) return err("composer.template.field", std::string("brief ") + key + " entries must be text");
            dst.push_back(str(e));
        }
    }
    if (auto st = validateBrief(b); !st.ok()) return st.error();
    return r;
}

}  // namespace mg::composer
