// MG-3678: the must-sound guards in the core (analysis/must_sound.h) on planted MIDI built in memory: key map reading,
// refusals and hash, key states, decision 140 (newly silent, unknown, unresolved, group bound, proven cells, O reference,
// chain), decision 141 (below, exempt one tick, gate receipt) and the absolute (factory) check. The review scripts' oracle
// agrees field by field in cli.sound_parity; the numbers here are the same planted cases.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/analysis/must_sound.h"
#include "midigenesis/midi/note_events.h"

namespace {

namespace snd = mg::analysis::sound;
using Bytes = std::vector<std::uint8_t>;

#define MS_CHECK(x) do { if (!(x)) { std::printf("must_sound_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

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

std::vector<mg::midi::NoteEvent> smf(const std::vector<Bytes>& tracks) {
    Bytes out{'M', 'T', 'h', 'd', 0, 0, 0, 6, 0, 1, 0, static_cast<std::uint8_t>(tracks.size()), 0x01, 0xE0};
    for (const auto& t : tracks) out.insert(out.end(), t.begin(), t.end());
    auto ev = mg::midi::noteEvents(out);
    return ev.ok() ? ev.value() : std::vector<mg::midi::NoteEvent>{};
}

const char* kMap = R"({"schema": "mg.kit.keymap/1", "note": "synthetic two-lane map, no kit data",
  "lanes": {"23 FX hits": {"keys": [60]}, "09 Pad": {"shift": -12, "ranges": [[40, 72]], "probed": [[30, 90]]}}})";

int keymaps() {
    // The hash is the review scripts' fingerprint: sha256 of json.dumps(sort_keys=True, separators=(",", ":"),
    // ensure_ascii=True); the value below was computed by Python for this exact map (non-ASCII and a 1.0 float).
    auto km = snd::readKeymap(R"({"schema":"mg.kit.keymap/1","note":"kit é— 🎵",
        "lanes":{"Zed":{"keys":[60]},"FX":{"shift":-12,"ranges":[[40,72]],"probed":[[30,90]]}},"sources":{"x":1.5,"y":1.0}})");
    MS_CHECK(km.ok());
    MS_CHECK(km.value().sha256 == "10b4eaaf8811965fd1bdff55dc88ee70604a57d4e6595f20fe3f65f2ce0499af");
    MS_CHECK(km.value().lanes.size() == 2 && km.value().lanes[0].name == "Zed" && km.value().lanes[1].name == "FX");  // file order
    for (const char* bad : {R"({"schema":"mg.kit.keymap/2","lanes":{}})", R"({"schema":"mg.kit.keymap/1","lanes":{},"x":1})",
                            R"({"schema":"mg.kit.keymap/1","lanes":{"A":{"shift":128}}})", R"({"schema":"mg.kit.keymap/1","lanes":{"A":{"keys":[128]}}})",
                            R"({"schema":"mg.kit.keymap/1","lanes":{"A":{"ranges":[[5,4]]}}})", R"({"schema":"mg.kit.keymap/1","lanes":{"A":{"keys":[1.0]}}})",
                            R"({"schema":"mg.kit.keymap/1","lanes":{"A":{"shift":true}}})", R"({"schema":"mg.kit.keymap/1","lanes":{"A":{"gain":1}}})",
                            R"({"schema":"mg.kit.keymap/1","lanes":{"":{}}})", R"({"schema":"mg.kit.keymap/1"})", "not json"})
        MS_CHECK(!snd::readKeymap(bad).ok());
    MS_CHECK(snd::readKeymap(R"({"schema":"mg.kit.keymap/1","lanes":{"A":{"probed":null}}})").ok());  // null probed = not given
    return 0;
}

