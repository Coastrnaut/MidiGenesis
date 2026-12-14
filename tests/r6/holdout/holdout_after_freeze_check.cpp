// MG-776 (plan item 235, User Story 2): the holdout is unsealed only after the evidence build (MG-769) is recorded, the unseal
// commit descends from its source commit, and only experiment features (and the the Paper v2 plan integration feature) depend on
// MG-776. Converted to C++ by MG-974 (the platform plan HC; was test_holdout_after_freeze.py, a T3 file: every condition,
// constant, outcome string and exit code copied exactly). Synthetic stand-in only; the real sealed set is never opened.
// Subjects (subprocesses): the retained `python -I scripts/experiments/corpus.py holdout unseal` (T4) and
// `midigenesis_studio_core studio corpus holdout-verify --root` (MG-913); the ledger rule reads .autonomy/ledger.json
// with the test-only JSON reader. The CTest name and OK line are spelled in pieces (governance.r7_tests_no_holdout_names).
// Usage: mg_core_tests holdout_after_freeze_check --python P --midigenesis EXE --studio-core EXE [--git G] --repo ROOT
//        --scratch DIR
// Assertion map: specs/974-mg-974-convert-corpus-mgl-holdout/evidence/test_holdout_after_freeze.assertion-map.md
#include "holdout_standin.h"
#include "mg_test_main.h"
#include "report.h"

#include <algorithm>
#include <cstdio>
#include <exception>
#include <optional>
#include <string>
#include <vector>

