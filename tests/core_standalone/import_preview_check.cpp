// MG-2995: the roles shown before an import are the roles of the opened song, and the chosen part leads. Two planted runs (the choice is
// ignored; the list shows other roles) must be rejected by the same comparison. Prints "import_preview_check: OK".
#include "mg_test_main.h"

#include <cstdio>
#include <optional>
#include <string>

#include "midigenesis/analysis/import_preview.h"
#include "midigenesis/core/score.h"

using namespace mg;

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
Track part(const std::string& name, TrackRole role, int channel, int pitch, int notes) {
    Track t;
    t.name = name;
    t.role = role;
    t.channel = channel;
    for (int i = 0; i < notes; ++i) {
        Note n;
        n.start = Tick{480} * i;
        n.duration = 480;
        n.pitch = pitch + i % 3;
        n.velocity = 80;
        t.notes.push_back(n);
    }
    return t;
}

Composition file() {
    Composition c;
    c.tracks = {part("Kit", TrackRole::Drums, 9, 36, 16), part("Bass", TrackRole::Bass, 1, 40, 16), part("Flute", TrackRole::Winds, 2, 76, 16),
                part("Pad", TrackRole::Pad, 3, 60, 16), part("Empty", TrackRole::Strings, 4, 60, 0)};
    return c;
}

// Empty when the opened song has the roles of the list and, after a choice, the chosen part as its only lead.
std::string disagreement(const analysis::ImportPreview& shown, const Composition& opened, std::optional<std::size_t> chosen) {
    if (shown.parts.size() != opened.tracks.size()) return "a part is missing in the list";
    int leads = 0;
    for (std::size_t i = 0; i < opened.tracks.size(); ++i) {
        if (shown.parts[i].role != opened.tracks[i].role) return "part " + std::to_string(i + 1) + " has another role than the list shows";
        leads += opened.tracks[i].role == TrackRole::Lead;
    }
    if (chosen && (leads != 1 || opened.tracks[*chosen].role != TrackRole::Lead)) return "the chosen part is not the only lead";
    return {};
}
}  // namespace

MG_TEST_MAIN(import_preview_check) {
    const Composition read = file();
    const auto before = analysis::importPreview(read);
    CHECK(before.parts.size() == 5 && before.parts[2].name == "Flute" && before.parts[2].notes == 16 && before.parts[4].notes == 0);
    CHECK(!before.parts[0].canLead && before.parts[1].canLead && before.parts[2].canLead && !before.parts[4].canLead);
    CHECK(!before.lead && before.suggestion == std::size_t{2});
    CHECK(disagreement(before, read, std::nullopt).empty());

    Composition opened = read;
    CHECK(analysis::applyLead(opened, 2));
    const auto shown = analysis::importPreview(opened);
    CHECK(disagreement(shown, opened, 2).empty());
    CHECK(shown.lead == std::size_t{2} && !shown.suggestion);
    // Only the role is another one.
    Composition back = opened;
    back.tracks[2].role = TrackRole::Winds;
    CHECK(toJson(back).dump() == toJson(read).dump());

    // Planted run 1: the choice is ignored. Planted run 2: the list shows other roles than the song has.
    CHECK(disagreement(before, read, 2) == "the chosen part is not the only lead");
    CHECK(disagreement(before, opened, 2) == "part 3 has another role than the list shows");

    // Several leads: the first is shown; another choice leaves one.
    Composition two = read;
    two.tracks[1].role = two.tracks[3].role = TrackRole::Lead;
    CHECK(analysis::importPreview(two).lead == std::size_t{1} && !analysis::importPreview(two).suggestion);
    CHECK(analysis::applyLead(two, 2) && disagreement(analysis::importPreview(two), two, 2).empty());
    CHECK(two.tracks[1].role == TrackRole::Other && two.tracks[3].role == TrackRole::Other);

    for (const std::size_t cannot : {std::size_t{0}, std::size_t{4}, std::size_t{5}}) {
        Composition same = read;
        CHECK(!analysis::applyLead(same, cannot) && toJson(same).dump() == toJson(read).dump());
    }
    Composition drums;
    drums.tracks = {read.tracks[0]};
    CHECK(!analysis::importPreview(drums).lead && !analysis::importPreview(drums).suggestion);
    std::printf("import_preview_check: OK\n");
    return 0;
}
