// MG-3708: evidence.groove_reference. A synthetic info.csv, synthetic kit songs (saved as projects) and planted part-mode
// tables run through `mg_evidence groove-reference list|stats`: counts, quantiles, drummer medians, the funk 200 shares,
// the descriptive block, the privacy scan and a byte-identical rerun. Usage: mg_evidence_groove_reference_test WORK
#include "canonjson.h"
#include "cli.h"
#include "files.h"

#include "midigenesis/core/project.h"

#include <cmath>
#include <iostream>
#include <string>
#include <vector>

using namespace mgevidence;

namespace {

int failures = 0;
void check(bool good, const std::string& what) {
    if (good) return;
    ++failures;
    std::cout << "FAIL: " << what << "\n";
}

int run(std::vector<std::string> words, std::string& text) {
    std::string error;
    words.push_back("--json");
    const int exit = runCli(words, text, error);
    if (exit != 0) std::cout << "exit " << exit << ": " << text << error << "\n";
    return exit;
}

// Eight 4/4 bars at 125 qpm: kick on 1 and 3 (10 ms late), snare on 2 and 4 (one ghost per bar), eighth hats.
mg::Composition kit() {
    mg::Composition c;
    c.timeMap = mg::TimeMap(480);
    c.timeMap.setTempo(0, 125.0);
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Kit";
    t.channel = 9;
    t.role = mg::TrackRole::Drums;
    auto add = [&](mg::Tick s, int pitch, int vel) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = s;
        n.duration = 60;
        n.pitch = pitch;
        n.velocity = vel;
        t.notes.push_back(n);
    };
    for (int bar = 0; bar < 8; ++bar) {
        const mg::Tick s = bar * 1920;
        add(s + 10, 36, 110);
        add(s + 960 + 10, 36, 110);
        add(s + 480, 38, 100);
        add(s + 1440, 38, 100);
        add(s + 1200, 38, 30);
        for (int e = 0; e < 8; ++e) add(s + e * 240, 42, 60 + 5 * e);
    }
    t.sortEvents();
    c.tracks.push_back(t);
    return c;
}

std::string metricsHeader() {
    std::string h = "file\tsha256\tscorer_sha256\tlead_track\tpart\twindow\twindow_start_bar\tnotes\tdropped_notes\trow_status";
    for (const char* m : {"rhythm.syncopation", "rhythm.onset_entropy", "rhythm.lhl_syncopation", "rhythm.pattern_similarity",
                          "rhythm.groove_consistency", "rhythm.density_consistency", "rhythm.meter_coherence", "rhythm.diversity",
                          "rhythm.measured_swing_ratio"})
        h += std::string("\t") + m;
    return h + "\n";
}
std::string row(const std::string& file, const std::string& window, const std::string& status, const std::string& sync) {
    std::string r = file + "\t" + std::string(64, 'a') + "\t" + std::string(64, 'b') + "\t\tdrums\t" + window + "\t0\t10\t" +
                    (status == "ok" ? "1" : "") + "\t" + status + "\t" + sync;
    for (int i = 0; i < 8; ++i) r += "\t";
    return r + "\n";
}

