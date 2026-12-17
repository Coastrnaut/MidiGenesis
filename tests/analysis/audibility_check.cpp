// MG-3608: audibility proof cells, measurement, verdicts and receipts on synthetic signals and on recorded floor
// readings (values as the calibration evidence reports them; no private file is read). Also writes the synthetic WAV
// and MIDI inputs of cli.audibility (`write-wav`, `write-midi`).
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <fstream>
#include <string>
#include <vector>

#include "midigenesis/analysis/audibility.h"
#include "midigenesis/midi/smf_doc.h"

using namespace mg;
namespace au = mg::analysis::audibility;

#define AU_CHECK(x) do { if (!(x)) { std::printf("audibility_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

const std::string kA(64, 'a'), kB(64, 'b'), kC(64, 'c'), kD(64, 'd');

Json cellJson(double gate, Json plateau, int velocity = 20, const std::string& tpl = kA) {
    auto j = Json::parse(R"({"schema": "mg.audibility.cell/1", "template": {"rpp_sha256": "", "fx_state_sha256": "", "reaper_version": "7.22/win64"},
        "title": "006", "mix_sha256": "", "track": "15 Organ", "key": 47, "trigger": 47, "velocity": 1, "gate_s": 1,
        "cc": {"cc7": null, "cc11": 0, "bend": null, "cc11_curve": [], "cc11_plateau_s": null}, "keyswitch": null})").value();
    j["template"]["rpp_sha256"] = tpl;
    j["template"]["fx_state_sha256"] = kB;
    j["mix_sha256"] = kC;
    j["velocity"] = velocity;
    j["gate_s"] = gate;
    j["cc"]["cc11_plateau_s"] = plateau;
    return j;
}

au::Cell cellOf(double gate, Json plateau, int velocity = 20) { return au::cellFromJson(cellJson(gate, plateau, velocity)).value(); }

// Stereo 1 kHz sine: silence before the attack at 1.0 s, a CC11-like swell from -80 dB to `dbfs` over `swellS`, held to
// the gate end, then silence; `seconds` long.
au::Pcm swell(double dbfs, double swellS, double gateS, double seconds, int rate = 44100) {
    au::Pcm p;
    p.sampleRate = rate;
    p.channels = 2;
    p.bits = 32;
    p.isFloat = true;
    const auto n = static_cast<std::size_t>(seconds * rate);
    p.samples.assign(2, std::vector<double>(n, 0.0));
    for (std::size_t i = 0; i < n; ++i) {
        const double t = static_cast<double>(i) / rate - 1.0;
        if (t < 0 || t > gateS) continue;
        const double db = t >= swellS ? dbfs : -80.0 + (dbfs + 80.0) * t / swellS;
        const double v = std::pow(10.0, db / 20.0) * std::sin(2 * 3.14159265358979323846 * 1000.0 * t);
        p.samples[0][i] = v;
        p.samples[1][i] = v;
    }
    return p;
}

au::Verdict judgeWav(const au::Pcm& p, const au::Cell& c) {
    au::Rule r;
    return au::judge(c, au::measure(p, 1.0, au::windowFor(c.gateS, r), r), r, {});
}

// Organ CC11 case: the plateau 243-289 ms after the attack lies inside the window (attack .. attack + max(gate, 0.4 s)), so these
// peaks are measured; none is unavailable because of the gate.
int organPlateau() {
    for (double plateau : {0.243, 0.289}) {
        const au::Cell c = cellOf(1.9875, Json(plateau));
        const auto loud = judgeWav(swell(-48.7, plateau, 1.9875, 3.4), c);
        const auto mid = judgeWav(swell(-56.8, plateau, 1.9875, 3.4), c);
        const auto low = judgeWav(swell(-59.3, plateau, 1.9875, 3.4), c);
        AU_CHECK(loud.verdict == "pass" && loud.framesAbove >= 3 && loud.maxMomentaryLufs >= -55.0);
        AU_CHECK(mid.verdict == "fail" && low.verdict == "fail");
        AU_CHECK(std::fabs(loud.windowS - 1.9875) < 1e-9);
    }
    // The rule thresholds are parameters: a looser loudness floor passes the -56.8 dBFS note.
    au::Rule loose;
    loose.momentaryMaxMinLufs = -58.0;
    const au::Cell c = cellOf(1.9875, Json(0.289));
    const auto p = swell(-56.8, 0.289, 1.9875, 3.4);
    AU_CHECK(au::judge(c, au::measure(p, 1.0, 1.9875, loose), loose, {}).verdict == "pass");
    return 0;
}

