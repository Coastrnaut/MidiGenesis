// MG-919 core.r7_lab_control and core.r7_lab_perturb: the E59 controls (midigenesis/generators/lab_controls.h) and the
// E64 perturbations and E02 swap (midigenesis/analysis/lab_perturb.h) against values pinned from the Python they
// replace, run once on songs realised by the real studio from development plans (tests/fixtures/r7/smf) and synthetic
// songs (tests/fixtures/r7/lab) only (tests/fixtures/r7/lab/expected/oracle.json; script, classes and verdicts in
// specs/919-mg-919-studio-lab-control-and-perturb/equivalence.md).
//   control: C1 controlShape equals e59 shape (tempo, metre, quarters); C2 every song x kind x seed: note count and the
//            SMF sha256 equal E59's write_smf(make_control(...)) (E59 pinned behaviour: byte-identical controls);
//            C3 a refused metre (numerator 0, denominator above 1920).
//   perturb: P1 PyRandom equals random.Random for getrandbits(32/64), randrange, sample in both set-size branches and
//            randint, for four seeds; P2 every song x kind x level x seed: moved count and the rebuilt SMF sha256 equal
//            E64 (not applicable where E64 returned None); P3 the swap on every development plan with a pair equals
//            E02's swap_notes bytes, and a plan without a pair gives no pair.
// Usage: r7_lab_check control|perturb <oracle.json> <repo root>
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/analysis/lab_perturb.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/generators/lab_controls.h"
#include "midigenesis/mgl/plan_rewrite.h"
#include "midigenesis/midi/smf_doc.h"

namespace {
using namespace mg;
namespace fs = std::filesystem;
namespace doc = mg::midi::doc;
namespace lab = mg::analysis::lab;

int failures = 0;
void fail(const std::string& what) {
    if (failures < 80) std::printf("FAIL %s\n", what.c_str());
    ++failures;
}
#define EXPECT(cond, what) do { if (!(cond)) fail(what); } while (0)

std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream s;
    s << in.rdbuf();
    return s.str();
}

doc::Doc song(const fs::path& p) {
    const std::string b = readFile(p);
    auto d = doc::read(std::vector<std::uint8_t>(b.begin(), b.end()));
    if (!d.ok()) {
        fail("cannot read " + p.string() + ": " + d.error().code);
        return {};
    }
    return d.value();
}

std::string sha(const Result<std::vector<std::uint8_t>>& r) { return r.ok() ? sha256Hex(r.value()) : "error " + r.error().code; }

void runControl(const Json& o, const fs::path& root) {
    int checked = 0;
    for (const auto& row : o["control"].asArray()) {
        const std::string file = row["file"].asString(), kindName = row["kind"].asString();
        const auto seed = static_cast<std::uint64_t>(row["seed"].asInt());
        const std::string what = file + " " + kindName + " seed " + std::to_string(seed);
        const auto kind = gen::lab::controlKindFromName(kindName);
        EXPECT(kind.has_value(), what + ": kind");
        if (!kind) continue;
        const auto shape = gen::lab::controlShape(song(root / file));
        const Json& ws = row["shape"];
        EXPECT(shape.tempoUsec == ws["tempo_usec"].asInt() && shape.num == ws["metre"].asArray()[0].asInt() &&
                   shape.den == ws["metre"].asArray()[1].asInt() && shape.quarters == ws["quarters"].asDouble(),
               "C1 " + what + ": shape");
        const auto notes = gen::lab::controlNotes(*kind, shape, seed);
        EXPECT(notes.ok() && static_cast<std::int64_t>(notes.value().size()) == row["notes"].asInt(), "C2 " + what + ": note count");
        const std::string got = sha(gen::lab::controlSmf(*kind, shape, seed));
        EXPECT(got == row["sha256"].asString(), "C2 " + what + ": sha256 " + got);
        ++checked;
    }
    EXPECT(checked >= 100, "C2 at least 100 song x kind x seed cases (" + std::to_string(checked) + ")");
    gen::lab::ControlShape bad;
    bad.num = 0;
    bad.quarters = 4;
    EXPECT(!gen::lab::controlNotes(gen::lab::ControlKind::Constant, bad, 1).ok(), "C3 numerator 0 refused");
    bad.num = 4;
    bad.den = 4096;
    EXPECT(!gen::lab::controlNotes(gen::lab::ControlKind::Arpeggio, bad, 1).ok(), "C3 denominator 4096 refused");
}

