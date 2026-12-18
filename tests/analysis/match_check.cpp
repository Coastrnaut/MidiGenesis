// MG-3676: the versioned note matcher mg.match/1 (midi/match.h) and the side-by-side comparison
// (analysis/match_compare.h) on planted MIDI built in memory: descriptors and refusals, identity and edit-2tick pairs
// and groups (the re-pitched three-note chord), hook-legacy-ppq8 survival and the comparison rows.
#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/analysis/match_compare.h"
#include "midigenesis/midi/match.h"
#include "midigenesis/midi/note_events.h"

namespace {

namespace mm = mg::midi;
using Bytes = std::vector<std::uint8_t>;

#define MC_CHECK(x) do { if (!(x)) { std::printf("match_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

struct Note {
    int tick, key, length = 1, velocity = 100;
};
struct Cc {
    int tick, number, value;
};

void vlq(Bytes& out, int v) {
    Bytes tmp{static_cast<std::uint8_t>(v & 0x7F)};
    for (v >>= 7; v; v >>= 7) tmp.insert(tmp.begin(), static_cast<std::uint8_t>(0x80 | (v & 0x7F)));
    out.insert(out.end(), tmp.begin(), tmp.end());
}

Bytes track(const std::string& name, const std::vector<Note>& notes, const std::vector<Cc>& cc = {}) {
    std::vector<std::tuple<int, int, Bytes>> ev{{0, 0, Bytes{0xFF, 0x03, static_cast<std::uint8_t>(name.size())}}};
    std::get<2>(ev[0]).insert(std::get<2>(ev[0]).end(), name.begin(), name.end());
    for (const auto& c : cc) ev.emplace_back(c.tick, 1, Bytes{0xB0, static_cast<std::uint8_t>(c.number), static_cast<std::uint8_t>(c.value)});
    for (const auto& n : notes) {
        ev.emplace_back(n.tick, 2, Bytes{0x90, static_cast<std::uint8_t>(n.key), static_cast<std::uint8_t>(n.velocity)});
        ev.emplace_back(n.tick + n.length, 0, Bytes{0x80, static_cast<std::uint8_t>(n.key), 0});
    }
    std::stable_sort(ev.begin(), ev.end(), [](const auto& a, const auto& b) {
        return std::tie(std::get<0>(a), std::get<1>(a)) < std::tie(std::get<0>(b), std::get<1>(b));
    });
    Bytes data;
    int now = 0;
    for (const auto& [t, order, body] : ev) {
        vlq(data, t - now);
        data.insert(data.end(), body.begin(), body.end());
        now = t;
    }
    for (int b : {0x00, 0xFF, 0x2F, 0x00}) data.push_back(static_cast<std::uint8_t>(b));
    Bytes out{'M', 'T', 'r', 'k'};
    for (int s = 24; s >= 0; s -= 8) out.push_back(static_cast<std::uint8_t>((data.size() >> s) & 0xFF));
    out.insert(out.end(), data.begin(), data.end());
    return out;
}

Bytes file(const std::vector<Bytes>& tracks) {
    Bytes out{'M', 'T', 'h', 'd', 0, 0, 0, 6, 0, 1, 0, static_cast<std::uint8_t>(tracks.size()), 0x01, 0xE0};
    for (const auto& t : tracks) out.insert(out.end(), t.begin(), t.end());
    return out;
}

std::vector<mg::midi::NoteEvent> smf(const std::vector<Bytes>& tracks) {
    Bytes out{'M', 'T', 'h', 'd', 0, 0, 0, 6, 0, 1, 0, static_cast<std::uint8_t>(tracks.size()), 0x01, 0xE0};
    for (const auto& t : tracks) out.insert(out.end(), t.begin(), t.end());
    auto ev = mg::midi::noteEvents(out);
    return ev.ok() ? ev.value() : std::vector<mg::midi::NoteEvent>{};
}


int descriptor() {
    auto e = mm::matcherOf("edit-2tick");
    MC_CHECK(e.ok());
    const auto d = mm::describe(e.value());
    MC_CHECK(d["schema"].asString() == "mg.match/1" && d["mode"].asString() == "edit-2tick" && d["version"].asInt() == 1);
    MC_CHECK(d["tolerance_ticks"].asInt() == 2 && !d.contains("tolerance_override"));
    MC_CHECK(mm::describe(mm::matcherOf("identity").value())["tolerance_ticks"].asInt() == 0);
    MC_CHECK(mm::describe(mm::matcherOf("hook-legacy-ppq8").value())["window"].asString() == "ppq/8");
    MC_CHECK(!mm::matcherOf("fuzzy").ok() && mm::matcherOf("fuzzy").error().code == "match.mode");
    MC_CHECK(!mm::matcherOf("identity", 2).ok());
    auto o = e.value();
    o.tolerance = 0;
    o.toleranceOverride = true;
    MC_CHECK(mm::describe(o)["tolerance_override"].asBool());
    return 0;
}

int chord() {
    // C-E-G re-pitched in place to D-F-A: no rule decides it; both event modes list one ambiguous 3+3 group.
    const auto p = smf({track("Keys", {{0, 60}, {0, 64}, {0, 67}, {480, 72}})});
    const auto c = smf({track("Keys", {{0, 62}, {0, 65}, {0, 69}, {480, 72}})});
    for (const char* mode : {"identity", "edit-2tick"}) {
        const auto r = mm::matchEvents(p, c, mm::matcherOf(mode).value());
        MC_CHECK(r.pairing.pairs.size() == 1 && r.pairing.unresolvedA.size() == 3 && r.pairing.unresolvedB.size() == 3);
        MC_CHECK(r.groups.size() == 1 && r.groups[0].ambiguous && r.groups[0].a.size() == 3 && r.groups[0].b.size() == 3);
        MC_CHECK(r.groups[0].track == "Keys" && r.groups[0].firstOnset == 0 && r.groups[0].lastOnset == 0);
        MC_CHECK(r.ambiguousA == 3 && r.ambiguousB == 3);
    }
    return 0;
}

int modes() {
    // One note re-pitched: edit-2tick pairs it (pitch); identity leaves a one-to-one candidate group, not ambiguous.
    const auto p = smf({track("Bass", {{0, 40}, {480, 43}})});
    const auto c = smf({track("Bass", {{0, 40}, {480, 45}})});
    auto e = mm::matchEvents(p, c, mm::matcherOf("edit-2tick").value());
    MC_CHECK(e.pairing.pairs.size() == 2 && e.groups.empty() && e.pairing.pairs[1].kind == "pitch");
    const auto legacy = mm::pairEvents(p, c, 2);
    MC_CHECK(legacy.pairs.size() == e.pairing.pairs.size());
    for (std::size_t i = 0; i < legacy.pairs.size(); ++i)
        MC_CHECK(legacy.pairs[i].a == e.pairing.pairs[i].a && legacy.pairs[i].b == e.pairing.pairs[i].b && legacy.pairs[i].kind == e.pairing.pairs[i].kind);
    auto i = mm::matchEvents(p, c, mm::matcherOf("identity").value());
    MC_CHECK(i.pairing.pairs.size() == 1 && i.groups.size() == 1 && !i.groups[0].ambiguous && i.ambiguousA == 0);
    // A chord moved as a whole by 1 tick: edit-2tick pairs every note (onset); identity groups nothing (tolerance 0).
    const auto p2 = smf({track("Keys", {{0, 60}, {0, 64}, {0, 67}})});
    const auto c2 = smf({track("Keys", {{1, 60}, {1, 64}, {1, 67}})});
    MC_CHECK(mm::matchEvents(p2, c2, mm::matcherOf("edit-2tick").value()).pairing.pairs.size() == 3);
    auto i2 = mm::matchEvents(p2, c2, mm::matcherOf("identity").value());
    MC_CHECK(i2.pairing.pairs.empty() && i2.groups.empty());
    // Chained nearby onsets join one edit-2tick group (0, 2, 4); a one-sided track forms no group.
    // Two voices per onset, no shared pitch or pitch class: no rule decides, so all six notes a side stay unpaired.
    const auto p3 = smf({track("Pad", {{0, 50}, {0, 53}, {2, 51}, {2, 54}, {4, 52}, {4, 55}}), track("Only A", {{0, 30}})});
    const auto c3 = smf({track("Pad", {{0, 60}, {0, 63}, {2, 61}, {2, 64}, {4, 62}, {4, 65}})});
    auto e3 = mm::matchEvents(p3, c3, mm::matcherOf("edit-2tick").value());
    MC_CHECK(e3.groups.size() == 1 && e3.groups[0].track == "Pad" && e3.groups[0].firstOnset == 0 && e3.groups[0].lastOnset == 4);
    MC_CHECK(e3.pairing.unresolvedA.size() == 7 && e3.groups[0].a.size() == 6 && e3.groups[0].ambiguous);
    return 0;
}

int hook() {
    // Lead top line: the highest key per onset, drum channel left out; window = 480 / 8 = 60 ticks.
    const Bytes mid = file({track("17 Trumpet", {{0, 70}, {0, 74}, {480, 77}, {960, 79}, {1920, 76}, {2400, 79}, {2880, 81}, {3840, 50}})});
    const char* map = R"({"id": "004", "status": "mapped", "lead_track": "17 Trumpet", "o_midi_sha256": "ab",
      "hook_intervals": [3, 2], "occurrences": [
        {"bar": 1, "beat": 1.0, "ticks": [10, 490, 950], "keys": [74, 77, 79]},
        {"bar": 2, "beat": 1.5021, "ticks": [1920, 2400, 2880], "keys": [74, 77, 79]},
        {"bar": 3, "beat": 2, "ticks": [3840, 4320, 4800], "keys": [74, 77, 79]}]})";
    const auto m = mg::Json::parse(map).value();
    auto r = mm::hookSurvival(m, mid, "ab");
    MC_CHECK(r.ok());
    const auto& h = r.value();
    MC_CHECK(h["occurrences"].asInt() == 3 && h["exact"].asInt() == 1 && h["transposed"].asInt() == 1 && h["lost"].asInt() == 1);
    MC_CHECK(h["lost_at"].asArray()[0].asString() == "bar 3 beat 2: [74, 77, 79] -> [50, None, None]");
    MC_CHECK(h["label"].isNull() && h["matcher"]["mode"].asString() == "hook-legacy-ppq8");
    MC_CHECK(std::abs(h["survival"].asDouble() - 2.0 / 3.0) < 1e-12);
    MC_CHECK(mm::hookSurvival(m, mid, "cd").value()["status"].asString() == "map_mismatch");
    auto un = m;
    un["status"] = "unknown";
    MC_CHECK(mm::hookSurvival(un, mid, "ab").value()["reason"].asString() == "title not mapped");
    auto none = m;
    none["occurrences"] = mg::Json(mg::JsonArray{});
    MC_CHECK(mm::hookSurvival(none, mid, "ab").value()["reason"].asString() == "the map has no hook occurrence");
    // All lost: survival 0, label set; beat printed as Python prints a float.
    auto lostAll = mm::hookSurvival(m, file({track("17 Trumpet", {{5000, 40}})}), "ab").value();
    MC_CHECK(lostAll["survival"].asDouble() == 0 && lostAll["label"].asString() == "lead/hook replaced");
    MC_CHECK(lostAll["lost_lines"].asArray()[0].asString() == "bar 1 beat 1.0: [74, 77, 79] -> [None, None, None]");
    MC_CHECK(lostAll["lost_lines"].asArray()[1].asString().rfind("bar 2 beat 1.5021:", 0) == 0);
    return 0;
}

