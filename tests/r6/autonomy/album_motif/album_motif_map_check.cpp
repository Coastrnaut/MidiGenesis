// MG-703 (R6-099) core.r6_album_motif_map: every planted use of a bible motif is located with the right form or type,
// track, voice and bar. Album: frozen plan item 004 main-01 with a track "plant" carrying the five-note test motif at bars 2
// (exact), 6 (transposed +5), 10 (inverted), 14 (retrograde), 18 (re-rhythmed) and 22 (augmented x2), plus a track
// "inner" whose lower voice carries the motif under a held upper line (bar 26); main-02 as a second song; a planned
// track without a song version (not_measured); a two-note motif (not_searchable). Reruns are identical and the JSON
// equals golden/planted-map.json (chance draws reduced to 50 here; core.r6_album_motif_chance runs 1,000).
// Usage: album_motif_map_check <tests/fixtures> <tests/r6/autonomy/album_motif>
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "album_motif_fixture.h"
#include "midigenesis/analysis/album_motif_map.h"
#include "midigenesis/analysis/album_motif_order_links.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CHECK_MSG(x, msg) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s [%s] (%s:%d)\n", #x, std::string(msg).c_str(), __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::analysis;
namespace fs = std::filesystem;

namespace {

const AlbumMotifOccurrence* findAt(const AlbumMotifCell& c, const std::string& track, int bar) {
    for (const auto& o : c.occurrences)
        if (o.track == track && o.bar == bar && o.type != "fragmented") return &o;
    return nullptr;
}

}  // namespace

