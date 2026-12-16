// MG-739 (R6-172) governance.r6_mgl_mine_diagnostics: the MGL diagnostic taxonomy of the recorded attempts on the
// planted fixture root (taxonomy_fixture: every loader record counted once (with diagnostics, without, unreadable) plus
// the P1 rows; turn kinds and next-turn dispositions; registry join and the unregistered block; byte-identical reruns
// equal to the committed taxonomy.json; --check; a missing listed source refused with nothing written).
// Converted to C++ by MG-974 (the platform plan HC; was test_mine_diagnostics.py). Subject: `midigenesis_studio_core studio
// corpus taxonomy` and `studio corpus read` (MG-913, the owners after G6), run as subprocesses; JSON read with the
// test-only reader. Exit 0 only when every check passes (the CTest has no pass pattern; the OK line is printed anyway).
// `--write` regenerates the committed taxonomy.json from a fresh planted root (a tool mode, never run by CTest).
// Usage: mg_core_tests mine_diagnostics_check STUDIO_EXE REPO_ROOT WORK_DIR [--write]
// Assertion map: specs/974-mg-974-convert-corpus-mgl-holdout/evidence/test_mine_diagnostics.assertion-map.md
#include "mg_test_main.h"
#include "r6_test_util.h"
#include "report.h"
#include "taxonomy_fixture.h"

#include <cstdio>
#include <exception>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace {

namespace fs = std::filesystem;
using mgh::JsonValue;
using r6t::at;

struct Ctx {
    std::string exe;
    fs::path repo;
    fs::path work;
};

long long sumMembers(const JsonValue* o) {
    long long n = 0;
    if (o != nullptr && o->kind == JsonValue::Kind::Object) {
        for (const auto& [k, v] : o->members) {
            n += static_cast<long long>(r6t::numOf(&v, 0));
        }
    }
    return n;
}

long long numL(const JsonValue* v) { return static_cast<long long>(r6t::numOf(v, -1)); }

const JsonValue* codeRow(const JsonValue* list, const std::string& code) {
    if (list == nullptr || list->kind != JsonValue::Kind::Array) {
        return nullptr;
    }
    for (const auto& c : list->items) {
        if (r6t::isStr(at(&c, "code"), code)) {
            return &c;
        }
    }
    return nullptr;
}

// doc(): the taxonomy written to out/t.json and out/t.md, read back.
std::optional<JsonValue> doc(mgh::Report& c, const fs::path& root, const fs::path& out, const Ctx& x) {
    std::error_code ec;
    fs::create_directories(out, ec);
    const r6t::Studio s =
        r6t::studio(x.exe, tax::args(root, {"--json-out", r6t::text(out / "t.json"), "--md", r6t::text(out / "t.md")}));
    c.check(s.ok() && s.proc.code == 0, "TX-001", "taxonomy run: " + s.proc.err);
    return r6t::parse(r6t::readFile(out / "t.json"));
}

