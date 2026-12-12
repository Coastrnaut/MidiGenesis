// MG-1140 S1: the b5 Revision 3 listening draw.
//   listening_draw_check unit            structural checks, digest bytes, refusals (no fixture)
//   listening_draw_check oracle <dir>    agreement with research's draw_codes.py golden fixture in <dir>
// The oracle fixture is research's (synthetic item lists and stated seeds only, never the real listening set). Until
// research commits <dir>/manifest.json the oracle case prints the reason and exits 77 (CTest SKIP_RETURN_CODE), never
// a pass.
// Fixture format (research commits every file; engineering never edits them; synthetic lists and stated seeds only):
//   tests/analysis/listening/fixtures/draw_codes/manifest.json
//     {"schema": "mg.listen.draw_fixture/1", "draw_codes_py_sha256": "<sha256 of draw_codes.py as run>",
//      "research_commit": "<research/paper commit>", "sets": [{"name": "A", "dir": "A", "lanes": ["M", ...],
//      "draw_seed": 20261210, "order_seed": 20261211, "key_sha256": "<sha256 of A/key.json>", "exit_code": 0}, ...]}
//   <dir>/pairs.csv, <dir>/pool.csv: the --pairs / --pool inputs as given; <dir>/key.json: the --key output unchanged
//   (schema lp1-draw-key.v1), only for exit_code 0. exit_code 5 is checked as listen.validation, 7 as
//   listen.forbidden_path. Compared: key_sha256, the key's input hashes and seeds, selection_sha256, mapping_sha256,
//   the counts, lanes present, and every part_a / part_b entry in order. The product refuses a brief with more than two
//   complete rows (draw_codes.py takes the first), so no exit-0 set should hold one.
#include <filesystem>
#include <iostream>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/analysis/listening_draw.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "mg_test_main.h"