// (b) A window that ends before the CC11 plateau is unavailable, never pass, however loud the note is.
int plateauAfterWindow() {
    const auto loud = swell(-20.0, 0.289, 6.0, 7.5);
    AU_CHECK(judgeWav(loud, cellOf(3.0, Json(3.5))).verdict == "unavailable");     // plateau after the 3 s gate
    AU_CHECK(judgeWav(loud, cellOf(0.25, Json(0.5))).verdict == "unavailable");    // plateau after the 0.4 s minimum window
    AU_CHECK(judgeWav(loud, cellOf(6.0, Json())).verdict == "unavailable");        // plateau unknown
    AU_CHECK(judgeWav(loud, cellOf(6.0, Json(0.289))).verdict == "pass");
    // A render shorter than the window is unavailable too (the old 0.6 s calibration renders).
    AU_CHECK(judgeWav(swell(-20.0, 0.0, 2.0, 1.6), cellOf(2.0, Json(0.0))).verdict == "unavailable");
    return 0;
}

// (a) Floor readings as the 351-event calibration recorded them (peak, gate, 0.6 s rendered after the attack, no
// finite loudness): strings 98 and trombone 73 read the -180 dBFS floor, organ keys 37 and 47 a quiet swell opening
// with a 1.99 s gate. All stay unavailable, as recorded; none passes.
int recordedFloor() {
    struct Row { double gate, peak; };
    for (const Row r : {Row{0.1314431499999955, -180.0}, Row{0.5499994500000014, -180.0}, Row{1.987498012499998, -70.95686927924822},
                        Row{1.987498012499998, -63.33499328449687}}) {
        au::Levels l;
        l.peakDbfs = r.peak;
        l.silent = r.peak <= -180.0;
        l.renderedAfterAttackS = 0.6;
        l.loudnessKnown = false;
        const auto v = au::judge(cellOf(r.gate, Json(0.0)), l, au::Rule{}, {});
        AU_CHECK(v.verdict == "unavailable");
    }
    // Digital silence measured from a WAV is unavailable (a range limit, not a level).
    AU_CHECK(judgeWav(swell(-300.0, 0.0, 0.5, 2.0), cellOf(0.5, Json(0.0))).verdict == "unavailable");
    return 0;
}

