// MG-4254: the adherence check reads a brief's prompt with the brief's reading. Argument 1 is the mode, argument 2 the
// fixture root (tests/fixtures). Made-up sentences and a composed song; no provider, no network.
//   reading  a brief marked with the newest reading (as `adherence --prompt` and the studio card build it) reads each
//            row of the table as a new song brief's plan does (ai::compileNewPrompt); "jazz in C sharp minor" asks for
//            no arpeggio part (AC-1);
//   stored   a brief without the mark reads each row as before (reading 1): the prompt items, score, hard violations and
//            asks equal those of the earliest reading; the note is there exactly where the readings differ and names
//            each difference; marks 1, 4, "3" and 2.5 are refused with adherence.brief.value; a brief without a prompt
//            has no reading (AC-2);
//   report   every report with a prompt object names its reading; the studio's brief-target report names it as
//            brief_reading only for a brief with a prompt (AC-3);
//   planted  each check above catches its planted fault.
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/ai/ai.h"
#include "midigenesis/analysis/brief_adherence.h"
#include "midigenesis/core/json.h"
#include "midigenesis/generators/song.h"

using namespace mg;
using namespace mg::analysis;
namespace fs = std::filesystem;

namespace {

// Each row holds a word inside another word (the first five certainly change the request: arp in sharp; horn, lead and
// sad in "thorny, pleading ... crusade"; keys in monkeys; drum in conundrum; pad in padded).
const std::vector<std::string> kTable = {
    "jazz in C sharp minor",
    "A thorny, pleading song about a crusade",
    "monkeys dancing in the rain",
    "a conundrum of a song",
    "a padded rhythm, slow",
    "a harpsichord waltz",
    "organic techno for a late night",
    "music from the wilderness",
    "something simpler than before",
    "the epicentre of a party",
};
constexpr std::size_t kSureRows = 5;
const std::string kPlain = "jazz at 90 bpm in F# major, with guitar";

const char* kPlan = "MGL 1\nCOMPOSITION \"Reading study\"\nKEY C_MAJOR\nTEMPO 120\nMETER 4/4\nSECTION A 4 BARS { TYPE VERSE; HARMONY h }\n"
                    "HARMONY h { C | F | G | C }\nTRACK BASS { ROLE bass; ENGINE bass_octave; FOLLOW HARMONY h; REGISTER C2..C3 }\n";

Composition song() {
    gen::ComposeRequest r;
    r.preset = "progressive_trance";
    r.tempo = 128;
    r.key = KeySignature{2, "minor"};
    r.seed = 7;
    return gen::composeSong(r).value();
}

std::string slurp(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream s;
    s << in.rdbuf();
    return s.str();
}

Json briefOf(const std::string& text, int reading) {
    Json j = Json::object();
    j["prompt"] = text;
    if (reading > 0) j["reading"] = reading;
    return j;
}

std::string rolesOf(const std::vector<TrackRole>& roles) {
    std::string s;
    for (auto r : roles) s += roleName(r) + ",";
    return s;
}

std::string requestOf(const ai::ConstraintSet& c) {
    return rolesOf(c.instruments) + " mood=" + c.mood.value_or("") + " creativity=" + std::to_string(c.creativity) +
           " complexity=" + std::to_string(c.complexity);
}

bool asksFor(const Json& report, const std::string& constraint) {
    for (const auto& i : report["prompt"]["items"].asArray())
        if (i["constraint"].asString() == constraint) return true;
    return false;
}

// The report parts FR-006 keeps: prompt items, score, hard violations and asks (reading and reading_note left out).
std::string keptParts(const Json& report) {
    return report["prompt"]["items"].dump() + "|" + report["prompt"]["score"].dump() + "|" + report["prompt"]["hard_violations"].dump() + "|" +
           report["asks"].dump();
}

// The report of the earliest reading, as the build before MG-4254 made it for an unmarked brief.
Json earliestReport(const std::string& text, const Composition& c) {
    AdherenceBrief b;
    b.source = "json";
    b.prompt = ai::compilePrompt(text);
    if (b.prompt->mood && !b.prompt->mood->empty()) b.unmeasured.push_back({"mood", "prompt", *b.prompt->mood, "no metric measures this ask"});
    return briefAdherenceJson(b, c).value();
}

using Tamper = std::function<void(Json& report)>;
using BriefMaker = std::function<Json(const std::string& text)>;

std::string readingProblem(const Composition& c, const BriefMaker& typed, const Tamper& tamper) {
    for (const auto& text : kTable) {
        auto b = adherenceBriefFromJson(typed(text));
        if (!b.ok() || !b.value().prompt) return text + ": not read: " + (b.ok() ? std::string("no prompt") : b.error().message);
        const std::string got = requestOf(*b.value().prompt), want = requestOf(ai::compileNewPrompt(text));
        if (got != want) return text + ": read as " + got + ", a new brief's plan reads " + want;
        auto rep = briefAdherenceJson(b.value(), c);
        if (!rep.ok()) return text + ": no report";
        Json r = rep.value();
        if (tamper) tamper(r);
        if (r["prompt"]["reading"].asInt(-1) != static_cast<int>(ai::kNewestRequestReading)) return text + ": the report names reading " + r["prompt"]["reading"].dump();
        if (r["prompt"].contains("reading_note")) return text + ": a marked brief has a note";
    }
    auto b = adherenceBriefFromJson(typed(kTable[0]));
    if (!b.ok()) return "the first row is not read";
    if (asksFor(briefAdherenceJson(b.value(), c).value(), "instrument:" + roleName(TrackRole::Arpeggio)))
        return "\"jazz in C sharp minor\" asks for an arpeggio part";
    return {};
}

std::string storedProblem(const Composition& c, const BriefMaker& stored, const Tamper& tamper) {
    std::vector<std::string> rows = kTable;
    rows.push_back(kPlain);
    for (std::size_t i = 0; i < rows.size(); ++i) {
        const std::string& text = rows[i];
        auto b = adherenceBriefFromJson(stored(text));
        if (!b.ok()) return text + ": not read: " + b.error().message;
        Json r = briefAdherenceJson(b.value(), c).value();
        if (tamper) tamper(r);
        if (keptParts(r) != keptParts(earliestReport(text, c))) return text + ": the report differs from the earliest reading's";
        if (r["prompt"]["reading"].asInt(-1) != 1) return text + ": the report names reading " + r["prompt"]["reading"].dump();
        const auto differences = ai::earlierReadingDifferences(text);
        const bool differ = ai::requestReadingsDiffer(text, ai::RequestReading::Earlier, ai::kNewestRequestReading);
        if (i < kSureRows && !differ) return text + ": the readings were meant to differ";
        const std::string note = r["prompt"]["reading_note"].asString();
        if (differ != !note.empty()) return text + ": note \"" + note + "\" where the readings " + (differ ? "differ" : "agree");
        if (!differ) continue;
        if (note.rfind("note: this brief has no \"reading\" field, so it is read as when it was stored: ", 0) != 0 ||
            !note.ends_with("; add \"reading\": " + std::to_string(static_cast<int>(ai::kNewestRequestReading)) + " to read it as a new request"))
            return text + ": the note's words: " + note;
        for (const auto& d : differences)
            if (note.find(d) == std::string::npos) return text + ": the note leaves out " + d;
    }
    auto b = adherenceBriefFromJson(stored(kTable[0]));
    const Json r = briefAdherenceJson(b.value(), c).value();
    if (!asksFor(r, "instrument:" + roleName(TrackRole::Arpeggio))) return "the stored brief no longer asks for the arpeggio part it was checked with";
    if (r["prompt"]["reading_note"].asString().find("\"arp\" counts inside \"sharp\"") == std::string::npos)
        return "the note does not name arp inside sharp: " + r["prompt"]["reading_note"].asString();
    return {};
}

std::string refusalProblem(const fs::path& fixtures) {
    for (const char* f : {"bad-one.json", "bad-four.json", "bad-text.json", "bad-half.json"}) {
        auto b = adherenceBriefFromText(slurp(fixtures / "adherence_reading" / f));
        if (b.ok()) return std::string(f) + ": accepted";
        if (b.error().code != "adherence.brief.value" || b.error().message.find("from 2 to 3") == std::string::npos)
            return std::string(f) + ": " + b.error().code + " " + b.error().message;
    }
    for (const char* f : {"marked.json", "marked2.json", "stored.json", "plain.json", "noprompt.json"})
        if (!adherenceBriefFromText(slurp(fixtures / "adherence_reading" / f)).ok()) return std::string(f) + ": refused";
    return {};
}

std::string reportProblem(const fs::path& fixtures, const Composition& c, const Tamper& tamper) {
    auto plan = instrumentPlanFromMgl(kPlan);
    if (!plan.ok()) return "the plan does not load";
    struct Row {
        const char* file;
        int reading;  // 0: no reading named
    };
    for (const Row& row : {Row{"marked.json", 3}, Row{"marked2.json", 2}, Row{"stored.json", 1}, Row{"noprompt.json", 0}}) {
        const std::string text = slurp(fixtures / "adherence_reading" / row.file);
        auto brief = adherenceBriefFromText(text);
        if (!brief.ok()) return std::string(row.file) + ": refused";
        if (row.reading) {
            Json r = briefAdherenceJson(brief.value(), c).value();
            if (tamper) tamper(r);
            if (r["prompt"]["reading"].asInt(-1) != row.reading) return std::string(row.file) + ": the report names " + r["prompt"]["reading"].dump();
        } else if (auto r = briefAdherenceJson(brief.value(), c); !r.ok() || r.value()["prompt"].contains("reading")) {
            return std::string(row.file) + ": a brief without a prompt text names a reading";
        }
        auto targets = adherenceTargetsFromText(text);
        if (!targets.ok()) return std::string(row.file) + ": no targets";
        auto inst = adherenceInstrumentJson(&targets.value(), plan.value(), c);
        if (!inst.ok()) return std::string(row.file) + ": no studio report";
        Json s = inst.value();
        if (tamper) tamper(s);
        if (row.reading ? s["brief_reading"].asInt(-1) != row.reading : s.contains("brief_reading"))
            return std::string(row.file) + ": brief_reading " + s["brief_reading"].dump();
    }
    return {};
}

int finish(const char* mode, const std::string& why) {
    if (!why.empty()) {
        std::printf("adherence_reading_check: FAIL %s: %s\n", mode, why.c_str());
        return 1;
    }
    std::printf("adherence_reading_check %s: OK\n", mode);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(adherence_reading_check, int argc, char** argv) {
    if (argc < 3) {
        std::printf("adherence_reading_check: usage: MODE FIXTURES\n");
        return 2;
    }
    const std::string mode = argv[1];
    const fs::path fixtures = argv[2];
    const Composition c = song();
    const int newest = static_cast<int>(ai::kNewestRequestReading);
    const BriefMaker typed = [&](const std::string& t) { return briefOf(t, newest); };
    const BriefMaker stored = [](const std::string& t) { return briefOf(t, 0); };
    if (mode == "reading") return finish("reading", readingProblem(c, typed, {}));
    if (mode == "stored") {
        std::string why = storedProblem(c, stored, {});
        if (why.empty()) why = refusalProblem(fixtures);
        return finish("stored", why);
    }
    if (mode == "report") return finish("report", reportProblem(fixtures, c, {}));
    if (mode == "planted") {
        int caught = 0, planted = 0;
        const auto expectFail = [&](const char* what, const std::string& why) {
            ++planted;
            if (!why.empty()) ++caught;
            else std::printf("adherence_reading_check: planted fault not caught: %s\n", what);
        };
        expectFail("the earliest reading for a typed text", readingProblem(c, stored, {}));
        expectFail("the newest reading for an unmarked brief", storedProblem(c, typed, {}));
        expectFail("the reading left out of the report", reportProblem(fixtures, c, [](Json& r) {
                       if (r.contains("prompt")) r["prompt"].mutObject().erase("reading");
                       r.mutObject().erase("brief_reading");
                   }));
        expectFail("a note where the readings agree", storedProblem(c, stored, [](Json& r) {
                       if (!r["prompt"].contains("reading_note")) r["prompt"]["reading_note"] = "note: planted";
                   }));
        if (caught != planted) return 1;
        std::printf("adherence_reading_check planted: %d of %d planted faults caught\nadherence_reading_check planted: OK\n", caught, planted);
        return 0;
    }
    std::printf("adherence_reading_check: unknown mode %s\n", mode.c_str());
    return 2;
}