MG_TEST_MAIN_ARGS(album_motif_map_check, int argc, char** argv) {
    if (argc < 3) {
        std::fprintf(stderr, "usage: album_motif_map_check <tests/fixtures> <tests/r6/autonomy/album_motif>\n");
        return 2;
    }
    const fs::path fixtures = argv[1], here = argv[2];
    auto s1 = motiffix::compileSong(fixtures / "r6/main/songs/main-01.mgl");
    auto s2 = motiffix::compileSong(fixtures / "r6/main/songs/main-02.mgl");
    CHECK(s1 && s2);
    const int ppq = s1->timeMap.ppq();

    // ---- plant one use per form/type ----
    using motiffix::plant;
    const auto m = motiffix::motifNotes(ppq);
    plant(*s1, "plant", m, 2);
    plant(*s1, "plant", motiffix::motifNotes(ppq, {65, 69, 67, 72, 70}), 6);           // transposed +5
    plant(*s1, "plant", motiffix::motifNotes(ppq, {60, 56, 58, 53, 55}), 10);          // inverted around C4
    plant(*s1, "plant", motiffix::motifNotes(ppq, {65, 67, 62, 64, 60}, {4, 2, 1, 1, 2}), 14);  // retrograde
    plant(*s1, "plant", motiffix::motifNotes(ppq, motiffix::kPitches, {1, 2, 1, 4, 2}), 18);    // re-rhythmed
    plant(*s1, "plant", motiffix::motifNotes(ppq, motiffix::kPitches, {4, 2, 2, 4, 8}), 22);    // augmented x2
    // Lower voice: the motif under a held upper note (C6) sounding at every motif onset.
    {
        auto low = motiffix::motifNotes(ppq);
        std::vector<Note> both = low;
        for (const auto& n : low) {
            Note hi = n;
            hi.pitch = 84;
            both.push_back(hi);
        }
        plant(*s1, "inner", both, 26);
    }

    std::vector<AlbumSongInput> songs = {{"one", &*s1}, {"two", &*s2}, {"planned", nullptr}};
    std::vector<AlbumMotifInput> motifs = {{"HOOK", m}, {"TINY", motiffix::motifNotes(ppq, {60, 62}, {2, 2})}};
    AlbumMotifOptions opt;
    opt.chanceDraws = 50;
    auto r = albumMotifMap(songs, motifs, opt);
    CHECK_MSG(r.ok(), r.ok() ? "" : r.error().message);
    CHECK(r->motifs.size() == 2);
    const auto& hook = r->motifs[0];
    CHECK(hook.status == "searched" && hook.cells.size() == 3);
    const auto& one = hook.cells[0];

    struct Expect { int bar; MotifForm form; std::vector<std::string> types; };
    const std::vector<Expect> expect = {
        {2, MotifForm::Prime, {"exact", "reharmonised"}},
        {6, MotifForm::Prime, {"transposed"}},
        {10, MotifForm::Inverted, {"exact", "reharmonised"}},
        {14, MotifForm::Retrograde, {"exact", "reharmonised"}},
        {18, MotifForm::Prime, {"re_rhythmed"}},
        {22, MotifForm::Prime, {"augmented"}},
    };
    for (const auto& e : expect) {
        const auto* o = findAt(one, "plant", e.bar);
        CHECK_MSG(o != nullptr, "no whole use at bar " + std::to_string(e.bar));
        CHECK_MSG(o->form == e.form, "bar " + std::to_string(e.bar) + " form " + motifFormName(o->form));
        bool typeOk = false;
        for (const auto& t : e.types) typeOk = typeOk || o->type == t;
        CHECK_MSG(typeOk, "bar " + std::to_string(e.bar) + " type " + o->type);
    }
    // Transposition reported for the transposed plant.
    CHECK(findAt(one, "plant", 6)->semitones == 5);
    // The section of a planted bar inside a declared section is named.
    for (const auto& sec : s1->sections) {
        const int b = sec.startBar + 1;
        for (const auto& e : expect)
            if (e.bar >= b && e.bar < b + sec.bars) {
                const auto* o = findAt(one, "plant", e.bar);
                CHECK(o->section.has_value() && *o->section == (sec.label.empty() ? sec.type : sec.label));
            }
    }
    // Lower voice: found in a voice other than the top line.
    {
        const auto* o = findAt(one, "inner", 26);
        CHECK_MSG(o != nullptr, "no lower-voice use at bar 26");
        CHECK_MSG(o->voice != "top1", "voice " + o->voice);
    }
    CHECK(one.found && one.wholeUses >= 7);
    CHECK(one.chanceRate.has_value() && one.chanceMean.has_value());
    // Not measured and not searchable.
    CHECK(!hook.cells[2].measured);
    CHECK(r->motifs[1].status == "not_searchable" && !r->motifs[1].coverage.reason.empty());

    // ---- MG-5339 (FR-004a of MG-1415): the order links of a motif that was not searched are its status and no pairs ----
    {
        const auto links = albumMotifOrderLinks(r.value());
        CHECK(links.motifs.size() == 2 && links.motifs[0].shuffled && links.motifs[1].shuffled);
        CHECK(links.motifs[0].status == "searched" && links.motifs[0].album.pairs.size() == 2 && links.motifs[0].shuffled->pairs.size() == 2);
        CHECK(links.motifs[1].status == "not_searchable");
        CHECK_MSG(links.motifs[1].album.pairs.empty() && links.motifs[1].shuffled->pairs.empty(),
                  std::to_string(links.motifs[1].album.pairs.size()) + " pairs for a motif that was not searched");
        CHECK(albumMotifOrderLinksJson(links)["motifs"].asArray()[1].dump() ==
              R"({"album":{"linked":0,"pairs":[]},"name":"TINY","shuffled":{"linked":0,"pairs":[]},"status":"not_searchable"})");
    }

    // ---- JSON: rerun identical, golden ----
    const std::string text = albumMotifMapJson(r.value()).dump(2) + "\n";
    CHECK(text == albumMotifMapJson(albumMotifMap(songs, motifs, opt).value()).dump(2) + "\n");
    const Json j = albumMotifMapJson(r.value());
    CHECK(j["schema"].asString() == "mg.album.motif_map/1");
    CHECK(j["motifs"].asArray()[1]["coverage"]["verdict"].isNull());
    CHECK(j["motifs"].asArray()[0]["cells"].asArray()[2]["status"].asString() == "not_measured");
    std::ifstream g(here / "golden" / "planted-map.json", std::ios::binary);
    std::stringstream gs;
    gs << g.rdbuf();
    std::string golden = gs.str();
    for (std::string::size_type p; (p = golden.find("\r\n")) != std::string::npos;) golden.erase(p, 1);
    if (golden != text) {
        std::ofstream out("album_motif_map_new.json", std::ios::binary);
        out << text;
        std::fprintf(stderr, "golden/planted-map.json differs (new output in album_motif_map_new.json in the working directory)\n");
        return 1;
    }
    std::printf("album_motif_map_check: OK\n");
    return 0;
}
