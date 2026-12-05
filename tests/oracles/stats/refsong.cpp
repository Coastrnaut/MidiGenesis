// Independent end-to-end reference song check (MG-863, R6-287; former MG-127 Python oracle). Standard C++20 only.
// Checks the exported bundle against the fixture specification: SMF format 1, constant 128 BPM, 4/4 (read from the raw
// MIDI bytes of the first track), D minor, 160 bars = 16 intro + 32 build + 32 theme + 16 breakdown + 48 climax + 16
// outro, 300 s, seven instrument roles with notes, an evolving energy arc, the hard gate, motif and theme recurrence
// above 0, a recorded motif and a 16-bit stereo preview of 300 to 302 s (RIFF header). No listening review is part of
// this check; it stays pending.
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <set>
#include <sstream>

#include "pyfmt.h"
#include "stats.h"

namespace oracle {

namespace {

std::string readBytes(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    if (!f) throw InputError("cannot read " + path);
    std::ostringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

std::uint32_t be32(const std::string& d, std::size_t i) {
    if (i + 4 > d.size()) throw InputError("SMF truncated");
    return (static_cast<std::uint32_t>(static_cast<unsigned char>(d[i])) << 24) |
           (static_cast<std::uint32_t>(static_cast<unsigned char>(d[i + 1])) << 16) |
           (static_cast<std::uint32_t>(static_cast<unsigned char>(d[i + 2])) << 8) | static_cast<unsigned char>(d[i + 3]);
}

unsigned be16(const std::string& d, std::size_t i) {
    if (i + 2 > d.size()) throw InputError("SMF truncated");
    return (static_cast<unsigned>(static_cast<unsigned char>(d[i])) << 8) | static_cast<unsigned char>(d[i + 1]);
}

unsigned byteAt(const std::string& d, std::size_t i) {
    if (i >= d.size()) throw InputError("SMF truncated");
    return static_cast<unsigned char>(d[i]);
}

std::uint32_t vlq(const std::string& d, std::size_t& i) {
    std::uint32_t v = 0;
    while (true) {
        const unsigned b = byteAt(d, i++);
        v = (v << 7) | (b & 0x7F);
        if (!(b & 0x80)) return v;
    }
}

struct Meta {
    unsigned fmt = 0;
    std::vector<std::pair<long long, std::uint32_t>> tempos;     // tick, microseconds per quarter
    std::vector<std::pair<unsigned, unsigned>> meters;           // numerator, denominator
};

Meta firstTrackMeta(const std::string& path) {
    const std::string d = readBytes(path);
    if (d.compare(0, 4, "MThd") != 0) throw InputError(path + " is not an SMF");
    const std::uint32_t hlen = be32(d, 4);
    Meta m;
    m.fmt = be16(d, 8);
    std::size_t i = 8 + hlen;
    if (d.compare(i, 4, "MTrk") != 0) throw InputError(path + ": first chunk after the header is not MTrk");
    const std::uint32_t tlen = be32(d, i + 4);
    i += 8;
    const std::size_t end = i + tlen;
    long long tick = 0;
    unsigned status = 0;
    while (i < end) {
        tick += vlq(d, i);
        const unsigned b = byteAt(d, i);
        if (b == 0xFF) {
            const unsigned typ = byteAt(d, i + 1);
            std::size_t j = i + 2;
            const std::uint32_t ln = vlq(d, j);
            if (j + ln > d.size()) throw InputError("SMF truncated");
            if (typ == 0x51) {
                std::uint32_t t = 0;
                for (std::uint32_t k = 0; k < ln; ++k) t = (t << 8) | byteAt(d, j + k);
                m.tempos.emplace_back(tick, t);
            } else if (typ == 0x58 && ln >= 2) {
                m.meters.emplace_back(byteAt(d, j), 1u << byteAt(d, j + 1));
            }
            i = j + ln;
        } else if (b == 0xF0 || b == 0xF7) {
            std::size_t j = i + 1;
            const std::uint32_t ln = vlq(d, j);
            i = j + ln;
        } else {
            if (b & 0x80) {
                status = b;
                ++i;
            }
            i += ((status & 0xF0) == 0xC0 || (status & 0xF0) == 0xD0) ? 1 : 2;
        }
    }
    return m;
}

struct Wav {
    unsigned channels = 0;
    unsigned sampleWidth = 0;
    unsigned rate = 0;
    std::uint64_t frames = 0;
};

std::uint32_t le32(const std::string& d, std::size_t i) {
    if (i + 4 > d.size()) throw InputError("WAV truncated");
    return static_cast<unsigned char>(d[i]) | (static_cast<std::uint32_t>(static_cast<unsigned char>(d[i + 1])) << 8) |
           (static_cast<std::uint32_t>(static_cast<unsigned char>(d[i + 2])) << 16) |
           (static_cast<std::uint32_t>(static_cast<unsigned char>(d[i + 3])) << 24);
}

unsigned le16(const std::string& d, std::size_t i) {
    if (i + 2 > d.size()) throw InputError("WAV truncated");
    return static_cast<unsigned char>(d[i]) | (static_cast<unsigned>(static_cast<unsigned char>(d[i + 1])) << 8);
}

// Reads the RIFF chunk headers only (fmt and the size of data).
Wav readWav(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    if (!f) throw InputError("cannot read " + path);
    std::string head(12, '\0');
    f.read(head.data(), 12);
    if (!f || head.compare(0, 4, "RIFF") != 0 || head.compare(8, 4, "WAVE") != 0) throw InputError(path + " is not a RIFF WAVE file");
    Wav w;
    bool haveFmt = false;
    while (true) {
        std::string ch(8, '\0');
        f.read(ch.data(), 8);
        if (!f) break;
        const std::uint32_t size = le32(ch, 4);
        if (ch.compare(0, 4, "fmt ") == 0) {
            std::string body(size, '\0');
            f.read(body.data(), size);
            if (!f || size < 16) throw InputError(path + ": bad fmt chunk");
            w.channels = le16(body, 2);
            w.rate = le32(body, 4);
            w.sampleWidth = (le16(body, 14) + 7) / 8;
            haveFmt = true;
            if (size & 1) f.seekg(1, std::ios::cur);
        } else if (ch.compare(0, 4, "data") == 0) {
            if (!haveFmt || w.channels == 0 || w.sampleWidth == 0) throw InputError(path + ": data before fmt");
            w.frames = size / (w.channels * w.sampleWidth);
            return w;
        } else {
            f.seekg(static_cast<std::streamoff>(size + (size & 1)), std::ios::cur);
        }
    }
    throw InputError(path + ": no data chunk");
}

std::string q(const std::string& s) {
    std::string o = "\"";
    for (char c : s) {
        if (c == '"' || c == '\\') o.push_back('\\');
        o.push_back(c);
    }
    return o + "\"";
}

std::string jnum(const JValue* v) {
    if (!v || v->isNull()) return "null";
    return v->kind == JValue::Kind::Number ? pyRepr(v->d()) : show(*v);
}

}  // namespace

int referenceSong(const std::string& bundle) {
    std::vector<std::string> problems;
    auto check = [&](bool cond, const std::string& msg) {
        if (!cond) problems.push_back(msg);
    };
    const Meta meta = firstTrackMeta(bundle + "/full_composition.mid");
    check(meta.fmt == 1, "SMF format " + std::to_string(meta.fmt) + " != 1");
    std::set<std::uint32_t> distinct;
    for (const auto& t : meta.tempos) distinct.insert(t.second);
    std::string tempoText;
    for (const auto& t : meta.tempos) tempoText += (tempoText.empty() ? "(" : ", (") + std::to_string(t.first) + ", " + std::to_string(t.second) + ")";
    check(!meta.tempos.empty() && meta.tempos[0].second == 468750 && distinct.size() == 1, "tempo map [" + tempoText + "] is not constant 128 BPM");
    check(!meta.meters.empty() && meta.meters[0].first == 4 && meta.meters[0].second == 4, "meter is not 4/4");
    const JValue comp = readOutput(bundle, "composition.json");
    const JValue struc = readOutput(bundle, "musical_structure.json");
    const JValue& key = comp["key"];
    const bool dMinor = key.kind == JValue::Kind::Object && key.obj.size() == 2 && key.has("scale") && key.has("tonic") &&
                        key["scale"].kind == JValue::Kind::String && key["scale"].s() == "minor" && key["tonic"].d() == 2.0;
    check(dMinor, "key " + show(key) + " is not D minor");
    static const std::vector<std::pair<std::string, long long>> EXPECTED = {{"intro", 16}, {"build", 32}, {"theme", 32},
                                                                            {"breakdown", 16}, {"climax", 48}, {"outro", 16}};
    std::vector<std::pair<std::string, long long>> secs;
    std::vector<double> energies;
    for (const JValue& s : struc["sections"].arr) {
        secs.emplace_back(s["label"].s(), s["bars"].i());
        energies.push_back(s["energy"].d());
    }
    std::string secText;
    for (const auto& s : secs) secText += (secText.empty() ? "[\"" : ", [\"") + s.first + "\", " + std::to_string(s.second) + "]";
    secText = "[" + secText + "]";
    check(secs == EXPECTED, "sections " + secText);
    long long sum = 0;
    for (const auto& s : secs) sum += s.second;
    check(struc["bars"].d() == 160.0 && sum == 160, "bar count is not 160");
    check(std::fabs(struc["seconds"].d() - 160.0 * 4 * 60 / 128) < 1e-9, "duration " + show(struc["seconds"]) + " != 300 s");
    static const std::set<std::string> ROLES = {"drums", "bass", "piano", "lead", "strings", "pad", "arpeggio"};
    std::vector<std::string> roles;
    bool allNotes = true;
    for (const JValue& t : comp["tracks"].arr) {
        roles.push_back(t["role"].s());
        allNotes = allNotes && !t["notes"].arr.empty();
    }
    std::string roleText;
    for (const auto& r : roles) roleText += (roleText.empty() ? "" : ", ") + q(r);
    check(std::set<std::string>(roles.begin(), roles.end()) == ROLES && roles.size() == 7, "roles [" + roleText + "]");
    check(allNotes, "a role has no notes");
    bool arc = energies.size() >= 6;
    if (arc) {
        double mx = energies[0];
        for (double e : energies) mx = std::max(mx, e);
        arc = mx == energies[4] && energies[0] < energies[2] && energies[3] < energies[2] && energies[5] < energies[4];
    }
    std::string eText;
    for (double e : energies) eText += (eText.empty() ? "" : ", ") + pyRepr(e);
    check(arc, "energy arc does not evolve as specified: [" + eText + "]");
    const JValue qr = readOutput(bundle, "quality_report.json");
    check(qr.has("hardGatePassed") && qr["hardGatePassed"].kind == JValue::Kind::Bool && qr["hardGatePassed"].b, "hard gate failed");
    auto metric = [&](const std::string& id) -> const JValue* {
        const JValue* found = nullptr;
        for (const JValue& m : qr["metrics"].arr) {
            std::string mid;
            if (m.has("id") && m["id"].kind == JValue::Kind::String && !m["id"].s().empty()) mid = m["id"].s();
            else if (m.has("name") && m["name"].kind == JValue::Kind::String) mid = m["name"].s();
            if (mid == id) found = &m;  // last entry wins, as a dict built from the list
        }
        return found && found->has("value") ? &(*found)["value"] : nullptr;
    };
    for (const char* k : {"melody.motif_recurrence", "longform.theme_recurrence"}) {
        const JValue* v = metric(k);
        check(v && !v->isNull() && v->d() > 0, std::string(k) + " = " + (v ? show(*v) : "None"));
    }
    bool motifs = false;
    if (comp.has("motifs")) {
        const JValue& m = comp["motifs"];
        motifs = m.truthy() || (m.kind == JValue::Kind::Array && !m.arr.empty()) || (m.kind == JValue::Kind::Object && !m.obj.empty()) ||
                 (m.kind == JValue::Kind::String && !m.str.empty());
    }
    check(motifs, "no motif recorded");
    const Wav w = readWav(bundle + "/preview.wav");
    const double secsWav = static_cast<double>(w.frames) / static_cast<double>(w.rate);
    check(w.channels == 2 && w.sampleWidth == 2, "WAV is not 16-bit stereo");
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.3f", secsWav);
    check(300.0 <= secsWav && secsWav <= 302.0, std::string("WAV duration ") + buf + " s not 300 s + release tail");
    const JValue* composite = qr.has("composite") && qr["composite"].has("score") ? &qr["composite"]["score"] : nullptr;
    std::cout << "{\n  \"bundle\": " << q(bundle) << ",\n  \"tempo_us_per_quarter\": "
              << (meta.tempos.empty() ? std::string("null") : std::to_string(meta.tempos[0].second)) << ",\n  \"meter\": "
              << (meta.meters.empty() ? std::string("null")
                                      : "[" + std::to_string(meta.meters[0].first) + ", " + std::to_string(meta.meters[0].second) + "]")
              << ",\n  \"sections\": " << secText << ",\n  \"roles\": [" << roleText << "],\n  \"wav_seconds\": " << pyRepr(pyRound(secsWav, 3))
              << ",\n  \"motif_recurrence\": " << jnum(metric("melody.motif_recurrence")) << ",\n  \"composite\": " << jnum(composite)
              << ",\n  \"listening_review\": \"pending (no human review performed)\",\n  \"problems\": [";
    for (std::size_t i = 0; i < problems.size(); ++i) std::cout << (i ? ", " : "") << q(problems[i]);
    std::cout << "]\n}" << std::endl;
    return problems.empty() ? 0 : 1;
}

}  // namespace oracle