int body(const Ctx& x) {
    mgh::Report c("r6_mgl_mine_diagnostics");
    const fs::path committed = x.repo / "tests" / "r6" / "mgl" / "taxonomy" / "taxonomy.json";

    {  // test_every_record_counted (US1-1, SC-001)
        const fs::path tmp = r6t::freshDir(x.work, "every");
        const fs::path root = tax::makeRoot(tmp / "root");
        const auto d = doc(c, root, tmp / "out", x);
        const JsonValue* rec = d ? at(&*d, "records") : nullptr;
        const r6t::Studio rd = r6t::studio(
            x.exe, {"corpus", "read", "--root", r6t::text(root), "--sources", r6t::text(root / "sources.json")});
        const long long loader = numL(at(rd.result(), "count"));
        c.equal(numL(at(rec, "loader_records")), loader, "TX-002");
        c.equal(numL(at(rec, "total")), loader + 2, "TX-003");
        c.equal(sumMembers(at(rec, "by_class")), numL(at(rec, "total")), "TX-004");
        c.check(r6t::sameJson(at(rec, "by_class"), R"({"with_diagnostics": 4, "without_diagnostics": 7, "unreadable": 1})"),
                "TX-005", "by_class");
        c.check(r6t::sameJson(at(rec, "unreadable"), R"(["stage:MG-642:fixture:S2"])"), "TX-006", "unreadable list");
        c.equal(numL(at(rec, "uncoded_error_strings")), 1LL, "TX-007");
        bool sums = true;
        for (const char* key : {"by_source", "by_grade", "by_provider"}) {
            long long n = 0;
            const JsonValue* o = at(rec, key);
            if (o != nullptr && o->kind == JsonValue::Kind::Object) {
                for (const auto& [k, v] : o->members) {
                    n += sumMembers(&v);
                }
            }
            sums = sums && n == numL(at(rec, "total"));
        }
        c.check(sums, "TX-008", "by_source/by_grade/by_provider sum to the total");
        c.check(at(at(rec, "by_grade"), "unbindable:status_failed") != nullptr, "TX-009",
                "unbindable records are read and counted");
        c.equal(numL(at(at(at(rec, "by_grade"), "unbindable:status_failed"), "with_diagnostics")), 1LL, "TX-010");
    }

    {  // test_turns_and_removal (US1-2)
        const fs::path tmp = r6t::freshDir(x.work, "turns");
        const auto d = doc(c, tax::makeRoot(tmp / "root"), tmp / "out", x);
        const JsonValue* codes = d ? at(&*d, "codes") : nullptr;
        const JsonValue* gate = codeRow(codes, "lint.range.role_gate");
        c.check(r6t::sameJson(at(gate, "first"), R"({"claude": 1})"), "TX-011", "gate first");
        c.check(r6t::sameJson(at(gate, "repair"), R"({"local": 1})"), "TX-012", "gate repair");
        c.check(numL(at(gate, "removed")) == 1 && numL(at(gate, "kept")) == 0 && numL(at(gate, "no_next_turn")) == 1,
                "TX-013", "gate removed/kept/no_next_turn");
        c.check(r6t::numOf(at(gate, "removal_rate")) == 1.0 && numL(at(gate, "n_removal")) == 1, "TX-014",
                "gate removal_rate/n_removal");
        const JsonValue* tok = codeRow(codes, "mgl.parse.unexpected_token");
        c.check(r6t::sameJson(at(tok, "first"), "{}") && r6t::sameJson(at(tok, "repair"), R"({"local": 1})"), "TX-015",
                "token first/repair");
        c.check(r6t::isNull(at(tok, "removal_rate")), "TX-016", "token removal_rate is null");
        c.equal(numL(at(tok, "n_removal")), 0LL, "TX-017");
        const JsonValue* dup = codeRow(codes, "mgl.sem.duplicate_name");
        c.check(r6t::sameJson(at(dup, "repair"), R"({"local": 3})") && numL(at(dup, "occurrences")) == 3 &&
                    numL(at(dup, "no_next_turn")) == 3,
                "TX-018", "duplicate repair/occurrences/no_next_turn");
        c.check(codeRow(codes, "gen.bad_range") == nullptr, "TX-019", "a bracketed tag is message text");
        c.check(codeRow(codes, "bench.real.invalid_plan") == nullptr, "TX-020", "a wrapper prefix is not a code");
        c.check(codeRow(codes, "lint.names.duplicate") == nullptr, "TX-021", "rulesRun names are not diagnostics");
    }

    {  // test_registry_join (US1-3, US1-4, SC-004)
        const fs::path tmp = r6t::freshDir(x.work, "registry");
        const fs::path root = tax::makeRoot(tmp / "root");
        const auto d = doc(c, root, tmp / "out", x);
        const JsonValue* codes = d ? at(&*d, "codes") : nullptr;
        const JsonValue* gate = codeRow(codes, "lint.range.role_gate");
        c.check(r6t::isStr(at(gate, "stage"), "lint") && r6t::isStr(at(gate, "production"), "track_item") &&
                    r6t::isStr(at(gate, "family"), "lint.range"),
                "TX-022", "gate stage/production/family");
        c.check(r6t::isStr(at(codeRow(codes, "mgl.parse.unexpected_token"), "family"), "mgl.parse"), "TX-023", "parse family");
        std::set<std::string> reg;
        const auto regDoc = r6t::parse(r6t::readFile(root / "registry.json"));
        if (const JsonValue* rc = regDoc ? at(&*regDoc, "codes") : nullptr) {
            for (const auto& r : rc->items) {
                reg.insert(r6t::strOf(at(&r, "code")));
            }
        }
        bool subset = codes != nullptr;
        if (codes != nullptr) {
            for (const auto& r : codes->items) {
                subset = subset && reg.count(r6t::strOf(at(&r, "code"))) == 1;
            }
        }
        c.check(subset, "TX-024", "every code is registered");
        const JsonValue* un = d ? at(&*d, "unregistered") : nullptr;
        std::vector<std::string> unCodes;
        if (un != nullptr && un->kind == JsonValue::Kind::Array) {
            for (const auto& r : un->items) {
                unCodes.push_back(r6t::strOf(at(&r, "code")));
            }
        }
        c.check(unCodes == std::vector<std::string>{"lint.zz.not_registered"}, "TX-025", "the unregistered block");
        const JsonValue* zz = codeRow(un, "lint.zz.not_registered");
        bool noJoin = true;
        for (const char* k : {"stage", "production", "severity", "family"}) {
            noJoin = noJoin && zz != nullptr && at(zz, k) == nullptr;
        }
        c.check(noJoin, "TX-026", "no registry fields on an unregistered code");
        c.equal(numL(at(zz, "removed")), 1LL, "TX-027");
        c.check(d && at(at(&*d, "families"), "lint.zz") == nullptr, "TX-028", "no family for the unregistered code");
        const std::string md = r6t::readFile(tmp / "out" / "t.md");
        const auto cut = md.find("## Unregistered codes");
        c.check(cut != std::string::npos && r6t::contains(md.substr(cut), "`lint.zz.not_registered`"), "TX-029",
                "the markdown lists the unregistered code");
    }

    {  // test_deterministic_and_committed (US1-5, SC-002)
        const fs::path tmp = r6t::freshDir(x.work, "determinism");
        const fs::path root = tax::makeRoot(tmp / "root");
        const fs::path out = tmp / "out";
        doc(c, root, out, x);
        const std::string t1 = r6t::readFile(out / "t.json");
        const std::string m1 = r6t::readFile(out / "t.md");
        const fs::path other = tax::makeRoot(tmp / "root2");
        const r6t::Studio s =
            r6t::studio(x.exe, tax::args(other, {"--json-out", r6t::text(out / "u.json"), "--md", r6t::text(out / "u.md")}));
        c.check(s.ok() && s.proc.code == 0, "TX-030", "second root: " + s.proc.err);
        c.check(t1 == r6t::readFile(out / "u.json") && m1 == r6t::readFile(out / "u.md") && !t1.empty(), "TX-031",
                "two independent roots give byte-identical outputs");
        c.check(t1 == r6t::lf(r6t::readFile(committed)), "TX-032",
                "taxonomy.json is stale: mg_core_tests mine_diagnostics_check STUDIO REPO WORK --write");
        const std::vector<std::string> chk = {"--json-out", r6t::text(out / "t.json"), "--md", r6t::text(out / "t.md"), "--check"};
        r6t::Studio k = r6t::studio(x.exe, tax::args(root, chk));
        c.check(k.ok() && k.proc.code == 0 && r6t::isStr(at(k.result(), "outcome"), "equal") &&
                    r6t::sameJson(at(k.result(), "differing_files"), "[]"),
                "TX-033", "--check equal");
        r6t::writeFile(out / "t.md", "changed\n");
        k = r6t::studio(x.exe, tax::args(root, chk));
        c.check(r6t::isStr(at(k.result(), "outcome"), "differs"), "TX-034", "--check after a change: differs");
        c.check(r6t::sameJson(at(k.result(), "differing_files"), R"(["t.md"])"), "TX-035", "the differing file is named");
    }

    {  // test_missing_source_refused (US1-6)
        const fs::path tmp = r6t::freshDir(x.work, "missing");
        const fs::path root = tax::makeRoot(tmp / "root");
        std::error_code ec;
        fs::remove(root / "ev" / "MG-201" / "session.json", ec);
        const fs::path out = tmp / "out";
        fs::create_directories(out, ec);
        const r6t::Studio s = r6t::studio(x.exe, tax::args(root, {"--json-out", r6t::text(out / "t.json")}));
        c.check(!s.ok() && s.proc.code == 5, "TX-036", "missing source refused: exit " + std::to_string(s.proc.code));
        c.check(s.errorCode().rfind("studio.validation.corpus", 0) == 0, "TX-037", "refusal code: " + s.errorCode());
        c.check(r6t::filesUnder(out).empty(), "TX-038", "nothing written");
    }
    return c.finish();
}

