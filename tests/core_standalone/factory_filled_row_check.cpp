// MG-4253 in the song factory: a single reply with a drum row that stops inside a bar is no longer held for it and carries a
// remark; a joined song is held as before, and so is a cut inside a line where only the reading with such a row would do;
// an archived song is proved again with the reading its record was made with. Made-up charts; nothing is sent.
// Planted faults: kJoinReading left out of factory_join.cpp (the join cases); wholeDrumRows not set in factory_reprove.cpp
// (the archived song).
#include "mg_test_main.h"

#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/ai/factory.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/factory_post.h"
#include "midigenesis/orchestration/factory_record.h"
#include "midigenesis/orchestration/factory_reprove.h"

using namespace mg;
namespace fp = mg::orch::factory;
namespace frec = mg::factory;
namespace fs = std::filesystem;

namespace {

int failures = 0;
void check(bool ok, const std::string& what) {
    if (ok) return;
    std::printf("FAIL %s\n", what.c_str());
    ++failures;
}

void write(const fs::path& p, const std::string& text) {
    fs::create_directories(p.parent_path());
    std::ofstream(p, std::ios::binary) << text;
}

std::string read(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream s;
    s << in.rdbuf();
    return s.str();
}

// The kick row is line 10; `cut` leaves 20 of its 32 steps.
std::string song(bool cut) {
    return std::string("CHART 3\nSONG \"Row Test\"\nTEMPO 100\nMETRE 4/4\nKEY E F# G A B C D\n\nPAT beat KIT\nBARS 2\n# the drums, two bars\n") +
           "kick  X... .... ..x. .... | ..x." + (cut ? "" : " .... X.o. ....") + "\nsnare .... x... .... x... | .... x... .... x...\n\n" +
           "PAT low BASS\nN 1:4:E2:100\n\nSECTION \"Groove\" bars=4\n1-4 low, beat\nEND OF SONG\n";
}

std::vector<ai::factory::StreamReply> twoReplies(const std::string& text, const std::string& marker, std::size_t offset, bool dropBreak) {
    const std::size_t at = text.find(marker) + offset;
    std::vector<ai::factory::StreamReply> v(2);
    v[0].text = text.substr(0, at);
    v[1].text = text.substr(at + (dropBreak ? 1 : 0));
    return v;
}

Json header() {
    const std::string hash(64, 'a');
    Json h = Json::object();
    h["schema"] = frec::kSongSchema;
    h["run_id"] = "run-row";
    h["cell"] = 1;
    h["purpose"] = "dev";
    h["mock"] = true;
    h["build"] = JsonObject{{"version", "0.0.0-test"}, {"commit", "0000000"}};
    h["brief"] = JsonObject{{"sha256", hash}, {"seed", "7"}};
    h["prompt"] = JsonObject{{"schema", "mg.factory.prompt/1"}, {"sha256", hash}};
    h["arm"] = JsonObject{{"label", "api dev"}, {"route", "api"}, {"model", "test-model"}, {"effort", "default"}, {"tools", "none"}};
    h["api"] = JsonObject{{"model_id", "test-model"}, {"key_label", "dev"}};
    h["consent"] = "consent-dev";
    return h;
}

bool hasReason(const Json& record, const std::string& code) {
    for (const auto& r : record["reasons"].asArray())
        if (r["code"].asString() == code) return true;
    return false;
}

bool lists(const Json& list, const std::string& text) {
    for (const auto& x : list.asArray())
        if (x.asString() == text) return true;
    return false;
}

}  // namespace