// (d) The same cell and measurement give the same receipt body and content address; the cell id follows the template.
int receiptStable() {
    const au::Cell c = cellOf(1.9875, Json(0.289));
    const auto p = swell(-48.7, 0.289, 1.9875, 3.4);
    au::Rule r;
    const Json render = Json::parse(R"({"origin_s": 0, "attack_s": 1.0})").value();
    auto once = [&] {
        const auto l = au::measure(p, 1.0, 1.9875, r);
        return au::makeReceipt(c, l, au::judge(c, l, r, {}), r, render, "wav", kD);
    };
    const auto a = once(), b = once();
    AU_CHECK(a.contentSha == b.contentSha && a.body.dump() == b.body.dump());
    AU_CHECK(a.body["schema_version"].asInt() == 2 && a.body["setup"]["fx_state_sha256"].asString() == kB);
    AU_CHECK(a.body["rule"]["frames_min"].asInt() == 3 && a.body["rule"]["momentary_max_min_lufs"].asDouble() == -55.0);
    AU_CHECK(au::cellFromJson(cellJson(1.9875, Json(0.289), 20, kD)).value().id != c.id);
    // WAV round trip (24-bit) keeps the peak within one step.
    au::Pcm q = p;
    q.bits = 24;
    q.isFloat = false;
    const auto back = au::readWav(au::writeWav(q));
    AU_CHECK(back && back.value().bits == 24 && back.value().samples[0].size() == p.samples[0].size());
    const auto l1 = au::measure(back.value(), 1.0, 1.9875, r), l0 = au::measure(p, 1.0, 1.9875, r);
    AU_CHECK(std::fabs(l1.peakDbfs - l0.peakDbfs) < 0.01);
    // A closed schema: an unknown key or a velocity of 0 is refused.
    Json bad = cellJson(1.0, Json(0.0));
    bad["extra"] = 1;
    AU_CHECK(!au::cellFromJson(bad));
    AU_CHECK(!au::cellFromJson(cellJson(1.0, Json(0.0), 0)));
    return 0;
}

// Decision 138 (option A, "Include the ringing tail"): the window runs from the attack to attack + max(gate, 0.4 s).
// A 0.05 s note whose ringing tail is audible passes on the tail; the same short note in digital silence is unavailable.
au::Pcm tail(double dbfs, double gateS, double decayDbPerS, double seconds, int rate = 44100) {
    au::Pcm p;
    p.sampleRate = rate;
    p.channels = 2;
    p.bits = 32;
    p.isFloat = true;
    const auto n = static_cast<std::size_t>(seconds * rate);
    p.samples.assign(2, std::vector<double>(n, 0.0));
    for (std::size_t i = 0; i < n; ++i) {
        const double t = static_cast<double>(i) / rate - 1.0;
        if (t < 0) continue;
        const double db = t <= gateS ? dbfs : dbfs - decayDbPerS * (t - gateS);
        const double v = std::pow(10.0, db / 20.0) * std::sin(2 * 3.14159265358979323846 * 1000.0 * t);
        p.samples[0][i] = v;
        p.samples[1][i] = v;
    }
    return p;
}

int tailWindow() {
    const au::Rule r;
    AU_CHECK(r.windowMinS == 0.4 && au::windowFor(0.05, r) == 0.4 && au::windowFor(1.5, r) == 1.5);
    AU_CHECK(std::string(au::kRuleSchema) == "mg.audibility.rule/2" && au::ruleJson(r)["window_min_s"].asDouble() == 0.4);
    const au::Cell c = cellOf(0.05, Json(0.0));
    const auto ring = judgeWav(tail(-30.0, 0.05, 30.0, 2.0), c);
    AU_CHECK(ring.verdict == "pass" && std::fabs(ring.windowS - 0.4) < 1e-9 && ring.framesAbove >= 3 && ring.maxMomentaryLufs >= -55.0);
    const auto silent = judgeWav(tail(-300.0, 0.05, 0.0, 2.0), c);
    AU_CHECK(silent.verdict == "unavailable" && std::fabs(silent.windowS - 0.4) < 1e-9);
    // The receipt records the decision 138 window.
    const Json render = Json::parse(R"({"origin_s": 0, "attack_s": 1.0})").value();
    const auto p = tail(-30.0, 0.05, 30.0, 2.0);
    const auto l = au::measure(p, 1.0, au::windowFor(c.gateS, r), r);
    const auto rec = au::makeReceipt(c, l, au::judge(c, l, r, {}), r, render, "wav", kD);
    AU_CHECK(rec.body["schema_version"].asInt() == 2 && rec.body["window"]["min_s"].asDouble() == 0.4 &&
             rec.body["window"]["rule"].asString() == "attack + max(gate, min_s)" && rec.body["rule"]["schema"].asString() == "mg.audibility.rule/2");
    // A version 1 rule file (window_cap_s) is refused, so old and new receipts never mix silently.
    AU_CHECK(!au::ruleFromJson(Json::parse(R"({"schema": "mg.audibility.rule/1", "window_cap_s": 3})").value()));
    return 0;
}