int writeCommitted(const Ctx& x) {
    const fs::path tmp = r6t::freshDir(x.work, "write");
    const r6t::Studio s = r6t::studio(
        x.exe, tax::args(tax::makeRoot(tmp / "root"),
                         {"--json-out", r6t::text(x.repo / "tests" / "r6" / "mgl" / "taxonomy" / "taxonomy.json"), "--overwrite"}));
    r6t::removeTree(tmp);
    std::printf("%s\n", s.ok() ? "taxonomy.json written" : s.errorMessage().c_str());
    return s.ok() ? 0 : 1;
}

}  // namespace

MG_TEST_MAIN_ARGS(mine_diagnostics_check, int argc, char** argv) {
    if (argc < 4) {
        std::printf("usage: mg_core_tests mine_diagnostics_check STUDIO_EXE REPO_ROOT WORK_DIR [--write]\n");
        return 2;
    }
    Ctx x{argv[1], r6t::u8path(argv[2]), r6t::u8path(argv[3])};
    try {
        if (argc == 5 && std::string(argv[4]) == "--write") {
            return writeCommitted(x);
        }
        const int rc = body(x);
        if (rc == 0) {
            r6t::removeTree(x.work);
        }
        return rc;
    } catch (const std::exception& e) {
        std::printf("FAIL: %s\nr6_mgl_mine_diagnostics: FAILED\n", e.what());
        return 1;
    }
}
