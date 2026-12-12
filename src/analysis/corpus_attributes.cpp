// MG-913: the frozen prompt attribute sidecars of scripts/experiments/corpus.py (rule r6-attr-1), check only. The
// sidecars were frozen before any Round 6 scoring; this regenerates them from the committed prompt sets and compares
// the bytes and the pins of the source list, with corpus.py's two reasons.
#include <regex>

#include "corpus_util.h"
#include "midigenesis/analysis/corpus.h"
#include "midigenesis/core/project.h"

namespace mg::analysis::corpus {

using namespace detail;

namespace {

constexpr const char* kTuningSidecar = "scripts/experiments/prompt_attributes.json";
constexpr const char* kHoldoutSidecar = "scripts/experiments/holdout_attributes.json";
constexpr const char* kSidecarSchema = "midigenesis.r6.prompt_attributes.v1";
constexpr const char* kRuleVersion = "r6-attr-1";
const char* const kModes[] = {"major", "minor", "ionian", "dorian", "phrygian", "lydian", "mixolydian", "aeolian", "locrian"};
// The sidecars are frozen before any Round 6 scoring, so their text keeps the loader's path at the time of writing.
constexpr const char* kWrittenBy = "scripts/r6/corpus/loader.py attributes --write (MG-664, R6-220), before any Round 6 scoring";

std::string modesList(const char* sep) {
    std::string s;
    for (std::size_t i = 0; i < std::size(kModes); ++i) s += (i ? sep : "") + std::string(kModes[i]);
    return s;
}

std::string ruleText() {
    return "Attributes come from the prompt text and hints only, never from a plan. key_tonic: first match of "
           "'in <A-G>[-sharp|-flat][ <mode>]' in the text (source text); mode: only when that match names one of " +
           modesList(", ") +
           " (source text); metre: first 'N/M' in the text (source text); tempo and genre: the "
           "hint values, source text when the hint value occurs as a whole word in the text (case-insensitive), "
           "otherwise hint. Absent attributes are null.";
}

int pitchClass(char letter) {
    switch (letter) {
        case 'C': return 0;
        case 'D': return 2;
        case 'E': return 4;
        case 'F': return 5;
        case 'G': return 7;
        case 'A': return 9;
        default: return 11;  // B
    }
}

std::string lower(std::string s) {
    for (char& ch : s)
        if (ch >= 'A' && ch <= 'Z') ch = static_cast<char>(ch - 'A' + 'a');
    return s;
}

std::string regexEscape(const std::string& s) {
    std::string out;
    for (char ch : s) {
        if (std::string("\\^$.|?*+()[]{}/").find(ch) != std::string::npos) out.push_back('\\');
        out.push_back(ch);
    }
    return out;
}

// The source_file text of an input: relative to root in POSIX form, or the absolute POSIX form outside root.
std::string sourceFileText(const fs::path& root, const fs::path& p) {
    const std::string rel = relOf(root, p);
    if (rel == ".." || rel.rfind("../", 0) == 0) return utf8Of(fs::path(p.generic_u8string()));
    return rel;
}

std::string sidecarText(const fs::path& root, const fs::path& promptsPath, const std::string& setName,
                        const fs::path& holdoutPrompts, const fs::path& prereg) {
    Json side = Json::object();
    side["schema"] = kSidecarSchema;
    side["rule_version"] = kRuleVersion;
    side["rule"] = ruleText();
    side["prompt_set"] = setName;
    side["source_file"] = sourceFileText(root, promptsPath);
    side["source_sha256_lf"] = sha256LfOf(promptsPath);
    side["written_by"] = kWrittenBy;
    Json rows = Json::array();
    const Json prompts = readJson(promptsPath)["prompts"];
    if (prompts.isArray())
        for (const auto& p : prompts.asArray()) rows.push(promptAttributes(p));
    side["prompts"] = rows;
    if (setName == "holdout") {
        side["holdout_hash_ok"] = pyEqual(Json(sha256LfOf(holdoutPrompts)), readJson(prereg)["holdout_sha256"]);
        side["note"] = "P031..P040 are committed and visible: new units, not sealed ones; no MG-286 cell used them (see the source census)";
    }
    return fileText(side);
}

}  // namespace

Json promptAttributes(const Json& p) {
    static const std::regex keyRe("\\bin ([A-G])(-sharp|-flat)?(?: (" + modesList("|") + "))?\\b");
    static const std::regex metreRe(R"(\b(\d{1,2}/\d{1,2})\b)");
    const std::string text = p["text"].asString();
    const Json hints = p["hints"].isObject() ? p["hints"] : Json::object();
    Json out = Json::object();
    out["id"] = p["id"];
    for (const char* k : {"tempo", "key_tonic", "mode", "metre", "genre"}) out[k] = Json();
    std::smatch m;
    if (std::regex_search(text, m, keyRe)) {
        std::string sign;
        int shift = 0;
        if (m[2].matched && m[2].str() == "-sharp") sign = "#", shift = 1;
        if (m[2].matched && m[2].str() == "-flat") sign = "b", shift = -1;
        const char letter = m[1].str()[0];
        Json kt = Json::object();
        kt["value"] = std::string(1, letter) + sign;
        kt["pc"] = Json(static_cast<std::int64_t>(((pitchClass(letter) + shift) % 12 + 12) % 12));
        kt["source"] = "text";
        out["key_tonic"] = kt;
        if (m[3].matched) {
            Json mo = Json::object();
            mo["value"] = m[3].str();
            mo["source"] = "text";
            out["mode"] = mo;
        }
    }
    std::smatch mm;
    if (std::regex_search(text, mm, metreRe)) {
        Json me = Json::object();
        me["value"] = mm[1].str();
        me["source"] = "text";
        out["metre"] = me;
    }
    const std::string low = lower(text);
    for (const char* k : {"tempo", "genre"}) {
        if (!hints.contains(k)) continue;
        const std::regex word("\\b" + regexEscape(lower(pyStr(hints[k]))) + "\\b");
        Json e = Json::object();
        e["value"] = hints[k];
        e["source"] = std::regex_search(low, word) ? "text" : "hint";
        out[k] = e;
    }
    return out;
}

Result<AttributesCheck> checkAttributes(const std::string& rootText, const AttributeInputs& inputs, const std::string& sourcesPath) {
    try {
        const fs::path root = absoluteOf(rootText);
        guardPath(root);
        const fs::path sp = sourcesPath.empty() ? (root / kSourcesFile).lexically_normal() : absoluteOf(sourcesPath);
        guardPath(sp);
        for (const auto* given : {&inputs.tuningPrompts, &inputs.holdoutPrompts, &inputs.preregistration})
            if (given->empty()) fail("corpus.source", "a prompt attribute input was not given");
        const fs::path tuning = absoluteOf(inputs.tuningPrompts), holdout = absoluteOf(inputs.holdoutPrompts),
                       prereg = absoluteOf(inputs.preregistration);
        for (const auto& p : {tuning, holdout, prereg}) guardPath(p);
        AttributesCheck out;
        const std::vector<std::pair<std::string, std::string>> texts = {
            {kTuningSidecar, sidecarText(root, tuning, "tuning", holdout, prereg)},
            {kHoldoutSidecar, sidecarText(root, holdout, "holdout", holdout, prereg)}};
        const Json cfg = readJson(sp);
        for (const auto& [relPath, t] : texts) {
            out.texts[relPath] = t;
            const fs::path p = (root / relPath).lexically_normal();
            std::string cur;
            {
                std::error_code ec;
                if (fs::is_regular_file(p, ec)) {
                    std::string b = readBytes(p);
                    for (std::size_t i = 0; i < b.size(); ++i) {
                        if (b[i] == '\r' && i + 1 < b.size() && b[i + 1] == '\n') continue;
                        cur.push_back(b[i]);
                    }
                }
            }
            const std::string name = utf8Of(pathOf(relPath).filename());
            if (cur != t) out.reasons.push_back(relPath + " differs from its regeneration by rule " + kRuleVersion);
            const Json pin = cfg["frozen"].isObject() ? cfg["frozen"][name] : Json();
            if (!pyEqual(pin, Json(sha256Hex(cur)))) out.reasons.push_back(relPath + " sha256 differs from its pin in corpus_sources.json");
            Json e = Json::object();
            e["file"] = relPath;
            e["sha256_lf"] = cur.empty() ? Json() : Json(sha256Hex(cur));
            e["pin"] = pin;
            auto parsed = Json::parse(t);
            e["rows"] = Json(static_cast<std::int64_t>(parsed.ok() ? parsed.value()["prompts"].size() : 0));
            out.sidecars.push(e);
        }
        out.equal = out.reasons.empty();
        return out;
    } catch (const CorpusError& e) {
        return Result<AttributesCheck>::fail(e.code, e.what());
    }
}

}  // namespace mg::analysis::corpus
