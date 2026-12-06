// MG-746 (R6-102) core.r6_album_dup_mask: declared bible-motif reuse is masked and not flagged. (1) maskMotifOccurrences
// removes exactly the notes of the occurrence's voice line inside the occurrence. (2) main-02 and main-04 each carry the
// five-note test motif four times back to back (exact and transposed) on a new track: with the motif declared the pair
// is clear and the masked spans are listed (song, motif, track, voice, bar, last bar, notes); with no motif declared
// nothing is masked, the report says so and the shared motif line is flagged. (3) A transplanted section of main-01 that
// also holds a motif use: the use is masked on both sides and the section is still flagged. (4) A 2-note motif is
// not_searchable and masks nothing.
// Usage: album_dup_mask_check <tests/fixtures>
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

#include "album_dup_fixture.h"
#include "midigenesis/analysis/album_duplicates.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CHECK_MSG(x, msg) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s [%s] (%s:%d)\n", #x, std::string(msg).c_str(), __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::analysis;
namespace fs = std::filesystem;

namespace {

std::size_t noteCount(const Composition& c) {
    std::size_t n = 0;
    for (const auto& t : c.tracks) n += t.notes.size();
    return n;
}

// The motif four times back to back from 1-based `bar` on track "motif": exact, +2, exact, -3.
void plantRun(Composition& c, int bar) {
    const int ppq = c.timeMap.ppq();
    const Tick barLen = c.timeMap.barToTick(1);
    const int shifts[] = {0, 2, 0, -3};
    for (int i = 0; i < 4; ++i) {
        std::vector<int> p = motiffix::kPitches;
        for (auto& x : p) x += shifts[i];
        auto notes = motiffix::motifNotes(ppq, p);
        for (auto& n : notes) n.start += i * 2 * barLen;  // the motif lasts 5 quarters; one use per 2 bars
        motiffix::plant(c, "motif", notes, bar);
    }
}

}  // namespace

MG_TEST_MAIN_ARGS(album_dup_mask_check, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: album_dup_mask_check <tests/fixtures>\n");
        return 2;
    }
    const fs::path songsDir = fs::path(argv[1]) / "r6/main/songs";
    auto m1 = dupfix::compileSong(songsDir / "main-01.mgl");
    auto m2 = dupfix::compileSong(songsDir / "main-02.mgl");
    auto m3 = dupfix::compileSong(songsDir / "main-03.mgl");
    auto m4 = dupfix::compileSong(songsDir / "main-04.mgl");
    CHECK(m1 && m2 && m3 && m4);
    const int ppq = m1->timeMap.ppq();
    const AlbumMotifInput hook{"HOOK", motiffix::motifNotes(ppq)};

    // ---- (2) motif-only pair ----
    Composition a = *m2, b = *m4;
    plantRun(a, 5);
    plantRun(b, 13);
    {
        std::vector<AlbumSongInput> songs = {{"two", &a}, {"four", &b}};
        auto declared = albumDuplicates(songs, {hook});
        CHECK_MSG(declared.ok(), declared.ok() ? "" : declared.error().message);
        std::size_t inTwo = 0, inFour = 0;
        for (const auto& m : declared->masked) {
            CHECK(m.motif == "HOOK" && m.track == "motif" && m.notes == 5 && m.barLast >= m.bar);
            if (m.song == "two") {
                ++inTwo;
                CHECK(m.bar >= 5 && m.barLast <= 13);
            }
            if (m.song == "four") {
                ++inFour;
                CHECK(m.bar >= 13 && m.barLast <= 21);
            }
        }
        std::printf("declared: masked %zu + %zu, verdict %s\n", inTwo, inFour, declared->verdict.c_str());
        CHECK(inTwo == 4 && inFour == 4);
        for (const auto& f : declared->pairs[0].flags)
            std::fprintf(stderr, "unexpected flag %s %s %.4f\n", f.kind.c_str(), simReprName(f.repr), f.value);
        CHECK(declared->verdict == "clear");
        const Json j = albumDuplicatesJson(declared.value());
        CHECK(j["masked"].asArray().size() == 8);
        CHECK(j["masked"].asArray()[0].contains("voice") && j["masked"].asArray()[0].contains("bar_last"));

        auto undeclared = albumDuplicates(songs, {});
        CHECK(undeclared.ok());
        CHECK(undeclared->masked.empty());
        const Json u = albumDuplicatesJson(undeclared.value());
        CHECK(u["mask_statement"].asString().find("no bible motif") != std::string::npos);
        std::printf("undeclared: verdict %s, flags %zu\n", undeclared->verdict.c_str(), undeclared->pairs[0].flags.size());
        CHECK(undeclared->verdict == "flagged");
        bool motifFlag = false;
        for (const auto& f : undeclared->pairs[0].flags)
            motifFlag = motifFlag || (f.kind == "span" && f.spanA && f.spanA->track == "motif" && f.spanB && f.spanB->track == "motif");
        CHECK(motifFlag);
    }

    // ---- (1) exact mask ----
    {
        std::vector<AlbumSongInput> songs = {{"two", &a}};
        auto map = albumMotifMap(songs, {hook}, AlbumMotifOptions{0});
        CHECK(map.ok());
        const auto& occ = map->motifs[0].cells[0].occurrences;
        std::vector<MaskedSpan> masked;
        const Composition out = maskMotifOccurrences(a, occ, "two", "HOOK", &masked);
        std::size_t removed = 0;
        for (const auto& m : masked) removed += m.notes;
        CHECK(masked.size() == 4 && removed == 20);
        CHECK(noteCount(a) - noteCount(out) == 20);
        for (const auto& t : out.tracks)
            if (t.name == "motif") CHECK(t.notes.empty());
        // Every other track is unchanged.
        for (std::size_t i = 0; i < a.tracks.size(); ++i)
            if (a.tracks[i].name != "motif") CHECK(a.tracks[i].notes == out.tracks[i].notes);
    }

    // ---- (3) transplant holding a motif use ----
    {
        Composition src = *m1, dst = *m3;
        motiffix::plant(src, "hook", motiffix::motifNotes(ppq), 14);
        dupfix::copySpan(src, "", 13, 8, dst, 21, dupfix::CopyKind::Transplant);
        std::vector<AlbumSongInput> songs = {{"one", &src}, {"three", &dst}};
        auto r = albumDuplicates(songs, {hook});
        CHECK(r.ok());
        bool maskedSrc = false, maskedDst = false;
        for (const auto& m : r->masked) {
            maskedSrc = maskedSrc || (m.song == "one" && m.track == "hook" && m.bar == 14);
            maskedDst = maskedDst || (m.song == "three" && m.track == "copy_hook" && m.bar == 22);
        }
        std::printf("transplant with motif: verdict %s, masked %zu\n", r->verdict.c_str(), r->masked.size());
        CHECK(maskedSrc && maskedDst);
        CHECK(r->verdict == "flagged");
    }

    // ---- (4) 2-note motif ----
    {
        std::vector<AlbumSongInput> songs = {{"two", &a}, {"four", &b}};
        auto r = albumDuplicates(songs, {{"TINY", motiffix::motifNotes(ppq, {60, 62}, {2, 2})}});
        CHECK(r.ok());
        CHECK(r->masked.empty() && r->motifs.size() == 1 && r->motifs[0].status == "not_searchable" && !r->motifs[0].reason.empty());
    }
    std::printf("album_dup_mask_check: OK\n");
    return 0;
}