void runPerturb(const Json& o, const fs::path& root) {
    // P1 the random.Random port
    for (const auto& [seedText, d] : o["draws"].asObject()) {
        lab::PyRandom r(std::stoull(seedText));
        const std::string w = "P1 seed " + seedText;
        for (const auto& v : d["bits32"].asArray()) EXPECT(r.getrandbits(32) == static_cast<std::uint64_t>(v.asInt()), w + " getrandbits(32)");
        // getrandbits(64) can exceed int64, so the oracle writes it as decimal text
        const std::uint64_t b64 = r.getrandbits(64);
        EXPECT(std::to_string(b64) == d["bits64"].asString(), w + " getrandbits(64) " + std::to_string(b64) + " want " + d["bits64"].asString());
        for (const auto& v : d["below4"].asArray()) EXPECT(r.randbelow(4) == static_cast<std::uint64_t>(v.asInt()), w + " randrange(4)");
        EXPECT(r.randbelow(1000003) == static_cast<std::uint64_t>(d["below1000003"].asInt()), w + " randrange(1000003)");
        const auto s10 = r.sampleIndices(10, 4);
        for (std::size_t i = 0; i < 4; ++i) EXPECT(static_cast<std::int64_t>(s10[i]) == d["sample10_4"].asArray()[i].asInt(), w + " sample(range(10), 4)");
        const auto s1000 = r.sampleIndices(1000, 30);
        for (std::size_t i = 0; i < 30; ++i) EXPECT(static_cast<std::int64_t>(s1000[i]) == d["sample1000_30"].asArray()[i].asInt(), w + " sample(range(1000), 30)");
        for (const auto& v : d["randint"].asArray()) EXPECT(r.randint(-5, 5) == v.asInt(), w + " randint(-5, 5)");
    }
    // P2 perturbations
    int checked = 0;
    for (const auto& row : o["perturb"].asArray()) {
        const std::string file = row["file"].asString(), kindName = row["kind"].asString();
        const auto kind = lab::perturbKindFromName(kindName);
        const int level = static_cast<int>(row["level"].asInt());
        const auto seed = static_cast<std::uint64_t>(row["seed"].asInt());
        const std::string what = file + " " + kindName + " " + std::to_string(level) + " seed " + std::to_string(seed);
        EXPECT(kind.has_value(), what + ": kind");
        if (!kind) continue;
        EXPECT(lab::perturbStrength(*kind, level) == row["strength"].asDouble(), "P2 " + what + ": strength");
        const doc::Doc s = song(root / file);
        const auto p = lab::perturb(s, *kind, level, seed);
        ++checked;
        if (row["sha256"].isNull()) {
            EXPECT(!p.applicable && p.moved == 0, "P2 " + what + ": not applicable as E64");
            continue;
        }
        EXPECT(p.applicable && p.moved == row["moved"].asInt(), "P2 " + what + ": moved " + std::to_string(p.moved));
        auto rebuilt = doc::rebuild(s, p.notes);
        const std::string got = rebuilt.ok() ? sha(doc::write(rebuilt.value())) : "error " + rebuilt.error().code;
        EXPECT(got == row["sha256"].asString(), "P2 " + what + ": sha256 " + got);
    }
    EXPECT(checked >= 200, "P2 at least 200 perturbation cases (" + std::to_string(checked) + ")");
    // P3 swap
    int swaps = 0;
    for (const auto& row : o["swap"].asArray()) {
        const std::string plan = row["plan"].asString();
        auto secs = mgl::rewrite::planSections(readFile(root / plan));
        EXPECT(secs.ok(), "P3 " + plan + ": sections");
        if (!secs.ok()) continue;
        const auto pair = lab::swapPair(secs.value());
        if (row["status"].asString() == "not_applicable") {
            EXPECT(!pair.has_value(), "P3 " + plan + ": no pair as E02");
            continue;
        }
        EXPECT(pair.has_value() && pair->a.name == row["a"].asString() && pair->b.name == row["b"].asString(), "P3 " + plan + ": pair");
        if (!pair) continue;
        const doc::Doc s = song(root / row["song"].asString());
        const auto bar = lab::barTicks(s);
        EXPECT(bar == row["bar_ticks"].asInt(), "P3 " + plan + ": bar ticks");
        const std::string got = sha(doc::write(lab::swapNotes(s, *pair, bar)));
        EXPECT(got == row["sha256"].asString(), "P3 " + plan + ": sha256 " + got);
        ++swaps;
    }
    EXPECT(swaps >= 1, "P3 at least one development plan with a swap pair");
}
}  // namespace

MG_TEST_MAIN_ARGS(r7_lab_check, int argc, char** argv) {
    if (argc < 4) {
        std::printf("usage: r7_lab_check control|perturb <oracle.json> <repo root>\n");
        return 2;
    }
    const std::string mode = argv[1];
    auto o = Json::parse(readFile(argv[2]));
    if (!o.ok()) {
        std::printf("FAIL cannot parse %s\n", argv[2]);
        return 1;
    }
    const fs::path root = argv[3];
    if (mode == "control") runControl(o.value(), root);
    else if (mode == "perturb") runPerturb(o.value(), root);
    else {
        std::printf("unknown mode %s\n", mode.c_str());
        return 2;
    }
    if (failures) {
        std::printf("r7_lab_check %s: %d failure(s)\n", mode.c_str(), failures);
        return 1;
    }
    std::printf("r7_lab_check: OK (%s)\n", mode.c_str());
    return 0;
}