MG_TEST_MAIN(factory_filled_row_check) {
    const std::string whole = song(false), cut = song(true);
    const std::string old = "drum row has 20 steps, not whole bars of 16";

    // --- joins are as strict as before
    {
        const auto fine = ai::factory::joinContinued(twoReplies(whole, "PAT low", 0, false), "funk");
        check(fine.resolved && ai::factory::joinedChartProblem(fine, "funk").empty(), "a joined song with whole rows is taken: " + fine.unresolvedNote);
        const auto joined = ai::factory::joinContinued(twoReplies(cut, "PAT low", 0, false), "funk");
        const std::string problem = ai::factory::joinedChartProblem(joined, "funk");
        check(problem == "the joined text cannot be read as a funk chart; line 10: " + old + " (away from every seam: the model's own text)",
              "a joined song with a cut row is held with the words from before: " + problem);
        const auto atSeam = ai::factory::joinContinued(twoReplies(cut, "snare .... x...", 0, false), "funk");
        const std::string there = atSeam.resolved ? ai::factory::joinedChartProblem(atSeam, "funk") : atSeam.unresolvedNote;
        check(there == "the joined text cannot be read as a funk chart; line 10: " + old + " (at a seam: the join made this line)",
              "a row that ends exactly at the join is held with the words from before: " + there);
        // The line break after the cut row is lost: with a break the text would read, but for the cut row.
        const auto oneReading = ai::factory::joinContinued(twoReplies(cut, "| ..x.\nsnare", 6, true), "funk");
        const std::string neither = "; neither reading reads as a song (as sent: bar rule 2: the last bar of PAT beat may be missing at the seam before line 12; "
                                    "with a break: it does not export to MIDI)";  // MG-4250's bar rule 2 speaks first for the first reading
        check(!oneReading.resolved && oneReading.unresolvedNote.rfind("the replies meet inside line 10: ", 0) == 0 && oneReading.unresolvedNote.ends_with(neither),
              "two readings, one with a cut row: held, and the reading with a break is refused for the cut row: " + oneReading.unresolvedNote);
        check(!ai::factory::chartMidi(cut, "funk") && !ai::factory::chartMidi(cut, "industrial") && ai::factory::chartMidi(whole, "funk"),
              "the reader that compares two readings refuses the row");
    }

    // --- the record of a reply
    for (const auto dialect : {chart::Dialect::Funk, chart::Dialect::Industrial}) {
        fp::PostOptions o;
        o.dialect = dialect;
        o.joinedReply = false;
        auto one = fp::computeAttempt(o, cut, 1, std::nullopt, "001");
        auto plain = fp::computeAttempt(o, whole, 1, std::nullopt, "001");
        o.joinedReply = true;
        auto several = fp::computeAttempt(o, cut, 1, std::nullopt, "001");
        if (!one.ok() || !plain.ok() || !several.ok()) {
            check(false, "the attempts are computed");
            continue;
        }
        const Json& r = one.value().record;
        const Json m = r["remarks"].size() == 1 ? r["remarks"].asArray()[0] : Json();
        check(!hasReason(r, "factory.check.error") && r["built"].asBool() && r["check"]["accepted"].asBool() && r["check"]["rules"].asString() == "mgchart-check/15",
              "a single reply is not held for the row: " + r["reasons"].dump());
        check(m["code"].asString() == "chart.count.bar_steps" && m["line"].asInt() == 10 && m["steps"].asInt() == 20 && m["bar"].asInt() == 16 &&
                  m["message"].asString() == "line 10: the drum row stops inside a bar: 20 steps, bars here have 16; filled with 12 rests to 2 bars",
              "the record names the row: " + r["remarks"].dump());
        check(!plain.value().record.contains("remarks") && plain.value().record["check"]["rules"].asString() == "mgchart-check/12", "a song without such a row has no remark");
        const Json& s = several.value().record;
        check(hasReason(s, "factory.check.error") && !s["built"].asBool() && !s.contains("remarks") && s["check"]["rules"].asString() == "mgchart-check/12" &&
                  s["reasons"].dump().find("chart.count.bar_steps@10: " + old) != std::string::npos,
              "a song from several replies is held as before: " + s["reasons"].dump());
    }

    // --- archived records: one made with the reading from before, one made now, and a harness song
    const fs::path root = fs::temp_directory_path() / ("mg_filled_row_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    write(root / "reply.txt", cut);
    for (const bool before : {true, false}) {
        const fs::path dir = root / (before ? "before" : "now");
        fs::create_directories(dir);
        check(frec::writeHeader(dir.string(), header()).ok(), "the song folder is made");
        fp::PostOptions o;
        o.reply = (root / "reply.txt").string();
        o.songDir = dir.string();
        o.wholeDrumRows = before;
        auto posted = fp::postReply(o);
        check(posted.ok() && hasReason(posted.value().record, "factory.check.error") == before, "posted: " + dir.filename().string());
        check(read(dir / "attempt-1" / "reply.txt") == cut && read(dir / "attempt-1" / "chart.mgchart") == cut, "the answer is stored as it came");
    }
    fp::PostOptions lenient;  // as the older songs were delivered: up to four lines that cannot be read
    lenient.rules = "judge-400";
    lenient.joinedReply = false;
    lenient.wholeDrumRows = true;
    auto delivered = fp::computeAttempt(lenient, cut, 1, std::nullopt, "h1");
    std::string midi;
    if (delivered.ok())
        for (const auto& [name, bytes] : delivered.value().files)
            if (name == "song.mid") midi = bytes;
    check(!midi.empty(), "the harness song has a MIDI");
    write(root / "h1" / "source.txt", cut);
    write(root / "h1" / "prompt.txt", "made-up prompt\n");
    write(root / "h1" / "song.mid", midi);
    write(root / "plan.json", R"({"schema":"mg.factory.reprove.plan/1","items":[{"id":"before","kind":"song","dir":"before"},{"id":"now","kind":"song","dir":"now"},)"
                              R"({"id":"h1","kind":"harness","dialect":"funk","folder":"h1","midi":"song.mid","arm":"a","archived_rules":"judge-strict","midi_sha256":")" +
                                  sha256Hex(midi) + R"(","prompt_sha256":")" + sha256Hex(std::string("made-up prompt\n")) + R"("}]})");
    fp::ReproveOptions ro;
    ro.plan = (root / "plan.json").string();
    ro.out = (root / "out").string();
    ro.reprovedBy = JsonObject{{"id", "0.0.0-test@0000000"}, {"program_sha256", "unknown"}};
    auto proved = fp::reprove(ro);
    check(proved.ok(), "the proof runs: " + (proved.ok() ? std::string() : proved.error().message));
    if (proved.ok()) {
        const auto& results = proved.value().report["results"].asArray();
        check(results.size() == 3, "three results");
        for (const auto& r : results) {
            const std::string item = r["item"].asString();
            if (item != "h1") {
                check(r["state"].asString() == "reproved" && r["codes"].size() == 0, item + " is proved without a difference: " + r.dump());
                continue;
            }
            check(lists(r["archived_judge"]["reasons"], "factory.check.error") && !lists(r["current_judge"]["reasons"], "factory.check.error"),
                  "a harness song: judged with the old reading for its own time, with the new one today: " + r.dump());
        }
    }
    std::error_code ec;
    fs::remove_all(root, ec);
    if (failures == 0) std::printf("factory_filled_row_check: OK\n");
    return failures == 0 ? 0 : 1;
}
