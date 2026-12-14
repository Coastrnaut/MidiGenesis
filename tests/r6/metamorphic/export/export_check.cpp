// MG-715 (R6-140) core.r6_mt_export: SMF export/import and MGL compile under the R6-136 relations, over the 24 R6-004
// songs and the in-test score. Arguments: <plan item 004 songs dir> <verdicts.json> [--write].
//  smf_round_trip x channel_remap   (rotation by 3, swap 0<->1; channel 10 fixed): the remapped song and the original
//                                   are exported (current SMF version) and imported; track for track the notes (start,
//                                   duration, pitch, velocity) are equal and the channel is the permuted channel;
//  smf_round_trip x track_reorder   (rotation by 1, reversal): imported track i of the copy equals imported track
//                                   perm[i] of the original (channel and notes);
//  mgl_compile x enharmonic_respell (full): the respelled document compiles to the same SMF bytes (every song counts);
//  mgl_compile x section_reorder    (rotation of the sections after the first): the compiled section labels follow
//                                   the declared order and the note count is unchanged (fewer than 3 sections:
//                                   inapplicable, the relation keeps section 0 first).
// Qt-free, offline.
#include "mg_test_main.h"

#include <string>
#include <vector>

#include "midigenesis/midi/smf.h"
#include "../mr_test_util.h"
#include "../mt_verdicts.h"

namespace {
using namespace mg;
namespace mr = mg::analysis::mr;

struct Imported {
    bool ok = false;
    std::string error;
    std::vector<std::pair<int, std::string>> tracks;  // channel, notes text
};
Imported roundTrip(const Composition& c) {
    Imported im;
    const auto bytes = midi::writeSmf(midi::compositionToSmf(c));
    auto f = midi::readSmf(bytes);
    if (!f.ok()) { im.error = "read " + f.error().code; return im; }
    midi::ImportReport rep;
    auto back = midi::smfToComposition(f.value(), rep);
    if (!back.ok()) { im.error = "import " + back.error().code; return im; }
    for (const auto& t : back.value().tracks) {
        std::string s;
        for (const auto& n : t.notes)
            s += std::to_string(n.start) + "," + std::to_string(n.duration) + "," + std::to_string(n.pitch) + "," + std::to_string(n.velocity) + ";";
        im.tracks.emplace_back(t.channel, s);
    }
    im.ok = true;
    return im;
}
std::size_t noteCount(const Composition& c) {
    std::size_t n = 0;
    for (const auto& t : c.tracks) n += t.notes.size();
    return n;
}
std::vector<int> channelRotation(int r) {
    std::vector<int> nd;
    for (int ch = 0; ch < 16; ++ch)
        if (ch != kPercussionChannel) nd.push_back(ch);
    std::vector<int> p(16);
    p[kPercussionChannel] = kPercussionChannel;
    for (std::size_t i = 0; i < nd.size(); ++i) p[nd[i]] = nd[(i + static_cast<std::size_t>(r)) % nd.size()];
    return p;
}
std::string head(const std::string& s) { return s.size() > 120 ? s.substr(0, 120) + "..." : s; }
}  // namespace