int keyStates() {
    snd::LaneSpec pad{"09 Pad", -12, {{40, 72}}, {}, std::vector<snd::Span>{{30, 90}}};
    MS_CHECK(snd::keyState(pad, 60) == snd::KeyState::Ok);       // trigger 48
    MS_CHECK(snd::keyState(pad, 50) == snd::KeyState::Silent);   // trigger 38: probed, not sounding
    MS_CHECK(snd::keyState(pad, 104) == snd::KeyState::Unknown); // trigger 92: outside every probed range
    MS_CHECK(snd::keyState(pad, 5) == snd::KeyState::Silent);    // trigger -7: outside 0..127
    snd::LaneSpec fx{"FX", 0, {}, {60}, std::nullopt};
    MS_CHECK(snd::keyState(fx, 60) == snd::KeyState::Ok && snd::keyState(fx, 61) == snd::KeyState::Silent);
    return 0;
}

int silent() {
    const auto km = snd::readKeymap(kMap).value();
    auto fx = [](std::vector<Note> n, std::vector<Cc> c = {}) { return track("23 FX hits", n, c); };
    auto pad = [](std::vector<Note> n) { return track("09 Pad", n); };
    const auto parent = smf({fx({{0, 60}, {480, 60}}), pad({{0, 60}, {480, 50}})});
    const auto child = smf({fx({{0, 28}, {481, 60}}), pad({{0, 104}, {480, 49}})});
    auto u = snd::silentNew(km, child, parent, nullptr, {}, false, {});
    MS_CHECK(u["silent_new"].asInt() == 1 && u["lanes"]["23 FX hits"].asInt() == 1 && u["first"].asArray()[0]["trigger"].asInt() == 28);
    MS_CHECK(u["unknown_new"].asInt() == 1 && u["by_reference"]["parent"].asInt() == 1 && u["refused"].asBool());
    MS_CHECK(u["keymap_sha256"].asString() == km.sha256 && u["codes"].size() == 2);
    mg::Json check = mg::Json::object();
    check["keymap_sha256"] = km.sha256;
    check["silent"] = u;
    MS_CHECK(snd::soundStatus(check) == "fail");
    // A receipt for each moved cell clears it; report only never refuses.
    std::vector<snd::ProvenCell> proven{{"23 FX hits", 28, 100, std::nullopt, std::nullopt, std::nullopt},
                                        {"09 Pad", 104, 100, std::nullopt, std::nullopt, std::nullopt}};
    auto cleared = snd::silentNew(km, child, parent, nullptr, {}, false, proven);
    MS_CHECK(!cleared["refused"].asBool() && cleared["receipts_cleared"].asInt() == 2);
    MS_CHECK(!snd::silentNew(km, child, parent, nullptr, {}, true, {})["refused"].asBool());
    // Already silent in the parent: not new, unless it sounded in O.
    const auto c1 = smf({fx({{0, 60}}), pad({{0, 49}})}), p1 = smf({fx({{0, 60}}), pad({{0, 50}})}), o = smf({fx({{0, 60}}), pad({{0, 62}})});
    MS_CHECK(snd::silentNew(km, c1, p1, nullptr, {}, false, {})["silent_new"].asInt() == 0);
    auto r = snd::silentNew(km, c1, p1, &o, {}, false, {});
    MS_CHECK(r["silent_new"].asInt() == 1 && r["by_reference"]["parent"].asInt() == 0 && r["by_reference"]["original"].asInt() == 1);
    auto chained = snd::silentNew(km, c1, p1, &o, {o, smf({fx({{0, 60}}), pad({{0, 61}})})}, false, {});
    MS_CHECK(chained["silent_new"].asInt() == 1 && chained["pairing"].asString().find("parent chain") != std::string::npos);
    // An added note with no counterpart is unresolved, never 0.
    auto added = snd::silentNew(km, smf({fx({{0, 60}, {480, 60}, {960, 28}}), pad({{0, 60}, {480, 50}})}), parent, nullptr, {}, false, {});
    MS_CHECK(added["unresolved_new"].asInt() == 1 && added["silent_new"].asInt() == 0 && added["blocking_total"].asInt() == 1);
    // The controller context at the attack is in the cell.
    auto ccd = snd::silentNew(km, smf({fx({{0, 28}}, {{0, 7, 90}, {0, 11, 64}})}), smf({fx({{0, 60}})}), nullptr, {}, false, {});
    MS_CHECK(ccd["cells"].size() == 1 && ccd["cells"].asArray()[0]["cc7"].asInt() == 90 && ccd["cells"].asArray()[0]["cc11"].asInt() == 64);
    MS_CHECK(ccd["cells"].asArray()[0]["shift"].asInt() == 0);
    // Amendment 001: a receipt carries no controller state, so that cell stays uncleared, still counts as silent and
    // is listed as unclearable (controller state); a cell without controllers is not listed.
    auto stuck = snd::silentNew(km, smf({fx({{0, 28}}, {{0, 7, 90}, {0, 11, 64}})}), smf({fx({{0, 60}})}), nullptr, {}, false,
                                {{"23 FX hits", 28, 100, std::nullopt, std::nullopt, std::nullopt}});
    MS_CHECK(stuck["silent_new"].asInt() == 1 && stuck["unclearable"]["count"].asInt() == 1);
    MS_CHECK(stuck["unclearable"]["reason"].asString() == "controller state" && stuck["unclearable"]["cells"].asArray()[0]["cc7"].asInt() == 90);
    MS_CHECK(u["unclearable"]["count"].asInt() == 0 && u["unclearable"]["cells"].size() == 0);
    return 0;
}