// Parent and candidate with one organ note; the candidate lowers the velocity (and adds a CC11 swell).
std::vector<std::uint8_t> organMidi(int velocity, int otherKeyVelocity) {
    midi::doc::Doc d;
    d.ppq = 480;
    midi::doc::Track conductor;
    conductor.events.push_back({0, midi::doc::Kind::Tempo, 500000, 0, 0, ""});
    midi::doc::Track organ;
    organ.name = "15 Organ";
    using K = midi::doc::Kind;
    organ.events.push_back({0, K::Meta, 3, 0, 0, "3135204f7267616e"});  // track name "15 Organ"
    organ.events.push_back({0, K::Ctl, 0xB0, 0, 0, "0b00"});
    organ.events.push_back({0, K::On, 0, 47, velocity, ""});
    organ.events.push_back({139, K::Ctl, 0xB0, 0, 0, "0b64"});
    organ.events.push_back({1908, K::Off, 0, 47, 0, ""});
    organ.events.push_back({1920, K::On, 0, 55, otherKeyVelocity, ""});
    organ.events.push_back({2400, K::Off, 0, 55, 0, ""});
    d.tracks = {conductor, organ};
    return midi::doc::write(d).value();
}

int newLowNotes() {
    const Json setup = Json::parse(R"({"schema": "mg.audibility.setup/1", "template": {"rpp_sha256": ")" + kA +
                                   R"(", "fx_state_sha256": ")" + kB + R"(", "reaper_version": "7.22/win64"}, "title": "006", "mix_sha256": ")" + kC +
                                   R"(", "lanes": {"15 Organ": {"shift": 0}}})").value();
    const auto lows = au::newLows(organMidi(20, 80), organMidi(40, 80), setup);
    AU_CHECK(lows && lows.value().size() == 1);
    const auto& n = lows.value()[0];
    AU_CHECK(n.key == 47 && n.velocity == 20 && n.parentMin && *n.parentMin == 40);
    AU_CHECK(n.cell.json["cc"]["cc11"].asInt() == 0 && n.cell.plateauS && std::fabs(*n.cell.plateauS - 0.1448) < 1e-4);
    AU_CHECK(std::fabs(n.cell.gateS - 1.9875) < 1e-4);
    // No lower velocity, no new low; a key the parent never plays counts as new.
    AU_CHECK(au::newLows(organMidi(40, 80), organMidi(40, 80), setup).value().empty());
    AU_CHECK(au::newLows(organMidi(40, 70), organMidi(40, 80), setup).value().size() == 1);
    // Probe cells at any velocity (Music's ghost-note pilot: 3, 5, 7, 9 plus a control), on a named note.
    const auto probes = au::probeCells(organMidi(40, 80), setup, "15 Organ", 47, 0, 1908, {3, 5, 7, 9, 40});
    AU_CHECK(probes && probes.value().size() == 5 && probes.value()[0].velocity == 3 && probes.value()[4].velocity == 40);
    AU_CHECK(std::fabs(probes.value()[0].gateS - 1.9875) < 1e-4 && probes.value()[0].json["cc"]["cc11"].asInt() == 0);
    AU_CHECK(probes.value()[0].id != probes.value()[1].id);
    AU_CHECK(!au::probeCells(organMidi(40, 80), setup, "15 Organ", 47, 0, 55, {3}));      // wrong length
    AU_CHECK(!au::probeCells(organMidi(40, 80), setup, "15 Organ", 47, 100, {}, {3}));    // no note at that tick
    AU_CHECK(!au::probeCells(organMidi(40, 80), setup, "15 Organ", 47, 0, {}, {0}));      // velocity out of range
    return 0;
}

