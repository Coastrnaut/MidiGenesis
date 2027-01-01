// MG-4833 (ruling 294): the files of a run folder that guard money or an approval are never guessed. A cost cap that does not read, an
// attempt whose record is lost, and a pilot release that names nobody stop the run before its next send. See midigenesis/ai/factory.h.
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <map>
#include <mutex>
#include <set>
#include <sstream>
#include <thread>
#include <utility>

#include "midigenesis/ai/factory.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/guard_file.h"
#include "midigenesis/core/project.h"

namespace fs = std::filesystem;

namespace mg::ai::factory {

std::string outcomeProblem(const Json& r) {
    if (!r.isObject()) return "it is damaged";
    const std::string schema = r["schema"].asString();
    if (schema != kAttemptSchema) return schema.rfind("mg.factory.attempt/", 0) == 0 ? "a newer version of MidiGenesis wrote it" : "it is damaged";
    if (!r["state"].isString() || r["state"].asString().empty()) return "it does not say how the song ended";
    if (r.contains("code") && !r["code"].isNull() && !r["code"].isString()) return "the reason why the song ended does not read";
    return "";
}

std::string recordProblem(const Json& r) {
    if (const std::string ended = outcomeProblem(r); !ended.empty()) return ended;
    // No cost at all is a route that gives none: it counts at the worst case. A cost that does not read is a lost amount.
    if (r.contains("cost_usd_eq") && !r["cost_usd_eq"].isNull()) {
        const Json& cost = r["cost_usd_eq"];
        if (!cost.isNumber() || !std::isfinite(cost.asDouble()) || cost.asDouble() < 0) return "its cost does not read";
    }
    if (!r.contains("limit") || r["limit"].isNull()) return "";
    const Json& limit = r["limit"];
    if (!limit.isObject() || !limit["kind"].isString()) return "it does not say which limit was reached";
    if (limit["kind"].asString() != "session" || limit["resets_at"].isNull()) return "";  // no time was named: nothing to wait for
    if (!limit["resets_at"].isInt() || limit["resets_at"].asInt() <= 0 || !r["ended_at"].isInt() || r["ended_at"].asInt() <= 0)
        return "the time at which the session limit resets does not read";
    return "";
}

// A folder of an attempt is made just before its song is sent; one that can't be looked for counts as there.
static bool attemptFolderThere(const fs::path& cells) {
    std::error_code ec;
    if (!fs::exists(cells, ec)) return static_cast<bool>(ec);
    for (fs::directory_iterator song(cells, ec), end; !ec && song != end; song.increment(ec)) {
        std::error_code in;
        if (!song->is_directory(in)) continue;
        for (fs::directory_iterator a(song->path(), in), none; !in && a != none; a.increment(in))
            if (pathToUtf8(a->path().filename()).rfind("attempt-", 0) == 0) return true;
        if (in) return true;
    }
    return static_cast<bool>(ec);
}

std::string lookFirstText(fs::path folder) {
    return "look in " + pathToUtf8(folder.make_preferred()) + " first: if its answer came, it is in reply.txt there";
}

std::string planLostText(const fs::path& runDir) {
    const fs::path file = runDir / "run.json";
    std::error_code ec;
    const bool there = fs::exists(file, ec) || ec;
    bool used = there;
    for (const char* sign : {"events.log", "runner.epoch"}) used = used || fs::exists(runDir / sign, ec) || ec;
    used = used || attemptFolderThere(runDir / "cells");
    if (!used) return "use a new folder or the run's own folder";
    fs::path native = file;
    return "the plan " + pathToUtf8(native.make_preferred()) + (there ? " can't be read" : " is missing") +
           ", but songs of this batch may have been sent. Put back a copy of the file, or check the account and make a new plan in a new folder only "
           "for the songs you still need; nothing was sent";
}

namespace {

constexpr std::size_t kMaxRecordBytes = std::size_t{64} << 20;

std::string shown(fs::path p) { return pathToUtf8(p.make_preferred()); }

std::string recordTextProblem(const std::string& text) {
    const auto j = Json::parse(text);
    return j.ok() ? recordProblem(j.value()) : "it is damaged";
}

// The number in "cells/<number>" and "attempt-<number>"; 0 for another name.
int numberOf(const std::string& name) {
    if (name.empty() || name.size() > 9 || !std::all_of(name.begin(), name.end(), [](unsigned char c) { return c >= '0' && c <= '9'; })) return 0;
    return std::stoi(name);
}
int attemptOf(const fs::path& folder) {
    const std::string name = pathToUtf8(folder.filename());
    return name.rfind("attempt-", 0) == 0 ? numberOf(name.substr(8)) : 0;
}
fs::path cellFolder(const fs::path& runDir, int cell) {
    char name[16];
    std::snprintf(name, sizeof name, "%03d", cell);
    return runDir / "cells" / name;
}

// What events.log says about sent songs. The runner writes one "start" line for each attempt, before it sends.
struct StartLog {
    std::set<std::pair<int, int>> named;   // song and attempt in any line that still names both
    std::set<std::pair<int, int>> starts;  // of these, the ones in a start line
    std::map<int, int> damagedOf;          // damaged start lines that still name their song
    int damaged = 0;                       // damaged lines that may be the start line of any song
    bool unreadable = false;               // the log, or an earlier one, is gone or can't be read
};

bool isEventTime(const std::string& s) {  // 2026-12-25T21:44:35Z
    static const std::string shape = "0000-00-00T00:00:00Z";
    if (s.size() != shape.size()) return false;
    for (std::size_t i = 0; i < s.size(); ++i)
        if (shape[i] == '0' ? s[i] < '0' || s[i] > '9' : s[i] != shape[i]) return false;
    return true;
}

void readEvent(const std::string& line, StartLog& out) {
    constexpr std::size_t kTime = 20;
    for (std::size_t at = 1; at + kTime < line.size(); ++at)  // the next event was written behind a cut-off line
        if (line[at + kTime] == '\t' && isEventTime(line.substr(at, kTime))) {
            readEvent(line.substr(0, at), out);
            readEvent(line.substr(at), out);
            return;
        }
    if (line.empty()) return;
    std::vector<std::string> f(1);
    for (const char c : line) {
        if (c == '\t') f.emplace_back();
        else f.back() += c;
    }
    const auto ended = [&](std::size_t i) { return f.size() > i + 1; };  // the field has its tab, so it is whole
    const std::string kind = f.size() > 1 ? f[1] : std::string();
    const bool word = !kind.empty() && std::all_of(kind.begin(), kind.end(), [](char c) { return (c >= 'a' && c <= 'z') || c == '_'; });
    const int cell = ended(2) ? numberOf(f[2]) : 0, attempt = ended(3) ? numberOf(f[3]) : 0;
    // Ruling 349: this log was begun after an earlier one was lost, or a person went on without knowing which songs were sent.
    if (ended(3) && f[2] == "0" && attempt == 1 && (kind == "log_lost" || kind == "record_lost_accepted")) {
        out.unreadable = true;
        return;
    }
    if (kind == "end" && cell > 0 && attempt > 0 && ended(4) && f[4] == "pending") {  // MG-4858: nothing was started, and the attempt was taken back
        out.named.erase({cell, attempt});
        out.starts.erase({cell, attempt});
        return;
    }
    if (ended(1) && word && cell > 0 && attempt > 0) {
        out.named.emplace(cell, attempt);
        if (kind == "start") out.starts.emplace(cell, attempt);
        return;
    }
    if (ended(1) && word && kind != "start") return;  // another event
    if (cell > 0) {
        ++out.damagedOf[cell];
        return;
    }
    // A clean beginning whose event can no longer become "start" is no start line; any other damage may be one.
    const bool clean = std::all_of(line.begin(), line.end(), [](char c) { return c == '\t' || (c >= ' ' && c <= '~'); });
    if (clean && f.size() == 2 && isEventTime(f[0]) && std::string("start").rfind(kind, 0) != 0) return;
    ++out.damaged;
}

// Every song of a run asks for the log, so the last one read is kept until the file changes.
StartLog startLog(const fs::path& runDir) {
    static std::mutex m;
    static fs::path lastFile;
    static std::uintmax_t lastSize = 0;
    static fs::file_time_type lastTime;
    static StartLog last;
    const fs::path file = runDir / "events.log";
    std::error_code sizeError, timeError;
    const auto size = fs::file_size(file, sizeError);
    const auto time = fs::last_write_time(file, timeError);
    std::lock_guard<std::mutex> lock(m);
    if (!sizeError && !timeError && file == lastFile && size == lastSize && time == lastTime) return last;
    const guard::Look log = guard::look(file, kMaxRecordBytes);
    StartLog now;
    now.unreadable = !log.usable() || startedLogGone(runDir);
    std::istringstream lines(log.text);
    for (std::string line; std::getline(lines, line);) readEvent(line, now);
    if (log.usable() && !sizeError && !timeError && log.text.size() == size) lastFile = file, lastSize = size, lastTime = time, last = now;
    return now;
}

bool notThere(const std::error_code& ec) { return ec == std::errc::no_such_file_or_directory; }

// `listed` becomes false when the folder is there but can't be read, so that its attempts are not known.
std::set<std::pair<int, int>> attemptFolders(const fs::path& runDir, int cell, bool* listed = nullptr) {
    std::set<std::pair<int, int>> out;
    std::error_code ec;
    for (fs::directory_iterator it(cellFolder(runDir, cell), ec), end; !ec && it != end; it.increment(ec))
        if (const int attempt = attemptOf(it->path()); attempt > 0) out.emplace(cell, attempt);
    if (listed) *listed = !ec || notThere(ec);
    return out;
}

struct Started {
    std::set<std::pair<int, int>> attempts;  // that events.log shows
    bool anySong = false;                    // a song was started and nothing says which one
    std::size_t unnamed = 0;                 // start lines that name no song and that no known attempt explains
};

Started startedAttempts(const fs::path& runDir) {
    const StartLog log = startLog(runDir);
    Started out{log.named, log.unreadable};
    std::size_t starts = log.starts.size() + static_cast<std::size_t>(log.damaged);
    // Each start line belongs to one attempt. A damaged one is explained when that attempt has a folder or another line.
    for (const auto& [cell, damaged] : log.damagedOf) {
        std::set<std::pair<int, int>> known = attemptFolders(runDir, cell);
        std::size_t mine = static_cast<std::size_t>(damaged);
        for (const auto& s : log.named)
            if (s.first == cell) known.insert(s);
        for (const auto& s : log.starts) mine += s.first == cell ? 1 : 0;
        for (int next = 1; known.size() < mine; ++next)
            if (known.emplace(cell, next).second) out.attempts.emplace(cell, next);
        starts += static_cast<std::size_t>(damaged);
    }
    if (log.damaged > 0) {
        std::set<std::pair<int, int>> known = out.attempts;
        std::error_code ec;
        for (fs::directory_iterator it(runDir / "cells", ec), end; !ec && it != end && known.size() < starts; it.increment(ec))
            if (const int cell = numberOf(pathToUtf8(it->path().filename())); cell > 0) known.merge(attemptFolders(runDir, cell));
        if (known.size() < starts) out.anySong = true, out.unnamed = starts - known.size();
    }
    return out;
}

int lastOf(const fs::path& runDir, int cell, const Started& started) {
    bool listed = true;
    const auto folders = attemptFolders(runDir, cell, &listed);
    int last = listed ? 0 : 1;  // its attempts can't be seen: never a song that was not sent
    for (const auto& a : folders) last = std::max(last, a.second);
    for (const auto& a : started.attempts)
        if (a.first == cell) last = std::max(last, a.second);
    return last;
}

std::vector<std::pair<int, int>> withoutFolder(const fs::path& runDir, const Started& started) {
    std::vector<std::pair<int, int>> out;
    for (const auto& [cell, attempt] : started.attempts) {
        std::error_code ec;
        if (!fs::exists(cellFolder(runDir, cell) / ("attempt-" + std::to_string(attempt)), ec) && !ec) out.emplace_back(cell, attempt);
    }
    return out;
}

// MG-5375: "nobody started this song" is proven only by records without a gap.
bool recordsComplete(const fs::path& runDir, const std::vector<int>& songs, bool ownRun) {
    if (startsUnknown(runDir)) return false;
    const auto status = Json::parse(guard::look(runDir / "status.json", kMaxRecordBytes).text);
    if (!status.ok() || !status.value().isObject()) return false;
    const Json& st = status.value();
    const std::string state = st["state"].isString() ? st["state"].asString() : std::string();
    if (state.empty() || (state == "running" && !ownRun)) return false;
    std::error_code ec;
    const guard::Look log = guard::look(runDir / "events.log", kMaxRecordBytes);
    if (!log.usable()) return false;
    if (log.state == guard::State::Readable && (log.text.empty() || log.text.back() != '\n')) return false;  // cut off
    bool runs = false, ended = false;
    std::istringstream lines(log.text);
    for (std::string line; std::getline(lines, line);) {
        std::istringstream row(line);
        std::string time, kind;
        if (!std::getline(row, time, '\t') || !std::getline(row, kind, '\t')) return false;
        if (kind == "runner_start") runs = true, ended = false;
        // A runner that was superseded writes its end behind the start of the next one.
        if (kind == "runner_end" && line.find("factory.runner_superseded") == std::string::npos) ended = true;
    }
    const StartLog told = startLog(runDir);
    bool attempts = false;
    for (const int song : songs) {
        bool listed = true;
        for (const auto& a : attemptFolders(runDir, song, &listed)) {
            attempts = true;
            if (told.named.count(a)) continue;
            const auto rec = Json::parse(guard::look(cellFolder(runDir, song) / ("attempt-" + std::to_string(a.second)) / "record.json", kMaxRecordBytes).text);
            if (!rec.ok() || !surelyNeverStarted(rec.value())) return false;  // a line of the log is lost
        }
        if (!listed) return false;
    }
    if (runs) return ended || ownRun;
    return state == "planned" && !attempts && told.starts.empty() && !fs::exists(runDir / "runner.epoch", ec) && !ec;
}

}  // namespace

bool surelyNeverStarted(const Json& r) {
    if (!outcomeProblem(r).empty()) return false;
    const std::string state = r["state"].asString();
    if (state != "refused" && state != "failed") return false;
    // This code is written only in the last check before the start, so it proves it in records from before MG-5375 too.
    if (!(r["sent"].isBool() && !r["sent"].asBool()) && r["code"].asString() != "factory.argv_mismatch") return false;
    if (r["cost_usd_eq"].isNumber() ? r["cost_usd_eq"].asDouble() != 0 : !r["cost_usd_eq"].isNull()) return false;
    return !r["reply_sha256"].isString() && !r["bench"]["reached_model"].asBool(false);
}

namespace {
struct SongPast {
    bool sent = false, started = false;  // started: at least one attempt isn't surely a refusal before the start
    std::string answer;                  // the last answer's file, or its attempt folder
};
// All attempts, not the last one only: a rerun that was refused says nothing about the attempt before it.
SongPast songPast(const fs::path& runDir, int song) {
    SongPast out;
    std::error_code ec;
    for (int k = 1, last = attemptsSeen(runDir, song).last; k <= last; ++k) {
        const fs::path dir = cellFolder(runDir, song) / ("attempt-" + std::to_string(k));
        const auto rec = Json::parse(guard::look(dir / "record.json", kMaxRecordBytes).text);
        if (!rec.ok() || !outcomeProblem(rec.value()).empty() || rec.value()["cell"].asInt() != song || rec.value()["attempt"].asInt() != k) {
            out.started = true;
            continue;
        }
        const Json& r = rec.value();
        const std::string state = r["state"].asString();
        if (state == "replied" || state == "held" || r["reply_sha256"].isString() || (r["cost_usd_eq"].isNumber() && r["cost_usd_eq"].asDouble() > 0) ||
            (state != "sending" && state != "uncertain" && r["bench"]["reached_model"].asBool(false))) {
            out.sent = true;
            fs::path answer = fs::exists(dir / "reply.txt", ec) ? dir / "reply.txt" : dir;
            out.answer = pathToUtf8(answer.make_preferred());
        }
        if (!surelyNeverStarted(r)) out.started = true;
        for (const char* file : {"stream.jsonl", "reply.txt", "recovery.json", kReplyReceiptFile})
            if (fs::exists(dir / file, ec) || ec) out.started = true;  // something came, whatever the record says
    }
    return out;
}
}  // namespace

SongGroups songGroupsNow(const fs::path& runDir, bool ownRun) {
    SongGroups out;
    const auto pin = Json::parse(guard::look(runDir / "run.json", kMaxRecordBytes).text);
    if (!pin.ok()) return out;
    std::vector<int> songs;
    for (const auto& c : pin.value()["cells"].asArray()) songs.push_back(static_cast<int>(c["number"].asInt()));
    const bool complete = recordsComplete(runDir, songs, ownRun);
    const TakenOver note = takenOver(runDir);
    out.takenText = takenText(note);
    out.noteUnreadable = note.unreadable;
    for (const int song : songs) {
        const SongPast past = songPast(runDir, song);
        if (std::any_of(note.plans.begin(), note.plans.end(), [&](const auto& p) { return std::count(p.songs.begin(), p.songs.end(), song) > 0; })) {
            if (!past.started) {
                out.taken.push_back(song);
                continue;
            }
            const std::string which = "; song " + std::to_string(song);  // an older MidiGenesis, or the note was away for a while
            out.takenStarted += past.sent ? which + " was sent from this folder all the same; its answer is in " + past.answer
                                       : which + " was started from this folder all the same, and it isn't known whether it was sent";
        }
        bool never = complete && !note.unreadable && !past.started;
        std::error_code ec;
        for (fs::directory_iterator it(cellFolder(runDir, song), ec), end; !ec && it != end; it.increment(ec)) {
            std::error_code in;
            if ((it->is_directory(in) || in) && attemptOf(it->path()) == 0) never = false;  // what this is, nobody knows
        }
        if (ec && !notThere(ec)) never = false;
        (past.sent ? out.sent : never ? out.unsent : out.uncertain).push_back(song);
    }
    return out;
}

std::string songRanges(const std::vector<int>& songs) {
    std::string out;
    for (std::size_t i = 0; i < songs.size();) {
        std::size_t j = i;
        while (j + 1 < songs.size() && songs[j + 1] == songs[j] + 1) ++j;
        out += (out.empty() ? "" : ", ") + std::to_string(songs[i]) + (j > i ? "-" + std::to_string(songs[j]) : std::string());
        i = j + 1;
    }
    return out;
}

namespace {
std::string songsAre(const std::vector<int>& songs) { return (songs.size() == 1 ? "song " : "songs ") + songRanges(songs) + (songs.size() == 1 ? " is" : " are"); }
std::string shownPath(fs::path p) { return pathToUtf8(p.make_preferred()); }
}  // namespace

TakenOver takenOver(const fs::path& runDir) {
    TakenOver out;
    const guard::Look look = guard::look(runDir / kTakenOverFile, kMaxRecordBytes);
    const auto bad = [] {
        TakenOver none;
        none.unreadable = true;
        return none;
    };
    if (look.state == guard::State::Never) {
        std::error_code ec;
        return fs::exists(runDir / kTakenOverCopy, ec) || ec ? bad() : out;  // there was a note, and it is gone
    }
    const auto note = Json::parse(look.text);
    if (!look.usable() || !note.ok() || !note.value().isObject()) return bad();
    const Json& n = note.value();
    if (n["schema"].asString() != kTakenOverSchema || n["plans"].asArray().empty()) return bad();
    for (const auto& p : n["plans"].asArray()) {
        TakenOver::Plan plan{p["run"].asString(), p["run_id"].asString(), p["plan_sha256"].asString(), {}};
        for (const auto& s : p["songs"].asArray()) {
            if (!s.isInt() || s.asInt() < 1) return bad();
            plan.songs.push_back(static_cast<int>(s.asInt()));
        }
        if (plan.run.empty() || plan.songs.empty()) return bad();
        out.plans.push_back(std::move(plan));
    }
    out.note = n;
    return out;
}

fs::path approvalFile(const fs::path& runDir) {
    for (const char* note : {kTakenOverFile, kTakenOverCopy}) {
        std::error_code ec;
        if (fs::exists(runDir / note, ec) || ec) return runDir / kApprovalAfterTakeOver;
    }
    return runDir / "consent.json";
}

std::string fullPlace(const fs::path& runDir) {
    std::error_code ec;
    fs::path place = fs::weakly_canonical(fs::absolute(runDir, ec), ec);
    if (ec) return "";
    if (!place.has_filename()) place = place.parent_path();
    return shownPath(place);
}

bool isPlace(const std::string& named, const fs::path& runDir) {
    if (named.empty()) return false;
    std::error_code same;
    return named == fullPlace(runDir) || (fs::equivalent(pathFromUtf8(named), runDir, same) && !same);
}

bool isPlanOf(const TakenOver::Plan& plan, const fs::path& runDir) {
    const auto id = Json::parse(guard::look(runDir / kRunIdFile, kMaxRecordBytes).text);
    if (!id.ok() || plan.runId.empty() || id.value()["run_id"].asString() != plan.runId) return false;
    std::error_code ec;
    return isPlace(plan.run, runDir) || (!fs::exists(pathFromUtf8(plan.run), ec) && !ec);
}

std::string planHint(const TakenOver::Plan& plan) {
    std::error_code ec;
    const fs::path run = pathFromUtf8(plan.run);
    if (!fs::exists(run, ec) && !ec) return ". The folder " + plan.run + " isn't there any more. If you moved it, approve its plan again in its new place";
    if (guard::look(approvalFile(run), kMaxRecordBytes).state == guard::State::Never && !fs::exists(run / "consent.before-taken-over-1.json", ec) && !ec) return ". That plan was never approved. Approve it to send them from there";
    return "";
}

namespace {
std::string putBack(const fs::path& runDir) { return ". Put back its copy, " + shownPath(runDir / kTakenOverCopy) + ", under the name " + kTakenOverFile; }
}  // namespace

std::string takenText(const TakenOver& note) {
    std::string out;
    for (const auto& p : note.plans) out += (out.empty() ? "" : ", and ") + songsAre(p.songs) + " in the plan " + p.run + " now";
    return out;
}

std::string unreadableNoteText(const fs::path& runDir, const std::string& ending) {
    return shownPath(runDir / kTakenOverFile) + " can't be read, so it isn't known which songs of this folder are in another plan" + ending + putBack(runDir);
}

Status checkTakenOver(const fs::path& runDir, const std::vector<int>& songs, const std::string& ending) {
    if (songs.empty()) return okStatus();
    const TakenOver note = takenOver(runDir);
    if (note.unreadable) return Status::fail("factory.taken_over_unreadable", unreadableNoteText(runDir, ending));
    for (const auto& p : note.plans) {
        std::vector<int> gone;
        for (const int s : songs)
            if (std::count(p.songs.begin(), p.songs.end(), s)) gone.push_back(s);
        if (!gone.empty())
            return Status::fail("factory.songs_taken_over", songsAre(gone) + " in the plan " + p.run + " now, so this folder doesn't send " +
                                                                (gone.size() == 1 ? "it" : "them") + " any more" + ending + planHint(p));
    }
    return okStatus();
}

Status checkTakeOverStands(const fs::path& runDir, const std::vector<int>& songs, const std::string& ending) {
    const auto pin = Json::parse(guard::look(runDir / "run.json", kMaxRecordBytes).text);
    if (songs.empty() || !pin.ok() || !pin.value().contains("taken_from")) return okStatus();
    const auto lost = [&](const std::string& why, const std::string& then) { return Status::fail("factory.take_over_lost", why + ending + then); };
    const std::string shown = pin.value()["taken_from"]["run"].asString();
    const fs::path old = pathFromUtf8(shown);
    const auto yes = Json::parse(guard::look(approvalFile(runDir), kMaxRecordBytes).text);  // without one the run is refused for that
    const bool approved = yes.ok() && yes.value().contains("taken_from");
    const std::string place = approved ? yes.value()["taken_over"]["run"].asString() : std::string();
    if (approved && !isPlace(place, runDir))
        return lost("this plan was approved in " + (place.empty() ? std::string("another place") : place) + ", and now it is in " + fullPlace(runDir) + ", so both could send the same songs",
                    ". If this folder is a copy, go on in the other one. If you moved it, approve this plan again");
    std::error_code ec;
    if (!fs::exists(old, ec)) {
        if (ec) return lost(shown + " can't be looked at (" + ec.message() + "), so it isn't known whether it sends the same songs", "");
        if (approved && yes.value()["taken_over"]["old_gone"].asBool(false)) return okStatus();  // the person knew it at the last approval
        return lost("the old folder " + shown + " isn't there any more, so it isn't known whether it sends the same songs", ". Approve this plan again to go on without it");
    }
    const TakenOver note = takenOver(old);
    if (note.unreadable) return lost(shownPath(old / kTakenOverFile) + " can't be read, so it isn't known whether that folder sends the same songs", putBack(old));
    const std::string sha = planSha256(pin.value());
    const auto mine = std::find_if(note.plans.begin(), note.plans.end(), [&](const auto& p) { return p.planSha256 == sha && isPlanOf(p, runDir) && isPlace(p.run, runDir); });
    if (mine == note.plans.end()) {
        const auto id = Json::parse(guard::look(runDir / kRunIdFile, kMaxRecordBytes).text);
        for (const auto& p : note.plans)
            if (id.ok() && !p.runId.empty() && p.runId == id.value()["run_id"].asString() && !isPlace(p.run, runDir))
                return lost("the songs of this plan belong to the folder " + p.run + ", and this folder is a copy of it", ". Go on in that folder");
        return lost(shown + " doesn't name this plan any more, so it could send the same songs", ". Approve this plan again; then they are taken over again");
    }
    std::vector<int> started;
    for (const int song : songs)
        if (!std::count(mine->songs.begin(), mine->songs.end(), song) || songPast(old, song).started) started.push_back(song);
    if (!started.empty())
        return lost((started.size() == 1 ? "song " : "songs ") + songRanges(started) + " may have been sent from " + shown + " all the same",
                    ". Look at `factory status` of that folder for the answer");
    return okStatus();
}

Result<UnsentPlan> planUnsentFrom(const fs::path& oldRun, const fs::path& newRun, const std::string& poolSha256, const std::vector<Cell>& cells,
                                  const std::string& route, std::int64_t now, const Liveness& live) {
    const auto no = [](const std::string& why) { return Result<UnsentPlan>::fail("factory.unsent_from", why); };
    std::error_code ec, same;
    fs::path from = fs::weakly_canonical(fs::absolute(oldRun, ec), ec);
    if (ec) from = fs::absolute(oldRun);
    if (!from.has_filename()) from = from.parent_path();
    const std::string shown = shownPath(from);
    if (fs::equivalent(oldRun, newRun, same) && !same) return no("--unsent-from names the new run folder itself; give the old one");
    const auto pinOf = [](const fs::path& run) { return Json::parse(guard::look(run / "run.json", kMaxRecordBytes).text); };
    const auto pin = pinOf(oldRun);
    if (!pin.ok() || !pin.value()["cells"].isArray()) return no(shown + " is not a factory run folder; nothing was planned");
    if (pin.value()["pool_sha256"].asString() != poolSha256) return no(shown + " was planned with another song list; give the one it was planned with");
    if (route == "mock" && pin.value()["arm"]["route"].asString() != "mock") return no("a mock plan can't take songs from a real one; nothing was planned");
    UnsentPlan out;
    if (const auto made = pinOf(newRun); made.ok() && made.value()["taken_from"]["run"].asString() == shown) {  // the same command again
        out.takenFrom = made.value()["taken_from"];
        return out;
    }
    const SongGroups songs = songGroups(oldRun, now, live);
    if (songs.inUse) return no(shown + " is in use now, or its lock can't be read. Try again when that run has ended; nothing was written");
    const std::string unsure =
        songs.uncertain.empty() ? std::string() : ". Not known whether these were sent: " + songRanges(songs.uncertain) + ". Look at your account before you make them again";
    if (songs.unsent.empty()) return no("no song of " + shown + " is surely unsent; nothing was planned" + (songs.takenText.empty() ? "" : "; " + songs.takenText) + unsure);
    JsonArray taken;
    for (const int n : songs.unsent) {
        const auto cell = std::find_if(cells.begin(), cells.end(), [&](const Cell& c) { return c.number == n; });
        const auto text = cell == cells.end() ? Result<std::string>::fail("factory.unsent_from", "") : cellRequestText(*cell);
        const auto rows = pin.value()["cells"].asArray();
        const auto row = std::find_if(rows.begin(), rows.end(), [&](const Json& r) { return r["number"].asInt() == n; });
        if (!text.ok() || (*row)["request_sha256"].asString() != sha256Hex(text.value()) || (*row)["title"].asString() != cell->title || (*row)["seed"].asInt() != cell->seed)
            return no("song " + std::to_string(n) + " has another text, title or seed now than in " + shown + "; nothing was planned");
        taken.push_back(Json(n));
    }
    const auto id = Json::parse(guard::look(oldRun / kRunIdFile, kMaxRecordBytes).text);
    out.takenFrom = Json(JsonObject{{"run", Json(shown)}, {"run_id", Json(id.ok() ? id.value()["run_id"].asString() : std::string())}, {"plan_sha256", Json(planSha256(pin.value()))}, {"songs", Json(std::move(taken))}});
    out.uncertain = songs.uncertain;
    return out;
}

std::vector<Cell> onlyPlanned(const fs::path& runDir, const std::vector<Cell>& cells, const Json& takenFrom) {
    Json from = takenFrom;
    if (const auto pin = Json::parse(guard::look(runDir / "run.json", kMaxRecordBytes).text); pin.ok() && pin.value().contains("taken_from")) from = pin.value()["taken_from"];
    if (from.isNull()) return cells;
    std::set<int> songs;
    for (const auto& s : from["songs"].asArray()) songs.insert(static_cast<int>(s.asInt()));
    std::vector<Cell> out;
    for (const Cell& c : cells)
        if (songs.count(c.number)) out.push_back(c);
    return out;
}

std::string wayOnText(const SongGroups& songs, bool study) {
    std::string out = "Approving this plan again does not help, because it keeps the old command line. ";
    if (songs.inUse) return out + "This run folder is in use now, so its unsent songs can't be listed. Give the command again when that run has ended.";
    out += songs.unsent.empty() ? std::string("No song of this plan is surely unsent.")
                                : "Plan the unsent songs (" + songRanges(songs.unsent) + ") in a new run folder with `factory plan --unsent-from` and approve that plan. "
                                      "From then on this folder doesn't send them any more.";
    out += " Only this run folder was looked at; songs that were sent from another one can't be seen here.";
    if (!songs.unsent.empty()) out += " If there are such songs, don't approve the new plan and don't run this folder again, because both would send them again.";
    if (!songs.takenText.empty()) out += " S" + songs.takenText.substr(1) + songs.takenStarted + ".";
    if (songs.noteUnreadable) out += " " + std::string(kTakenOverFile) + " can't be read, so it isn't known which songs are in another plan. Put back its copy, " + kTakenOverCopy + ", under the name " + kTakenOverFile + ".";
    if (!songs.uncertain.empty())
        out += " Not known whether these were sent: " + songRanges(songs.uncertain) + ". Look at your account before you make them again.";
    if (study) out += " A new plan of a study needs its own protocol record.";
    return out;
}

bool startedLogGone(const fs::path& runDir) {
    std::error_code ec;
    if (fs::status(runDir / "events.log", ec).type() != fs::file_type::not_found) return false;
    if (fs::exists(runDir / "runner.epoch", ec) || ec) return true;
    for (fs::directory_iterator it(runDir / "cells", ec), end; !ec && it != end; it.increment(ec))
        if (const int cell = numberOf(pathToUtf8(it->path().filename())); cell > 0 && !attemptFolders(runDir, cell).empty()) return true;
    return false;
}

bool startsUnknown(const fs::path& runDir) { return startedAttempts(runDir).anySong; }

std::vector<std::pair<int, int>> startedWithoutFolder(const fs::path& runDir) {
    const Started started = startedAttempts(runDir);
    const auto missing = withoutFolder(runDir, started);
    std::set<std::pair<int, int>> out(missing.begin(), missing.end());
    // In a folder that can't be read, each attempt that the log names is there unseen, and at least one.
    const auto unseen = [&](int cell) {
        bool any = false;
        for (const auto& a : started.attempts)
            if (cell == 0 || a.first == cell) out.insert(a), any = true;
        if (!any) out.emplace(cell, 1);
    };
    std::error_code ec;
    for (fs::directory_iterator it(runDir / "cells", ec), end; !ec && it != end; it.increment(ec)) {
        const int cell = numberOf(pathToUtf8(it->path().filename()));
        bool listed = true;
        if (cell > 0) (void)attemptFolders(runDir, cell, &listed);
        if (!listed) unseen(cell);
    }
    if (ec && !notThere(ec)) unseen(0);
    if (started.anySong) {
        std::size_t open = 0;
        const auto pin = Json::parse(guard::look(runDir / "run.json", kMaxRecordBytes).text);
        if (pin.ok())
            for (const auto& c : pin.value()["cells"].asArray())
                if (const int cell = static_cast<int>(c["number"].asInt()); cell > 0 && lastOf(runDir, cell, started) == 0) out.emplace(cell, 1), ++open;
        for (; open < started.unnamed; ++open) out.emplace(0, static_cast<int>(open) + 2);  // start lines beyond these songs
    }
    return {out.begin(), out.end()};
}

AttemptsSeen attemptsSeen(const fs::path& runDir, int cell) {
    const Started started = startedAttempts(runDir);
    AttemptsSeen out;
    const auto folders = attemptFolders(runDir, cell, &out.sure);
    out.sure = out.sure && !started.anySong;
    for (const auto* seen : {&folders, &started.attempts})
        for (const auto& [song, attempt] : *seen)
            if (song == cell) out.last = std::max(out.last, attempt);
    return out;
}

int lastStartedAttempt(const fs::path& runDir, int cell) { return lastStartedAttempts(runDir, {cell}).front(); }

std::vector<int> lastStartedAttempts(const fs::path& runDir, const std::vector<int>& cells) {
    const Started started = startedAttempts(runDir);
    std::vector<int> out;
    for (const int cell : cells) out.push_back(std::max(lastOf(runDir, cell, started), started.anySong ? 1 : 0));
    return out;
}

Result<PlannedCaps> plannedCaps(const fs::path& runDir, const Json& plan) {
    using R = Result<PlannedCaps>;
    PlannedCaps out;
    const std::string wayOut = ". Put back a copy of the file, or set the cap again with `factory plan` and --cap-usd-eq N --cell-worst-usd-eq N, "
                               "then approve the plan again; nothing was sent";
    if (!plan.contains("caps")) {
        const guard::Look consent = guard::look(approvalFile(runDir), kMaxRecordBytes);
        const auto c = consent.state == guard::State::Readable ? Json::parse(consent.text) : Result<Json>::fail("", "");
        if (c.ok() && c.value().contains("caps"))
            return R::fail("factory.cap_unreadable", "the plan " + shown(runDir / "run.json") +
                                                         " holds no cost cap, although the approval beside it names one" + wayOut);
        return out;
    }
    const Json& caps = plan["caps"];
    const auto amount = [&](const char* key) {
        const double v = caps[key].isNumber() ? caps[key].asDouble() : 0.0;
        return std::isfinite(v) && v > 0 && v <= 100000 ? v : 0.0;  // the range of usdCaps
    };
    out.capUsdEq = amount("usd_eq");
    out.cellWorstUsdEq = amount("cell_worst_usd_eq");
    if (out.capUsdEq <= 0 || out.cellWorstUsdEq <= 0 || out.cellWorstUsdEq > out.capUsdEq)
        return R::fail("factory.cap_unreadable", "the cost cap in the plan " + shown(runDir / "run.json") + " can't be read (it says " + caps.dump() + ")" + wayOut);
    return out;
}

namespace {
// What one look finds.
std::vector<LostRecord> lostNow(const fs::path& runDir) {
    std::vector<LostRecord> out;
    std::error_code ec;
    const fs::path cells = runDir / "cells";
    const auto folderLost = [&](int cell, const fs::path& folder) {
        out.push_back(LostRecord{cell, 0, folder, "the folder " + shown(folder) + " can't be read"});
    };
    const auto folders = [&](const fs::path& in, int cell) {
        std::vector<fs::path> found;
        for (fs::directory_iterator it(in, ec), end; !ec && it != end; it.increment(ec)) found.push_back(it->path());
        if (ec) folderLost(cell, in);
        ec.clear();
        std::sort(found.begin(), found.end());
        return found;
    };
    const auto recordLost = [&](int cell, int attempt, const guard::Look& look) {
        const fs::path file = cellFolder(runDir, cell) / ("attempt-" + std::to_string(attempt)) / "record.json";
        out.push_back(LostRecord{cell, attempt, file, guard::sentence(look, file, "the record")});
    };
    guard::Look gone;
    gone.state = guard::State::Gone;
    // Without the log, or with a start line that names no song, nobody knows whether a song without a folder was sent.
    const Started started = startedAttempts(runDir);
    if (started.anySong) {
        guard::Look log = guard::look(runDir / "events.log", kMaxRecordBytes, [&] { return startedLogGone(runDir); });
        if (log.usable()) log.state = guard::State::Unreadable, log.reason = started.unnamed > 0 ? "it is damaged" : "an earlier one is lost";
        out.push_back(LostRecord{0, 1, runDir / "events.log", guard::sentence(log, runDir / "events.log", "the list of the started songs")});
    }
    for (const auto& [cell, attempt] : withoutFolder(runDir, started)) recordLost(cell, attempt, gone);
    if (!fs::exists(cells, ec) && !ec) return out;
    for (const fs::path& c : folders(cells, 0)) {
        const int cell = numberOf(pathToUtf8(c.filename()));
        if (cell == 0 || !fs::is_directory(c, ec)) continue;
        for (const fs::path& a : folders(c, cell)) {
            const int attempt = attemptOf(a);
            if (attempt == 0 || !fs::is_directory(a, ec)) continue;
            const fs::path file = a / "record.json";
            // The attempt's folder is made with its record, just before the send: a folder without one means that something was sent.
            const guard::Look look = guard::look(file, kMaxRecordBytes, [] { return true; }, recordTextProblem);
            if (!look.usable()) out.push_back(LostRecord{cell, attempt, file, guard::sentence(look, file, "the record")});
        }
    }
    return out;
}
}  // namespace

std::vector<LostRecord> lostRecords(const fs::path& runDir) {
    std::vector<LostRecord> lost = lostNow(runDir);
    // A runner at work makes a song's folder, its record and the start line one after the other and replaces the record at the end. One
    // look can meet that. Only what every look misses is lost: 5 looks more, 20 ms apart, beside a runner's lock, else one.
    for (int i = 0; !lost.empty() && i < 5; ++i) {
        std::error_code ec;
        const bool runner = fs::exists(runDir / "runner.lock", ec) || ec;
        if (i > 0 && !runner) break;
        if (runner) std::this_thread::sleep_for(std::chrono::milliseconds(20));
        const std::vector<LostRecord> again = lostNow(runDir);
        const auto found = [&](const LostRecord& l) {
            return std::none_of(again.begin(), again.end(), [&](const LostRecord& a) { return a.cell == l.cell && a.attempt == l.attempt; });
        };
        lost.erase(std::remove_if(lost.begin(), lost.end(), found), lost.end());
    }
    return lost;
}

std::vector<LostRecord> undecidedRecords(const fs::path& runDir, const std::string& planSha256) {
    std::vector<LostRecord> lost = lostRecords(runDir);
    if (lost.empty()) return lost;
    Json accepted;
    if (const guard::Look c = guard::look(approvalFile(runDir), kMaxRecordBytes); c.state == guard::State::Readable)
        if (const auto j = Json::parse(c.text); j.ok() && j.value()["plan_sha256"].asString() == planSha256) accepted = j.value()[kLostRecordsKey];
    if (!accepted.isArray()) return lost;
    lost.erase(std::remove_if(lost.begin(), lost.end(),
                              [&](const LostRecord& l) {
                                  return std::any_of(accepted.asArray().begin(), accepted.asArray().end(), [&](const Json& a) {
                                      return a["cell"].asInt(-1) == l.cell && a["attempt"].asInt(-1) == l.attempt;
                                  });
                              }),
               lost.end());
    return lost;
}

Status checkRecords(const fs::path& runDir, const std::string& planSha256) {
    if (const auto lost = undecidedRecords(runDir, planSha256); !lost.empty()) {
        const LostRecord& l = lost.front();
        const bool list = l.cell == 0 && l.attempt == 1;  // events.log
        return Status::fail("factory.record_unreadable",
                            (l.cell > 0 ? "cell " + std::to_string(l.cell) + ": " : std::string()) + l.sentence +
                                (list ? ", so it is not known which songs were sent" : ", so its cost, a limit it met or a safety stop is not known") +
                                ". Put back a copy of the file, or check the account and approve the plan again with `factory consent --run DIR "
                                "--plan-sha256 SHA` to go on without it (in the studio, press Make the plan and then Approve this plan on the "
                                "batch page): a cost that can't be read then counts at the planned worst case, and " +
                                (list ? "a song without a folder is not sent again in this plan; make a new plan for the songs you still need"
                                 : l.attempt > 0
                                     ? "this song is not sent again in this plan; " + lookFirstText(l.file.parent_path()) + ". If not, check the account for this song, then make a new plan for it if you still need it"
                                     : "this song is not sent again in this plan; make a new plan for it if you still need it") +
                                "; nothing was sent");
    }
    return okStatus();
}

Json lostRecordsAccepted(const fs::path& runDir) {
    JsonArray out;
    for (const LostRecord& l : lostRecords(runDir))
        out.push_back(Json(JsonObject{{"cell", Json(l.cell)}, {"attempt", Json(l.attempt)}, {"why", Json(l.sentence)}}));
    return Json(std::move(out));
}

Result<std::string> releasedBy(const fs::path& runDir) {
    const fs::path file = runDir / "release.json";
    std::string author;
    const guard::Look look = guard::look(file, kMaxRecordBytes, {}, [&](const std::string& text) -> std::string {
        const auto j = Json::parse(text);
        if (!j.ok() || !j.value().isObject()) return "it is damaged";
        if (j.value()["author"].isString()) author = j.value()["author"].asString();
        if (author.empty()) return "it does not say who released the batch";
        if (!j.value()["released_at"].isInt() || j.value()["released_at"].asInt() <= 0) return "it does not say when the batch was released";
        return "";
    });
    if (!look.usable())
        return Result<std::string>::fail("factory.release_unreadable", guard::sentence(look, file, "the pilot's release") +
                                                                           ", so the rest of the batch is not released. Read the pilot songs and release it again with "
                                                                           "`factory release --run DIR --author NAME`; the old file is kept under another name; nothing was sent");
    return look.state == guard::State::Readable ? author : std::string();
}

}  // namespace mg::ai::factory