int compare() {
    const auto p = smf({track("Keys", {{0, 60}, {0, 64}, {0, 67}})});
    const auto same = mg::analysis::match::compareStep(p, p, nullptr, nullptr, mm::matcherOf("edit-2tick").value(), mm::matcherOf("identity").value());
    MC_CHECK(same["changed"].asArray().empty() && same["old"]["pairs"].asInt() == 3);
    const auto c = smf({track("Keys", {{0, 60}, {0, 64}, {0, 69}})});  // one re-pitch: paired by edit-2tick only
    const auto one = mg::analysis::match::compareStep(c, p, nullptr, nullptr, mm::matcherOf("edit-2tick").value(), mm::matcherOf("identity").value());
    MC_CHECK(one["old"]["pairs"].asInt() == 3 && one["new"]["pairs"].asInt() == 2 && one["old"]["changed_gross"].asInt() == 1);
    MC_CHECK(one["new"]["changed_gross"].asInt() == 2 && one["changed"].size() == 4);
    const auto km = mg::analysis::sound::readKeymap(R"({"schema":"mg.kit.keymap/1","lanes":{"Keys":{"ranges":[[0,127]]}}})").value();
    const auto withKm = mg::analysis::match::compareStep(c, p, nullptr, &km, mm::matcherOf("edit-2tick").value(), mm::matcherOf("identity").value());
    MC_CHECK(withKm["old"]["silent_new"].asInt() == 0 && withKm["new"].contains("unresolved_new"));
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(match_check, int argc, char** argv) {
    const std::string wanted = argc > 1 ? argv[1] : "";
    int failed = 2;
    if (wanted == "descriptor") failed = descriptor();
    if (wanted == "chord") failed = chord();
    if (wanted == "modes") failed = modes();
    if (wanted == "hook") failed = hook();
    if (wanted == "compare") failed = compare();
    if (failed == 0) std::printf("match_check %s: OK\n", wanted.c_str());
    return failed;
}