// Owner decision 140: a key cell (title, track, written key, velocity) is cleared by any passing receipt for exactly that
// key cell on the template; another velocity, another template or a disagreeing receipt is refused.
int keyCells() {
    au::Rule r;
    const Json render = Json::parse(R"({"origin_s": 0, "attack_s": 1.0})").value();
    auto body = [&](double gate, double dbfs) {
        const au::Cell c = cellOf(gate, Json(0.0));
        const auto l = au::measure(swell(dbfs, 0.0, gate, gate + 1.5), 1.0, au::windowFor(gate, r), r);
        return au::makeReceipt(c, l, au::judge(c, l, r, {}), r, render, "wav", kD).body;
    };
    au::KeyReceipts k;
    k.add(body(1.0, -30.0));
    AU_CHECK(k.size() == 1);
    const Json tpl = cellJson(1.0, Json(0.0))["template"];
    const auto ok = k.proof({"006", "15 Organ", 47, 20}, tpl);
    AU_CHECK(ok.status == "proven" && ok.receipts == 1 && ok.reason.empty());
    AU_CHECK(k.proof({"006", "15 Organ", 47, 21}, tpl).reason == "no receipt for this key cell");
    AU_CHECK(k.proof({"006", "15 Organ", 48, 20}, Json()).status == "refused");
    Json other = tpl;
    other["rpp_sha256"] = kC;
    AU_CHECK(k.proof({"006", "15 Organ", 47, 20}, other).status == "refused");
    AU_CHECK(k.proof({"006", "15 Organ", 47, 20}, Json()).status == "proven");
    k.add(body(0.3, -75.0));  // the same key cell with another gate fails: the key cell is no longer proven
    AU_CHECK(k.proof({"006", "15 Organ", 47, 20}, tpl).reason == "receipts disagree for this key cell");
    // A key-cell probe (no tick) uses the first note on that track and key.
    const Json setup = Json::parse(R"({"schema": "mg.audibility.setup/1", "template": {"rpp_sha256": ")" + kA +
                                   R"(", "fx_state_sha256": ")" + kB + R"(", "reaper_version": "7.22/win64"}, "title": "006", "mix_sha256": ")" + kC +
                                   R"(", "lanes": {"15 Organ": {"shift": 0}}})").value();
    const auto probes = au::probeCells(organMidi(40, 80), setup, "15 Organ", 55, std::nullopt, std::nullopt, {5});
    AU_CHECK(probes && probes.value().size() == 1 && probes.value()[0].key == 55);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(audibility_check, int argc, char** argv) {
    const std::string wanted = argc > 1 ? argv[1] : "";
    // Fixture writers of cli.audibility.
    if (wanted == "write-wav" && argc == 7) {  // OUT DBFS SWELL_S GATE_S SECONDS
        au::Pcm p = swell(std::stod(argv[3]), std::stod(argv[4]), std::stod(argv[5]), std::stod(argv[6]));
        p.bits = 24;
        p.isFloat = false;
        const auto bytes = au::writeWav(p);
        std::ofstream(argv[2], std::ios::binary).write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
        return 0;
    }
    if (wanted == "write-midi" && argc == 4) {  // OUT VELOCITY
        const auto bytes = organMidi(std::stoi(argv[3]), 80);
        std::ofstream(argv[2], std::ios::binary).write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
        return 0;
    }
    int failed = 2;
    if (wanted == "organ_plateau") failed = organPlateau();
    if (wanted == "plateau_after_window") failed = plateauAfterWindow();
    if (wanted == "recorded_floor") failed = recordedFloor();
    if (wanted == "receipt_stable") failed = receiptStable();
    if (wanted == "new_lows") failed = newLowNotes();
    if (wanted == "tail_window") failed = tailWindow();
    if (wanted == "key_cells") failed = keyCells();
    if (failed == 0) std::printf("audibility_check %s: OK\n", wanted.c_str());
    return failed;
}
