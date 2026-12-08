// MG-973 (Round 7 HB): governance.r6_lineage_check, converted from tests/r6/paper/lineage/test_lineage_check.py
// (MG-796): `lineage check` passes untouched records (`lineage_ok`) and names the table for every planted broken link
// (`lineage_broken`): a bundle without a run manifest, an edited record hash, a changed result file in a re-made
// bundle, a removed `used` relation, a run whose command lines were removed; a missing bundle or lineage folder exits
// 3. `mg_evidence lineage|bundle` run as subprocesses. Assertion ids:
// specs/973-mg-973-convert-paper-claims-lineage/evidence/map-test_lineage_check.md.
#include "lineage_common.h"
#include "mg_temp_dir.h"
#include "mg_test_main.h"
#include "report.h"

#include <algorithm>
#include <functional>

namespace {

namespace fs = std::filesystem;
using mgh::JsonValue;

struct Ctx {
    mgh::Report* rep;
    const hb::Bins* bins;
    fs::path tmp;
};

hb::EvidenceRun check(const Ctx& c, const fs::path& d, const fs::path& lineage = {}) {
    std::vector<std::string> args = {"lineage", "check", (d / "bundle.zip").string()};
    if (!lineage.empty()) {
        args.push_back("--lineage");
        args.push_back(lineage.string());
    }
    return lin::run(*c.bins, args);
}

void broken(const Ctx& c, const std::string& label, const hb::EvidenceRun& r, std::vector<std::string> wantIds,
            const std::string& reason, const char* id) {
    std::map<std::string, std::string> got;
    if (const auto* b = r.doc.find("broken"))
        for (const auto& x : b->items) got[hb::text(x.find("id"))] = hb::text(x.find("reason"));
    c.rep->check(r.code() == 0 && r.str("outcome") == "lineage_broken", "LCK-001",
                 label + ": exit " + std::to_string(r.code()) + " outcome " + r.str("outcome") + ": " + r.r.err);
    std::vector<std::string> ids;
    for (const auto& kv : got) ids.push_back(kv.first);
    std::sort(wantIds.begin(), wantIds.end());
    bool reasons = true;
    for (const auto& i : wantIds)
        if (got.count(i)) reasons = reasons && got[i].find(reason) != std::string::npos;
    std::string shown;
    for (const auto& kv : got) shown += kv.first + "=" + kv.second + "; ";
    c.rep->check(ids == wantIds && reasons, "LCK-002", label + ": broken " + shown + " want '" + reason + "'");
    c.rep->check(true, id);  // the planted case ran (one site per broken() call of the old file)
}

void edit(const fs::path& path, const std::function<void(JsonValue&)>& change) {
    JsonValue doc = lin::readJson(path);
    change(doc);
    lin::writeJson(path, doc);
}

// A bundled fixture run with its lineage written; "" or what failed (the old helper raised).
std::string fresh(const Ctx& c, const std::string& name) {
    std::string err = lin::makeRun(*c.bins, c.tmp, name);
    if (!err.empty()) return err;
    const fs::path d = c.tmp / name;
    const auto r = lin::run(*c.bins, {"lineage", "write", (d / "bundle.zip").string(), "--tables", lin::tablesList(*c.bins).string()});
    return r.code() == 0 ? std::string() : "lineage write failed: " + r.r.err;
}

std::string replaced(std::string s, const std::string& from, const std::string& to) {
    for (auto at = s.find(from); at != std::string::npos; at = s.find(from, at + to.size())) s.replace(at, from.size(), to);
    return s;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_lineage_check, int argc, char** argv) {
    mgh::Report rep("r6_lineage_check");
    const hb::Bins bins = hb::parseBins(argc, argv);
    mgtest::ScopedTempDir dir("mg796k-");
    Ctx c{&rep, &bins, dir.path()};
    if (!rep.check(bins.error.empty() && dir.ok(), "LCK-000", "usage or scratch folder: " + bins.error)) return rep.finish();
    const char* const kFresh = "LCK-003";  // the old fresh() raised when a planting failed
    std::string err = fresh(c, "ok");
    if (rep.check(err.empty(), kFresh, "fresh: " + err)) {
        const auto r = check(c, c.tmp / "ok");
        rep.check(r.code() == 0 && r.str("outcome") == "lineage_ok" && hb::text(r.doc.find("records")) == "3", "LCK-004",
                  "untouched: " + r.brief());
    }
    auto plant = [&](const std::string& name, const std::function<void(const fs::path&)>& change) {
        const std::string e = fresh(c, name);
        rep.check(e.empty(), kFresh, name + ": " + e);
        change(c.tmp / name);
        return c.tmp / name;
    };
    auto d = plant("nomanifest", [&](const fs::path& p) {
        std::error_code ec;
        fs::remove(p / "E-82" / "manifest.json", ec);
        lin::rebundle(bins, p);
    });
    broken(c, "missing manifest", check(c, d), {"T2", "E-82/primary"}, "missing E-82/manifest.json", "LCK-005");
    d = plant("edited", [&](const fs::path& p) {
        edit(p / "lineage" / "T1.prov.json", [](JsonValue& doc) {
            doc.members["entity"].members["r6:result/E-81"].members["r6:sha256"] = hb::jstring(std::string(64, '0'));
        });
    });
    broken(c, "edited record hash", check(c, d), {"T1"}, "hash", "LCK-006");
    d = plant("changed", [&](const fs::path& p) {
        const fs::path f = p / "E-81" / "result.json";
        mgh::writeBytes(f, replaced(mgh::readBytes(f), "0.42", "0.43"));
        lin::rebundle(bins, p);
    });
    broken(c, "changed result file", check(c, d), {"T1", "T2"}, "hash", "LCK-007");
    d = plant("unused", [&](const fs::path& p) {
        edit(p / "lineage" / "T1.prov.json", [](JsonValue& doc) {
            auto& used = doc.members["used"].members;
            for (auto it = used.begin(); it != used.end();)
                it = hb::text(it->second.find("prov:entity")).rfind("r6:entry/", 0) == 0 ? used.erase(it) : std::next(it);
        });
    });
    broken(c, "removed used relation", check(c, d), {"T1"}, "incomplete", "LCK-008");
    d = plant("nocmd", [&](const fs::path& p) {
        edit(p / "lineage" / "E-82__primary.prov.json", [](JsonValue& doc) {
            auto& cmds = doc.members["activity"].members["r6:run/E-82"].members["r6:commands"];
            cmds = JsonValue();
            cmds.kind = JsonValue::Kind::Array;
        });
    });
    broken(c, "run without command lines", check(c, d), {"E-82/primary"}, "incomplete", "LCK-009");
    rep.check(lin::run(bins, {"lineage", "check", (c.tmp / "absent.zip").string()}).code() == 3, "LCK-010",
              "missing bundle is not exit 3");
    rep.check(check(c, c.tmp / "ok", c.tmp / "no-lineage").code() == 3, "LCK-011", "missing lineage folder is not exit 3");
    return rep.finish();
}
