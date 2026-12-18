// MG-3608: per-cell audibility proof (see audibility.h). Qt-free, network-free, deterministic.
// Loudness: ITU-R BS.1770 K-weighting (pre-filter and RLB high-pass, coefficients for any sample rate as in the
// recommendation's reference derivation), channel weights 1.0 for the two front channels, momentary = 400 ms block.
#include "midigenesis/analysis/audibility.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <map>
#include <set>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/midi/smf_doc.h"

namespace mg::analysis::audibility {

namespace {

constexpr double kPi = 3.14159265358979323846;
constexpr double kFloorDb = -180.0;
constexpr double kNegInf = -std::numeric_limits<double>::infinity();

double round4(double x) { return std::isfinite(x) ? std::round(x * 1e4) / 1e4 : x; }
Json num4(double x) { return std::isfinite(x) ? Json(round4(x)) : Json(); }
double dbOf(double amplitude) { return amplitude > 0 ? std::max(kFloorDb, 20.0 * std::log10(amplitude)) : kFloorDb; }

Error err(const std::string& code, const std::string& msg) { return Error{code, msg}; }

bool isHexLower(const std::string& s) {
    return std::all_of(s.begin(), s.end(), [](char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'); });
}

bool closedKeys(const Json& j, std::initializer_list<const char*> allowed, std::string& bad) {
    if (!j.isObject()) return false;
    std::set<std::string> ok(allowed.begin(), allowed.end());
    for (const auto& [k, v] : j.asObject())
        if (!ok.count(k)) { bad = k; return false; }
    return true;
}

std::optional<int> intIn(const Json& j, int lo, int hi) {
    if (!j.isInt()) return std::nullopt;
    const auto v = j.asInt();
    if (v < lo || v > hi) return std::nullopt;
    return static_cast<int>(v);
}

// ---------------- K-weighting ----------------
struct Biquad {
    double b0, b1, b2, a1, a2;
    double z1 = 0, z2 = 0;
    double run(double x) {
        const double y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }
};

Biquad preFilter(double fs) {
    const double f0 = 1681.974450955533, G = 3.999843853973347, Q = 0.7071752369554196;
    const double K = std::tan(kPi * f0 / fs);
    const double Vh = std::pow(10.0, G / 20.0), Vb = std::pow(Vh, 0.4996667741545416);
    const double a0 = 1.0 + K / Q + K * K;
    return Biquad{(Vh + Vb * K / Q + K * K) / a0, 2.0 * (K * K - Vh) / a0, (Vh - Vb * K / Q + K * K) / a0,
                  2.0 * (K * K - 1.0) / a0, (1.0 - K / Q + K * K) / a0};
}

Biquad rlbFilter(double fs) {
    const double f0 = 38.13547087602444, Q = 0.5003270373238773;
    const double K = std::tan(kPi * f0 / fs);
    const double a0 = 1.0 + K / Q + K * K;
    return Biquad{1.0, -2.0, 1.0, 2.0 * (K * K - 1.0) / a0, (1.0 - K / Q + K * K) / a0};
}

std::uint32_t le32(const std::vector<std::uint8_t>& b, std::size_t p) {
    return std::uint32_t(b[p]) | (std::uint32_t(b[p + 1]) << 8) | (std::uint32_t(b[p + 2]) << 16) | (std::uint32_t(b[p + 3]) << 24);
}
std::uint16_t le16(const std::vector<std::uint8_t>& b, std::size_t p) { return std::uint16_t(b[p] | (b[p + 1] << 8)); }
void put32(std::vector<std::uint8_t>& o, std::uint32_t v) { for (int i = 0; i < 4; ++i) o.push_back(std::uint8_t(v >> (8 * i))); }
void put16(std::vector<std::uint8_t>& o, std::uint16_t v) { o.push_back(std::uint8_t(v)); o.push_back(std::uint8_t(v >> 8)); }

}  // namespace

bool isSha256(const std::string& s) { return s.size() == 64 && isHexLower(s); }

// ---------------- rule ----------------
Json ruleJson(const Rule& r) {
    JsonObject o;
    o["schema"] = kRuleSchema;
    o["peak_above_dbfs"] = r.peakAboveDbfs;
    o["momentary_max_min_lufs"] = r.momentaryMaxMinLufs;
    o["frame_above_lufs"] = r.frameAboveLufs;
    o["frames_min"] = r.framesMin;
    o["window_min_s"] = r.windowMinS;
    o["block_s"] = r.blockS;
    o["hop_s"] = r.hopS;
    o["preroll_max_dbfs"] = r.prerollMaxDbfs;
    return Json(o);
}

Result<Rule> ruleFromJson(const Json& j) {
    std::string bad;
    if (!closedKeys(j, {"schema", "peak_above_dbfs", "momentary_max_min_lufs", "frame_above_lufs", "frames_min", "window_min_s",
                        "block_s", "hop_s", "preroll_max_dbfs"}, bad) || j["schema"].asString() != kRuleSchema)
        return err("audibility.rule", "rule file must be a mg.audibility.rule/2 object" + (bad.empty() ? "" : " (unknown key " + bad + ")"));
    Rule r;
    auto take = [&](const char* k, double& v, double lo, double hi) {
        if (!j.contains(k)) return true;
        if (!j[k].isNumber() || !std::isfinite(j[k].asDouble()) || j[k].asDouble() < lo || j[k].asDouble() > hi) return false;
        v = j[k].asDouble();
        return true;
    };
    double frames = r.framesMin;
    if (!take("peak_above_dbfs", r.peakAboveDbfs, -180, 0) || !take("momentary_max_min_lufs", r.momentaryMaxMinLufs, -180, 0) ||
        !take("frame_above_lufs", r.frameAboveLufs, -180, 0) || !take("frames_min", frames, 0, 1000) ||
        !take("window_min_s", r.windowMinS, 0.05, 30) || !take("block_s", r.blockS, 0.05, 3) || !take("hop_s", r.hopS, 0.01, 1) ||
        !take("preroll_max_dbfs", r.prerollMaxDbfs, -180, 0))
        return err("audibility.rule", "a rule value is not a number in range");
    r.framesMin = static_cast<int>(frames);
    return r;
}

// ---------------- cells ----------------
Result<Cell> cellFromJson(const Json& j) {
    std::string bad;
    auto fail = [&](const std::string& why) { return Result<Cell>(err("audibility.cell", "invalid cell: " + why)); };
    if (!closedKeys(j, {"schema", "template", "title", "mix_sha256", "track", "key", "trigger", "velocity", "gate_s", "gate_ticks", "cc", "keyswitch"}, bad))
        return fail(bad.empty() ? "not an object" : "unknown key " + bad);
    if (j["schema"].asString() != kCellSchema) return fail("schema must be mg.audibility.cell/1");
    const Json& t = j["template"];
    if (!closedKeys(t, {"rpp_sha256", "fx_state_sha256", "reaper_version"}, bad) || !isSha256(t["rpp_sha256"].asString()) ||
        !isSha256(t["fx_state_sha256"].asString()) || !t["reaper_version"].isString() || t["reaper_version"].asString().empty() ||
        t["reaper_version"].asString().size() > 64)
        return fail("template needs rpp_sha256, fx_state_sha256 (lower-case sha256) and reaper_version");
    if (!j["title"].isString() || j["title"].asString().empty() || j["title"].asString().size() > 64) return fail("title");
    if (!isSha256(j["mix_sha256"].asString())) return fail("mix_sha256");
    if (!j["track"].isString() || j["track"].asString().empty() || j["track"].asString().size() > 128) return fail("track");
    Cell c;
    const auto key = intIn(j["key"], 0, 127), trig = intIn(j["trigger"], 0, 127), vel = intIn(j["velocity"], 1, 127);
    if (!key || !trig || !vel) return fail("key and trigger must be 0..127 and velocity 1..127 (integers)");
    if (!j["gate_s"].isNumber() || !(j["gate_s"].asDouble() > 0) || j["gate_s"].asDouble() > 60) return fail("gate_s must be in (0, 60]");
    const Json& cc = j["cc"];
    if (!closedKeys(cc, {"cc7", "cc11", "bend", "cc11_curve", "cc11_plateau_s"}, bad)) return fail("cc object");
    for (const char* k : {"cc7", "cc11"})
        if (!cc[k].isNull() && !intIn(cc[k], 0, 127)) return fail(std::string("cc.") + k);
    if (!cc["bend"].isNull() && !intIn(cc["bend"], 0, 16383)) return fail("cc.bend");
    if (!cc["cc11_curve"].isArray()) return fail("cc.cc11_curve must be an array");
    double last = 0;
    for (const auto& p : cc["cc11_curve"].asArray()) {
        if (!p.isArray() || p.size() != 2 || !p.asArray()[0].isNumber() || !intIn(p.asArray()[1], 0, 127)) return fail("cc11_curve point");
        const double at = p.asArray()[0].asDouble();
        if (!(at > 0) || at < last) return fail("cc11_curve times must be after the attack and in order");
        last = at;
    }
    if (!cc["cc11_plateau_s"].isNull() && (!cc["cc11_plateau_s"].isNumber() || cc["cc11_plateau_s"].asDouble() < 0))
        return fail("cc.cc11_plateau_s");
    if (!j["keyswitch"].isNull() && !intIn(j["keyswitch"], 0, 127)) return fail("keyswitch");
    if (j.contains("gate_ticks") && (!j["gate_ticks"].isInt() || j["gate_ticks"].asInt() < 0)) return fail("gate_ticks must be a tick count >= 0");
    c.json = j;
    c.id = sha256Hex(j.dump());
    c.templateSha = t["rpp_sha256"].asString();
    c.track = j["track"].asString();
    c.key = *key;
    c.trigger = *trig;
    c.velocity = *vel;
    c.gateS = j["gate_s"].asDouble();
    if (!cc["cc11_plateau_s"].isNull()) c.plateauS = cc["cc11_plateau_s"].asDouble();
    if (!j["keyswitch"].isNull()) c.keyswitch = static_cast<int>(j["keyswitch"].asInt());
    return c;
}

Result<std::vector<Cell>> cellsFromJson(const Json& list) {
    std::string bad;
    if (!closedKeys(list, {"schema", "cells"}, bad) || list["schema"].asString() != kCellsSchema || !list["cells"].isArray())
        return err("audibility.cell", "a cell list is {\"schema\": \"mg.audibility.cells/1\", \"cells\": [...]}");
    std::vector<Cell> out;
    std::set<std::string> seen;
    for (const auto& j : list["cells"].asArray()) {
        auto c = cellFromJson(j);
        if (!c) return c.error();
        if (seen.insert(c.value().id).second) out.push_back(c.value());
    }
    return out;
}

// ---------------- WAV ----------------
Result<Pcm> readWav(const std::vector<std::uint8_t>& b) {
    if (b.size() < 12 || std::string(b.begin(), b.begin() + 4) != "RIFF" || std::string(b.begin() + 8, b.begin() + 12) != "WAVE")
        return err("audibility.wav", "not a RIFF WAVE file");
    Pcm p;
    int format = 0, blockAlign = 0;
    std::size_t dataAt = 0, dataLen = 0;
    bool haveFmt = false;
    for (std::size_t pos = 12; pos + 8 <= b.size();) {
        const std::string id(b.begin() + pos, b.begin() + pos + 4);
        const std::size_t len = le32(b, pos + 4);
        const std::size_t body = pos + 8;
        if (body + len > b.size()) {
            if (id == "data") { dataAt = body; dataLen = (b.size() - body); break; }
            return err("audibility.wav", "truncated chunk " + id);
        }
        if (id == "fmt " && len >= 16) {
            format = le16(b, body);
            p.channels = le16(b, body + 2);
            p.sampleRate = static_cast<int>(le32(b, body + 4));
            blockAlign = le16(b, body + 12);
            p.bits = le16(b, body + 14);
            if (format == 0xFFFE && len >= 26) format = le16(b, body + 24);
            haveFmt = true;
        } else if (id == "data") {
            dataAt = body;
            dataLen = len;
        }
        pos = body + len + (len & 1);
    }
    if (!haveFmt || !dataAt) return err("audibility.wav", "missing fmt or data chunk");
    p.isFloat = format == 3;
    const bool okFormat = (format == 1 && (p.bits == 16 || p.bits == 24 || p.bits == 32)) || (format == 3 && p.bits == 32);
    if (!okFormat || p.channels < 1 || p.channels > 8 || p.sampleRate < 8000 || p.sampleRate > 384000 ||
        blockAlign != p.channels * p.bits / 8)
        return err("audibility.wav", "unsupported WAV format (PCM 16/24/32-bit or float 32-bit, 1..8 channels)");
    const std::size_t frames = dataLen / static_cast<std::size_t>(blockAlign);
    p.samples.assign(static_cast<std::size_t>(p.channels), std::vector<double>(frames));
    const int bytes = p.bits / 8;
    for (std::size_t f = 0; f < frames; ++f)
        for (int c = 0; c < p.channels; ++c) {
            const std::size_t at = dataAt + f * static_cast<std::size_t>(blockAlign) + static_cast<std::size_t>(c * bytes);
            double v = 0;
            if (p.isFloat) {
                const std::uint32_t u = le32(b, at);
                float fl;
                std::memcpy(&fl, &u, 4);
                v = fl;
            } else if (bytes == 2) {
                v = static_cast<std::int16_t>(le16(b, at)) / 32768.0;
            } else if (bytes == 3) {
                std::int32_t s = std::int32_t(b[at]) | (std::int32_t(b[at + 1]) << 8) | (std::int32_t(b[at + 2]) << 16);
                if (s & 0x800000) s -= 0x1000000;
                v = s / 8388608.0;
            } else {
                v = static_cast<std::int32_t>(le32(b, at)) / 2147483648.0;
            }
            p.samples[static_cast<std::size_t>(c)][f] = v;
        }
    return p;
}

std::vector<std::uint8_t> writeWav(const Pcm& p) {
    const int bytes = p.bits / 8;
    const std::size_t frames = p.samples.empty() ? 0 : p.samples[0].size();
    const std::uint32_t dataLen = static_cast<std::uint32_t>(frames * static_cast<std::size_t>(p.channels * bytes));
    std::vector<std::uint8_t> o{'R', 'I', 'F', 'F'};
    put32(o, 36 + dataLen);
    for (char ch : std::string("WAVEfmt ")) o.push_back(static_cast<std::uint8_t>(ch));
    put32(o, 16);
    put16(o, p.isFloat ? 3 : 1);
    put16(o, static_cast<std::uint16_t>(p.channels));
    put32(o, static_cast<std::uint32_t>(p.sampleRate));
    put32(o, static_cast<std::uint32_t>(p.sampleRate * p.channels * bytes));
    put16(o, static_cast<std::uint16_t>(p.channels * bytes));
    put16(o, static_cast<std::uint16_t>(p.bits));
    for (char ch : std::string("data")) o.push_back(static_cast<std::uint8_t>(ch));
    put32(o, dataLen);
    for (std::size_t f = 0; f < frames; ++f)
        for (int c = 0; c < p.channels; ++c) {
            const double v = std::clamp(p.samples[static_cast<std::size_t>(c)][f], -1.0, 1.0);
            if (p.isFloat) {
                const float fl = static_cast<float>(v);
                std::uint32_t u;
                std::memcpy(&u, &fl, 4);
                put32(o, u);
            } else if (bytes == 2) {
                put16(o, static_cast<std::uint16_t>(static_cast<std::int16_t>(std::lround(std::clamp(v * 32768.0, -32768.0, 32767.0)))));
            } else {
                const auto s = static_cast<std::int32_t>(std::lround(std::clamp(v * 8388608.0, -8388608.0, 8388607.0)));
                o.push_back(std::uint8_t(s));
                o.push_back(std::uint8_t(s >> 8));
                o.push_back(std::uint8_t(s >> 16));
            }
        }
    return o;
}

// ---------------- measurement ----------------
Levels measure(const Pcm& pcm, double attackOffsetS, double windowS, const Rule& rule) {
    Levels L;
    const double sr = pcm.sampleRate;
    const std::size_t frames = pcm.samples.empty() ? 0 : pcm.samples[0].size();
    const auto toFrame = [&](double s) { return static_cast<std::size_t>(std::max<long long>(0, std::llround(s * sr))); };
    const std::size_t a = std::min(frames, toFrame(attackOffsetS));
    const std::size_t e = std::min(frames, toFrame(attackOffsetS + windowS));
    L.renderedAfterAttackS = static_cast<double>(frames - a) / sr;
    L.prerollS = static_cast<double>(a) / sr;
    const double railLimit = pcm.isFloat ? 1.0 : 1.0 - 1.0 / std::pow(2.0, pcm.bits - 1);
    double peak = 0, pre = 0;
    for (const auto& ch : pcm.samples) {
        for (std::size_t i = 0; i < a; ++i) pre = std::max(pre, std::fabs(ch[i]));
        for (std::size_t i = a; i < e; ++i) {
            const double v = std::fabs(ch[i]);
            peak = std::max(peak, v);
            if (v >= railLimit) ++L.railSamples;
        }
    }
    L.peakDbfs = dbOf(peak);
    L.silent = peak == 0;
    if (a > 0) L.prerollPeakDbfs = dbOf(pre);
    // K-weighted squares of the whole file (filters primed from the file start), summed over channels 1 and 2 (weight
    // 1.0) and any further channel (weight 1.0; probes are stereo).
    std::vector<double> z(frames, 0.0);
    for (const auto& ch : pcm.samples) {
        Biquad f1 = preFilter(sr), f2 = rlbFilter(sr);
        for (std::size_t i = 0; i < frames; ++i) {
            const double y = f2.run(f1.run(ch[i]));
            z[i] += y * y;
        }
    }
    std::vector<double> cum(frames + 1, 0.0);
    for (std::size_t i = 0; i < frames; ++i) cum[i + 1] = cum[i] + z[i];
    const std::size_t block = std::max<std::size_t>(1, toFrame(rule.blockS));
    for (int k = 1;; ++k) {
        const double endS = k * rule.hopS;
        if (endS > windowS + 1e-9) break;
        const std::size_t end = toFrame(attackOffsetS + endS);
        if (end > frames) break;
        const std::size_t start = end >= block ? end - block : 0;
        const double ms = (cum[end] - cum[start]) / static_cast<double>(block);
        L.momentaryLufs.push_back(ms > 0 ? -0.691 + 10.0 * std::log10(ms) : kNegInf);
    }
    return L;
}

Verdict judge(const Cell& cell, const Levels& L, const Rule& rule, const std::vector<std::string>& problems) {
    Verdict v;
    v.windowS = windowFor(cell.gateS, rule);
    v.maxMomentaryLufs = kNegInf;
    for (double m : L.momentaryLufs) {
        v.maxMomentaryLufs = std::max(v.maxMomentaryLufs, m);
        if (m > rule.frameAboveLufs) ++v.framesAbove;
    }
    std::vector<std::string> unavailable = problems;
    if (!cell.plateauS)
        unavailable.push_back("CC11 plateau unknown: the swell may still rise after the window");
    else if (*cell.plateauS >= v.windowS)
        unavailable.push_back("window ends before the CC11 plateau (plateau " + std::to_string(round4(*cell.plateauS)) + " s, window " +
                              std::to_string(round4(v.windowS)) + " s)");
    if (L.renderedAfterAttackS + 1e-6 < v.windowS)
        unavailable.push_back("render ends before the window ends (rendered " + std::to_string(round4(L.renderedAfterAttackS)) +
                              " s after the attack, window " + std::to_string(round4(v.windowS)) + " s)");
    if (L.silent || L.peakDbfs <= kFloorDb)
        unavailable.push_back("digital silence (-180 dBFS floor): nothing rendered, a range limit and not a level");
    if (L.prerollS && *L.prerollS + 1e-6 < rule.blockS - rule.hopS)
        unavailable.push_back("pre-roll shorter than the momentary block reaches back (" + std::to_string(round4(*L.prerollS)) +
                              " s, needs " + std::to_string(round4(rule.blockS - rule.hopS)) + " s): frames may hold sound from before the attack");
    if (L.prerollPeakDbfs && *L.prerollPeakDbfs > rule.prerollMaxDbfs)
        unavailable.push_back("pre-roll is not silent: the level may not come from this note");
    if (!L.loudnessKnown) unavailable.push_back("momentary loudness not recorded");
    if (!unavailable.empty()) {
        v.verdict = "unavailable";
        v.reasons = unavailable;
        return v;
    }
    if (L.railSamples > 0) v.reasons.push_back("clipping: samples at full scale");
    if (!(L.peakDbfs > rule.peakAboveDbfs)) v.reasons.push_back("peak not above the peak threshold");
    if (!(v.maxMomentaryLufs >= rule.momentaryMaxMinLufs)) v.reasons.push_back("max momentary loudness below the loudness threshold");
    if (v.framesAbove < rule.framesMin) v.reasons.push_back("too few momentary frames above the frame threshold");
    v.verdict = v.reasons.empty() ? "pass" : "fail";
    return v;
}

Receipt makeReceipt(const Cell& cell, const Levels& L, const Verdict& v, const Rule& rule, const Json& render,
                    const std::string& measuredFrom, const std::string& wavSha, const std::string& binarySha) {
    JsonObject o;
    o["schema"] = kReceiptSchema;
    o["schema_version"] = 2;  // 2: decision 138 window attack + max(gate, min_s)
    o["cell_id"] = cell.id;
    o["cell"] = cell.json;
    const Json& t = cell.json["template"];
    JsonObject setup;
    setup["rpp_sha256"] = t["rpp_sha256"];
    setup["fx_state_sha256"] = t["fx_state_sha256"];
    setup["reaper_version"] = t["reaper_version"];
    o["setup"] = Json(setup);
    // Codex review: every receipt pins what produced it.
    JsonObject pins;
    pins["probe_binary_sha256"] = isSha256(binarySha) ? Json(binarySha) : Json();
    pins["probe_script_sha256"] = render["script_sha256"].isString() ? render["script_sha256"] : Json();
    pins["rule"] = kRuleSchema;
    pins["kit_sha256"] = t["fx_state_sha256"];
    pins["project_sha256"] = t["rpp_sha256"];
    pins["reaper_version"] = t["reaper_version"];
    pins["mix_sha256"] = cell.json["mix_sha256"];
    o["pins"] = Json(pins);
    o["measured_from"] = measuredFrom;
    o["wav_sha256"] = wavSha.empty() ? Json() : Json(wavSha);
    o["render"] = render;
    JsonObject w;
    w["from"] = "attack";
    w["length_s"] = num4(v.windowS);
    w["gate_s"] = num4(cell.gateS);
    w["min_s"] = rule.windowMinS;
    w["rule"] = "attack + max(gate, min_s)";
    o["window"] = Json(w);
    JsonObject lv;
    lv["peak_dbfs"] = num4(L.peakDbfs);
    lv["silent"] = L.silent;
    lv["preroll_peak_dbfs"] = L.prerollPeakDbfs ? num4(*L.prerollPeakDbfs) : Json();
    lv["rail_samples"] = L.railSamples;
    lv["rendered_after_attack_s"] = num4(L.renderedAfterAttackS);
    if (L.loudnessKnown) {
        JsonArray m;
        for (double x : L.momentaryLufs) m.push_back(num4(x));
        lv["momentary_lufs"] = Json(m);
    } else {
        lv["momentary_lufs"] = Json();
    }
    lv["max_momentary_lufs"] = num4(v.maxMomentaryLufs);
    lv["frames_above"] = v.framesAbove;
    o["levels"] = Json(lv);
    o["repeat"] = Json();  // filled by the caller when repeats were rendered
    o["rule"] = ruleJson(rule);
    o["verdict"] = v.verdict;
    JsonArray rs;
    for (const auto& r : v.reasons) rs.push_back(r);
    o["reasons"] = Json(rs);
    o["scope"] = "this exact cell only: no other key, velocity, controller context, articulation, title mix or template";
    Receipt r;
    r.body = Json(o);
    r.contentSha = sha256Hex(r.body.dump());
    return r;
}

// ---------------- candidate check ----------------
namespace {

struct Ctl {
    std::int64_t tick;
    int channel;
    int kind;  // 7, 11, or -1 for bend
    int value;
};

double secondsAt(const std::vector<std::array<std::int64_t, 2>>& tempo, int ppq, std::int64_t tick) {
    double s = 0;
    std::int64_t at = 0, usec = 500000;
    for (const auto& [t, u] : tempo) {
        if (t >= tick) break;
        s += static_cast<double>(t - at) * usec / 1e6 / ppq;
        at = t;
        usec = u;
    }
    return s + static_cast<double>(tick - at) * usec / 1e6 / ppq;
}

Result<std::vector<std::vector<Ctl>>> readCtls(const midi::doc::Doc& C) {
    std::vector<std::vector<Ctl>> ctls(C.tracks.size());
    for (std::size_t ti = 0; ti < C.tracks.size(); ++ti)
        for (const auto& e : C.tracks[ti].events) {
            if (e.kind != midi::doc::Kind::Ctl || e.hex.size() != 4) continue;
            const int status = static_cast<int>(e.a), d1 = std::stoi(e.hex.substr(0, 2), nullptr, 16), d2 = std::stoi(e.hex.substr(2, 2), nullptr, 16);
            if ((status & 0xF0) == 0xB0 && (d1 == 7 || d1 == 11)) ctls[ti].push_back({e.tick, status & 0x0F, d1, d2});
            if ((status & 0xF0) == 0xE0) ctls[ti].push_back({e.tick, status & 0x0F, -1, d1 | (d2 << 7)});
        }
    return ctls;
}

Status checkSetup(const Json& setup) {
    std::string bad;
    if (!closedKeys(setup, {"schema", "template", "title", "mix_sha256", "lanes"}, bad) || setup["schema"].asString() != kSetupSchema ||
        !setup["lanes"].isObject())
        return err("audibility.setup", "setup must be a mg.audibility.setup/1 object with template, title, mix_sha256 and lanes");
    return okStatus();
}

// The cell of note `n` of C played at velocity `vel`: the note's own gate and controller context under `setup`.
Result<Cell> noteCell(const midi::doc::Doc& C, const std::vector<std::array<std::int64_t, 2>>& tempo, const std::vector<std::vector<Ctl>>& ctls,
                      const midi::doc::Note& n, int vel, const Json& setup, std::optional<std::int64_t> gateTicks = std::nullopt) {
    const std::int64_t len = gateTicks ? *gateTicks : n[3];
    const auto ti = static_cast<std::size_t>(n[0]);
    const std::string& track = C.tracks[ti].name;
    const int key = static_cast<int>(n[2]), ch = static_cast<int>(n[5]);
    const Json& lane = setup["lanes"][track];
    if (!lane.isObject()) return err("audibility.track", "setup lanes has no entry for track '" + track + "'");
    const int shift = static_cast<int>(lane["shift"].asInt(0));
    const double attack = secondsAt(tempo, C.ppq, n[1]);
    const double gate = secondsAt(tempo, C.ppq, n[1] + len) - attack;
    std::optional<int> cc7, cc11, bend;
    JsonArray curve;
    double plateau = 0;
    for (const auto& c : ctls[ti]) {
        if (c.channel != ch) continue;
        if (c.tick <= n[1]) {
            (c.kind == 7 ? cc7 : c.kind == 11 ? cc11 : bend) = c.value;
        } else if (c.kind == 11 && c.tick < n[1] + len) {
            const double at = round4(secondsAt(tempo, C.ppq, c.tick) - attack);
            curve.push_back(Json(JsonArray{Json(at), Json(c.value)}));
            plateau = at;
        }
    }
    std::optional<int> keyswitch;
    if (lane["keyswitches"].isArray()) {
        std::set<int> ks;
        for (const auto& k : lane["keyswitches"].asArray()) ks.insert(static_cast<int>(k.asInt()));
        std::int64_t best = -1;
        for (const auto& m : midi::doc::notes(C))
            if (static_cast<std::size_t>(m[0]) == ti && m[1] <= n[1] && ks.count(static_cast<int>(m[2]) + shift) && m[1] >= best) {
                best = m[1];
                keyswitch = static_cast<int>(m[2]) + shift;
            }
    }
    JsonObject cc;
    cc["cc7"] = cc7 ? Json(*cc7) : Json();
    cc["cc11"] = cc11 ? Json(*cc11) : Json();
    cc["bend"] = bend ? Json(*bend) : Json();
    cc["cc11_curve"] = Json(curve);
    cc["cc11_plateau_s"] = plateau;
    JsonObject cell;
    cell["schema"] = kCellSchema;
    cell["template"] = setup["template"];
    cell["title"] = setup["title"];
    cell["mix_sha256"] = setup["mix_sha256"];
    cell["track"] = track;
    cell["key"] = key;
    cell["trigger"] = key + shift;
    cell["velocity"] = vel;
    cell["gate_s"] = round4(gate);
    cell["gate_ticks"] = len;
    cell["cc"] = Json(cc);
    cell["keyswitch"] = keyswitch ? Json(*keyswitch) : Json();
    auto c = cellFromJson(Json(cell));
    if (!c) return err("audibility.setup", c.error().message);
    return c.value();
}

}  // namespace

Result<std::vector<NewLow>> newLows(const std::vector<std::uint8_t>& candidateBytes, const std::vector<std::uint8_t>& parentBytes,
                                    const Json& setup) {
    if (auto st = checkSetup(setup); !st) return st.error();
    auto cand = midi::doc::read(candidateBytes);
    if (!cand) return err("audibility.midi", "candidate: " + cand.error().message);
    auto par = midi::doc::read(parentBytes);
    if (!par) return err("audibility.midi", "parent: " + par.error().message);
    const auto& C = cand.value();
    std::map<std::pair<std::string, std::int64_t>, int> parentMin;
    for (const auto& n : midi::doc::notes(par.value())) {
        const auto k = std::make_pair(par.value().tracks[static_cast<std::size_t>(n[0])].name, n[2]);
        auto it = parentMin.find(k);
        if (it == parentMin.end() || n[4] < it->second) parentMin[k] = static_cast<int>(n[4]);
    }
    const auto tempo = midi::doc::tempoMap(C);
    const auto ctls = readCtls(C).value();
    std::vector<NewLow> out;
    for (const auto& n : midi::doc::notes(C)) {
        const auto ti = static_cast<std::size_t>(n[0]);
        const std::string& track = C.tracks[ti].name;
        const int key = static_cast<int>(n[2]), vel = static_cast<int>(n[4]);
        auto pm = parentMin.find({track, key});
        if (pm != parentMin.end() && vel >= pm->second) continue;
        auto c = noteCell(C, tempo, ctls, n, vel, setup);
        if (!c) return c.error();
        NewLow nl;
        nl.track = track;
        nl.tick = n[1];
        nl.key = key;
        nl.velocity = vel;
        if (pm != parentMin.end()) nl.parentMin = pm->second;
        nl.cell = c.value();
        out.push_back(std::move(nl));
    }
    return out;
}

Result<std::vector<Cell>> probeCells(const std::vector<std::uint8_t>& midiBytes, const Json& setup, const std::string& track, int key,
                                     std::optional<std::int64_t> tick, std::optional<std::int64_t> length, const std::vector<int>& velocities,
                                     std::optional<std::int64_t> gateTicks) {
    if (auto st = checkSetup(setup); !st) return st.error();
    if (gateTicks && *gateTicks < 1) return err("audibility.probe", "gate_ticks must be at least 1");
    auto doc = midi::doc::read(midiBytes);
    if (!doc) return err("audibility.midi", doc.error().message);
    const auto& C = doc.value();
    const auto tempo = midi::doc::tempoMap(C);
    const auto ctls = readCtls(C).value();
    for (const auto& n : midi::doc::notes(C)) {
        if (C.tracks[static_cast<std::size_t>(n[0])].name != track || n[2] != key || (tick && n[1] != *tick)) continue;
        if (length && n[3] != *length)
            return err("audibility.probe", "the note at tick " + std::to_string(n[1]) + " lasts " + std::to_string(n[3]) + " ticks, not " +
                                               std::to_string(*length));
        std::vector<Cell> out;
        for (int v : velocities) {
            if (v < 1 || v > 127) return err("audibility.probe", "velocities must be 1..127");
            auto c = noteCell(C, tempo, ctls, n, v, setup, gateTicks);
            if (!c) return c.error();
            out.push_back(c.value());
        }
        return out;
    }
    return err("audibility.probe", "no note on track '" + track + "' at key " + std::to_string(key) +
                                       (tick ? ", tick " + std::to_string(*tick) : std::string(" (any tick)")));
}

std::optional<Json> validReceipt(const std::vector<std::uint8_t>& bytes, const std::string& fileStem, const std::string& folderName) {
    auto j = Json::parse(std::string(bytes.begin(), bytes.end()));
    if (!j || !j.value().isObject()) return std::nullopt;
    Json body = j.value();
    body.mutObject().erase("created_utc");
    if (sha256Hex(body.dump()) != fileStem || body["schema"].asString() != kReceiptSchema ||
        body["cell_id"].asString().substr(0, 16) != folderName || sha256Hex(body["cell"].dump()) != body["cell_id"].asString())
        return std::nullopt;
    return body;
}

namespace {
std::string keyOf(const std::string& title, const std::string& track, std::int64_t key, std::int64_t velocity) {
    JsonObject o;
    o["title"] = title;
    o["track"] = track;
    o["key"] = key;
    o["velocity"] = velocity;
    return Json(o).dump();
}
}  // namespace

void KeyReceipts::add(const Json& body) {
    const Json& c = body["cell"];
    byKey_[keyOf(c["title"].asString(), c["track"].asString(), c["key"].asInt(), c["velocity"].asInt())].push_back(body);
    ++count_;
}

KeyProof KeyReceipts::proof(const KeyCell& cell, const Json& templ) const {
    KeyProof p;
    p.status = "refused";
    auto it = byKey_.find(keyOf(cell.title, cell.track, cell.key, cell.velocity));
    if (it == byKey_.end()) {
        p.reason = "no receipt for this key cell";
        return p;
    }
    const auto ccOk = [](const Json& v) { return v.isNull() || (v.isInt() && v.asInt() >= 0 && v.asInt() <= 127); };
    if (!isSha256(cell.mixSha) || !cell.shift || !ccOk(cell.cc7) || !ccOk(cell.cc11) || !ccOk(cell.keyswitch)) {
        p.reason = "the key cell does not state its context (mix_sha256, shift, cc7, cc11, keyswitch)";
        return p;
    }
    const auto sameInt = [](const Json& a, const Json& b) { return a.isNull() ? b.isNull() : (!b.isNull() && a.asInt() == b.asInt()); };
    // The first context field in which receipt cell `c` differs from the asked-for cell; empty when none.
    const auto differs = [&](const Json& c) -> std::string {
        if (c["mix_sha256"].asString() != cell.mixSha) return "mix";
        if (c["trigger"].asInt() - c["key"].asInt() != *cell.shift) return "trigger shift";
        if (cell.gateTicks) {  // owner decision 141: the receipt's gate within +-1 tick
            if (!c["gate_ticks"].isInt()) return "gate (the receipt does not record gate ticks)";
            const std::int64_t d = c["gate_ticks"].asInt() - *cell.gateTicks;
            if (d > 1 || d < -1) return "gate";
        }
        if (!sameInt(c["cc"]["cc7"], cell.cc7)) return "CC7 at the attack";
        if (!sameInt(c["cc"]["cc11"], cell.cc11)) return "CC11 at the attack";
        if (!sameInt(c["keyswitch"], cell.keyswitch)) return "keyswitch (articulation)";
        return {};
    };
    bool pass = false, contrary = false, onTemplate = false, pinned = false;
    std::string other, firstDiff, scriptProblem;
    for (const auto& b : it->second) {
        const Json& t = b["cell"]["template"];
        if (!templ.isNull() && (t["rpp_sha256"].asString() != templ["rpp_sha256"].asString() ||
                                t["fx_state_sha256"].asString() != templ["fx_state_sha256"].asString() ||
                                t["reaper_version"].asString() != templ["reaper_version"].asString()))
            continue;
        onTemplate = true;
        const Json& pin = b["pins"];
        if (!isSha256(pin["probe_binary_sha256"].asString()) || pin["rule"].asString() != kRuleSchema ||
            pin["kit_sha256"].asString() != t["fx_state_sha256"].asString() || pin["reaper_version"].asString() != t["reaper_version"].asString() ||
            pin["mix_sha256"].asString() != b["cell"]["mix_sha256"].asString())
            continue;
        // The probe script that rendered it (lead, 2026-12-16): null or another script never counts.
        const std::string ss = pin["probe_script_sha256"].isString() ? pin["probe_script_sha256"].asString() : std::string();
        if (!isSha256(ss)) {
            if (scriptProblem.empty()) scriptProblem = "receipt does not pin the probe script (probe_script_sha256 null)";
            continue;
        }
        if (!script_.empty() && ss != script_) {
            if (scriptProblem.empty()) scriptProblem = "receipt pins another probe script (" + ss.substr(0, 12) + ", expected " + script_.substr(0, 12) + ")";
            continue;
        }
        pinned = true;
        if (const std::string d = differs(b["cell"]); !d.empty()) {
            if (firstDiff.empty()) firstDiff = d;
            continue;
        }
        ++p.receipts;
        const Json& rep = b["repeat"];
        const bool repeatsAgree = rep.isNull() || !(rep["peak_spread_db"].asDouble(0) > 1.0);
        if (b["verdict"].asString() == "pass" && b["measured_from"].asString() == "wav" && repeatsAgree) pass = true;
        else contrary = true, other = repeatsAgree ? b["verdict"].asString() : "repeat renders more than 1 dB apart";
    }
    if (!onTemplate) p.reason = "receipt only on a different template, kit/FX state or REAPER version";
    else if (!pinned) p.reason = scriptProblem.empty() ? "no receipt pins the probe binary, rule version, kit, REAPER version and mix" : scriptProblem;
    else if (p.receipts == 0) p.reason = "receipt only for a different " + firstDiff;
    else if (!pass) p.reason = "no passing receipt (" + other + ")";
    else if (contrary) p.reason = "receipts disagree for this key cell";
    else p.status = "proven";
    return p;
}

KeyReceipts loadKeyReceipts(const std::string& dirUtf8, int* invalid, const std::string& requiredScriptSha) {
    KeyReceipts out;
    out.requireScript(requiredScriptSha);
    std::error_code ec;
    for (const auto& cdir : std::filesystem::directory_iterator(pathFromUtf8(dirUtf8), ec)) {
        if (!cdir.is_directory()) continue;
        for (const auto& f : std::filesystem::directory_iterator(cdir.path(), ec)) {
            if (f.path().extension() != ".json") continue;
            auto b = midi::readFileBytes(pathToUtf8(f.path()));
            auto body = b ? validReceipt(b.value(), pathToUtf8(f.path().stem()), pathToUtf8(cdir.path().filename())) : std::nullopt;
            if (!body) {
                if (invalid) ++*invalid;
                continue;
            }
            out.add(*body);
        }
    }
    return out;
}

// ---------------- legacy calibration adapter (amendment 002) ----------------
namespace {

std::vector<std::string> splitOn(const std::string& s, char sep) {
    std::vector<std::string> out(1);
    for (char c : s) {
        if (c == sep) out.emplace_back();
        else out.back() += c;
    }
    return out;
}

std::optional<double> numberOf(const std::string& s) {
    if (s.empty()) return std::nullopt;
    char* end = nullptr;
    const double v = std::strtod(s.c_str(), &end);
    if (end != s.c_str() + s.size() || !std::isfinite(v)) return std::nullopt;
    return v;
}

// The export's controllers column: a Python-style dict such as {} or {'-1': 8192, '7': 100} (key -1 is pitch bend).
std::optional<std::map<int, int>> controllersOf(std::string s) {
    std::map<int, int> out;
    if (s.size() < 2 || s.front() != '{' || s.back() != '}') return std::nullopt;
    s = s.substr(1, s.size() - 2);
    if (s.find_first_not_of(' ') == std::string::npos) return out;
    for (std::string part : splitOn(s, ',')) {
        const auto colon = part.find(':');
        if (colon == std::string::npos) return std::nullopt;
        std::string k = part.substr(0, colon), v = part.substr(colon + 1);
        std::string kk;
        for (char c : k)
            if (c != ' ' && c != '\'' && c != '"') kk += c;
        while (!v.empty() && v.front() == ' ') v.erase(v.begin());
        while (!v.empty() && v.back() == ' ') v.pop_back();
        const auto kn = numberOf(kk), vn = numberOf(v);
        if (!kn || !vn) return std::nullopt;
        out[static_cast<int>(*kn)] = static_cast<int>(*vn);
    }
    return out;
}

}  // namespace

Result<std::vector<LegacyRow>> legacyRows(const std::string& tsv, const std::string& sourceSha, double renderedAfterAttackS) {
    auto fail = [](const std::string& why) { return Result<std::vector<LegacyRow>>(err("audibility.legacy", why)); };
    if (!isSha256(sourceSha)) return fail("the source sha256 must be lower-case sha256");
    if (!(renderedAfterAttackS >= 0) || !std::isfinite(renderedAfterAttackS)) return fail("the rendered length must be a number >= 0");
    std::vector<std::string> lines = splitOn(tsv, '\n');
    for (auto& l : lines)
        if (!l.empty() && l.back() == '\r') l.pop_back();
    if (lines.empty() || lines[0].empty()) return fail("the export has no header row");
    const std::vector<std::string> head = splitOn(lines[0], '\t');
    std::map<std::string, std::size_t> col;
    for (std::size_t i = 0; i < head.size(); ++i) col.emplace(head[i], i);
    for (const char* n : {"title", "track", "written", "trigger", "velocity", "controllers", "peak_dbfs", "gate_seconds", "opening_swell", "plateau", "id"})
        if (!col.count(n)) return fail(std::string("the export has no column ") + n);
    std::vector<LegacyRow> out;
    for (std::size_t li = 1; li < lines.size(); ++li) {
        if (lines[li].empty()) continue;
        const std::vector<std::string> f = splitOn(lines[li], '\t');
        const std::string where = "row " + std::to_string(li);
        if (f.size() != head.size()) return fail(where + ": expected " + std::to_string(head.size()) + " fields");
        auto at = [&](const char* n) -> const std::string& { return f[col.at(n)]; };
        const auto written = numberOf(at("written")), trigger = numberOf(at("trigger")), velocity = numberOf(at("velocity"));
        const auto gate = numberOf(at("gate_seconds")), peak = numberOf(at("peak_dbfs"));
        const auto ctl = controllersOf(at("controllers"));
        if (!written || !trigger || !velocity || !gate || !ctl) return fail(where + ": written, trigger, velocity, gate_seconds or controllers");
        if (!peak) return fail(where + ": no numeric peak_dbfs");
        JsonObject tpl;
        tpl["rpp_sha256"] = sourceSha;
        tpl["fx_state_sha256"] = sourceSha;
        tpl["reaper_version"] = "legacy-calibration";
        JsonObject cc;
        cc["cc7"] = ctl->count(7) ? Json(ctl->at(7)) : Json();
        cc["cc11"] = ctl->count(11) ? Json(ctl->at(11)) : Json();
        cc["bend"] = ctl->count(-1) ? Json(ctl->at(-1)) : Json();
        cc["cc11_curve"] = Json(JsonArray{});
        const bool plateauKnown = at("opening_swell") == "False" && at("plateau") == "within measured interval";
        cc["cc11_plateau_s"] = plateauKnown ? Json(0.0) : Json();
        JsonObject cell;
        cell["schema"] = kCellSchema;
        cell["template"] = Json(tpl);
        cell["title"] = at("title");
        cell["mix_sha256"] = sourceSha;
        cell["track"] = at("track");
        cell["key"] = static_cast<std::int64_t>(*written);
        cell["trigger"] = static_cast<std::int64_t>(*trigger);
        cell["velocity"] = static_cast<std::int64_t>(*velocity);
        cell["gate_s"] = round4(*gate);
        cell["cc"] = Json(cc);
        cell["keyswitch"] = Json();
        auto c = cellFromJson(Json(cell));
        if (!c) return fail(where + ": " + c.error().message);
        JsonObject rec;
        rec["peak_dbfs"] = *peak;
        rec["rendered_after_attack_s"] = renderedAfterAttackS;
        rec["rail_samples"] = 0;
        JsonObject src;
        src["kind"] = "mg.calibration-evidence events.tsv";
        src["sha256"] = sourceSha;
        src["row"] = static_cast<std::int64_t>(li);
        src["event_id"] = at("id");
        JsonObject m;
        m["schema"] = kMeasurementSchema;
        m["cell_id"] = c.value().id;
        m["recorded"] = Json(rec);
        m["source"] = Json(src);
        out.push_back({c.value().json, Json(m)});
    }
    return out;
}

}  // namespace mg::analysis::audibility
