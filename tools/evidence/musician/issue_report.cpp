// MG-1512: `mg_evidence issue-report add|list` (specs/1512-mg-1512-experiment-runner-mg-evidence-musician-persist).
// An issue a person heard is kept in the song's own record as a `listen` event (MG-3663) whose data holds the heard
// excerpt (seconds), the renderer, the time of listening and the song revision (the last recorded MIDI file and its
// sha256), beside the free text. Written only through the record API (chain, time, secret scan); offline.
#include "../commands.h"
#include "song_folder.h"

#include "midigenesis/midi/smf.h"

#include <cmath>
#include <cstdlib>
#include <ctime>

namespace mgevidence {

namespace {

using mg::Json;

bool utcOk(const std::string& t) {
    if (t.size() != 20 || t[4] != '-' || t[7] != '-' || t[10] != 'T' || t[13] != ':' || t[16] != ':' || t[19] != 'Z') return false;
    for (int i : {0, 1, 2, 3, 5, 6, 8, 9, 11, 12, 14, 15, 17, 18})
        if (t[static_cast<std::size_t>(i)] < '0' || t[static_cast<std::size_t>(i)] > '9') return false;
    const int mo = std::atoi(t.substr(5, 2).c_str()), d = std::atoi(t.substr(8, 2).c_str()), h = std::atoi(t.substr(11, 2).c_str()),
              mi = std::atoi(t.substr(14, 2).c_str()), s = std::atoi(t.substr(17, 2).c_str());
    return mo >= 1 && mo <= 12 && d >= 1 && d <= 31 && h <= 23 && mi <= 59 && s <= 59;
}

std::string nowUtc() {
    const std::time_t t = std::time(nullptr);
    std::tm tm{};
#ifdef _WIN32
    gmtime_s(&tm, &t);
#else
    gmtime_r(&t, &tm);
#endif
    char buf[32];
    std::strftime(buf, sizeof buf, "%Y-%m-%dT%H:%M:%SZ", &tm);
    return buf;
}

double seconds(const Args& a, const char* name) {
    const auto v = a.value(name);
    if (!v || v->empty()) throw EvidenceError(kExitUsage, "evidence.usage.argument", std::string("give --") + name + " SECONDS");
    char* end = nullptr;
    const double x = std::strtod(v->c_str(), &end);
    if (end == v->c_str() || *end != '\0' || !std::isfinite(x))
        throw EvidenceError(kExitUsage, "evidence.usage.argument", std::string("--") + name + " is not a number of seconds");
    return x;
}

std::string required(const Args& a, const char* name, std::size_t maxLen) {
    const std::string v = a.value(name).value_or("");
    if (v.empty()) throw EvidenceError(kExitUsage, "evidence.usage.argument", std::string("give --") + name);
    if (v.size() > maxLen)
        throw EvidenceError(kExitUsage, "evidence.usage.argument", std::string("--") + name + " is longer than " + std::to_string(maxLen) + " characters");
    return v;
}

// The song's length in seconds from its MIDI file (tempo map of the product's reader).
double songSeconds(const fs::path& midi) {
    const std::string bytes = readBytes(midi).value_or("");
    const auto smf = mg::midi::readSmf(std::vector<std::uint8_t>(bytes.begin(), bytes.end()));
    if (!smf.ok()) throw EvidenceError(kExitValidation, "evidence.issue.no_revision", "the song's MIDI file cannot be read: " + smf.error().message);
    mg::midi::ImportReport report;
    const auto song = mg::midi::smfToComposition(smf.value(), report);
    if (!song.ok()) throw EvidenceError(kExitValidation, "evidence.issue.no_revision", "the song's MIDI file cannot be read: " + song.error().message);
    return song.value().timeMap.tickToSeconds(song.value().endTick());
}

Outcome add(const Args& a) {
    const std::string songArg = required(a, "song", 4096);
    const std::string author = required(a, "author", 200);
    const std::string text = required(a, "text", 2000);
    const std::string renderer = required(a, "renderer", 200);
    const double from = seconds(a, "from"), to = seconds(a, "to");
    const std::string where = a.value("where").value_or("");
    if (where.size() > 200) throw EvidenceError(kExitUsage, "evidence.usage.argument", "--where is longer than 200 characters");
    const std::string heard = a.value("heard-utc").value_or(nowUtc());
    if (!utcOk(heard)) throw EvidenceError(kExitUsage, "evidence.usage.argument", "--heard-utc must be YYYY-MM-DDTHH:MM:SSZ");

    const fs::path dir = pathFromUtf8(songArg);
    const musician::SongScan s = musician::scanSong(dir);
    if (s.unreadable()) throw EvidenceError(kExitValidation, "evidence.issue.record", "no readable song record in " + songArg);
    if (s.midiPath.empty()) throw EvidenceError(kExitValidation, "evidence.issue.no_revision", "the song has no recorded MIDI file yet");
    if (fileSha256(dir / pathFromUtf8(s.midiPath)).value_or("absent") != s.midiSha)
        throw EvidenceError(kExitValidation, "evidence.issue.revision_changed",
                            s.midiPath + " differs from its recorded revision; record the change first");
    const double length = songSeconds(dir / pathFromUtf8(s.midiPath));
    if (!(from >= 0.0 && from < to && to <= length + 1e-9))
        throw EvidenceError(kExitValidation, "evidence.issue.range",
                            "the heard range must satisfy 0 <= from < to <= " + std::to_string(length) + " s (the song's length)");

    Json excerpt = Json::object();
    excerpt["from_s"] = from;
    excerpt["to_s"] = to;
    Json revision = Json::object();
    revision["path"] = s.midiPath;
    revision["sha256"] = s.midiSha;
    Json data = Json::object();
    data["text"] = text;
    if (!where.empty()) data["where"] = where;
    data["excerpt"] = excerpt;
    data["renderer"] = renderer;
    data["heard_utc"] = heard;
    data["revision"] = revision;
    mg::factory::EventInput in;
    in.kind = "listen";
    in.authorKind = "person";
    in.author = author;
    in.reason = "issue report (MG-1512)";
    in.data = data;
    auto r = mg::factory::appendEvent(pathToUtf8(dir), in);
    if (!r.ok()) throw EvidenceError(kExitValidation, "evidence.issue.record", r.error().code + ": " + r.error().message);
    Json result = Json::object();
    result["schema"] = "mg.evidence.issue_report/1";
    result["seq"] = r.value()["seq"];
    result["issue"] = data;
    Outcome o = Outcome::ok(result);
    o.text = "issue-report: event " + std::to_string(r.value()["seq"].asInt()) + " " + s.midiPath + " " + std::to_string(from) + "-" +
             std::to_string(to) + " s via " + renderer + "\n";
    return o;
}

Json orAbsent(const Json& v) { return v.isNull() ? Json("absent") : v; }

Outcome list(const Args& a) {
    const std::string songArg = required(a, "song", 4096);
    const musician::SongScan s = musician::scanSong(pathFromUtf8(songArg));
    if (s.unreadable()) throw EvidenceError(kExitValidation, "evidence.issue.record", "no readable song record in " + songArg);
    Json issues = Json::array();
    std::string text;
    for (const auto& e : s.events) {
        if (e["kind"].asString() != "listen") continue;
        const Json& d = e["data"];
        Json row = Json::object();
        row["seq"] = e["seq"];
        row["author"] = e["author"]["name"];
        row["recorded_utc"] = e["time"]["utc"];
        row["text"] = d["text"];
        row["where"] = orAbsent(d["where"]);
        row["excerpt"] = orAbsent(d["excerpt"]);
        row["renderer"] = orAbsent(d["renderer"]);
        row["heard_utc"] = orAbsent(d["heard_utc"]);
        row["revision"] = orAbsent(d["revision"]);
        issues.push(row);
        text += std::to_string(e["seq"].asInt()) + "\t" + (d["excerpt"].isNull() ? std::string("absent") : std::to_string(d["excerpt"]["from_s"].asDouble()) + "-" +
                std::to_string(d["excerpt"]["to_s"].asDouble()) + " s") + "\t" + d["renderer"].asString("absent") + "\t" +
                d["heard_utc"].asString("absent") + "\t" + (d["revision"].isNull() ? std::string("absent") : d["revision"]["sha256"].asString().substr(0, 12)) +
                "\t" + d["text"].asString() + "\n";
    }
    Json result = Json::object();
    result["schema"] = "mg.evidence.issue_list/1";
    result["issues"] = issues;
    Outcome o = Outcome::ok(result);
    o.text = "seq\texcerpt\trenderer\theard_utc\trevision\ttext\n" + text;
    return o;
}

}  // namespace

std::vector<Command> issueReportCommands() {
    Command add_;
    add_.name = "issue-report add";
    add_.summary = "keep a heard issue in the song record with its excerpt, renderer, time and song revision (MG-1512)";
    add_.schema = "mg.evidence.issue_report/1";
    add_.usage = "--song DIR --author NAME --text TEXT --from S --to S --renderer NAME [--heard-utc T] [--where TEXT] [--json]";
    add_.valueOptions = {"song", "author", "text", "from", "to", "renderer", "heard-utc", "where"};
    add_.run = add;
    Command list_;
    list_.name = "issue-report list";
    list_.summary = "list a song's issue reports and listening notes (MG-1512)";
    list_.schema = "mg.evidence.issue_list/1";
    list_.usage = "--song DIR [--json]";
    list_.valueOptions = {"song"};
    list_.run = list;
    return {add_, list_};
}

}  // namespace mgevidence