double at(const mg::Json& j, std::initializer_list<const char*> path) {
    const mg::Json* p = &j;
    for (const char* k : path) p = &(*p)[k];
    return p->isNumber() ? p->asDouble() : std::nan("");
}

}  // namespace

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cout << "usage: mg_evidence_groove_reference_test WORK\n";
        return 2;
    }
    const fs::path work = pathFromUtf8(argv[1]);
    std::error_code ec;
    fs::remove_all(work, ec);
    fs::create_directories(work / "data" / "d1", ec);
    fs::create_directories(work / "data" / "d2", ec);
    const auto song = kit();
    for (const char* f : {"d1/f1.mgproj", "d2/f2.mgproj", "d2/s1.mgproj"}) check(mg::saveProject(pathToUtf8(work / "data" / f), song).ok(), f);
    writeBytes(work / "data" / "info.csv",
               "drummer,session,id,style,bpm,beat_type,time_signature,midi_filename,audio_filename,duration,split\n"
               "drummer1,drummer1/session1,drummer1/session1/1,funk/groove1,125,beat,4-4,d1/f1.mgproj,x.wav,10,train\n"
               "drummer1,drummer1/session1,drummer1/session1/2,funk/groove1,125,fill,4-4,d1/fill.mgproj,x.wav,10,train\n"
               "drummer2,drummer2/session1,drummer2/session1/1,funk,125,beat,4-4,d2/f2.mgproj,x.wav,10,train\n"
               "drummer2,drummer2/session1,drummer2/session1/2,soul/groove3,125,beat,4-4,d2/s1.mgproj,x.wav,10,train\n"
               "drummer1,drummer1/eval_session,drummer1/eval_session/1,funk/groove1,125,beat,4-4,d1/e.mgproj,x.wav,10,test\n"
               "drummer2,drummer2/session1,drummer2/session1/3,latin,125,beat,4-4,d2/l.mgproj,x.wav,10,train\n");
    std::string text;
    const std::string list = pathToUtf8(work / "data" / "list.tsv"), counts = pathToUtf8(work / "counts.json");
    check(run({"groove-reference", "list", "--info", pathToUtf8(work / "data" / "info.csv"), "--out", list, "--counts", counts}, text) == 0, "list runs");
    const auto listText = readBytes(pathFromUtf8(list)).value_or("");
    check(listText.find("d1/f1.mgproj\tdrummer1\tfunk\n") != std::string::npos && listText.find("d2/s1.mgproj\tdrummer2\tsoul\n") != std::string::npos,
          "list names the funk and soul beats with drummer and style");
    check(listText.find("e.mgproj") == std::string::npos && listText.find("fill.mgproj") == std::string::npos && listText.find("l.mgproj") == std::string::npos,
          "eval files, fills and other styles are not listed");
    const auto c = parseJson(readBytes(pathFromUtf8(counts)).value_or(""));
    check(c.has_value(), "counts parse");
    if (c) {
        check(at(*c, {"eval_excluded"}) == 1 && at(*c, {"listed"}) == 3, "counts: 1 eval excluded, 3 listed");
        check(at(*c, {"drummers", "drummer1", "beats"}) == 1 && at(*c, {"drummers", "drummer1", "fills"}) == 1 &&
                  at(*c, {"drummers", "drummer1", "fill_beat_ratio"}) == 1 && at(*c, {"drummers", "drummer2", "beats"}) == 3,
              "counts per drummer and the fill/beat ratio");
        check(at(*c, {"styles", "funk", "beats"}) == 2 && at(*c, {"styles", "funk", "fills"}) == 1 && at(*c, {"styles", "funk", "info_beats"}) == 3 &&
                  at(*c, {"styles", "funk", "eval_beats_excluded"}) == 1 && at(*c, {"styles", "funk", "beats_by_drummer", "drummer2"}) == 1,
              "counts per style: info beats, eval excluded, listed, per drummer");
    }
    // Planted tables: Groove funk syncopation 1, 2, 3 (f1) and 4, 5 (f2); soul 10; the funk 200: 0.5, 3, 9 and a failure.
    writeBytes(work / "groove.tsv", metricsHeader() + row("d1/f1.mgproj", "0", "ok", "1") + row("d1/f1.mgproj", "1", "ok", "2") +
                                        row("d1/f1.mgproj", "2", "ok", "3") + row("d2/f2.mgproj", "0", "ok", "4") +
                                        row("d2/f2.mgproj", "1", "ok", "5") + row("d2/s1.mgproj", "0", "ok", "10"));
    writeBytes(work / "funk.tsv", metricsHeader() + row("a.mid", "0", "ok", "0.5") + row("a.mid", "1", "ok", "3") + row("b.mid", "0", "ok", "9") +
                                      row("c.mid", "", "error: drum-part: none", ""));
    writeBytes(work / "map.tsv", "22\t\n26\t\n");
    writeBytes(work / "research.md", "research\n");
    writeBytes(work / "zip.bin", "zip\n");
    writeBytes(work / "status.tsv", "title\tfile\n");
    auto stats = [&](const fs::path& out) {
        return run({"groove-reference", "stats", "--groove-list", list, "--groove-counts", counts, "--groove-table", pathToUtf8(work / "groove.tsv"),
                    "--funk-table", pathToUtf8(work / "funk.tsv"), "--drum-map", pathToUtf8(work / "map.tsv"), "--research",
                    pathToUtf8(work / "research.md"), "--zip", pathToUtf8(work / "zip.bin"), "--funk-status", pathToUtf8(work / "status.tsv"),
                    "--window-bars", "4", "--out", pathToUtf8(out)},
                   text);
    };
    check(stats(work / "stats1.json") == 0, "stats runs");
    check(stats(work / "stats2.json") == 0, "stats reruns");
    const auto s1 = readBytes(work / "stats1.json").value_or(""), s2 = readBytes(work / "stats2.json").value_or("x");
    check(s1 == s2, "stats rerun byte-identical");
    check(stats(work / "stats1.json") == kExitRefused, "an existing output is refused");
    check(s1.find(".mgproj") == std::string::npos && s1.find(".mid") == std::string::npos && s1.find("d1/") == std::string::npos &&
              s1.find(pathToUtf8(work)) == std::string::npos,
          "no path or file name in the statistics file");
    const auto j = parseJson(s1);
    check(j.has_value(), "stats parse");
    if (j) {
        const char* sy = "rhythm.syncopation";
        check(at(*j, {"styles", "funk", "stats", sy, "n"}) == 5 && at(*j, {"styles", "funk", "stats", sy, "median"}) == 3, "funk median 3 of 5");
        check(std::abs(at(*j, {"styles", "funk", "stats", sy, "p5"}) - 1.2) < 1e-9 && std::abs(at(*j, {"styles", "funk", "stats", sy, "p95"}) - 4.8) < 1e-9,
              "funk P5 1.2 and P95 4.8 (type 7)");
        check(at(*j, {"styles", "funk", "stats", sy, "drummer_medians", "drummer1"}) == 2 &&
                  at(*j, {"styles", "funk", "stats", sy, "drummer_medians", "drummer2"}) == 4.5,
              "drummer medians");
        check((*j)["styles"]["funk"]["stats"][sy]["median_ci"].isArray() && (*j)["styles"]["soul"]["thin"].asBool() &&
                  (*j)["styles"]["soul"]["stats"][sy]["median_ci"].isNull(),
              "CIs for funk; soul thin with null CIs");
        check(at(*j, {"styles", "funk", "stats", "rhythm.diversity", "unknown"}) == 5, "unknown windows counted");
        check(at(*j, {"funk200", "files"}) == 3 && at(*j, {"funk200", "files_failed"}) == 1 && at(*j, {"funk200", "windows"}) == 3, "funk 200 counts");
        check(std::abs(at(*j, {"funk200", "metrics", sy, "below_p5"}) - 0.333333) < 1e-12 &&
                  std::abs(at(*j, {"funk200", "metrics", sy, "outside"}) - 0.666667) < 1e-12,
              "funk 200 shares outside the Groove funk P5-P95");
        check((*j)["funk200"]["metrics"]["rhythm.diversity"]["outside"].isNull(), "no range: share null");
        // Ruling 2: a metric unknown on more than 10% of reference windows is not applicable, not a share.
        check((*j)["funk200"]["metrics"]["rhythm.measured_swing_ratio"]["status"].asString() ==
                  "not applicable (unknown on 100% of reference windows)",
              "unknown screen: not applicable, with the unknown share");
        check((*j)["funk200"]["metrics"][sy]["status"].asString() == "share", "known metric reported as a share");
        // Ruling 1: per-drummer counts beside the share and the leave-one-drummer-out sensitivity. Without drummer1
        // (the largest, 3 windows) the range is 4.05-4.95, so all 3 funk 200 windows fall outside: 0.667 -> 1.0.
        check(at(*j, {"funk200", "metrics", sy, "reference_by_drummer", "drummer1", "files"}) == 1 &&
                  at(*j, {"funk200", "metrics", sy, "reference_by_drummer", "drummer1", "windows"}) == 3 &&
                  at(*j, {"funk200", "metrics", sy, "reference_by_drummer", "drummer2", "windows"}) == 2,
              "reference files and windows per drummer beside the share");
        check(at(*j, {"funk200", "metrics", sy, "leave_one_drummer_out", "drummer1", "outside"}) == 1 &&
                  std::abs(at(*j, {"funk200", "metrics", sy, "leave_one_drummer_out", "drummer1", "move"}) - 0.333333) < 1e-12 &&
                  at(*j, {"funk200", "metrics", sy, "leave_one_drummer_out", "drummer1", "reference_windows"}) == 2,
              "leave-one-drummer-out share and move");
        check((*j)["funk200"]["largest_drummer"].asString() == "drummer1" &&
                  (*j)["funk200"]["metrics"][sy]["label"].asString() == "mostly one drummer",
              "share moving by more than 0.10 without the largest drummer is labelled mostly one drummer");
        check((*j)["citation_wording"].asString().find("on rhythm.syncopation the share is mostly one drummer") != std::string::npos,
              "the citation sentence says so");
        check((*j)["attribution"].asArray().at(0)["id"].asString() == "S1265", "S1265 attribution");
        check(at(*j, {"counts", "membership", "funk", "1_info_beats"}) == 3 && at(*j, {"counts", "membership", "funk", "2_eval_session_excluded"}) == 1 &&
                  at(*j, {"counts", "membership", "funk", "3_listed"}) == 2 && at(*j, {"counts", "membership", "funk", "5_scored"}) == 2,
              "membership count step by step");
        check((*j)["citation_wording"].asString().find("Groove MIDI Dataset (Gillick et al. 2019, CC BY 4.0; S1265)") != std::string::npos &&
                  (*j)["limits"].isArray() && (*j)["method"]["bootstrap"]["label"].asString().rfind("rough", 0) == 0,
              "citation wording, limits and the rough interval label");
        check(at(*j, {"descriptive", "fill_beat_ratio", "drummer1"}) == 1 && at(*j, {"descriptive", "fill_beat_ratio", "drummer2"}) == 0,
              "fill/beat file ratio per drummer in the descriptive block");
        check((*j)["allowed_claim"].asString().find("2 human funk beats by 2 drummers") != std::string::npos, "allowed claim with the counts");
        check(at(*j, {"descriptive", "styles", "funk", "files"}) == 2 && at(*j, {"descriptive", "styles", "funk", "ghost_share", "median"}) > 0.3 &&
                  at(*j, {"descriptive", "styles", "funk", "velocity_gap", "median"}) == 70,
              "descriptive ghost share and velocity gap");
        const mg::Json& kick0 = (*j)["descriptive"]["styles"]["funk"]["microtiming_ms"]["kick"].asArray().at(0);
        check(kick0["n"].asDouble() == 16 && std::abs(kick0["mean"].asDouble() - 10.0) < 1e-6 && kick0["sd"].asDouble() == 0,
              "kick microtiming +10 ms at position 0 (2 files x 8 bars = 16 onsets)");
    }
    if (failures) {
        std::cout << "groove_reference: " << failures << " failure(s)\n";
        return 1;
    }
    std::cout << "groove_reference: OK\n";
    return 0;
}