int lengths() {
    const auto km = snd::readKeymap(kMap).value();
    const auto o = smf({track("Bass", {{0, 40, 10}, {480, 41, 12}}), track("Keys", {{0, 60, 30}})});
    const auto c = smf({track("Bass", {{0, 40, 8}, {480, 41, 9}, {960, 42, 8}}), track("Keys", {{0, 60, 29}}), track("New", {{0, 1, 1}})});
    auto l = snd::lengthCheck(c, o, false, {}, &km);
    MS_CHECK(l["below"].asInt() == 2 && l["exempt_one_tick"].asInt() == 2 && l["lanes"]["Bass"]["o_min"].asInt() == 10);
    MS_CHECK(l["lanes"]["Bass"]["cand_min"].asInt() == 8 && l["codes"].asArray()[0].asString() == "needs_length_probe" && l["refused"].asBool());
    MS_CHECK(!l["lanes"].contains("New") && l["cells"].size() == 2 && l["cells"].asArray()[0]["shift"].isNull());
    auto cleared = snd::lengthCheck(c, o, false, {{"Bass", 40, 100, std::nullopt, std::nullopt, 8}}, &km);
    MS_CHECK(cleared["below"].asInt() == 1 && cleared["lanes"]["Bass"]["cleared"].asInt() == 1);
    return 0;
}

int absolute() {
    const auto km = snd::readKeymap(kMap).value();
    auto a = snd::absoluteSound(km, smf({track("23 FX hits", {{0, 60}, {480, 28}}), track("09 Pad", {{0, 104}}), track("Other", {{0, 60}})}));
    MS_CHECK(a["silent"].asInt() == 1 && a["unknown"].asInt() == 2 && a["lanes"]["Other"]["unknown"].asInt() == 1);
    mg::Json check = mg::Json::object();
    check["keymap_sha256"] = km.sha256;
    check["absolute"] = a;
    MS_CHECK(snd::soundStatus(check) == "fail");
    check["absolute"] = snd::absoluteSound(km, smf({track("Other", {{0, 60}})}));
    MS_CHECK(snd::soundStatus(check) == "pending");
    check["absolute"] = snd::absoluteSound(km, smf({track("23 FX hits", {{0, 60}})}));
    MS_CHECK(snd::soundStatus(check) == "pass");
    check["keymap_sha256"] = mg::Json();  // no key map: pending, never pass
    MS_CHECK(snd::soundStatus(check) == "pending");
    return 0;
}

