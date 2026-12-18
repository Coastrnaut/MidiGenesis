// MG-3608: audibility proof cells, measurement, verdicts and receipts on synthetic signals and on recorded floor
// readings (values as the calibration evidence reports them; no private file is read). Also writes the synthetic WAV
// and MIDI inputs of cli.audibility (`write-wav`, `write-midi`).
#include "mg_test_main.h"

#include <array>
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

// (c2) Amendment 002, the legacy adapter: planted dev rows shaped like the calibration export (a -180 dBFS floor row, a
// 1.99 s gate with 0.6 s rendered, a known-plateau row with a loud peak) are read into recorded measurements and judged:
// each is unavailable for the stated reason; a malformed export is refused.
int legacyRowsCase() {
    const std::string head = "title\ttrack\ttick\tattack_seconds\tduration\twritten\ttrigger\tvelocity\tcontrollers\troute\tpeak_dbfs\t"
                             "true_peak_dbtp\tfinal\tcaution\tat_attack\tnext_ms\tnext_value\tminimum\tmaximum\tgate_seconds\topening_swell\tplateau\tid\twav_sha256\n";
    const std::string rows =
        "dev1\tLane A\t100\t1.0\t462\t73\t73\t95\t{'-1': 8192}\tinstrument\t-180.0\t\tunavailable\t\t\t\t\t\t\t0.55\tFalse\tunmeasured\tr1\t\n"
        "dev2\tLane B\t200\t2.0\t102\t98\t98\t67\t{}\tinstrument\t-180.0\t\tunavailable\t\t\t\t\t\t\t0.1314\tFalse\twithin measured interval\tr2\t\n"
        "dev3\tLane C\t300\t3.0\t2862\t37\t37\t86\t{}\tinstrument\t-70.9\t\tunavailable\tswell\t\t1.39\t1\t1\t24\t1.9875\tTrue\tunmeasured\tr3\t\n"
        "dev3\tLane C\t300\t3.0\t2862\t47\t47\t87\t{'7': 100, '11': 64}\tinstrument\t-20.0\t-19.9\tmeasured\t\t\t\t\t\t\t1.9875\tFalse\twithin measured interval\tr4\t\n";
    auto r = au::legacyRows(head + rows, kC, 0.6);
    AU_CHECK(r && r.value().size() == 4);
    auto has = [](const au::Verdict& v, const std::string& part) {
        for (const auto& x : v.reasons)
            if (x.find(part) != std::string::npos) return true;
        return false;
    };
    std::vector<au::Verdict> vs;
    for (const auto& row : r.value()) {
        auto c = au::cellFromJson(row.cell);
        AU_CHECK(c && row.measurement["cell_id"].asString() == c.value().id && row.measurement["schema"].asString() == au::kMeasurementSchema);
        AU_CHECK(c.value().templateSha == kC && row.cell["template"]["reaper_version"].asString() == "legacy-calibration");
        const Json& rec = row.measurement["recorded"];
        AU_CHECK(!rec.contains("momentary_lufs") && rec["rendered_after_attack_s"].asDouble() == 0.6);
        au::Levels l;  // as `studio audibility receipt` reads a recorded measurement
        l.peakDbfs = rec["peak_dbfs"].asDouble(-180.0);
        l.silent = l.peakDbfs <= -180.0;
        l.renderedAfterAttackS = rec["rendered_after_attack_s"].asDouble(0);
        l.loudnessKnown = false;
        vs.push_back(au::judge(c.value(), l, au::Rule{}, {}));
        AU_CHECK(vs.back().verdict == "unavailable");
    }
    AU_CHECK(has(vs[0], "digital silence") && has(vs[0], "plateau unknown") && r.value()[0].cell["cc"]["bend"].asInt() == 8192);
    AU_CHECK(has(vs[1], "digital silence") && !has(vs[1], "plateau"));
    AU_CHECK(has(vs[2], "render ends before the window ends") && has(vs[2], "plateau unknown"));
    AU_CHECK(has(vs[3], "render ends before the window ends") && !has(vs[3], "digital silence") && has(vs[3], "momentary loudness not recorded"));
    AU_CHECK(r.value()[3].cell["cc"]["cc7"].asInt() == 100 && r.value()[3].cell["cc"]["cc11"].asInt() == 64);
    AU_CHECK(r.value()[3].measurement["source"]["event_id"].asString() == "r4");
    // Refusals: a missing column, a row without a numeric peak, a bad source hash.
    AU_CHECK(!au::legacyRows("title\ttrack\n", kC, 0.6));
    std::string noPeak = rows.substr(0, rows.find('\n') + 1);
    noPeak.replace(noPeak.find("-180.0"), 6, "");
    AU_CHECK(!au::legacyRows(head + noPeak, kC, 0.6));
    AU_CHECK(!au::legacyRows(head + rows, "x", 0.6));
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

// Sine parts {start s, dBFS, gate s, decay dB/s after the gate}, summed, stereo float; `seconds` long.
au::Pcm parts(const std::vector<std::array<double, 4>>& ps, double seconds, int rate = 44100) {
    au::Pcm p;
    p.sampleRate = rate;
    p.channels = 2;
    p.bits = 32;
    p.isFloat = true;
    const auto n = static_cast<std::size_t>(seconds * rate);
    p.samples.assign(2, std::vector<double>(n, 0.0));
    for (const auto& q : ps)
        for (std::size_t i = 0; i < n; ++i) {
            const double t = static_cast<double>(i) / rate - q[0];
            if (t < 0) continue;
            const double db = t <= q[2] ? q[1] : q[1] - q[3] * (t - q[2]);
            const double v = std::pow(10.0, db / 20.0) * std::sin(2 * 3.14159265358979323846 * 1000.0 * t);
            p.samples[0][i] += v;
            p.samples[1][i] += v;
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
    // Codex review: frame counting. A 0.4 s window has 4 momentary frames (block ends 0.1 .. 0.4 s after the attack);
    // the blocks reach back 0.3 s before the attack, so the measured pre-roll must be silent and at least 0.3 s long.
    AU_CHECK(l.momentaryLufs.size() == 4 && l.prerollS && std::fabs(*l.prerollS - 1.0) < 1e-9 && l.prerollPeakDbfs && *l.prerollPeakDbfs <= -60.0);
    AU_CHECK(au::measure(p, 1.0, 1.0, r).momentaryLufs.size() == 10);
    // Silent pre-roll and the note's own tail: pass (above). A neighbour's tail alone (the probed note renders nothing, a
    // note started at 0.5 s rings through the window) is unavailable: the pre-roll is not silent.
    const auto neighbour = parts({{0.5, -30.0, 0.05, 30.0}}, 2.0);
    const auto nv = judgeWav(neighbour, c);
    AU_CHECK(nv.verdict == "unavailable");
    bool loudPreroll = false;
    for (const auto& why : nv.reasons) loudPreroll = loudPreroll || why.find("pre-roll is not silent") != std::string::npos;
    AU_CHECK(loudPreroll);
    // The neighbour leaking into the probed note's window does not make an otherwise silent or audible note pass either.
    AU_CHECK(judgeWav(parts({{0.5, -30.0, 0.05, 30.0}, {1.0, -30.0, 0.05, 30.0}}, 2.0), c).verdict == "unavailable");
    // A pre-roll shorter than the block reaches back (attack 0.2 s into the file) is unavailable even when silent.
    const auto early = parts({{0.2, -30.0, 0.05, 30.0}}, 1.2);
    const auto ev = au::judge(c, au::measure(early, 0.2, 0.4, r), r, {});
    AU_CHECK(ev.verdict == "unavailable" && ev.reasons.size() == 1 && ev.reasons[0].find("pre-roll shorter") != std::string::npos);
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

// Owner decision 140: a key cell (title, track, written key, velocity) is cleared by a passing receipt for exactly that
// key cell on the template. Codex review: the receipt also has to match the cell's context (mix, trigger shift, gate
// ticks, CC7/CC11 at the attack, keyswitch) and pin the binary, rule, kit, REAPER version and mix; negative controls below.
int keyCells() {
    au::Rule r;
    // script_sha256: the probe Lua's hash, which `studio audibility receipt` computes and pins (lead, 2026-12-16).
    const Json render = Json::parse(R"({"origin_s": 0, "attack_s": 1.0, "script_sha256": ")" + kA + R"("})").value();
    auto cellCtx = [](int cc11, int shift) {
        Json j = cellJson(1.0, Json(0.0));
        j["gate_ticks"] = 1908;
        j["cc"]["cc11"] = cc11;
        j["trigger"] = 47 + shift;
        return au::cellFromJson(j).value();
    };
    auto bodyOf = [&](const au::Cell& c, const au::Pcm& pcm, const std::string& bin = kD, const Json& rnd = Json()) {
        const auto l = au::measure(pcm, 1.0, au::windowFor(c.gateS, r), r);
        return au::makeReceipt(c, l, au::judge(c, l, r, {}), r, rnd.isNull() ? render : rnd, "wav", kD, bin).body;
    };
    const au::Cell base = cellCtx(100, 0);
    const Json good = bodyOf(base, swell(-30.0, 0.0, 1.0, 2.5));
    AU_CHECK(good["verdict"].asString() == "pass" && good["pins"]["probe_binary_sha256"].asString() == kD &&
             good["pins"]["rule"].asString() == "mg.audibility.rule/2" && good["pins"]["kit_sha256"].asString() == kB &&
             good["pins"]["reaper_version"].asString() == "7.22/win64" && good["pins"]["mix_sha256"].asString() == kC &&
             good["pins"]["probe_script_sha256"].asString() == kA);
    au::KeyReceipts k;
    k.requireScript(kA);
    k.add(good);
    AU_CHECK(k.size() == 1);
    const Json tpl = cellJson(1.0, Json(0.0))["template"];
    auto ask = [](int velocity) {
        au::KeyCell q{"006", "15 Organ", 47, velocity};
        q.mixSha = kC;
        q.shift = 0;
        q.gateTicks = 1908;
        q.cc11 = Json(100);
        return q;
    };
    const auto ok = k.proof(ask(20), tpl);
    AU_CHECK(ok.status == "proven" && ok.receipts == 1 && ok.reason.empty());
    AU_CHECK(k.proof(ask(21), tpl).reason == "no receipt for this key cell");
    AU_CHECK(k.proof({"006", "15 Organ", 47, 20}, tpl).reason.find("does not state its context") != std::string::npos);
    Json other = tpl;
    other["rpp_sha256"] = kC;
    AU_CHECK(k.proof(ask(20), other).status == "refused");
    AU_CHECK(k.proof(ask(20), Json()).status == "proven");
    // Negative controls: expression muted (CC11 = 0), a changed shift, a stale mix sha, another gate.
    auto q = ask(20);
    q.cc11 = Json(0);
    AU_CHECK(k.proof(q, tpl).reason == "receipt only for a different CC11 at the attack");
    q = ask(20);
    q.shift = 12;
    AU_CHECK(k.proof(q, tpl).reason == "receipt only for a different trigger shift");
    q = ask(20);
    q.mixSha = kA;
    AU_CHECK(k.proof(q, tpl).reason == "receipt only for a different mix");
    q = ask(20);
    q.gateTicks = 120;
    AU_CHECK(k.proof(q, tpl).reason == "receipt only for a different gate");
    // Owner decision 141: gate_ticks is optional; given, the receipt's gate must be within +-1 tick. The long-gate receipt
    // (1908 ticks) does not clear a short-gate cell (240 ticks); a short-gate receipt does.
    q = ask(20);
    q.gateTicks = 1909;
    AU_CHECK(k.proof(q, tpl).status == "proven");
    q.gateTicks = std::nullopt;
    AU_CHECK(k.proof(q, tpl).status == "proven");
    q.gateTicks = 240;
    AU_CHECK(k.proof(q, tpl).reason == "receipt only for a different gate");
    {
        Json j = cellJson(0.25, Json(0.0));
        j["gate_ticks"] = 240;
        j["cc"]["cc11"] = 100;
        au::KeyReceipts shortGate;
        shortGate.add(bodyOf(au::cellFromJson(j).value(), swell(-30.0, 0.0, 0.25, 2.0)));
        AU_CHECK(shortGate.proof(q, tpl).status == "proven");
        q.gateTicks = 1908;
        AU_CHECK(shortGate.proof(q, tpl).reason == "receipt only for a different gate");
    }
    // A receipt actually rendered with expression muted renders nothing: refused in that context.
    au::KeyReceipts muted;
    muted.add(bodyOf(cellCtx(0, 0), swell(-300.0, 0.0, 1.0, 2.5)));
    q = ask(20);
    q.cc11 = Json(0);
    AU_CHECK(muted.proof(q, tpl).reason == "no passing receipt (unavailable)");
    // A neighbouring note's tail alone (the probed note silent) is refused.
    au::KeyReceipts leak;
    leak.add(bodyOf(base, parts({{0.5, -30.0, 0.05, 30.0}}, 2.5)));
    AU_CHECK(leak.proof(ask(20), tpl).reason == "no passing receipt (unavailable)");
    // A receipt that does not pin the probe binary never proves a key.
    au::KeyReceipts unpinned;
    unpinned.add(bodyOf(base, swell(-30.0, 0.0, 1.0, 2.5), ""));
    AU_CHECK(unpinned.proof(ask(20), tpl).reason.find("no receipt pins") == 0);
    // Negative controls (lead, 2026-12-16): a receipt whose probe script hash is null, or is another script's, never
    // proves a key; with no required script any pinned hash counts, a null one still does not.
    {
        au::KeyReceipts nullScript;
        nullScript.requireScript(kA);
        nullScript.add(bodyOf(base, swell(-30.0, 0.0, 1.0, 2.5), kD, Json::parse(R"({"origin_s": 0, "attack_s": 1.0})").value()));
        AU_CHECK(nullScript.proof(ask(20), tpl).reason == "receipt does not pin the probe script (probe_script_sha256 null)");
        nullScript.requireScript("");
        AU_CHECK(nullScript.proof(ask(20), tpl).status == "refused");
        au::KeyReceipts otherScript;
        otherScript.requireScript(kA);
        otherScript.add(bodyOf(base, swell(-30.0, 0.0, 1.0, 2.5), kD,
                               Json::parse(R"({"origin_s": 0, "attack_s": 1.0, "script_sha256": ")" + kB + R"("})").value()));
        AU_CHECK(otherScript.proof(ask(20), tpl).reason.find("receipt pins another probe script") == 0);
        otherScript.requireScript("");
        AU_CHECK(otherScript.proof(ask(20), tpl).status == "proven");
    }
    // Contradictory repeats: repeat renders more than 1 dB apart, or a second receipt of the same cell that fails.
    au::KeyReceipts spread;
    Json rep = good;
    rep["repeat"] = Json::parse(R"({"n": 2, "peak_spread_db": 3.0, "momentary_max_spread_db": 3.0})").value();
    spread.add(rep);
    AU_CHECK(spread.proof(ask(20), tpl).reason == "no passing receipt (repeat renders more than 1 dB apart)");
    k.add(bodyOf(base, swell(-75.0, 0.0, 1.0, 2.5)));
    AU_CHECK(k.proof(ask(20), tpl).reason == "receipts disagree for this key cell");
    // A key-cell probe (no tick) uses the first note on that track and key, and records its gate in ticks.
    const Json setup = Json::parse(R"({"schema": "mg.audibility.setup/1", "template": {"rpp_sha256": ")" + kA +
                                   R"(", "fx_state_sha256": ")" + kB + R"(", "reaper_version": "7.22/win64"}, "title": "006", "mix_sha256": ")" + kC +
                                   R"(", "lanes": {"15 Organ": {"shift": 0}}})").value();
    const auto probes = au::probeCells(organMidi(40, 80), setup, "15 Organ", 55, std::nullopt, std::nullopt, {5});
    AU_CHECK(probes && probes.value().size() == 1 && probes.value()[0].key == 55 && probes.value()[0].json["gate_ticks"].asInt() == 480);
    // Decision 141: probe the organ note (1908 ticks) at a 240-tick gate; the CC11 rise at tick 139 stays inside it.
    const auto shortProbe = au::probeCells(organMidi(40, 80), setup, "15 Organ", 47, std::nullopt, std::nullopt, {5}, 240);
    AU_CHECK(shortProbe && shortProbe.value()[0].json["gate_ticks"].asInt() == 240 && std::fabs(shortProbe.value()[0].gateS - 0.25) < 1e-4);
    AU_CHECK(!au::probeCells(organMidi(40, 80), setup, "15 Organ", 47, std::nullopt, std::nullopt, {5}, 0));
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
    if (wanted == "legacy_rows") failed = legacyRowsCase();
    if (wanted == "receipt_stable") failed = receiptStable();
    if (wanted == "new_lows") failed = newLowNotes();
    if (wanted == "tail_window") failed = tailWindow();
    if (wanted == "key_cells") failed = keyCells();
    if (failed == 0) std::printf("audibility_check %s: OK\n", wanted.c_str());
    return failed;
}
