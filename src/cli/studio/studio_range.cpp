// `studio range variants|screen|build` (MG-3706): the damaging-edit variants of a MIDI list (analysis/edit_operators.h),
// the aggregate metric screen and the one-sided range profile builder (analysis/range_profile.h). Songless, offline, no
// provider. Outputs are diagnostics: "outside the human range of transcriptions in this genre; not a quality measure".
// Contract: specs/3706-mg-3706-cross-genre-chart-profile/contracts/cli.md. Exit codes: 0 written, 2 usage
// (studio.usage.range), 3 (studio.io.range), 5 (range.statistics_field, range.declaration, range.screen_pins,
// studio.validation.list), 7 (range.declaration_late, range.genre_ineligible, range.too_few_terms, studio.output.exists).
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "studio_core.h"

#include "midigenesis/analysis/edit_operators.h"
#include "midigenesis/analysis/metrics_batch.h"
#include "midigenesis/analysis/range_gate.h"
#include "midigenesis/analysis/range_profile.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"

namespace mg::studio {

namespace {

namespace fs = std::filesystem;

Result<Json> usage(const std::string& why) { return Result<Json>::fail("studio.usage.range", why); }

Result<std::string> readText(const std::string& path, const std::string& what) {
    std::ifstream f(pathFromUtf8(path), std::ios::binary);
    if (!f) return Result<std::string>::fail("studio.io.range", "cannot read the " + what + " " + path);
    std::ostringstream o;
    o << f.rdbuf();
    return o.str();
}

std::vector<std::string> splitComma(const std::string& s) {
    std::vector<std::string> out;
    std::size_t start = 0;
    for (;;) {
        const auto c = s.find(',', start);
        out.push_back(s.substr(start, c == std::string::npos ? std::string::npos : c - start));
        if (c == std::string::npos) break;
        start = c + 1;
    }
    return out;
}

std::string text(const Json& p, const char* key) { return p[key].isString() ? p[key].asString() : std::string(); }

std::vector<std::string> many(const Json& v) {
    std::vector<std::string> out;
    if (v.isString()) out.push_back(v.asString());
    if (v.isArray())
        for (const auto& x : v.asArray()) out.push_back(x.asString());
    return out;
}

Result<Json> cmdVariants(Invocation& inv) {
    const Json& p = inv.params;
    if (text(p, "list").empty() || text(p, "out").empty() || text(p, "seeds").empty())
        return usage("give --list LIST, --seeds 1,2,3 and --out DIR");
    analysis::VariantBatch batch;
    for (const auto& s : splitComma(text(p, "seeds"))) {
        if (s.empty() || s.size() > 6 || s.find_first_not_of("0123456789") != std::string::npos) return usage("--seeds takes whole numbers, comma separated");
        batch.seeds.push_back(std::stoi(s));
    }
    const std::string ops = text(p, "ops").empty() ? "C0,C1,C2,C3,C4,C5,C6,C7,C8,C9,C10" : text(p, "ops");
    for (const auto& o : splitComma(ops)) {
        const auto op = analysis::parseEditOperator(o);
        if (!op) return usage("--ops names C0..C10, comma separated");
        batch.ops.push_back(*op);
    }
    if (!text(p, "genre_median").empty()) {
        try {
            std::size_t used = 0;
            batch.genreMedian = std::stod(text(p, "genre_median"), &used);
            if (used != text(p, "genre_median").size()) return usage("--genre-median takes a number");
        } catch (...) {
            return usage("--genre-median takes a number");
        }
    }
    if (std::find(batch.ops.begin(), batch.ops.end(), 10) != batch.ops.end() && !batch.genreMedian)
        return usage("C10 needs --genre-median G (the genre's lead median pitch P50)");
    if (!text(p, "jobs").empty()) {
        const std::string j = text(p, "jobs");
        batch.jobs = j.size() <= 2 && j.find_first_not_of("0123456789") == std::string::npos ? std::stoi(j) : 0;
        if (batch.jobs < 1 || batch.jobs > 16) return usage("--jobs takes a whole number from 1 to 16");
    }
    auto listText = readText(text(p, "list"), "list");
    if (!listText) return listText.error();
    std::error_code ec;
    const fs::path listFolder = fs::absolute(pathFromUtf8(text(p, "list")), ec).parent_path();
    auto entries = analysis::parseBatchList(listText.value(), listFolder);
    if (!entries) return Result<Json>::fail("studio.validation.list", entries.error().message);
    for (const auto& e : entries.value()) batch.paths.push_back(pathToUtf8(e.path));
    if (!text(p, "lead_lane_from").empty()) {
        auto mapText = readText(text(p, "lead_lane_from"), "lead map");
        if (!mapText) return mapText.error();
        auto map = analysis::parseLeadMap(mapText.value(), entries.value());
        if (!map) return Result<Json>::fail("studio.validation.list", map.error().message);
        for (const auto& e : entries.value())
            if (auto it = map.value().find(e.text); it != map.value().end()) batch.leadNames[pathToUtf8(e.path)] = it->second;
    }
    const fs::path dir = pathFromUtf8(text(p, "out"));
    if (!fs::is_directory(dir, ec)) return Result<Json>::fail("studio.io.range", "the output folder does not exist: " + text(p, "out"));
    const fs::path table = dir / "variants.tsv";
    if (fs::exists(table, ec) && !p["overwrite"].asBool())
        return Result<Json>::fail("studio.output.exists", "the variant table already exists and was not changed; pass --overwrite to replace it");
    inv.alsoReads.insert(inv.alsoReads.end(), batch.paths.begin(), batch.paths.end());
    if (auto kept = inv.keepInputs({pathToUtf8(table)}); !kept.ok()) return kept.error();  // MG-4917
    const auto rows = analysis::makeVariants(batch);
    const auto variantFile = [&](const analysis::VariantRow& r) {
        return dir / r.sourceSha256 / (analysis::editOperatorName(r.op) + "-s" + std::to_string(r.seed) + ".mid");
    };
    // MG-4917: every refusal before the first write. A file that already holds the variant is left alone.
    std::set<const analysis::VariantRow*> inPlace;
    for (const auto& r : rows) {
        if (r.result.status != "ok") continue;
        const fs::path file = variantFile(r);
        if (!fs::exists(file, ec)) continue;
        const auto now = midi::readFileBytes(pathToUtf8(file));
        if (now.ok() && now.value() == r.result.bytes) {
            inPlace.insert(&r);
            continue;
        }
        if (auto kept = inv.keepInputs({pathToUtf8(file)}); !kept.ok()) return kept.error();
        if (!p["overwrite"].asBool())
            return Result<Json>::fail("studio.output.exists", "a file with other content has the name of a variant and was not changed: " + pathToUtf8(file) +
                                                                  "; nothing was written; pass --overwrite to replace it");
    }
    std::uint64_t written = 0, eligible = 0, failed = 0, noLead = 0;
    for (const auto& r : rows) {
        if (r.result.status == "failed") ++failed;
        if (r.result.status == "no_lead") ++noLead;
        if (r.result.status != "ok") continue;
        eligible += r.result.eligible ? 1 : 0;
        if (!inPlace.count(&r)) {
            fs::create_directories(dir / r.sourceSha256, ec);
            auto st = midi::writeFileAtomic(pathToUtf8(variantFile(r)), r.result.bytes);
            if (!st) return Result<Json>::fail("studio.io.range", "cannot write a variant: " + st.error().message);
        }
        ++written;
    }
    const std::string tableText = analysis::variantsTable(rows, batch.genreMedian);
    auto st = writeTextAtomic(pathToUtf8(table), tableText, false);
    if (!st) return Result<Json>::fail("studio.io.range", "cannot write variants.tsv: " + st.error().message);
    Json j = Json::object();
    j["schema"] = analysis::kRangeVariantsSchema;
    j["rows"] = Json(static_cast<std::uint64_t>(rows.size()));
    j["written"] = Json(written);
    j["eligible"] = Json(eligible);
    j["failed"] = Json(failed);
    j["no_lead"] = Json(noLead);
    j["table_sha256"] = sha256Hex(tableText);
    j["interpretation"] = analysis::kRangeDisclaimer;
    return j;
}

// SET=FILE pairs of --scored and --variants.
Result<std::map<std::string, std::string>> pairs(const Json& v, const char* option) {
    std::map<std::string, std::string> out;
    for (const auto& s : many(v)) {
        const auto eq = s.find('=');
        if (eq == std::string::npos || eq == 0 || eq + 1 == s.size())
            return Result<std::map<std::string, std::string>>::fail("studio.usage.range", std::string("--") + option + " takes SET=FILE");
        out[s.substr(0, eq)] = s.substr(eq + 1);
    }
    return out;
}

Result<Json> cmdScreen(Invocation& inv) {
    const Json& p = inv.params;
    const bool prototype = (p["prototype"].isBool() && p["prototype"].asBool()) || p["prototype"].asString() == "true";
    for (const char* k : {"declaration", "statistics", "genre", "e41", "out"})
        if (text(p, k).empty()) return usage("give --declaration, --statistics, --genre, --e41 and --out");
    if (prototype && (p.contains("determinism") || p.contains("scored")))
        return usage("--prototype takes no --determinism or --scored (S4 and S5 are not run)");
    if (!prototype)
        for (const char* k : {"determinism", "determinism_rerun"})
            if (text(p, k).empty())
                return usage("give --determinism, --determinism-rerun, --scored SET=TABLE and --variants SET=LIST (or --prototype)");
    auto scored = pairs(p["scored"], "scored");
    if (!scored) return scored.error();
    auto variants = pairs(p["variants"], "variants");
    if (!variants) return variants.error();
    if (!prototype && scored.value().empty()) return usage("give at least one --scored SET=TABLE with its --variants SET=LIST");
    analysis::ScreenInput in;
    in.prototype = prototype;
    in.genre = text(p, "genre");
    for (auto [key, field] : std::vector<std::pair<const char*, std::string*>>{{"declaration", &in.declarationText}, {"statistics", &in.statisticsText}, {"e41", &in.e41Text}}) {
        auto t = readText(text(p, key), key);
        if (!t) return t.error();
        *field = t.value();
    }
    if (!prototype) {
    auto d1 = readText(text(p, "determinism"), "determinism run");
    if (!d1) return d1.error();
    auto d2 = readText(text(p, "determinism_rerun"), "determinism rerun");
    if (!d2) return d2.error();
    auto t1 = analysis::readMetricsTable(d1.value());
    if (!t1) return t1.error();
    auto t2 = analysis::readMetricsTable(d2.value());
    if (!t2) return t2.error();
    in.determinism1 = std::move(t1).take();
    in.determinism2 = std::move(t2).take();
    in.determinismSha256 = sha256Hex(sha256Hex(d1.value()) + sha256Hex(d2.value()));
    }
    for (const auto& [set, file] : scored.value()) {
        const auto vf = variants.value().find(set);
        if (vf == variants.value().end()) return usage("--scored " + set + " has no --variants " + set);
        auto st = readText(file, "scored table");
        if (!st) return st.error();
        auto vt = readText(vf->second, "variant list");
        if (!vt) return vt.error();
        auto table = analysis::readMetricsTable(st.value());
        if (!table) return table.error();
        auto list = analysis::readVariantsList(vt.value());
        if (!list) return list.error();
        in.sets.push_back({set, std::move(table).take(), std::move(list).take(), sha256Hex(st.value()), sha256Hex(vt.value())});
    }
    auto record = analysis::rangeScreenRecord(in);
    if (!record) return record.error();
    auto written = inv.writeOutput(text(p, "out"), record.value(), "json");
    if (!written) return written;
    Json j = Json::parse(record.value()).value();
    Json r = Json::object();
    r["schema"] = analysis::kRangeScreenSchema;
    r["genre"] = in.genre;
    r["kept_order"] = j["kept_order"];
    if (j.contains("no_profile")) r["no_profile"] = j["no_profile"];
    r["out"] = written.value();
    r["interpretation"] = analysis::kRangeDisclaimer;
    return r;
}

Result<Json> cmdBuild(Invocation& inv) {
    const Json& p = inv.params;
    for (const char* k : {"declaration", "statistics", "screen", "e41", "genre", "out"})
        if (text(p, k).empty()) return usage("give --declaration, --statistics, --screen, --e41, --genre and --out");
    analysis::RangeBuildInput in;
    in.genre = text(p, "genre");
    for (auto [key, field] : std::vector<std::pair<const char*, std::string*>>{{"declaration", &in.declarationText}, {"statistics", &in.statisticsText},
                                                                             {"screen", &in.screenText}}) {
        auto t = readText(text(p, key), key);
        if (!t) return t.error();
        *field = t.value();
    }
    auto e41 = readText(text(p, "e41"), "E-41 file");
    if (!e41) return e41.error();
    in.e41Sha256 = sha256Hex(e41.value());
    if (p.contains("term_cap")) {  // amendment 15: 8 (primary range-<genre>) or 16 (candidate range-<genre>-c16)
        const std::string cap = p["term_cap"].isNumber() ? std::to_string(p["term_cap"].asInt()) : p["term_cap"].asString();
        if (cap != "8" && cap != "16") return usage("--term-cap takes 8 or 16");
        in.termCap = std::stoi(cap);
    }
    auto doc = analysis::buildRangeProfile(in);
    if (!doc) return doc.error();
    auto written = inv.writeOutput(text(p, "out"), doc.value(), "json");
    if (!written) return written;
    auto profile = analysis::readRangeProfileDocument(doc.value());
    Json r = Json::object();
    r["schema"] = analysis::kRangeProfileSchema;
    r["version"] = profile ? profile.value().version : std::string();
    r["name"] = profile ? profile.value().name : std::string();
    r["profile_sha256"] = sha256Hex(doc.value());
    r["terms"] = Json(static_cast<std::uint64_t>(profile ? profile.value().sides.size() : 0));
    r["gated"] = false;  // MG-3707 decides; until then the profile is never an optimisation target (range.not_gated)
    r["out"] = written.value();
    r["interpretation"] = analysis::kRangeDisclaimer;
    return r;
}

Json schemaOf(const char* t) {
    auto j = Json::parse(t);
    return j.ok() ? j.value() : Json();
}

CatalogInfo catalog(const char* params, const char* output, const char* description, std::vector<CatalogExample> examples) {
    CatalogInfo c;
    c.params = schemaOf(params);
    c.output = schemaOf(output);
    c.output["description"] = description;
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = std::move(examples);
    return c;
}

}  // namespace

namespace {

// `studio range gate` (MG-3707): the section 9 damaging-edit gate of one profile document over the three check sets.
Result<Json> cmdGate(Invocation& inv) {
    const Json& p = inv.params;
    for (const char* k : {"profile_file", "date", "out"})
        if (text(p, k).empty()) return usage("give --profile-file, --set funk200=VARIANTS,TABLE (and industrial96, lakh0), --date and --out");
    std::map<std::string, std::pair<std::string, std::string>> sets;
    for (const auto& s : many(p["set"])) {
        const auto eq = s.find('='), comma = s.find(',', eq == std::string::npos ? 0 : eq);
        if (eq == std::string::npos || comma == std::string::npos || eq == 0 || comma + 1 >= s.size())
            return usage("--set takes NAME=VARIANTS,TABLE");
        sets[s.substr(0, eq)] = {s.substr(eq + 1, comma - eq - 1), s.substr(comma + 1)};
    }
    for (const char* need : {"funk200", "industrial96", "lakh0"})
        if (!sets.count(need)) return usage(std::string("the gate needs --set ") + need + "=VARIANTS,TABLE (all three sets)");
    if (auto kept = inv.keepInputs({text(p, "out")}); !kept.ok()) return kept.error();  // MG-4917: before the long reading
    auto doc = readText(text(p, "profile_file"), "profile");
    if (!doc) return doc.error();
    auto profile = analysis::readRangeProfileDocument(doc.value());
    if (!profile) return profile.error();
    analysis::GateInput in;
    in.profile = profile.value();
    in.profileResource = text(p, "profile_resource");
    in.dateUtc = text(p, "date");
    in.agreement = p.contains("agreement") ? text(p, "agreement") : std::string("not run");
    if (p.contains("coverage")) {
        auto c = readText(text(p, "coverage"), "coverage");
        if (!c) return c.error();
        auto cj = Json::parse(c.value());
        if (!cj.ok()) return Result<Json>::fail("range.table", "the coverage file is not JSON");
        in.coverage = cj.value();
    }
    for (const auto& [name, files] : sets) {
        auto vt = readText(files.first, "variant list of " + name);
        if (!vt) return vt.error();
        auto st = readText(files.second, "scored table of " + name);
        if (!st) return st.error();
        auto list = analysis::readVariantsList(vt.value());
        if (!list) return list.error();
        auto table = analysis::readMetricsTable(st.value());
        if (!table) return table.error();
        in.sets.push_back({name, std::move(table).take(), std::move(list).take(), sha256Hex(st.value()), sha256Hex(vt.value())});
    }
    auto record = analysis::rangeGateRecord(in);
    if (!record) return record.error();
    std::string out = record.value();
    if (p.contains("append")) {  // amendment 14: the gate resource lists records in lock order
        std::string existing;
        if (fs::exists(pathFromUtf8(text(p, "append")))) {
            auto e = readText(text(p, "append"), "gate resource");
            if (!e) return e.error();
            existing = e.value();
        }
        auto appended = analysis::rangeGateAppend(existing, out, p["replace"].isBool() ? p["replace"].asBool() : p["replace"].asString() == "true");
        if (!appended) return appended.error();
        out = appended.value();
    }
    auto written = inv.writeOutput(text(p, "out"), out, "json");
    if (!written) return written;
    Json rec = Json::parse(record.value()).value();
    Json r = Json::object();
    r["schema"] = analysis::kRangeGateSchema;
    r["profile"] = rec["profile"];
    r["profile_sha256"] = rec["profile_sha256"];
    r["robustness"] = rec["robustness"];
    r["verdict"] = rec["verdict"];
    r["agreement"] = rec["agreement"];
    r["failures"] = rec["failures"];
    r["out"] = written.value();
    return r;
}

}  // namespace

void addRangeCommands(Registry& r) {
    CommandRow variants{"range variants", "damaging-edit variants C0-C10 of a MIDI list on the lead lane (MG-3706)", nullptr, false,
                        {0, 1, 2, 3, 5, 7}, cmdVariants};
    variants.catalog = catalog(R"json({"type": "object", "additionalProperties": false, "required": ["list", "seeds", "out"], "properties": {
        "list": {"type": "string", "minLength": 1, "description": "text file naming one MIDI file per line (relative to the list's folder)"},
        "lead_lane_from": {"type": "string", "minLength": 1, "description": "FILE<TAB>TRACK NAME lines naming a file's lead lane; else the declared rule"},
        "seeds": {"type": "string", "pattern": "^[0-9]{1,6}(,[0-9]{1,6})*$", "description": "seeds, comma separated"},
        "ops": {"type": "string", "description": "operators C0..C10, comma separated (default all)"},
        "genre_median": {"type": "string", "description": "G, the genre's lead median pitch P50 (required by C10)"},
        "out": {"type": "string", "minLength": 1, "description": "existing output folder"},
        "jobs": {"type": "string", "pattern": "^[0-9]{1,2}$", "description": "threads, 1 to 16"},
        "overwrite": {"type": "boolean", "description": "replace an existing variants.tsv, and variant files with other content"}}})json",
                               R"json({"type": "object", "required": ["schema", "rows", "written", "eligible", "failed", "no_lead", "table_sha256", "interpretation"], "properties": {
        "schema": {"type": "string", "enum": ["mg.range_variants/1"]}, "rows": {"type": "integer"}, "written": {"type": "integer"},
        "eligible": {"type": "integer"}, "failed": {"type": "integer"}, "no_lead": {"type": "integer"}, "table_sha256": {"type": "string"},
        "interpretation": {"type": "string"}}})json",
                               "mg.range_variants/1 counts: variant files under OUT/<source sha256>/ and OUT/variants.tsv",
                               {{{"studio", "range", "variants", "--list", "{song}", "--out", "{outdir}", "--json"}, 2,
                                 "without --seeds the command is refused with studio.usage.range"}});
    variants.songOptional = true;
    variants.valueOptions = {"list", "lead-lane-from", "seeds", "ops", "genre-median", "jobs"};
    r.add(std::move(variants));

    CommandRow screen{"range screen", "aggregate metric screen of one genre for a range profile (MG-3706)", nullptr, false, {0, 1, 2, 3, 5, 7}, cmdScreen};
    screen.catalog = catalog(R"json({"type": "object", "additionalProperties": false,
        "required": ["declaration", "statistics", "genre", "e41", "out"], "properties": {
        "prototype": {"type": "boolean", "description": "S4 and S5 not run; the record and its profiles are marked prototype and never lock"},
        "declaration": {"type": "string", "minLength": 1, "description": "mg.range_declaration/1 file"},
        "statistics": {"type": "string", "minLength": 1, "description": "MG-3705 genre statistics file"},
        "genre": {"type": "string", "minLength": 1, "description": "genre label"},
        "e41": {"type": "string", "minLength": 1, "description": "E-41 metric card results"},
        "determinism": {"type": "string", "minLength": 1, "description": "first metrics batch run of the determinism files"},
        "determinism_rerun": {"type": "string", "minLength": 1, "description": "second metrics batch run of the same files"},
        "scored": {"type": "array", "maxItems": 16, "items": {"type": "string", "minLength": 3, "maxLength": 4096}, "description": "SET=TABLE metrics batch table of a set's variants (repeatable)"},
        "variants": {"type": "array", "maxItems": 16, "items": {"type": "string", "minLength": 3, "maxLength": 4096}, "description": "SET=LIST variants.tsv of the same set (repeatable)"},
        "out": {"type": "string", "minLength": 1, "description": "the screen record to write"},
        "overwrite": {"type": "boolean", "description": "replace an existing record"}}})json",
                             R"json({"type": "object", "required": ["schema", "genre", "kept_order", "out", "interpretation"], "properties": {
        "schema": {"type": "string", "enum": ["mg.range_screen/1"]}, "genre": {"type": "string"}, "kept_order": {"type": "array", "items": {"type": "string"}},
        "no_profile": {"type": "string"}, "out": {"type": "object"}, "interpretation": {"type": "string"}}})json",
                             "the written mg.range_screen/1 record's kept metrics (aggregate only)",
                             {{{"studio", "range", "screen", "--genre", "Rock", "--out", "{outdir}/screen.json", "--json"}, 2,
                               "without the declaration and statistics the command is refused with studio.usage.range"}});
    screen.songOptional = true;
    screen.valueOptions = {"declaration", "statistics", "genre", "e41", "determinism", "determinism-rerun", "scored", "variants"};
    screen.flags = {"prototype"};
    r.add(std::move(screen));

    CommandRow build{"range build", "one-sided range profile of one genre from its screen record (MG-3706)", nullptr, false, {0, 1, 2, 3, 5, 7}, cmdBuild};
    build.catalog = catalog(R"json({"type": "object", "additionalProperties": false, "required": ["declaration", "statistics", "screen", "e41", "genre", "out"], "properties": {
        "declaration": {"type": "string", "minLength": 1, "description": "mg.range_declaration/1 file"},
        "statistics": {"type": "string", "minLength": 1, "description": "MG-3705 genre statistics file"},
        "screen": {"type": "string", "minLength": 1, "description": "mg.range_screen/1 record of the genre"},
        "e41": {"type": "string", "minLength": 1, "description": "E-41 metric card results the screen used"},
        "genre": {"type": "string", "minLength": 1, "description": "genre label"},
        "term_cap": {"type": "integer", "enum": [8, 16], "description": "8: the primary range-<genre> (default); 16: the candidate range-<genre>-c16 (amendment 15)"},
        "out": {"type": "string", "minLength": 1, "description": "the profile to write"},
        "overwrite": {"type": "boolean", "description": "replace an existing profile"}}})json",
                            R"json({"type": "object", "required": ["schema", "version", "profile_sha256", "terms", "gated", "out", "interpretation"], "properties": {
        "schema": {"type": "string", "enum": ["mg.range_profile/1"]}, "version": {"type": "string"}, "profile_sha256": {"type": "string"},
        "terms": {"type": "integer"}, "gated": {"type": "boolean"}, "out": {"type": "object"}, "interpretation": {"type": "string"}}})json",
                            "the written mg.range_profile/1 document's version, sha256 and term count; never gated here",
                            {{{"studio", "range", "build", "--genre", "Rock", "--out", "{outdir}/profile.json", "--json"}, 2,
                              "without the declaration, statistics and screen the command is refused with studio.usage.range"}});
    build.songOptional = true;
    build.valueOptions = {"declaration", "statistics", "screen", "e41", "genre", "term-cap"};
    r.add(std::move(build));

    CommandRow gate{"range gate", "section 9 damaging-edit gate of a range profile over funk200, industrial96 and lakh0 (MG-3707)", nullptr, false,
                    {0, 1, 2, 3, 5, 7}, cmdGate};
    gate.catalog = catalog(R"json({"type": "object", "additionalProperties": false, "required": ["profile_file", "set", "date", "out"], "properties": {
        "profile_file": {"type": "string", "minLength": 1, "description": "the mg.range_profile/1 document to gate"},
        "profile_resource": {"type": "string", "minLength": 1, "description": "the embedded resource id the record locks (default analysis.profile.<name>)"},
        "set": {"type": "array", "maxItems": 16, "items": {"type": "string", "minLength": 3, "maxLength": 8192}, "description": "NAME=VARIANTS,TABLE for funk200, industrial96 and lakh0 (repeatable; all three required)"},
        "agreement": {"type": "string", "enum": ["not run", "pass", "fail"], "description": "the listening agreement result (default not run)"},
        "coverage": {"type": "string", "minLength": 1, "description": "the coverage block (aggregates only)"},
        "date": {"type": "string", "pattern": "^[0-9]{4}-[0-9]{2}-[0-9]{2}", "description": "the record date (the lock date when it passes)"},
        "append": {"type": "string", "minLength": 1, "description": "the gate resource to append the record to (lock order); the result goes to --out"},
        "replace": {"type": "boolean", "description": "replace a passing record of the same profile sha256 (a new agreement result)"},
        "out": {"type": "string", "minLength": 1, "description": "the record (or the appended resource) to write"},
        "overwrite": {"type": "boolean", "description": "replace an existing output"}}})json",
                           R"json({"type": "object", "required": ["schema", "profile", "profile_sha256", "robustness", "verdict", "agreement", "failures", "out"], "properties": {
        "schema": {"type": "string", "enum": ["mg.range_gate/1"]}, "profile": {"type": "string"}, "profile_sha256": {"type": "string"},
        "robustness": {"type": "string"}, "verdict": {"type": "string"}, "agreement": {"type": "string"}, "failures": {"type": "array", "items": {"type": "object"}},
        "out": {"type": "object"}}})json",
                           "the written mg.range_gate/1 record's verdict, agreement and failures (aggregates only)",
                           {{{"studio", "range", "gate", "--date", "2026-12-20", "--out", "{outdir}/gate.json", "--json"}, 2,
                             "without the profile and the three sets the command is refused with studio.usage.range"}});
    gate.songOptional = true;
    gate.valueOptions = {"profile-file", "profile-resource", "set", "agreement", "coverage", "date", "append"};
    gate.flags = {"replace"};
    r.add(std::move(gate));
}

}  // namespace mg::studio