MG_TEST_MAIN_ARGS(r6_mt_export_check, int argc, char** argv) {
    if (argc < 3) {
        std::printf("usage: r6_mt_export_check <songs dir> <verdicts.json> [--write]\n");
        return 2;
    }
    const bool write = argc >= 4 && std::string(argv[3]) == "--write";
    auto songs = mrtest::loadSongs(argv[1]);
    std::vector<std::pair<std::string, Composition>> scores;
    for (const auto& s : songs) scores.emplace_back(s.name, s.comp);
    scores.emplace_back("in_test_empty_lead", mrtest::emptyLeadScore());
    mttest::check(songs.size() == 24, "24 R6-004 songs loaded (" + std::to_string(songs.size()) + ")");

    mttest::Table t;
    t.suite = "export";
    mg::Json names = mg::Json::array();
    for (const auto& [n, c] : scores) names.push(n);
    t.inputs["songs"] = names;
    t.inputs["smf_export_version"] = "current";

    // ---- SMF round trip
    std::vector<int> swap(16);
    for (int i = 0; i < 16; ++i) swap[i] = i;
    swap[0] = 1;
    swap[1] = 0;
    for (const auto& [name, c] : scores) {
        const Imported base = roundTrip(c);
        for (auto [label, perm] : {std::pair<std::string, std::vector<int>>{"rotation 3", channelRotation(3)}, {"swap 0<->1", swap}}) {
            auto& v = t.at("smf_round_trip", "channel_remap");
            const std::string where = name + " channel_remap " + label + ": ";
            auto r = mr::remapChannels(c, perm);
            if (!r.ok()) { v.inapplicableCase(r.error().code); continue; }
            if (r.value().outcome != mr::CaseOutcome::Applied) { v.inapplicableCase("identity"); continue; }
            const Imported got = roundTrip(r.value().value);
            std::string mm;
            if (!base.ok || !got.ok) mm = where + "round trip failed: " + base.error + got.error;
            else if (base.tracks.size() != got.tracks.size())
                mm = where + "track count expected " + std::to_string(base.tracks.size()) + " got " + std::to_string(got.tracks.size());
            for (std::size_t i = 0; mm.empty() && i < base.tracks.size(); ++i) {
                const int ch = base.tracks[i].first;
                const int want = ch >= 0 && ch < 16 ? perm[static_cast<std::size_t>(ch)] : ch;
                if (got.tracks[i].first != want)
                    mm = where + "track " + std::to_string(i) + " channel expected " + std::to_string(want) + " got " + std::to_string(got.tracks[i].first);
                else if (got.tracks[i].second != base.tracks[i].second)
                    mm = where + "track " + std::to_string(i) + " notes differ: expected " + head(base.tracks[i].second) + " got " + head(got.tracks[i].second);
            }
            v.appliedCase(mm.empty(), mm);
        }
        const int n = static_cast<int>(c.tracks.size());
        std::vector<int> rot(n), rev(n);
        for (int i = 0; i < n; ++i) { rot[i] = (i + 1) % std::max(n, 1); rev[i] = n - 1 - i; }
        for (auto [label, perm] : {std::pair<std::string, std::vector<int>>{"rotation 1", rot}, {"reversal", rev}}) {
            auto& v = t.at("smf_round_trip", "track_reorder");
            const std::string where = name + " track_reorder " + label + ": ";
            auto r = mr::reorderTracks(c, perm);
            if (!r.ok()) { v.inapplicableCase(r.error().code); continue; }
            if (r.value().outcome != mr::CaseOutcome::Applied) { v.inapplicableCase("identity"); continue; }
            const Imported got = roundTrip(r.value().value);
            std::string mm;
            if (!base.ok || !got.ok) mm = where + "round trip failed: " + base.error + got.error;
            else if (base.tracks.size() != got.tracks.size())
                mm = where + "track count expected " + std::to_string(base.tracks.size()) + " got " + std::to_string(got.tracks.size());
            else if (base.tracks.size() != perm.size())
                mm = where + "imported track count " + std::to_string(base.tracks.size()) + " differs from the score's " + std::to_string(perm.size());
            for (std::size_t i = 0; mm.empty() && i < perm.size(); ++i) {
                const auto& want = base.tracks[static_cast<std::size_t>(perm[i])];
                if (got.tracks[i] != want)
                    mm = where + "track " + std::to_string(i) + " expected original track " + std::to_string(perm[i]) + " (channel " +
                         std::to_string(want.first) + ") got channel " + std::to_string(got.tracks[i].first) + " notes " + head(got.tracks[i].second);
            }
            v.appliedCase(mm.empty(), mm);
        }
    }

    // ---- MGL compile
    mg::Json engineFree = mg::Json::object();
    for (const auto& s : songs) {
        engineFree[s.name] = s.engineFree;
        {
            auto& v = t.at("mgl_compile", "enharmonic_respell");
            auto r = mr::respellDocument(s.doc, mr::RespellMode::Full);
            if (!r.ok()) v.inapplicableCase(r.error().code);
            else if (r.value().outcome != mr::CaseOutcome::Applied) v.inapplicableCase("identity");
            else {
                std::string why;
                auto c2 = mrtest::compileDoc(r.value().value, &why);
                if (!c2) v.appliedCase(false, s.name + ": respelled document does not compile (" + why + ")");
                else {
                    const auto want = mr::smfBytes(s.comp), got = mr::smfBytes(*c2);
                    std::size_t at = 0;
                    while (at < want.size() && at < got.size() && want[at] == got[at]) ++at;
                    v.appliedCase(want == got, s.name + (s.engineFree ? " (engine-free)" : " (engines)") + ": SMF expected " +
                                                   std::to_string(want.size()) + " bytes, got " + std::to_string(got.size()) +
                                                   " bytes, first difference at byte " + std::to_string(at));
                }
            }
        }
        {
            auto& v = t.at("mgl_compile", "section_reorder");
            const int n = static_cast<int>(s.doc.sections.size());
            if (n < 3) { v.inapplicableCase("fewer_than_3_sections"); continue; }
            std::vector<int> perm(static_cast<std::size_t>(n));
            perm[0] = 0;
            for (int i = 1; i < n; ++i) perm[static_cast<std::size_t>(i)] = 1 + i % (n - 1);
            auto r = mr::reorderSections(s.doc, perm);
            if (!r.ok()) { v.inapplicableCase(r.error().code); continue; }
            std::string why;
            auto c2 = mrtest::compileDoc(r.value().value, &why);
            if (!c2) { v.appliedCase(false, s.name + ": reordered document does not compile (" + why + ")"); continue; }
            std::string want, got;
            for (int i = 0; i < n && i < static_cast<int>(s.comp.sections.size()); ++i)
                want += s.comp.sections[static_cast<std::size_t>(perm[static_cast<std::size_t>(i)])].label + " ";
            for (const auto& sec : c2->sections) got += sec.label + " ";
            std::string mm;
            if (want != got) mm = s.name + ": section labels expected " + want + "got " + got;
            else if (noteCount(*c2) != noteCount(s.comp))
                mm = s.name + ": note count expected " + std::to_string(noteCount(s.comp)) + " got " + std::to_string(noteCount(*c2));
            v.appliedCase(mm.empty(), mm);
        }
    }
    t.inputs["engine_free"] = engineFree;
    mttest::failures += mrtest::failures;
    return mttest::finish("r6_mt_export_check", t, argv[2], write);
}
