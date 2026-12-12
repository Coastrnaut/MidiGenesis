// MG-1046 (Round 8 F46 KIT-06): the kit dev corpus, the regression check, the promotion record and the grouped report.
//   kit corpus check | diff   load and validate a corpus (mg.kit.corpus/1); the change record of two versions
//   kit regress               two independent event diagnostics on a base run and a candidate run of one corpus
//   kit promote               the write-once promotion record (mg.kit.promotion/1) with evidence-level rules
//   kit report                planned units and statuses grouped by corpus id and version, never combined
// plus the shipped native operation section_sketch/1 (a deterministic melody and drum sketch from a corpus brief's
// key, mode, metre, tempo and section plan), the baseline the dev corpus runs. Qt-free, network-free, deterministic.
#pragma once

#include "../ops/registry.h"
#include "../verify/verify.h"

#include <map>
#include <optional>
#include <string>
#include <vector>

namespace mgevidence::kit::prom {

using rec::fail5;
using rec::need;
using rec::refuse7;
using ver::loadJson;

inline constexpr const char* kCorpusSchema = "mg.kit.corpus/1";
inline constexpr std::size_t kMaxCorpusBriefs = 500;

struct Corpus {
    mg::Json doc;
    std::string id, sha256;
    std::int64_t version = 0;
    std::vector<mg::Json> briefs;  // corpus order
    std::map<std::string, std::string> splitOf;  // brief id -> dev | withheld
};

// sha256 of the compact canonical JSON (sorted keys, no white space) of the corpus without its `sha256` field.
std::string corpusSha256(const mg::Json& doc);
// sha256 of one brief's compact canonical JSON.
std::string briefSha256(const mg::Json& brief);

// Loads and validates a corpus: schema, recorded sha256 (evidence.kit.corpus_hash), 1-500 briefs (corpus_size), unique
// ids (corpus_dup_id), splits dev and withheld disjoint and covering every id (corpus_split) and, when an exclusion
// file is given, no excluded name as a case-insensitive whole word in a brief (corpus_excluded). Refusals exit 7.
Corpus loadCorpus(const fs::path& file, const std::optional<fs::path>& exclusions);

// The briefs of one split, in corpus order.
std::vector<mg::Json> splitBriefs(const Corpus& c, const std::string& split);

// section_sketch/1: tracks "melody" (channel 1) and "drums" (channel 10) over the brief's section plan.
struct SketchNote {
    std::string track;  // melody | drums
    int channel = 0, key = 60, velocity = 80;
    std::int64_t start = 0, duration = 0;
};
struct Sketch {
    int num = 4, den = 4, bpm = 120;
    std::int64_t barTicks = 1920;
    std::vector<std::pair<std::int64_t, std::int64_t>> sections;  // [start, end) ticks at 480 PPQ
    std::vector<SketchNote> notes;
};
// The sketch of a brief (refuses a brief whose params are missing or out of range: evidence.kit.brief_params, exit 5).
Sketch sectionSketch(const OpContext& ctx);
std::string sketchSmf(const Sketch& s);
OpOutcome opSectionSketch(const OpContext& ctx);

// Section bounds of a brief's params at 480 PPQ (shared by the sketch and the regress diagnostics).
std::vector<std::pair<std::int64_t, std::int64_t>> sectionBounds(const mg::Json& params, std::int64_t& barTicks);

std::vector<Command> promoteCommands();  // kit corpus check, kit corpus diff, kit regress, kit promote, kit report

}  // namespace mgevidence::kit::prom
