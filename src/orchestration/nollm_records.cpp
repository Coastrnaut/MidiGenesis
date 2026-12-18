// MG-3674 amendment 002: nollm conformance records. See include/midigenesis/orchestration/nollm_records.h.
#include "midigenesis/orchestration/nollm_records.h"

#include <cstdint>
#include <filesystem>
#include <vector>

#include "midigenesis/core/build_provenance.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/orchestration/factory_provenance.h"
#include "midigenesis/orchestration/factory_record.h"

namespace mg::orch::nollm {
namespace fs = std::filesystem;
namespace frec = mg::factory;

namespace {
Status writeOnce(const fs::path& path, const std::string& bytes) {
    std::error_code ec;
    if (fs::exists(path, ec)) return Status::fail("nollm.records", pathToUtf8(path) + " exists; a record is written once");
    return midi::writeFileAtomic(pathToUtf8(path), std::vector<std::uint8_t>(bytes.begin(), bytes.end()));
}
}  // namespace

Json conformanceHeader(const RecordsInput& in, const Json& c, int cell) {
    const std::string sha = c["sha256"].asString();
    Json h = Json::parse(R"({"schema":"mg.factory.song/2","purpose":"conformance","mock":true,
        "build":{"gated":false},"prompt":{"schema":"mg.factory.prompt/1"},
        "arm":{"label":"nollm conformance","route":"none","model":"none","effort":"default","tools":"none"},
        "protocol_sha256":null,"consent":"none: no send"})").value();
    h["run_id"] = "nollm:" + in.manifestSha256;
    h["cell"] = static_cast<std::int64_t>(cell);
    h["build"]["version"] = thisBuild().engineVersion;
    h["build"]["commit"] = thisBuild().sourceCommit;
    h["build"]["binary_sha256"] = in.binarySha256;
    const std::string seed = c["chart_seed"].isString() ? c["chart_seed"].asString() : in.manifest["seed"].asString();
    h["brief"] = JsonObject{{"sha256", Json(sha)}, {"seed", Json(seed)}};
    h["prompt"]["sha256"] = sha;
    h["fixture"] = JsonObject{{"id", c["fixture"]}, {"file", c["file"]},
                              {"class", Json(c["class"].isString() ? c["class"].asString() : std::string("mixed"))},
                              {"sha256", Json(sha)}, {"manifest_sha256", Json(in.manifestSha256)},
                              {"generator_sha256", in.manifest["generator"]["sha256"]}};
    return h;
}

Result<int> writeRecords(const RecordsInput& in) {
    using R = Result<int>;
    std::map<std::string, Json> rows;
    for (const auto& r : in.run["rows"].asArray()) rows[r["fixture"].asString()] = r;
    int n = 0;
    for (const auto& c : in.manifest["charts"].asArray()) {
        const std::string fixture = c["fixture"].asString();
        auto fail = [&](const std::string& why) { return R::fail("nollm.records", fixture + ": " + why); };
        const auto row = rows.find(fixture);
        const auto chart = in.charts.find(c["file"].asString());
        if (row == rows.end() || chart == in.charts.end()) return fail("no run row or chart");
        ++n;
        const fs::path dir = pathFromUtf8(in.outDir) / "songs" / pathFromUtf8(fixture);
        const std::string chartSha = sha256Hex(chart->second);
        const Json conformance(JsonObject{{"outcomes_sha256", in.run["outcomes_sha256"]}, {"run_sha256", Json(in.runSha256)},
                                          {"report_sha256", Json(sha256Hex(row->second.dump()))}});
        Json header = conformanceHeader(in, c, n);
        header["conformance"] = conformance;
        if (auto h = frec::writeHeader(pathToUtf8(dir), header); !h.ok()) return fail(h.error().code + " " + h.error().message);
        if (auto st = writeOnce(dir / "chart.mgchart", chart->second); !st.ok()) return fail(st.error().message);
        std::string midiSha;
        const Json& file = row->second["build"]["file"];
        if (file.isString()) {
            const auto m = in.files.find(file.asString());
            if (m == in.files.end()) return fail("the run names " + file.asString() + " but did not write it");
            if (auto st = writeOnce(dir / "song.mid", m->second); !st.ok()) return fail(st.error().message);
            midiSha = sha256Hex(m->second);
        }
        const Json prov = provenance::buildConformance({fixture, chartSha, midiSha, conformance});
        const std::string provText = prov.dump(1) + "\n";
        if (auto st = writeOnce(dir / "provenance.json", provText); !st.ok()) return fail(st.error().message);
        auto step = [&](const std::string& name, const std::string& f, const std::string& input, const std::string& output,
                        const std::string& why, bool first) -> Status {
            frec::EventInput e;
            e.kind = "step";
            e.authorKind = "tool";
            e.author = "nollm";
            e.authorVersion = in.engine;
            e.reason = why;
            e.files = {f};
            Json d = Json::object();
            d["name"] = name;
            d["input_sha256"] = input;
            d["output_sha256"] = output;
            if (first) d["trace"] = JsonObject{{"state", Json("none")}};  // MG-3689 FR-007: no edit, so no trace
            e.data = d;
            auto r = frec::appendEvent(pathToUtf8(dir), e);
            if (!r.ok()) return r.error();
            return okStatus();
        };
        if (auto st = step("chart", "chart.mgchart", chartSha, chartSha, "the conformance fixture, as generated", true); !st.ok())
            return fail(st.error().code + " " + st.error().message);
        if (!midiSha.empty())
            if (auto st = step("midi", "song.mid", chartSha, midiSha, "the product chart builder (nollm run export)", false); !st.ok())
                return fail(st.error().code + " " + st.error().message);
        if (auto st = step("provenance", "provenance.json", midiSha.empty() ? chartSha : midiSha, sha256Hex(provText),
                           "MG-3686 forward provenance, no send", false);
            !st.ok())
            return fail(st.error().code + " " + st.error().message);
    }
    return n;
}
}  // namespace mg::orch::nollm
