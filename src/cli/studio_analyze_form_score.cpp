// MG-920 (Round 7 G4): `studio analyze form-score --input F.mid [--target AABA|verse,chorus,verse|-]` (studio family
// mg.studio.cli/1). Notes-only segmentation of a realised SMF (bar vectors, checkerboard novelty, recurrence labels)
// and the brief-level form score (count and order checks), from the one mg_core port of E02's segmentation
// (midigenesis/analysis/structure_adherence.h, formBarVectors/formSegment/formScore). The SMF is read byte for byte
// with the experiment pipeline's semantics (midigenesis/analysis/smf_view.h), never through the product importer, so
// the result equals scripts/experiments/e02/analysis.py on the same file. Offline, read-only, writes nothing; no clock,
// host or directory in the result. Contract: specs/920-mg-920-studio-analyze-form-score/contracts/form-score-cli.md.
// Qt-free.
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "studio_core.h"

#include "midigenesis/analysis/smf_view.h"
#include "midigenesis/analysis/structure_adherence.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/legacy_import.h"

namespace mg::studio {

namespace {

using R = Result<Json>;

constexpr std::size_t kMaxSmfBytes = 16u * 1024u * 1024u;
constexpr std::size_t kMaxTargetTokens = 256;

Json intArray(const std::vector<int>& v) {
    Json a = Json::array();
    for (int x : v) a.push(Json(static_cast<std::int64_t>(x)));
    return a;
}

// Labels as letters A, B, ... (Z, then AA ... for more than 26 labels), for reading only.
std::string labelText(int l) {
    std::string s;
    int x = l;
    do {
        s.insert(s.begin(), static_cast<char>('A' + x % 26));
        x = x / 26 - 1;
    } while (x >= 0);
    return s;
}

// --target: "-" is the empty order; with a comma, comma-separated tokens; otherwise one token per character.
Result<std::vector<std::string>> targetTokens(const std::string& t) {
    std::vector<std::string> out;
    if (t == "-") return out;
    if (t.find(',') != std::string::npos) {
        std::string cur;
        for (char ch : t) {
            if (ch == ',') {
                out.push_back(cur);
                cur.clear();
            } else {
                cur += ch;
            }
        }
        out.push_back(cur);
        for (const auto& x : out)
            if (x.empty()) return Result<std::vector<std::string>>::fail("studio.usage.target", "--target has an empty token between commas");
    } else {
        for (char ch : t) out.emplace_back(1, ch);
    }
    if (out.size() > kMaxTargetTokens)
        return Result<std::vector<std::string>>::fail("studio.usage.target", "--target has more than 256 sections");
    return out;
}

R cmdFormScore(Invocation& inv) {
    const std::string path = inv.inputPath;
    if (path.empty()) return R::fail("studio.usage.input", "name the realised song: studio analyze form-score --input SONG.mid [--target AABA]");
    const auto fmt = ws::legacyFormatForPath(path);
    if (!fmt || *fmt != ws::LegacyFormat::Midi) return R::fail("studio.usage.input_format", "--input must be a Standard MIDI File (.mid or .midi)");
    std::ifstream f(pathFromUtf8(path), std::ios::binary);
    if (!f) return R::fail("studio.io.input", "the input file cannot be read");
    std::stringstream ss;
    ss << f.rdbuf();
    const std::string bytes = ss.str();
    if (bytes.size() > kMaxSmfBytes) return R::fail("studio.io.input", "the input file is larger than 16 MiB");
    auto view = analysis::smfview::readSmf(bytes);
    if (!view) return R::fail("studio.validation." + view.error().code, view.error().message);

    const auto seg = analysis::formSegment(analysis::formBarVectors(view.value()));
    Json j = Json::object();
    j["schema"] = "mg.form_score/1";
    j["bars"] = Json(static_cast<std::int64_t>(seg.bars));
    j["boundaries"] = intArray(seg.starts);
    j["labels"] = intArray(seg.labels);
    std::string text;
    for (int l : seg.labels) text += labelText(l);
    j["labels_text"] = text;
    Json params = Json::object();
    params["half_kernel_bars"] = Json(static_cast<std::int64_t>(analysis::kFormHalfKernel));
    params["threshold_sd"] = Json(analysis::kFormThresholdSd);
    params["min_bars"] = Json(static_cast<std::int64_t>(analysis::kFormMinBars));
    params["same_label_cosine"] = Json(analysis::kFormSameLabel);
    j["parameters"] = params;
    Json input = Json::object();
    input["file"] = pathToUtf8(pathFromUtf8(path).filename());
    input["sha256"] = sha256Hex(bytes);
    j["input"] = input;

    const Json& t = inv.params["target"];
    if (t.isString()) {
        auto tokens = targetTokens(t.asString());
        if (!tokens) return tokens.error();
        const auto target = analysis::formCanon(tokens.value());
        const auto s = analysis::formScore(seg.labels, target);
        j["target"] = intArray(target);
        j["count_ok"] = s.countOk;
        j["order_ok"] = s.orderOk;
        j["score"] = Json(s.score);
    } else {
        j["target"] = Json();
        j["count_ok"] = Json();
        j["order_ok"] = Json();
        j["score"] = Json();
    }
    return j;
}

Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();
}

CatalogInfo formScoreCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"js({"type": "object", "additionalProperties": false, "required": [], "properties": {
        "branch": {"type": "string", "minLength": 1, "maxLength": 256, "description": "unused: the command reads only --input"},
        "target": {"type": "string", "minLength": 1, "maxLength": 4096,
                   "description": "section order of the brief: one token per character (AABA), comma-separated tokens (verse,chorus,verse), or - for none"}}})js");
    c.output = schemaOf(R"js({"type": "object", "required": ["schema", "bars", "boundaries", "labels", "labels_text", "parameters", "input",
        "target", "count_ok", "order_ok", "score"], "properties": {
        "schema": {"type": "string", "enum": ["mg.form_score/1"]},
        "bars": {"type": "integer", "minimum": 0},
        "boundaries": {"type": "array", "items": {"type": "integer"}, "description": "segment start bars, 0 first (e02 starts)"},
        "labels": {"type": "array", "items": {"type": "integer"}, "description": "recurrence label per segment (e02 labels)"},
        "labels_text": {"type": "string"},
        "parameters": {"type": "object"},
        "input": {"type": "object", "description": "file (last path component) and sha256"},
        "target": {"type": ["array", "null"], "items": {"type": "integer"}, "description": "canonical target order; null without --target"},
        "count_ok": {"type": ["boolean", "null"]}, "order_ok": {"type": ["boolean", "null"]},
        "score": {"type": ["number", "null"], "description": "(count_ok + order_ok) / 2: 0, 0.5 or 1"}}})js");
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "analyze", "form-score", "--input", "{song}", "--target", "-", "--json"}, 2,
                   "a song that is not a Standard MIDI File is refused (studio.usage.input_format)"}};
    return c;
}

}  // namespace

void addAnalyzeFormScoreCommand(Registry& r) {
    CommandRow row{"analyze form-score",
                   "notes-only segmentation of a realised SMF and the brief-level form score (--input SONG.mid [--target AABA])", nullptr, false,
                   {0, 1, 2, 3, 5}, cmdFormScore};
    row.catalog = formScoreCatalog();
    row.songOptional = true;
    r.add(std::move(row));
}

}  // namespace mg::studio
