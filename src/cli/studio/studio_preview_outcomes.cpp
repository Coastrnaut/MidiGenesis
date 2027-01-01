// MG-3327: studio preview outcomes, several plans or MIDI files labelled against the first one that has notes (contract
// specs/3327-mg-3327-full-review-group-draft-05c/contracts/preview-outcomes.md). A file that cannot be made into a song is a
// label with its reason, not an error of the command. Reads only the named files, offline, writes no file.
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>

#include "studio_core.h"

#include "midigenesis/analysis/corpus.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/midi/smf_doc.h"
#include "midigenesis/midi/song_open.h"
#include "midigenesis/orchestration/preview_outcomes.h"
#include "midigenesis/orchestration/workbench.h"

namespace mg::studio {
namespace {

Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();  // a literal that does not parse leaves the record incomplete (catalog check)
}

std::string extensionOf(const std::string& path) {
    std::string e = pathToUtf8(pathFromUtf8(path).extension());
    std::transform(e.begin(), e.end(), e.begin(), [](unsigned char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c + 32) : static_cast<char>(c); });
    return e;
}

void loadPlanFile(const std::string& path, std::uint64_t seed, orch::PreviewInput& in) {
    in.kind = "plan";
    std::ifstream f(pathFromUtf8(path), std::ios::binary);
    std::stringstream text;
    text << f.rdbuf();
    if (!f) {
        in.refusal = Error{"studio.io.input", "the plan file cannot be read"};
        return;
    }
    auto r = orch::wb::loadPlan(text.str(), seed);
    if (!r.ok()) {
        in.refusal = orch::wb::planPathRefusal(r);
        return;
    }
    for (const auto& t : r.composition->tracks) {
        orch::EngineRow row{t.name, t.engine, {}};
        for (const auto& s : r.engineSwaps)
            if (s.track == t.name) {
                row.declared = s.asked;
                row.swaps.push_back(s);
            }
        in.engines.push_back(std::move(row));
    }
    in.song = std::move(r.composition);
}

void loadMidiFile(const std::string& path, orch::PreviewInput& in) {
    in.kind = "midi";
    auto bytes = midi::readMidiFile(path);
    if (!bytes) {
        in.refusal = bytes.error();
        return;
    }
    auto song = midi::openSong(bytes.value(), path);
    if (!song) {
        in.refusal = song.error();
        return;
    }
    auto doc = midi::doc::read(bytes.value());  // the texts and the system exclusive messages, which the song does not keep
    if (!doc) {
        in.refusal = doc.error();
        return;
    }
    orch::FileEvents events;
    for (const auto& t : doc->tracks)
        for (const auto& e : t.events) {
            const Rational at(e.tick, doc->ppq);
            const std::string line = std::to_string(at.num) + "/" + std::to_string(at.den) + " " + std::to_string(e.a) + " " + e.hex;
            if (e.kind == midi::doc::Kind::Meta) events.texts.push_back(line);
            if (e.kind == midi::doc::Kind::Ctl && e.a >= 0xF0) events.sysex.push_back(line);
        }
    std::sort(events.texts.begin(), events.texts.end());
    std::sort(events.sysex.begin(), events.sysex.end());
    in.file = std::move(events);
    in.song = std::move(song.value().song);
}

Result<Json> cmdPreviewOutcomes(Invocation& inv) {
    std::vector<std::string> paths;
    if (inv.params["input"].isArray())
        for (const auto& p : inv.params["input"].asArray()) paths.push_back(p.asString());
    if (paths.size() < 2 || paths.size() > 32)
        return Result<Json>::fail("studio.usage.input", "give --input FILE from 2 to 32 times, once for each preview; got " + std::to_string(paths.size()));
    for (const auto& p : paths) {
        if (!analysis::corpus::holdoutGuard(p).ok())
            return Result<Json>::fail("studio.refused.holdout_path", "--input names the sealed holdout or its backup; nothing was opened");
        const std::string e = extensionOf(p);
        if (e != ".mgl" && e != ".json" && e != ".mid" && e != ".midi")
            return Result<Json>::fail("studio.usage.input", "'" + pathToUtf8(pathFromUtf8(p).filename()) + "' is neither a plan (.mgl, .json) nor a MIDI file (.mid, .midi)");
    }
    const std::uint64_t seed = inv.seed.value_or(1);
    std::vector<orch::PreviewInput> inputs;
    for (const auto& p : paths) {
        orch::PreviewInput in;
        in.name = pathToUtf8(pathFromUtf8(p).filename());
        const std::string e = extensionOf(p);
        if (e == ".mgl" || e == ".json") loadPlanFile(p, seed, in);
        else loadMidiFile(p, in);
        inputs.push_back(std::move(in));
    }
    return orch::toJson(orch::labelPreviews(inputs, seed));
}

}  // namespace

void addPreviewOutcomesCommand(Registry& r) {
    CommandRow row{"preview outcomes",
                   "label several previews (plans or MIDI files) against the first one that has notes: identical (no heard difference), changed (and in "
                   "what), silent, or unavailable with its reason; names the bars another engine played; writes nothing",
                   nullptr, false, {0, 1, 2, 7}, cmdPreviewOutcomes};
    CatalogInfo& c = row.catalog;
    c.params = schemaOf(R"json({"type": "object", "additionalProperties": false, "required": ["input"], "properties": {
        "input": {"type": "array", "items": {"type": "string", "minLength": 1, "maxLength": 4096}, "description": "a preview, 2 to 32 times: a plan (.mgl, .json), made with --seed (default 1), or a MIDI file (.mid, .midi)"}}})json");
    c.output = schemaOf(R"json({"type": "object", "required": ["schema", "seed", "previews", "summary", "text"],
        "description": "also reference, always present: number of the preview the others are compared with, counted from 1, or null when none has notes", "properties": {
        "schema": {"type": "string", "enum": ["mg.preview.outcomes/1"]},
        "seed": {"type": "integer"},
        "previews": {"type": "array", "items": {"type": "object", "description": "name, kind (plan, midi), label (reference, identical, changed, silent, unavailable), notes (heard notes), group (number of its distinct output), changed_in (notes, tempo, programs, controllers), metadata_differs, refusal (code, message) and engines (track, declared, swaps with the bars another engine played or that are silent)"}},
        "summary": {"type": "object", "description": "previews per label, distinct_outputs, and insufficient: fewer than two previews are neither unavailable nor silent"},
        "text": {"type": "string", "description": "one line per preview"}}})json");
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "preview", "outcomes", "--input", "{outdir}/a.mid", "--json"}, 2, "one preview cannot be compared with anything"},
                  {{"studio", "preview", "outcomes", "--input", "{outdir}/missing-a.mid", "--input", "{outdir}/missing-b.mid", "--json"}, 0, "files that cannot be read are labelled unavailable"}};
    row.songOptional = true;
    row.inputIsFile = true;
    row.printsText = true;
    r.add(std::move(row));
}

}  // namespace mg::studio