// MG-4847: a track's lane in the map is its exact name, its exact code or its number, never a word of its name.
int laneLookup() {
    const auto song = smf({track("09 Synth bass", {{0, 40}}), track("11 Chord chops guitar", {{0, 80}, {480, 81}, {960, 85}}), track("20 Tenor sax", {{0, 60}})});
    const auto check = [&](const std::string& lanes) {
        const auto km = snd::readKeymap(R"({"schema":"mg.kit.keymap/1","lanes":{)" + lanes + "}}").value();
        mg::Json j = mg::Json::object();
        j["keymap_sha256"] = km.sha256;
        j["absolute"] = snd::absoluteSound(km, song);
        if (const auto unused = snd::keymapUnused(km, song); !unused.empty()) j["keymap_unused"] = unused;
        return j;
    };
    const std::string guitar = R"({"ranges":[[40,80]],"probed":[[40,84]]})", all = R"({"ranges":[[0,127]]})", none = R"({"keys":[]})";
    const auto count = [](const mg::Json& j, const char* lane, const char* state) { return j["absolute"]["lanes"][lane][state].asInt(); };
    // By code: GTR is lane 11 of funk; the lanes "BASS" and "SAX" are not the synth bass and not the tenor sax.
    auto j = check(R"("GTR":)" + guitar + R"(,"BASS":)" + none + R"(,"SAX":)" + none);
    MS_CHECK(count(j, "11 Chord chops guitar", "silent") == 1 && count(j, "11 Chord chops guitar", "unknown") == 1);
    MS_CHECK(count(j, "09 Synth bass", "unknown") == 1 && count(j, "09 Synth bass", "silent") == 0 && count(j, "20 Tenor sax", "silent") == 0);
    // By number, whatever the words say.
    j = check(R"("11 Made-up part":)" + guitar + R"(,"09 Tenor sax":)" + all + R"(,"20 Chord chops guitar":)" + none);
    MS_CHECK(count(j, "11 Chord chops guitar", "silent") == 1 && !j["absolute"]["lanes"].contains("09 Synth bass") && count(j, "20 Tenor sax", "silent") == 1);
    // An exact name goes before a number; without one, two entries with the same number give no lane.
    j = check(R"("11 Other":)" + none + R"(,"11 Chord chops guitar":)" + guitar);
    MS_CHECK(count(j, "11 Chord chops guitar", "silent") == 1);
    j = check(R"("11 One":)" + none + R"(,"011 Two":)" + none);
    MS_CHECK(count(j, "11 Chord chops guitar", "silent") == 0 && count(j, "11 Chord chops guitar", "unknown") == 3);
    // A map of the industrial lanes judges nothing here: never silent, never a pass, and the reason is given.
    j = check(R"("09 Picked bass":)" + none + R"(,"11 Sequenced synth bass":)" + none + R"(,"20 Stabs":)" + none);
    MS_CHECK(j["absolute"]["silent"].asInt() == 0 && j["absolute"]["unknown"].asInt() == 5 && snd::soundStatus(j) == "pending");
    MS_CHECK(j["keymap_unused"].asString() == "the key map is for the industrial lanes, and this song is funk: no key was checked against it");
    MS_CHECK(!check(R"("GTR":)" + guitar).contains("keymap_unused"));
    // The check against a parent song finds the lane by the same rule: by code here.
    const auto chops = [&](int second) { return smf({track("11 Chord chops guitar", {{0, 80}, {480, second}})}); };
    const auto byCode = snd::readKeymap(R"({"schema":"mg.kit.keymap/1","lanes":{"GTR":)" + guitar + "}}").value();
    const auto against = snd::silentNew(byCode, chops(81), chops(80), nullptr, {}, false, {});
    MS_CHECK(against["silent_new"].asInt() == 1 && against["unknown_new"].asInt() == 0);
    // The same words, no number and no code: not the lane.
    const auto km = snd::readKeymap(R"({"schema":"mg.kit.keymap/1","lanes":{"FX":{"keys":[]}}})").value();
    MS_CHECK(snd::absoluteSound(km, smf({track("23 FX hits", {{0, 60}})}))["unknown"].asInt() == 1);
    return 0;
}

