// MG-2417 backlog.r8_144.ac02 (US2, PF-4, PF-5): with ScreenOptions::recordReferenceSet the screen report records its
// reference set: count, the sources sorted by label with provenance and version, a digest "sha256:<64 hex>" over the
// lines "label TAB provenance TAB version LF" in that order (recomputed here), the threshold and its status. The same
// run twice is equal; the sources reversed give the same digest; one reference note changed (no stated version) changes
// it; no sources give count 0 and the digest of the empty text; without the option there is no reference_set and the
// report equals the one with the option false.
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/analysis/originality_screen.h"
#include "midigenesis/core/project.h"

using namespace mg;

namespace {
int g_failures = 0;
void check(bool cond, const std::string& what) {
    if (!cond) {
        std::fprintf(stderr, "FAIL %s\n", what.c_str());
        ++g_failures;
    }
}

Composition song(const std::vector<int>& pitches) {
    Composition c;
    Track t;
    t.name = "Lead";
    t.role = TrackRole::Lead;
    Tick at = 0;
    for (int p : pitches) {
        Note n;
        n.start = at;
        n.duration = 240;
        n.pitch = p;
        n.velocity = 90;
        t.notes.push_back(n);
        at += 240;
    }
    c.tracks.push_back(t);
    return c;
}

analysis::ScreenSource source(const std::string& label, const std::string& provenance, const Composition& c, const std::string& version = {}) {
    analysis::ScreenSource s;
    s.label = label;
    s.provenance = provenance;
    s.lines = analysis::screenLinesOf(c);
    s.version = version;
    return s;
}

// The content version as the report defines it: "line" then "pitch start duration" per note, per line.
std::string contentVersion(const analysis::ScreenSource& s) {
    std::string text;
    for (const auto& l : s.lines) {
        text += "line\n";
        for (const auto& n : l.melody)
            text += std::to_string(n.pitch) + " " + std::to_string(n.start) + " " + std::to_string(n.duration) + "\n";
    }
    return "sha256:" + sha256Hex(text);
}

Json report(const Composition& cand, const std::vector<analysis::ScreenSource>& sources, bool record) {
    analysis::ScreenOptions o;
    o.recordReferenceSet = record;
    auto r = analysis::originalityScreenJson(cand, sources, analysis::kScreenDefaultThreshold, false, o);
    check(r.ok(), "the screen runs");
    return r.ok() ? r.value() : Json();
}
}  // namespace

MG_TEST_MAIN(mg2417_reference_set_check) {
    const Composition cand = song({60, 62, 64, 65, 67, 69, 71, 72});
    const Composition refA = song({72, 74, 76, 79, 81, 79, 76, 74});
    const Composition refB = song({55, 59, 62, 59, 55, 50, 55, 59});
    const auto zed = source("zed", "original", refA);
    const auto alpha = source("alpha", "approved:mg2417-fixture", refB, "v3");
    const std::vector<analysis::ScreenSource> two = {zed, alpha};

    const Json r = report(cand, two, true);
    const Json& set = r["reference_set"];
    check(set.isObject() && set["count"].asInt() == 2, "reference_set with count 2");
    check(set["sources"].size() == 2 && set["sources"].asArray()[0]["label"].asString() == "alpha" &&
              set["sources"].asArray()[1]["label"].asString() == "zed",
          "the sources sorted by label");
    check(set["sources"].asArray()[0]["provenance"].asString() == "approved:mg2417-fixture" &&
              set["sources"].asArray()[0]["version"].asString() == "v3" &&
              set["sources"].asArray()[1]["version"].asString() == contentVersion(zed),
          "provenance and version (stated, else the content sha256)");
    const std::string want = "sha256:" + sha256Hex("alpha\tapproved:mg2417-fixture\tv3\nzed\toriginal\t" + contentVersion(zed) + "\n");
    check(set["digest"].asString() == want, "the digest over the sorted lines, got " + set["digest"].asString());
    check(set["threshold"].asDouble() == analysis::kScreenDefaultThreshold && set["threshold_status"].asString() == "uncalibrated",
          "threshold 0.35, uncalibrated");

    check(report(cand, two, true).dump() == r.dump(), "the same run twice is equal");
    const Json reversed = report(cand, {alpha, zed}, true);
    check(reversed["reference_set"]["digest"].asString() == want, "the sources reversed give the same digest (PF-4)");

    Composition changed = refA;
    changed.tracks[0].notes[3].pitch += 1;
    const Json moved = report(cand, {source("zed", "original", changed), alpha}, true);
    check(moved["reference_set"]["digest"].asString() != want, "one reference note changed changes the digest (PF-5)");

    const Json empty = report(cand, {}, true);
    check(empty["reference_set"]["count"].asInt() == 0 && empty["reference_set"]["digest"].asString() == "sha256:" + sha256Hex(""),
          "no sources: count 0 and the digest of the empty text");

    const Json off = report(cand, two, false);
    analysis::ScreenOptions defaults;
    auto plain = analysis::originalityScreenJson(cand, two, analysis::kScreenDefaultThreshold, false, defaults);
    check(!off.contains("reference_set") && plain.ok() && plain->dump() == off.dump(), "without the option: no reference_set, the report unchanged");

    if (g_failures) {
        std::fprintf(stderr, "mg2417_reference_set_check: %d failure(s)\n", g_failures);
        return 1;
    }
    std::printf("mg2417_reference_set_check: OK\n");
    return 0;
}
