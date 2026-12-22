// MG-1225: opt-in AI provenance mark (see include/midigenesis/export/ai_provenance.h).
#include "midigenesis/export/ai_provenance.h"

#include <algorithm>
#include <utility>

namespace mg::exporter {
namespace {
std::string list(std::vector<std::string> items, const std::string& empty) {
    for (auto& s : items) std::replace(s.begin(), s.end(), ',', ' ');
    std::sort(items.begin(), items.end());
    items.erase(std::unique(items.begin(), items.end()), items.end());
    if (items.empty()) return empty;
    std::string out;
    for (const auto& s : items) out += (out.empty() ? "" : ",") + s;
    return out;
}
std::string licencePart(std::string licence) {
    if (licence.empty()) return {};
    std::replace(licence.begin(), licence.end(), ';', ',');
    return "; licence=" + licence;
}
}  // namespace

std::string AiProvenanceMark::text() const {
    return "MidiGenesis AI provenance: AI-assisted; models=" + list(models, "unknown model") + "; roles=" + list(roles, "none recorded") +
           "; app=MidiGenesis " + appVersion + "; revision=" + revisionToken + licencePart(licence);
}

void addToSmf(const AiProvenanceMark& mark, midi::SmfFile& smf) {
    if (smf.tracks.empty()) smf.tracks.emplace_back();
    const std::string t = mark.text();
    midi::RawEvent e;
    e.tick = 0;
    e.status = 0xFF;
    e.metaType = 0x01;
    e.data.assign(t.begin(), t.end());
    auto& ev = smf.tracks.front().events;
    ev.insert(ev.begin(), std::move(e));
}

void addLicenceToSmf(const std::string& licence, midi::SmfFile& smf) {
    if (licence.empty()) return;
    if (smf.tracks.empty()) smf.tracks.emplace_back();
    midi::RawEvent e;
    e.tick = 0;
    e.status = 0xFF;
    e.metaType = 0x02;
    e.data.assign(licence.begin(), licence.end());
    auto& ev = smf.tracks.front().events;
    ev.insert(ev.begin(), std::move(e));
}

namespace {
const std::string kMarkPrefix = "MidiGenesis AI provenance: ";

std::vector<std::string> splitList(const std::string& s) {
    std::vector<std::string> out;
    std::size_t from = 0;
    while (from <= s.size()) {
        const auto comma = s.find(',', from);
        const std::string item = s.substr(from, comma == std::string::npos ? std::string::npos : comma - from);
        if (!item.empty()) out.push_back(item);
        if (comma == std::string::npos) break;
        from = comma + 1;
    }
    return out;
}

// "AI-assisted; models=a,b; roles=r; app=MidiGenesis v; revision=t[; licence=x]" behind the prefix.
void readMarkText(const std::string& text, ReadProvenance& r) {
    if (text.rfind(kMarkPrefix, 0) != 0) return;
    std::vector<std::string> parts;
    const std::string body = text.substr(kMarkPrefix.size());
    std::size_t from = 0;
    while (true) {
        const auto sep = body.find("; ", from);
        parts.push_back(body.substr(from, sep == std::string::npos ? std::string::npos : sep - from));
        if (sep == std::string::npos) break;
        from = sep + 2;
    }
    if (parts.empty() || parts[0] != "AI-assisted") return;
    ReadProvenance out;
    out.marked = true;
    out.involvement = parts[0];
    for (std::size_t i = 1; i < parts.size(); ++i) {
        const auto eq = parts[i].find('=');
        if (eq == std::string::npos) continue;
        const std::string key = parts[i].substr(0, eq), value = parts[i].substr(eq + 1);
        if (key == "models") out.models = value == "unknown model" ? std::vector<std::string>{} : splitList(value);
        else if (key == "roles") out.roles = value == "none recorded" ? std::vector<std::string>{} : splitList(value);
        else if (key == "app") out.app = value;
        else if (key == "revision") out.revision = value;
        else if (key == "licence") out.licence = value;
    }
    out.licence = r.licence.empty() ? out.licence : r.licence;
    r = out;
}

std::string unescapeXml(std::string s) {
    for (const auto& [from, to] : {std::pair<std::string, std::string>{"&lt;", "<"}, {"&gt;", ">"}, {"&quot;", "\""}, {"&apos;", "'"}, {"&amp;", "&"}}) {
        std::size_t at = 0;
        while ((at = s.find(from, at)) != std::string::npos) {
            s.replace(at, from.size(), to);
            at += to.size();
        }
    }
    return s;
}

// The text of the first element that starts with `open` and ends with `close`, unescaped; nothing when there is none.
std::string elementText(const std::string& xml, const std::string& open, const std::string& close, std::size_t from = 0) {
    const auto start = xml.find(open, from);
    if (start == std::string::npos) return {};
    const auto bodyStart = start + open.size();
    const auto end = xml.find(close, bodyStart);
    if (end == std::string::npos) return {};
    return unescapeXml(xml.substr(bodyStart, end - bodyStart));
}
}  // namespace

Json ReadProvenance::toJson() const {
    Json j = Json::object();
    Json m = Json::array(), r = Json::array();
    for (const auto& s : models) m.push(s);
    for (const auto& s : roles) r.push(s);
    j["app"] = app;
    j["involvement"] = involvement;
    j["licence"] = licence;
    j["marked"] = marked;
    j["models"] = m;
    j["revision"] = revision;
    j["roles"] = r;
    return j;
}

ReadProvenance readAiProvenance(const midi::SmfFile& smf) {
    ReadProvenance r;
    if (!smf.tracks.empty())
        for (const auto& e : smf.tracks.front().events)
            if (e.isMeta() && e.metaType == 0x02 && e.tick == 0) { r.licence.assign(e.data.begin(), e.data.end()); break; }
    for (const auto& t : smf.tracks)
        for (const auto& e : t.events)
            if (e.isMeta() && e.metaType == 0x01) {
                readMarkText(std::string(e.data.begin(), e.data.end()), r);
                if (r.marked) return r;
            }
    return r;
}

ReadProvenance readAiProvenanceXml(const std::string& musicXml) {
    ReadProvenance r;
    for (std::size_t at = musicXml.find("<rights>"); at != std::string::npos && r.licence.empty(); at = musicXml.find("<rights>", at + 1))
        r.licence = elementText(musicXml, "<rights>", "</rights>", at);
    readMarkText(elementText(musicXml, "<miscellaneous-field name=\"midigenesis-ai-provenance\">", "</miscellaneous-field>"), r);
    return r;
}

const std::vector<ExportNotice>& exportNotices() {
    static const std::vector<ExportNotice> n = {
        {"midi_no_timbre",
         "MIDI holds notes and controllers but no sound: how this song sounds depends on the synth or instrument you choose in "
         "your player or DAW."},
        {"polymeter",
         "One meter applies to all tracks at a time: MGL and the MIDI export cannot write tracks in different meters at once "
         "(polymeter)."},
    };
    return n;
}

}  // namespace mg::exporter
