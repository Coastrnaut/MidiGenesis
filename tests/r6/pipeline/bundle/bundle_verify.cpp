// MG-970 (Round 7 HB): governance.r6_bundle_verify, converted from tests/r6/pipeline/bundle/test_bundle_verify.py.
// `mg_evidence bundle verify|write` as subprocesses: an untouched bundle verifies; a changed run-folder byte changes the
// content root; a changed, removed or added zip entry and an edited content root are each named with outcome
// bundle_mismatch (exit 5, MG-5170); a missing path or a file that is not a zip exits 3, a zip without bundle-manifest.json 5,
// no bundle argument 2; an empty folder or a file path does not bundle (3); odd files are kept byte for byte. The
// planted zips are written with the test-only tests/r6/hb/hb_zip writer.
// Assertion ids: specs/970-mg-970-convert-bundle-cleanroom-selfcheck/evidence/map-test_bundle_verify.md.
//   mg_core_tests r6_bundle_verify --mg-evidence EXE --midigenesis EXE --studio-core EXE --python EXE --source DIR
#include "files.h"
#include "hb_evidence.h"
#include "hb_zip.h"
#include "mg_temp_dir.h"
#include "mg_test_main.h"
#include "report.h"

#include <functional>
#include <system_error>

namespace {

namespace fs = std::filesystem;
using hb::Bins;

struct Rewrite {
    std::string change;                               // entry to change
    std::function<std::string(std::string)> how;      // its new bytes
    std::string drop;                                 // entry to drop
    std::string add;                                  // entry to add ("planted\n")
};

// A copy of a bundle zip with one entry changed, dropped or added (test_bundle_verify.rewrite).
void rewrite(const fs::path& src, const fs::path& dst, const Rewrite& w) {
    const auto a = hb::zip::read(src);
    std::vector<hb::zip::Entry> out;
    for (auto e : a.entries) {
        if (e.name == w.drop) continue;
        if (!w.change.empty() && e.name == w.change) e.data = w.how(e.data);
        out.push_back(e);
    }
    if (!w.add.empty()) {
        hb::zip::Entry e;
        e.name = w.add;
        e.data = "planted\n";
        e.externalAttr = 0600u << 16;
        out.push_back(e);
    }
    mgh::writeBytes(dst, hb::zip::write(out));
}

std::string replaceFirst(std::string s, const std::string& from, const std::string& to) {
    const auto at = s.find(from);
    if (at != std::string::npos) s.replace(at, from.size(), to);
    return s;
}

// bundle-manifest.json with its content_root set to 64 zeros (the old harness re-dumped the parsed object; only the
// root value matters to the verdict).
std::string zeroRoot(const std::string& d) {
    const std::string key = "\"content_root\"";
    auto at = d.find(key);
    if (at == std::string::npos) return d;
    at = d.find('"', d.find(':', at + key.size()));
    const auto end = d.find('"', at + 1);
    std::string s = d;
    s.replace(at + 1, end - at - 1, std::string(64, '0'));
    return s;
}

bool hasMismatch(const hb::EvidenceRun& v, const std::string& path, const std::string& reason) {
    mgh::JsonValue want = hb::jobject();
    want.members["path"] = hb::jstring(path);
    want.members["reason"] = hb::jstring(reason);
    if (const auto* ms = v.doc.find("mismatches"))
        for (const auto& m : ms->items)
            if (mgh::canonical(m) == mgh::canonical(want)) return true;
    return false;
}

void verifyCases(mgh::Report& rep, const Bins& bins, const fs::path& tmp) {
    const fs::path run = tmp / "fixture-run";
    std::error_code ec;
    fs::copy(bins.source / "tests/r6/pipeline/bundle/fixture-run", run, fs::copy_options::recursive, ec);
    const auto first = hb::runEvidence(bins, {"bundle", "write", run.string()}, {}, tmp, 300);
    const fs::path z = run / "bundle.zip";
    std::string exits;  // test_bundle_verify.verify: every verify call's exit code against the wanted one
    auto verify = [&](const fs::path& path, int want) {
        const auto v = hb::runEvidence(bins, {"bundle", "verify", path.string()}, {}, tmp, 300);
        if (v.code() != want)
            exits += "verify " + path.filename().string() + ": exit " + std::to_string(v.code()) + ", want " +
                     std::to_string(want) + ": " + v.brief() + "; ";
        return v;
    };
    rep.check(verify(z, 0).str("outcome") == "verified", "BVF-002", "untouched bundle not verified");
    const fs::path plan = run / "plan.json";
    mgh::writeBytes(plan, replaceFirst(hb::readText(plan), "\"E81\"", "\"E82\""));
    const auto changed = hb::runEvidence(bins, {"bundle", "write", run.string(), "--out", (tmp / "changed.zip").string()},
                                         {}, tmp, 300);
    rep.check(!first.str("content_root").empty() && changed.str("content_root") != first.str("content_root"), "BVF-003",
              "a changed content byte left the content root unchanged");
    struct Case {
        std::string label;
        Rewrite w;
        std::string path, reason;
    };
    const std::vector<Case> cases = {
        {"changed", {"content/plan.json", [](std::string d) { return replaceFirst(d, "run", "rUn"); }, "", ""},
         "content/plan.json", "sha256"},
        {"removed", {"", {}, "content/E-81/result.json", ""}, "content/E-81/result.json", "missing"},
        {"added", {"", {}, "", "content/extra.txt"}, "content/extra.txt", "unlisted"},
        {"root", {"bundle-manifest.json", zeroRoot, "", ""}, "content_root", "root"},
    };
    std::string wrong;
    for (const auto& c : cases) {
        const fs::path dst = tmp / (c.label + ".zip");
        rewrite(z, dst, c.w);
        const auto v = verify(dst, 5);
        if (v.str("outcome") != "bundle_mismatch" || !hasMismatch(v, c.path, c.reason))
            wrong += c.label + ": " + v.str("outcome") + " " + v.brief() + "; ";
    }
    rep.check(wrong.empty(), "BVF-004", wrong);
    verify(tmp / "absent.zip", 3);
    mgh::writeBytes(tmp / "text.zip", "not a zip\n");
    verify(tmp / "text.zip", 3);
    rewrite(z, tmp / "nomanifest.zip", {"", {}, "bundle-manifest.json", ""});
    verify(tmp / "nomanifest.zip", 5);
    rep.check(exits.empty(), "BVF-001", exits);
    const auto usage = hb::runEvidence(bins, {"bundle", "verify"}, {}, tmp, 300);
    rep.check(usage.code() == 2, "BVF-005", "verify without a bundle is not a usage error: " + usage.brief());
    // spec edge cases: an empty folder and a file path are io errors; odd files are kept, never dropped
    fs::create_directories(tmp / "empty", ec);
    std::string notThree;
    for (const auto& bad : {tmp / "empty", tmp / "text.zip"}) {
        const auto b = hb::runEvidence(bins, {"bundle", "write", bad.string()}, {}, tmp, 300);
        if (b.code() != 3) notThree += "bundle " + bad.filename().string() + ": not exit 3 (" + b.brief() + "); ";
    }
    rep.check(notThree.empty(), "BVF-006", notThree);
    const fs::path odd = tmp / "odd";
    fs::create_directories(odd, ec);
    const std::string raw = std::string("\xff\xfe\x00latin\xe9\r\n", 11);
    mgh::writeBytes(odd / "blob.txt", raw);
    mgh::writeBytes(odd / "broken.json", "{not json\r\n");
    const std::string utfName = "n\xc3\xa4me.md";
    mgh::writeBytes(odd / fs::path(std::u8string(reinterpret_cast<const char8_t*>(utfName.c_str()))), "x\n");
    const auto b = hb::runEvidence(bins, {"bundle", "write", odd.string()}, {}, tmp, 300);
    if (!rep.check(b.code() == 0, "BVF-007", "bundle odd: " + b.brief())) return;
    const auto zz = hb::zip::read(odd / "bundle.zip");
    const auto* blob = zz.find("content/blob.txt");
    rep.check(blob && blob->data == raw, "BVF-008", "non-UTF-8 file not stored byte-for-byte " + zz.error);
    const auto* broken = zz.find("content/broken.json");
    rep.check(broken && broken->data == "{not json\n", "BVF-009", "unparsable JSON not kept as canonical text");
    const auto* named = zz.find("content/" + utfName);
    rep.check(named && (named->flags & 0x800), "BVF-010", "non-ASCII name stored without the UTF-8 flag");
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_bundle_verify, int argc, char** argv) {
    mgh::Report rep("r6_bundle_verify");
    const Bins bins = hb::parseBins(argc, argv);
    if (!rep.check(bins.error.empty() && !bins.mgEvidence.empty(), "BVF-000",
                   "usage: r6_bundle_verify --mg-evidence --midigenesis --studio-core --python --source (" + bins.error + ")"))
        return rep.finish();
    try {
        mgtest::ScopedTempDir dir("mg791v-");
        if (rep.check(dir.ok(), "BVF-011", "no scratch folder")) verifyCases(rep, bins, dir.path());
    } catch (const std::exception& e) {  // a crash is a failure, never an OK
        rep.check(false, "BVF-012", std::string("exception: ") + e.what());
    }
    return rep.finish();
}