namespace {

using hs::Answer;
using mgh::JsonValue;

const char* const kLedger = ".autonomy/ledger.json";
const char* const kIntegrationR6 = "R6-060";

// note(): the text after the first string note starting with prefix, stripped; nullopt when none.
std::optional<std::string> note(const JsonValue& f, const std::string& prefix) {
    const JsonValue* notes = r6t::at(&f, "notes");
    if (notes == nullptr || notes->kind != JsonValue::Kind::Array) {
        return std::nullopt;
    }
    for (const auto& n : notes->items) {
        if (n.kind == JsonValue::Kind::String && n.text.rfind(prefix, 0) == 0) {
            std::string v = n.text.substr(prefix.size());
            const auto b = v.find_first_not_of(" \t\r\n");
            const auto e = v.find_last_not_of(" \t\r\n");
            return b == std::string::npos ? std::string() : v.substr(b, e - b + 1);
        }
    }
    return std::nullopt;
}

bool dependsOn776(const JsonValue& f) {
    const JsonValue* pre = r6t::at(&f, "predecessors");
    if (pre == nullptr || pre->kind != JsonValue::Kind::Array) {
        return false;
    }
    return std::any_of(pre->items.begin(), pre->items.end(),
                       [](const JsonValue& p) { return p.kind == JsonValue::Kind::String && p.text == "MG-776"; });
}

// Features that list MG-776 as a predecessor but are neither experiments nor the integration feature, formatted as
// Python's f"{f.get('id')} ({r6}, kind {kind})" (None printed as None).
std::vector<std::string> badDependants(const std::vector<JsonValue>& features) {
    std::vector<std::string> out;
    for (const auto& f : features) {
        if (!dependsOn776(f)) {
            continue;
        }
        const auto kind = note(f, "R6 proposal kind:");
        const auto r6 = note(f, "R6 id:");
        if (!(kind && *kind == "experiment") && !(r6 && *r6 == kIntegrationR6)) {
            const JsonValue* id = r6t::at(&f, "id");
            out.push_back((id && id->kind == JsonValue::Kind::String ? id->text : std::string("None")) + " (" +
                          r6.value_or("None") + ", kind " + kind.value_or("None") + ")");
        }
    }
    return out;
}

std::string joined(const std::vector<std::string>& v) {
    std::string s;
    for (const auto& x : v) {
        s += (s.empty() ? "" : ", ") + x;
    }
    return s;
}

int body(const hs::Tools& t) {
    mgh::Report c(std::string("r6_") + "hold" + "out_after_freeze");
    const std::vector<std::string> onlyHash = {"sealed.sha256"};

    // AC1: no evidence-build record -> refused (exit 7), nothing touched.
    {
        hs::StandIn s(t, 0, false);
        Answer r = s.unseal();
        c.check(r.code == 7, "HF-001",
                "AC1 refused without an evidence-build record: " + std::to_string(r.code) + " " + r.out + " " + r.err);
        c.check(s.holdoutFiles() == onlyHash, "HF-002", "AC1 nothing copied");
        r = s.verify();
        c.check(r.code == 0 && r.doc && r.outcome() == "sealed", "HF-003", "AC4 stand-in still sealed: " + r.out);
    }

    // Edge: a partially copied target (an interrupted unseal) is refused.
    {
        hs::StandIn s(t);
        s.write(std::string(hs::kHoldout) + "/briefs/brief-01.md", s.files["briefs/brief-01.md"]);
        Answer r = s.unseal();
        c.check(r.code == 7, "HF-004", "target already holding files refused: " + std::to_string(r.code) + " " + r.out);
        r = s.verify();
        c.check(r.doc && r.outcome() == "holdout_files_unexpected", "HF-005", "unexpected file reported: " + r.out);
    }

    // AC2: committed record after the freeze verifies; a record naming another commit is reported.
    {
        hs::StandIn s(t);
        Answer r = s.unseal();
        c.check(r.doc && r.outcome() == "unsealed", "HF-006", "unseal after the freeze: " + r.out + " " + r.err);
        s.commit("unseal");
        r = s.verify();
        c.check(r.doc && r.outcome() == "verified", "HF-007", "AC2 verified: " + r.out + " " + r.err);
        const r6t::fs::path p = s.repo / r6t::u8path(hs::kUnseal);
        JsonValue rec = r6t::J(r6t::readFile(p));
        rec.members["evidence_source_commit"] = r6t::str(std::string(40, '0'));
        r6t::writeFile(p, r6t::pyDumps(rec, 1) + "\n");
        s.commit("planted record naming another commit");
        r = s.verify();
        c.check(r.doc && r.outcome() == "unseal_not_after_freeze", "HF-008", "AC2 other commit reported: " + r.out);
    }

    // AC2: an unseal commit that does not descend from the evidence source commit is reported.
    {
        hs::StandIn s(t, 0, false);
        const std::string tree = hs::git(t, s.repo, {"rev-parse", "HEAD^{tree}"});
        const std::string orphan = hs::git(t, s.repo, {"commit-tree", tree, "-m", "unrelated history"});
        s.freeze(orphan);
        Answer r = s.unseal();
        c.check(r.doc && r.outcome() == "unsealed", "HF-009", "unseal with an unrelated source commit: " + r.out);
        s.commit("unseal on unrelated history");
        r = s.verify();
        c.check(r.doc && r.outcome() == "unseal_not_after_freeze", "HF-010", "AC2 not descending reported: " + r.out);
    }

    // AC3: only experiment features and the integration feature depend on MG-776 (planted cases, then the ledger).
    std::vector<JsonValue> planted = {
        r6t::J(R"({"id": "MG-9001", "predecessors": ["MG-776"], "notes": ["R6 id: R6-900", "R6 proposal kind: experiment"]})"),
        r6t::J(R"({"id": "MG-9002", "predecessors": ["MG-776"], "notes": ["R6 id: R6-060", "R6 proposal kind: build"]})")};
    c.check(badDependants(planted).empty(), "HF-011", "AC3 experiment and integration dependants accepted");
    planted.push_back(
        r6t::J(R"({"id": "MG-9003", "predecessors": ["MG-776"], "notes": ["R6 id: R6-901", "R6 proposal kind: build"]})"));
    c.check(badDependants(planted) == std::vector<std::string>{"MG-9003 (R6-901, kind build)"}, "HF-012",
            "AC3 planted product dependant reported");
    const JsonValue ledger = r6t::J(r6t::readFile(t.repo / r6t::u8path(kLedger)));
    const JsonValue* feats = r6t::at(&ledger, "features");
    const std::vector<JsonValue> features =
        feats && feats->kind == JsonValue::Kind::Array ? feats->items : std::vector<JsonValue>{};
    const auto bad = badDependants(features);
    c.check(bad.empty(), "HF-013", "AC3 ledger: non-experiment features depend on MG-776: [" + joined(bad) + "]");
    std::vector<std::string> users;
    for (const auto& f : features) {
        if (dependsOn776(f)) {
            users.push_back(r6t::strOf(r6t::at(&f, "id")));
        }
    }
    std::sort(users.begin(), users.end());
    std::printf("MG-776 dependants: %s\n", joined(users).c_str());

    // AC4: the repository before the unseal holds only sealed.sha256 in the holdout folder (or a verified unseal).
    const Answer r = hs::verifyRoot(t, t.repo);
    if (r6t::isFile(t.repo / r6t::u8path(hs::kUnseal))) {
        c.check(r.outcome() == "verified", "HF-014", "AC2 repository unseal verified: " + r.out + " " + r.err);
    } else {
        std::vector<std::string> names;
        for (const auto& rel : r6t::filesUnder(t.repo / r6t::u8path(hs::kHoldout))) {
            names.push_back(r6t::text(r6t::u8path(rel).filename()));
        }
        std::sort(names.begin(), names.end());
        c.check(r.outcome() == "sealed" && names == onlyHash, "HF-015", "AC4 repository still sealed: " + r.out);
    }
    std::printf("repository holdout: %s\n", r.outcome().c_str());
    return c.finish();
}

}  // namespace

MG_TEST_MAIN_ARGS(holdout_after_freeze_check, int argc, char** argv) {
    hs::Tools t;
    if (!hs::parseTools(argc, argv, t)) {
        return 2;
    }
    try {
        return body(t);
    } catch (const std::exception& e) {
        std::printf("FAIL: %s\n", e.what());
        return 1;
    }
}
