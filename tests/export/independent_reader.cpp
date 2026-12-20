// MG-1533 (CAP-0178 AC-4): independent reader of written export files (see independent_reader.h). Test code only.
#include "independent_reader.h"

#include <cstddef>
#include <cstdlib>

namespace mgtest {

namespace {

struct Cursor {
    const std::vector<std::uint8_t>& b;
    std::size_t at = 0;
    bool more(std::size_t n = 1) const { return at + n <= b.size(); }
    std::uint32_t be(int n) {
        std::uint32_t v = 0;
        for (int i = 0; i < n; ++i) v = (v << 8) | b[at++];
        return v;
    }
    std::uint32_t varLen() {
        std::uint32_t v = 0;
        for (int i = 0; i < 4 && more(); ++i) {
            const std::uint8_t c = b[at++];
            v = (v << 7) | (c & 0x7F);
            if (!(c & 0x80)) break;
        }
        return v;
    }
};

}  // namespace

SmfReadResult readSmfIndependently(const std::vector<std::uint8_t>& bytes) {
    SmfReadResult r;
    Cursor c{bytes};
    if (!c.more(14) || std::string(bytes.begin(), bytes.begin() + 4) != "MThd") { r.error = "no MThd"; return r; }
    c.at = 4;
    const std::uint32_t hlen = c.be(4);
    r.format = static_cast<int>(c.be(2));
    const int tracks = static_cast<int>(c.be(2));
    r.ppq = static_cast<int>(c.be(2));
    c.at = 8 + hlen;
    for (int ti = 0; ti < tracks; ++ti) {
        if (!c.more(8) || std::string(bytes.begin() + c.at, bytes.begin() + c.at + 4) != "MTrk") { r.error = "no MTrk"; return r; }
        c.at += 4;
        const std::size_t trackLen = c.be(4);  // read first: the length moves the cursor
        const std::size_t end = c.at + trackLen;
        std::int64_t tick = 0;
        std::uint8_t status = 0;
        std::map<int, std::vector<std::size_t>> sounding;  // channel*128+key -> open note indexes
        while (c.at < end && c.more()) {
            tick += c.varLen();
            std::uint8_t s = bytes[c.at];
            if (s & 0x80) { ++c.at; if (s < 0xF0) status = s; } else s = status;  // running status
            if (s == 0xFF) {
                const int type = bytes[c.at++];
                const std::uint32_t len = c.varLen();
                const std::string data(bytes.begin() + c.at, bytes.begin() + c.at + len);
                if (type == 0x51 && len == 3) {
                    r.tempoTicks.push_back(tick);
                    r.tempoMicros.push_back((std::uint8_t(data[0]) << 16) | (std::uint8_t(data[1]) << 8) | std::uint8_t(data[2]));
                } else if (type == 0x59 && len == 2) {
                    r.keySignatures.push_back({static_cast<std::int8_t>(data[0]), std::uint8_t(data[1])});
                } else if (type == 0x01) {
                    r.texts.push_back(data);
                } else if (type == 0x02) {
                    r.copyrights.push_back(data);
                }
                c.at += len;
                continue;
            }
            if (s == 0xF0 || s == 0xF7) { c.at += c.varLen(); continue; }
            const int kind = s & 0xF0, ch = s & 0x0F;
            const int d1 = bytes[c.at++];
            const int d2 = (kind == 0xC0 || kind == 0xD0) ? 0 : bytes[c.at++];
            const int slot = ch * 128 + d1;
            if (kind == 0x90 && d2 > 0) {
                if (!sounding[slot].empty()) ++r.overlappingOns;
                sounding[slot].push_back(r.notes.size());
                r.notes.push_back({ti, ch, d1, d2, tick, -1});
            } else if (kind == 0x80 || (kind == 0x90 && d2 == 0)) {
                auto& open = sounding[slot];
                if (!open.empty()) {
                    r.notes[open.front()].off = tick;
                    open.erase(open.begin());
                }
            } else if (kind == 0xB0) {
                ++r.controllerCounts[d1];
            }
        }
        c.at = end;
    }
    r.ok = true;
    return r;
}

namespace {
int count(const std::string& s, const std::string& what) {
    int n = 0;
    for (std::size_t at = s.find(what); at != std::string::npos; at = s.find(what, at + what.size())) ++n;
    return n;
}
std::string between(const std::string& s, const std::string& open, const std::string& close) {
    const auto a = s.find(open);
    if (a == std::string::npos) return {};
    const auto b = s.find(close, a + open.size());
    return b == std::string::npos ? std::string() : s.substr(a + open.size(), b - a - open.size());
}
std::string unescape(std::string s) {
    const std::pair<const char*, const char*> table[] = {{"&lt;", "<"}, {"&gt;", ">"}, {"&quot;", "\""}, {"&apos;", "'"}, {"&amp;", "&"}};
    for (const auto& [from, to] : table)
        for (std::size_t at = s.find(from); at != std::string::npos; at = s.find(from, at + 1)) s.replace(at, std::string(from).size(), to);
    return s;
}
}  // namespace

ScoreReadResult readScoreIndependently(const std::string& xml) {
    ScoreReadResult r;
    r.parts = count(xml, "<part id=");
    r.notes = count(xml, "<note>") + count(xml, "<note ");
    const std::string tempo = "<sound tempo=\"";
    for (std::size_t at = xml.find(tempo); at != std::string::npos; at = xml.find(tempo, at + 1)) {
        ++r.soundTempos;
        r.tempoValues.push_back(std::atoi(xml.c_str() + at + tempo.size()));
    }
    r.accents = count(xml, "<accent/>") + count(xml, "<strong-accent");
    r.dynamicsMarks = count(xml, "<dynamics>");
    for (std::size_t at = xml.find("<note "); at != std::string::npos; at = xml.find("<note ", at + 1)) {
        const auto close = xml.find('>', at);
        if (xml.substr(at, close - at).find("dynamics=") != std::string::npos) ++r.perNoteDynamics;
    }
    r.controllerElements = count(xml, "<pedal") + count(xml, "damper-pedal") + count(xml, "soft-pedal") + count(xml, "<bend");
    r.divisions = std::atoi(between(xml, "<divisions>", "</divisions>").c_str());
    int part = -1;
    for (std::size_t at = 0;;) {
        const auto p = xml.find("<part id=", at), n1 = xml.find("<note>", at), n2 = xml.find("<note ", at);
        const auto n = std::min(n1, n2);
        if (n == std::string::npos) break;
        if (p < n) { ++part; at = p + 1; continue; }
        const auto end = xml.find("</note>", n);
        if (end == std::string::npos) break;
        const std::string body = xml.substr(n, end - n);
        ScoreNote sn;
        sn.part = part;
        sn.rest = body.find("<rest") != std::string::npos;
        sn.step = between(body, "<step>", "</step>");
        sn.alter = std::atoi(between(body, "<alter>", "</alter>").c_str());
        sn.octave = std::atoi(between(body, "<octave>", "</octave>").c_str());
        sn.duration = std::atoi(between(body, "<duration>", "</duration>").c_str());
        r.noteList.push_back(sn);
        at = end;
    }
    r.rights = unescape(between(xml, "<rights>", "</rights>"));
    r.aiMark = unescape(between(xml, "<miscellaneous-field name=\"midigenesis-ai-provenance\">", "</miscellaneous-field>"));
    return r;
}

}  // namespace mgtest