namespace {

namespace fs = std::filesystem;
namespace L = mg::analysis::listen;
int g_failures = 0;
void expect(bool ok, const std::string& what) {
    if (!ok) {
        ++g_failures;
        std::cerr << "FAIL: " << what << "\n";
    }
}
template <class A, class B>
void expectEq(const A& got, const B& want, const std::string& what) {
    if (!(got == want)) {
        ++g_failures;
        std::cerr << "FAIL: " << what << ": got [" << got << "] want [" << want << "]\n";
    }
}

std::string hexFor(int i) {
    std::string h = mg::sha256Hex("planted-" + std::to_string(i));
    return h;
}

L::PairRow pair(const std::string& id, const std::string& brief, const std::string& seed, int f, int o,
                const std::string& complete = "yes") {
    return {id, brief, seed, "f/" + id + ".mid", hexFor(f), "0", "o/" + id + ".mid", hexFor(o), "0", complete};
}

// 20 briefs: 14 with two seeds, 4 with one, 2 with none complete (set-A shape of tasks T003).
std::vector<L::PairRow> plantedPairs(int briefs = 20, int two = 14, int one = 4) {
    std::vector<L::PairRow> v;
    int h = 0;
    for (int b = 1; b <= briefs; ++b) {
        const std::string brief = (b < 10 ? "b0" : "b") + std::to_string(b);
        const int kind = b <= two ? 2 : (b <= two + one ? 1 : 0);
        const int f4 = h + 1, o4 = h + 2, f5 = h + 3, o5 = h + 4;
        h += 4;
        v.push_back(pair(brief + "-s4", brief, "4", f4, o4, kind >= 1 ? "yes" : "no"));
        if (kind == 2) v.push_back(pair(brief + "-s5", brief, "5", f5, o5));
    }
    return v;
}

std::vector<L::PoolRow> plantedPool(const std::vector<std::string>& lanes, int perLane) {
    std::vector<L::PoolRow> v;
    int h = 1000;
    for (const auto& l : lanes)
        for (int i = 0; i < perLane; ++i) v.push_back({l, l + "/song" + std::to_string(i) + ".mid", hexFor(++h)});
    return v;
}

void unitCase() {
    // Digest bytes: draw_codes.py json.dumps(sort_keys=True) and mapping lines with a final LF.
    expectEq(L::selectionSha256({"p2", "p1"}, {"bb", "aa"}),
             mg::sha256Hex("{\"part_a\": [\"p1\", \"p2\"], \"part_b\": [\"aa\", \"bb\"]}"), "selection bytes");
    expectEq(L::selectionSha256({}, {}), mg::sha256Hex("{\"part_a\": [], \"part_b\": []}"), "selection empty");
    expectEq(L::mappingSha256({"b\t2", "a\t1"}), mg::sha256Hex("a\t1\nb\t2\n"), "mapping bytes");
    expectEq(L::pyJsonAsciiString("a\"b\\c\n\x01\xC3\xA9\xF0\x9F\x8E\xB5\x7F"),
             std::string("\"a\\\"b\\\\c\\n\\u0001\\u00e9\\ud83c\\udfb5\x7F\""), "ensure_ascii escapes");

    // US1/AC4: a planted order stream that repeats a code: the whole 6-character code is redrawn (not one character).
    {
        const std::vector<std::uint64_t> planted = {0, 1, 2, 3, 4, 5,  0, 1, 2, 3, 4, 5,  0, 1, 2, 3, 4, 6};
        std::size_t calls = 0;
        auto below = [&](std::uint64_t n) {
            expectEq(n, std::uint64_t{31}, "code draws use below(31)");
            return planted[calls++ % planted.size()];
        };
        std::set<std::string> used;
        expectEq(L::drawCode(below, used), std::string("234567"), "first code");
        expectEq(calls, std::size_t{6}, "one whole code drawn");
        expectEq(L::drawCode(below, used), std::string("234568"), "repeat redrawn whole, then a new code");
        expectEq(calls, std::size_t{18}, "the repeated code cost one whole redraw (12 more calls)");
        expectEq(used.size(), std::size_t{2}, "both codes recorded");
    }

    // Partial draw: k >= len keeps every element; the call count is min(k, len).
    {
        mg::RandomStream a(7), b(7);
        std::vector<int> v{1, 2, 3, 4, 5};
        auto r = L::partialDraw(a, v, 3);
        expectEq(r.size(), std::size_t{3}, "partial draw size");
        for (std::size_t i = 0; i < 3; ++i) b.below(5 - i);
        expectEq(a.next(), b.next(), "partial draw uses min(k,len) below() calls");
        auto all = L::partialDraw(a, v, 9);
        expectEq(std::multiset<int>(all.begin(), all.end()).size(), std::size_t{5}, "partial draw k > len");
    }

    const std::vector<std::string> lanes{"M", "T1", "T1b", "T2", "RR", "O-prod"};
    auto pairs = plantedPairs();
    auto pool = plantedPool(lanes, 3);
    auto r = L::drawPacket(pairs, pool, lanes, L::kDefaultDrawSeed, L::kDefaultOrderSeed);
    expect(r.ok(), "planted draw ok");
    if (!r.ok()) return;
    const auto& d = r.value();
    expectEq(d.part_a.size(), std::size_t{18}, "18 pairs, one per complete brief");
    expectEq(d.o_on_side_a, 9, "O on side A = floor(n/2)");
    expectEq(d.part_b.size(), std::size_t{10}, "10 singles");
    expectEq(d.briefs_dropped.size(), std::size_t{2}, "2 briefs without a complete pair");
    std::set<std::string> codes, briefs;
    for (std::size_t i = 0; i < d.part_a.size(); ++i) {
        const auto& t = d.part_a[i];
        char want[8];
        std::snprintf(want, sizeof want, "A%02zu", i + 1);
        expectEq(t.trial, std::string(want), "trial numbering");
        expect(t.code.size() == 6 && t.code.find_first_not_of(L::kCodeAlphabet) == std::string::npos, "code alphabet");
        expect(codes.insert(t.code).second, "unique code " + t.code);
        expect(briefs.insert(t.brief_id).second, "one pair per brief");
        expectEq(t.file_a, t.trial + "_" + t.code + "_A.wav", "file_a name");
        expectEq(t.file_b, t.trial + "_" + t.code + "_B.wav", "file_b name");
        expectEq((t.o_side == 'A' ? t.side_a : t.side_b).arm, std::string("O"), "O side");
    }
    std::set<std::string> lanesPicked;
    for (const auto& b : d.part_b) {
        expect(codes.insert(b.code).second, "unique part B code");
        lanesPicked.insert(b.lane);
        expectEq(b.filename, b.item + "_" + b.code + ".wav", "part B name");
    }
    expectEq(lanesPicked.size(), lanes.size(), "stratum: every present lane has a pick");
    expectEq(d.mapping_sha256, L::mappingSha256(L::mappingLines(d)), "mapping digest from the lines");

    // Same seeds twice: identical; order seed only: selection kept, mapping changes.
    auto r2 = L::drawPacket(pairs, pool, lanes, L::kDefaultDrawSeed, L::kDefaultOrderSeed);
    expectEq(r2->mapping_sha256, d.mapping_sha256, "repeatable");
    auto r3 = L::drawPacket(pairs, pool, lanes, L::kDefaultDrawSeed, 99);
    expectEq(r3->selection_sha256, d.selection_sha256, "order seed keeps the selection");
    expect(r3->mapping_sha256 != d.mapping_sha256, "order seed changes the mapping");
    auto r4 = L::drawPacket(pairs, pool, lanes, 99, L::kDefaultOrderSeed);
    expect(r4->selection_sha256 != d.selection_sha256, "draw seed changes the selection");

    // 25 briefs: 20 kept, sorted by brief id.
    auto r25 = L::drawPacket(plantedPairs(25, 25, 0), pool, lanes, L::kDefaultDrawSeed, L::kDefaultOrderSeed);
    expect(r25.ok(), "25-brief draw ok");
    if (r25.ok()) {
        expectEq(r25->part_a.size(), std::size_t{20}, "25 complete briefs keep 20");
        std::set<std::string> kept;
        for (const auto& t : r25->part_a) kept.insert(t.brief_id);
        expectEq(kept.size(), std::size_t{20}, "20 distinct briefs");
    }

    // Part A songs never enter part B; duplicates across lanes kept under the first lane; non-.mid skipped.
    {
        auto p2 = pool;
        p2.push_back({"T2", "T2/dup.mid", pool.front().sha256});
        p2.push_back({"RR", "RR/notes.txt", "x"});
        p2.push_back({"RR", "RR/used.mid", pairs.front().f_sha256});
        auto rd = L::drawPacket(pairs, p2, lanes, L::kDefaultDrawSeed, L::kDefaultOrderSeed);
        expect(rd.ok(), "pool extras ok");
        if (rd.ok()) {
            expectEq(rd->duplicates_dropped.size(), std::size_t{1}, "one duplicate");
            expectEq(rd->non_mid_rows_skipped, std::size_t{1}, "one non-.mid row");
            for (const auto& b : rd->part_b)
                for (const auto& t : rd->part_a)
                    expect(b.sha256 != t.side_a.sha256 && b.sha256 != t.side_b.sha256, "part A song in part B");
        }
    }
    // Small pool: all used.
    {
        auto small = plantedPool({"M"}, 7);
        auto rs = L::drawPacket(pairs, small, lanes, L::kDefaultDrawSeed, L::kDefaultOrderSeed);
        expect(rs.ok() && rs->part_b.size() == 7, "pool of 7 gives 7 items");
    }
    // No complete pair: part B only.
    {
        auto none = plantedPairs(5, 0, 0);
        auto rn = L::drawPacket(none, pool, lanes, L::kDefaultDrawSeed, L::kDefaultOrderSeed);
        expect(rn.ok() && rn->part_a.empty() && rn->part_b.size() == 10, "n = 0");
    }

    // Refusals (listen.validation).
    auto refused = [&](std::vector<L::PairRow> p, const std::string& what) {
        auto rr = L::drawPacket(p, pool, lanes, 1, 2);
        expect(!rr.ok() && rr.error().code == "listen.validation", "refuse " + what);
    };
    {
        auto p = pairs; p[0].f_rc = "1"; refused(p, "rc not 0");
    }
    {
        auto p = pairs; p[0].o_file = "x.wav"; refused(p, "non-.mid");
    }
    {
        auto p = pairs; p[0].f_sha256 = std::string(64, 'G'); refused(p, "bad hex");
    }
    {
        auto p = pairs; p[0].o_sha256 = p[0].f_sha256; refused(p, "same song both sides");
    }
    {
        auto p = pairs; p.push_back(p[0]); p.back().pair_id = "dup"; refused(p, "duplicate brief/seed");
    }
    {
        auto p = pairs; p.push_back(pair("b01-s6", "b01", "6", 900, 901)); refused(p, "more than two rows per brief");
    }
    {
        auto p = pairs; p[0].complete = "maybe"; refused(p, "complete not yes/no");
    }
    {
        auto p2 = pool;
        p2.push_back({"ZZ", "z.mid", hexFor(5000)});
        auto rr = L::drawPacket(pairs, p2, lanes, 1, 2);
        expect(!rr.ok() && rr.error().code == "listen.validation", "refuse unknown lane");
    }

    // CSV reader: BOM, quotes, CRLF, blank lines, strip, ragged rows, holdout value, empty table header.
    {
        auto t = L::parsePoolCsv("\xEF\xBB\xBFlane,file,sha256\r\n M ,\"a,\"\"b\"\".mid\",ab\r\n\r\nT1,c.mid,cd\n");
        expect(t.ok() && t->size() == 2 && t.value()[0].lane == "M" && t.value()[0].file == "a,\"b\".mid", "csv quoting");
        expect(!L::parsePoolCsv("lane,file,sha256\nM,a.mid\n").ok(), "csv ragged");
        auto h = L::parsePoolCsv("lane,file,sha256\nM,out/r6-HOLDOUT/a.mid,ab\n");
        expect(!h.ok() && h.error().code == "listen.forbidden_path", "csv holdout value");
        expect(L::parsePoolCsv("lane,file,sha256\n").ok(), "csv empty table");
        expect(!L::parsePoolCsv("lane,file\n").ok(), "csv empty table wrong header");
        expect(!L::parsePoolCsv("lane,file,sha256\nM,\xFF.mid,ab\n").ok(), "csv invalid utf-8");
    }
}

std::string readBytes(const fs::path& p) {
    auto t = mg::readText(p.string());
    return t.ok() ? t.value() : std::string();
}

std::string str(const mg::Json& j) { return j.asString(); }

void compareSide(const mg::Json& want, const L::DrawSide& got, const std::string& where) {
    expectEq(got.arm, str(want["arm"]), where + " arm");
    expectEq(got.file, str(want["file"]), where + " file");
    expectEq(got.sha256, str(want["sha256"]), where + " sha256");
}

int oracleCase(const fs::path& dir) {
    const fs::path manifestPath = dir / "manifest.json";
    if (!fs::exists(manifestPath)) {
        std::cout << "listening_draw_check: SKIP: research's draw_codes.py fixture " << manifestPath.generic_string()
                  << " is not committed yet\n";
        return 77;
    }
    auto m = mg::Json::parse(readBytes(manifestPath));
    if (!m.ok() || !m->isObject()) {
        std::cerr << "FAIL: manifest.json does not parse\n";
        return 1;
    }
    const auto& man = m.value();
    expectEq(str(man["schema"]), std::string("mg.listen.draw_fixture/1"), "manifest schema");
    std::cout << "draw_codes.py sha256 " << str(man["draw_codes_py_sha256"]) << " at research commit "
              << str(man["research_commit"]) << "\n";
    expect(man["sets"].isArray() && man["sets"].size() > 0, "manifest lists sets");
    if (!man["sets"].isArray()) return 1;
    for (const auto& set : man["sets"].asArray()) {
        const std::string name = str(set["name"]);
        const fs::path sdir = dir / str(set["dir"]);
        const std::string pairsBytes = readBytes(sdir / "pairs.csv");
        const std::string poolBytes = readBytes(sdir / "pool.csv");
        const int exitCode = static_cast<int>(set["exit_code"].asInt(0));
        std::vector<std::string> lanes;
        for (const auto& l : set["lanes"].asArray()) lanes.push_back(str(l));
        const auto drawSeed = static_cast<std::uint64_t>(set["draw_seed"].asInt(0));
        const auto orderSeed = static_cast<std::uint64_t>(set["order_seed"].asInt(0));
        auto pairs = L::parsePairsCsv(pairsBytes);
        auto pool = L::parsePoolCsv(poolBytes);
        if (exitCode != 0) {
            // draw_codes.py exit 5 = listen.validation, 7 = refused (forbidden path).
            std::string got = !pairs.ok()  ? pairs.error().code
                              : !pool.ok() ? pool.error().code
                                           : "";
            if (got.empty()) {
                auto r = L::drawPacket(pairs.value(), pool.value(), lanes, drawSeed, orderSeed);
                got = r.ok() ? "ok" : r.error().code;
            }
            const std::string want = exitCode == 5 ? "listen.validation" : "listen.forbidden_path";
            expectEq(got, want, name + " refusal");
            std::cout << "set " << name << ": refused " << got << " (draw_codes.py exit " << exitCode << ")\n";
            continue;
        }
        const std::string keyBytes = readBytes(sdir / "key.json");
        expectEq(mg::sha256Hex(keyBytes), str(set["key_sha256"]), name + " key.json sha256");
        auto k = mg::Json::parse(keyBytes);
        expect(k.ok(), name + " key.json parses");
        if (!k.ok() || !pairs.ok() || !pool.ok()) {
            expect(pairs.ok() && pool.ok(), name + " csv parses");
            continue;
        }
        const auto& key = k.value();
        expectEq(str(key["pairs_csv_sha256"]), mg::sha256Hex(pairsBytes), name + " pairs.csv sha256");
        expectEq(str(key["pool_csv_sha256"]), mg::sha256Hex(poolBytes), name + " pool.csv sha256");
        expectEq(static_cast<std::uint64_t>(key["draw_seed"].asInt()), drawSeed, name + " draw_seed");
        expectEq(static_cast<std::uint64_t>(key["order_seed"].asInt()), orderSeed, name + " order_seed");
        auto r = L::drawPacket(pairs.value(), pool.value(), lanes, drawSeed, orderSeed);
        expect(r.ok(), name + " draw ok");
        if (!r.ok()) {
            std::cerr << "  " << r.error().code << ": " << r.error().message << "\n";
            continue;
        }
        const auto& d = r.value();
        expectEq(d.selection_sha256, str(key["selection_sha256"]), name + " selection_sha256");
        expectEq(d.mapping_sha256, str(key["mapping_sha256"]), name + " mapping_sha256");
        expectEq(static_cast<std::int64_t>(d.part_a.size()), key["part_a_n"].asInt(-1), name + " part_a_n");
        expectEq(static_cast<std::int64_t>(d.o_on_side_a), key["part_a_o_on_side_a"].asInt(-1), name + " O on A");
        expectEq(static_cast<std::int64_t>(d.part_b.size()), key["part_b_n"].asInt(-1), name + " part_b_n");
        expectEq(static_cast<std::int64_t>(d.pool_size), key["part_b_pool_size"].asInt(-1), name + " pool size");
        expectEq(static_cast<std::int64_t>(d.non_mid_rows_skipped), key["part_b_non_mid_rows_skipped"].asInt(-1),
                 name + " non-.mid skipped");
        expectEq(d.duplicates_dropped.size(), key["part_b_duplicates_dropped"].size(), name + " duplicates");
        expectEq(d.briefs_dropped.size(), key["part_a_briefs_dropped"].size(), name + " briefs dropped");
        std::string lanesGot, lanesWant;
        for (const auto& l : d.lanes_present) lanesGot += l + ",";
        for (const auto& l : key["part_b_lanes_present"].asArray()) lanesWant += str(l) + ",";
        expectEq(lanesGot, lanesWant, name + " lanes present");
        const auto& pa = key["part_a"];
        expectEq(d.part_a.size(), pa.size(), name + " part_a size");
        for (std::size_t i = 0; i < d.part_a.size() && i < pa.size(); ++i) {
            const auto& w = pa.asArray()[i];
            const auto& g = d.part_a[i];
            const std::string at = name + " " + g.trial;
            expectEq(g.trial, str(w["trial"]), at + " trial");
            expectEq(g.code, str(w["code"]), at + " code");
            expectEq(g.pair_id, str(w["pair_id"]), at + " pair_id");
            expectEq(g.brief_id, str(w["brief_id"]), at + " brief_id");
            expectEq(g.seed_label, str(w["seed_label"]), at + " seed_label");
            expectEq(std::string(1, g.o_side), str(w["o_side"]), at + " o_side");
            expectEq(g.file_a, str(w["file_a"]), at + " file_a");
            expectEq(g.file_b, str(w["file_b"]), at + " file_b");
            compareSide(w["side_a"], g.side_a, at + " side_a");
            compareSide(w["side_b"], g.side_b, at + " side_b");
        }
        const auto& pb = key["part_b"];
        expectEq(d.part_b.size(), pb.size(), name + " part_b size");
        for (std::size_t i = 0; i < d.part_b.size() && i < pb.size(); ++i) {
            const auto& w = pb.asArray()[i];
            const auto& g = d.part_b[i];
            const std::string at = name + " " + g.item;
            expectEq(g.item, str(w["item"]), at + " item");
            expectEq(g.code, str(w["code"]), at + " code");
            expectEq(g.lane, str(w["lane"]), at + " lane");
            expectEq(g.file, str(w["file"]), at + " file");
            expectEq(g.sha256, str(w["sha256"]), at + " sha256");
            expectEq(g.filename, str(w["filename"]), at + " filename");
        }
        std::cout << "set " << name << ": n=" << d.part_a.size() << " m=" << d.part_b.size()
                  << " selection_sha256=" << d.selection_sha256 << " mapping_sha256=" << d.mapping_sha256 << "\n";
    }
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(listening_draw_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "unit";
    if (mode == "unit") {
        unitCase();
    } else if (mode == "oracle" && argc > 2) {
        const int rc = oracleCase(argv[2]);
        if (rc == 77) return 77;
        if (rc != 0) return rc;
    } else {
        std::cerr << "usage: listening_draw_check unit | oracle <fixture dir>\n";
        return 2;
    }
    if (g_failures) {
        std::cerr << "listening_draw_check: " << g_failures << " failure(s)\n";
        return 1;
    }
    std::cout << "listening_draw_check: OK\n";
    return 0;
}