// MG-3685 (amendment 001): the industrial profile's pinned map (kit full5, the album-1 render kit): 18 lanes, Storm's measured silent key 47 on the guitar lanes,
// the lead lanes ok only on triggers 60..104, the drum lanes and 24 (Noire) unmapped; an unknown profile is refused.
int profile() {
    auto km = snd::profileKeymap("industrial");
    MS_CHECK(km.ok());
    const auto& m = km.value();
    MS_CHECK(m.lanes.size() == 18);
    MS_CHECK(m.sha256.size() == 64);
    const auto lane = [&](const char* name) -> const snd::LaneSpec* {
        for (const auto& l : m.lanes)
            if (l.name == name) return &l;
        return nullptr;
    };
    const auto* chug = lane("12 Guitar left chug");
    MS_CHECK(chug && chug->shift == 24);
    MS_CHECK(snd::keyState(*chug, 23) == snd::KeyState::Silent);  // trigger 47
    MS_CHECK(snd::keyState(*chug, 24) == snd::KeyState::Ok);      // trigger 48
    MS_CHECK(snd::keyState(*chug, 19) == snd::KeyState::Unknown); // trigger 43: not probed
    const auto* lead = lane("17 Lead synth");
    MS_CHECK(lead && snd::keyState(*lead, 36) == snd::KeyState::Ok && snd::keyState(*lead, 35) == snd::KeyState::Unknown &&
             snd::keyState(*lead, 81) == snd::KeyState::Unknown);
    const auto* ruby = lane("18 Lead double or harmony");  // full5: Ruby at shift 12, RANGE 48..93 under both lead octaves
    MS_CHECK(ruby && ruby->shift == 12 && snd::keyState(*ruby, 48) == snd::KeyState::Ok && snd::keyState(*ruby, 81) == snd::KeyState::Ok &&
             snd::keyState(*ruby, 82) == snd::KeyState::Unknown && snd::keyState(*ruby, 47) == snd::KeyState::Unknown);
    MS_CHECK(m.sources["kit_version"].asString() == "arrangement-only-2-full5-53098d092f");
    MS_CHECK(m.sources["render_pin"]["batch"].asString() == "4306d56c5b0b");
    for (const char* unmapped : {"01 Kick", "02 Snare", "03 Hats", "04 Cymbals", "05 Toms", "06 Machine percussion",
                                 "08 Big impacts", "24 Piano and bells"})
        MS_CHECK(lane(unmapped) == nullptr);
    MS_CHECK(m.sources["calibration"]["sha256"].asString() == "d9e6deec7684bcf740fdd0aee47f0c2c5c82597fb642ab6de4cd874deecb9e59");
    auto again = snd::profileKeymap("industrial");
    MS_CHECK(again.ok() && again.value().sha256 == m.sha256);
    auto bad = snd::profileKeymap("funk");
    MS_CHECK(!bad.ok() && bad.error().code == "sound.keymap_profile");
    MS_CHECK(snd::keymapProfiles() == std::vector<std::string>{"industrial"});
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(must_sound_check, int argc, char** argv) {
    const std::string wanted = argc > 1 ? argv[1] : "";
    int failed = 2;
    if (wanted == "keymaps") failed = keymaps();
    if (wanted == "key_states") failed = keyStates();
    if (wanted == "silent") failed = silent();
    if (wanted == "lengths") failed = lengths();
    if (wanted == "absolute") failed = absolute();
    if (wanted == "profile") failed = profile();
    if (wanted == "lane_lookup") failed = laneLookup();
    if (failed == 0) std::printf("must_sound_check %s: OK\n", wanted.c_str());
    return failed;
}
