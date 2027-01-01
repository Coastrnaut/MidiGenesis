// MG-1134 fullsong run records (see include/midigenesis/orchestration/fullsong_records.h). No Qt.
#include "midigenesis/orchestration/fullsong_records.h"

#include <algorithm>
#include <cctype>
#include <deque>
#include <fstream>
#include <iterator>
#include <set>
#include <sstream>
#include <tuple>

#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"

namespace mg::orch {

namespace fs = std::filesystem;

namespace {

std::optional<std::string> readFile(const fs::path& p) {
    std::error_code ec;
    if (fs::is_directory(p, ec)) return std::nullopt;  // Linux and macOS open a folder as a file and throw at the first read; Windows doesn't open it
    std::ifstream f(p, std::ios::binary);
    if (!f) return std::nullopt;
    return std::string(std::istreambuf_iterator<char>(f), {});
}

Status writeFile(const fs::path& p, const std::string& bytes) {
    std::ofstream f(p, std::ios::binary | std::ios::trunc);
    f << bytes;
    f.close();  // writes the rest; the destructor would hide an error here
    if (!f) return Status::fail("real.record_write", "cannot write " + p.filename().string());
    return okStatus();
}

std::string lines(const std::vector<Json>& rows) {
    std::string out;
    for (const auto& r : rows) out += r.dump() + "\n";
    return out;
}

Json stringList(const std::vector<std::string>& v) {
    Json a = Json::array();
    for (const auto& s : v) a.push(Json(s));
    return a;
}

std::string plainRole(const std::string& track) {
    std::string out;
    for (char c : track) {
        const auto u = static_cast<unsigned char>(c);
        out.push_back(std::isalnum(u) ? static_cast<char>(std::tolower(u)) : '_');
    }
    return out.empty() ? std::string("track") : out;
}

// The error code at the start of a failed tool result ("<code>: text" or "<code>"), else tool.error.
std::string refusalCodeOf(const std::string& text) {
    const std::string head = text.substr(0, text.find_first_of(": \n"));
    bool code = !head.empty() && head.size() <= 64 && head.find('.') != std::string::npos && head.back() != '.';
    for (char c : head) {
        const auto u = static_cast<unsigned char>(c);
        code = code && (std::islower(u) || std::isdigit(u) || c == '.' || c == '_');
    }
    return code ? head : std::string("tool.error");
}

// Index of the accepted attempt of a window, or -1.
int acceptedAttempt(const WindowReport& w) {
    if (!windowAccepted(w)) return -1;
    for (int i = static_cast<int>(w.attempts.size()) - 1; i >= 0; --i)
        if (w.attempts[static_cast<std::size_t>(i)].passed) return i;
    return -1;
}

RecordNote toRecordNote(const NoteAdd& a, const TrackRoles& roles) {
    return {roles.roleOf(a.track), a.start, a.start + a.duration, a.pitch, a.velocity};
}

// The notes of a tool row; a gen_receipt row has no notes field, so its kept output is read when it is complete.
std::vector<RecordNote> notesOfRow(const Json& row, const TrackRoles& roles, const std::string& windowTrack) {
    if (row["notes"].isArray()) return recordNotesFromJson(row["notes"]);
    const std::string kept = row["output_kept"].asString();
    if (static_cast<std::int64_t>(kept.size()) != row["output_bytes"].asInt(-1)) return {};
    return toolResultNotes(kept, roles, windowTrack);
}

std::string resultIdOf(const Json& row) {
    return row["result_id"].isString() ? row["result_id"].asString() : "res-" + std::to_string(row["order"].asInt());
}

// The request that brought an answer: the latest request of the window with the same text hash. A successful one is
// preferred; an answer that was cut off counts as failed and keeps its request too.
// The request whose reply gave the attempt its answer (MG-1342: a checked draft came with the reply that asked for the check).
const RequestRecord* requestOf(const std::vector<RequestRecord>& requests, const std::string& window, const WindowAttempt& attempt) {
    const std::string textSha = sha256Hex(attempt.fromCheck > 0 ? attempt.checkedReply : attempt.text);
    const RequestRecord* failed = nullptr;
    for (auto it = requests.rbegin(); it != requests.rend(); ++it) {
        if (it->window != window || it->textSha256 != textSha) continue;
        if (it->success) return &*it;
        if (!failed) failed = &*it;
    }
    return failed;
}

}  // namespace

std::string fullsongCellId(const std::string& experiment, const std::string& unit, std::uint64_t seed, const std::string& arm) {
    return experiment + "/" + unit + "/s" + std::to_string(seed) + "/" + arm;
}

std::string keepPrefix(const std::string& text, std::size_t maxBytes) {
    if (text.size() <= maxBytes) return text;
    std::size_t n = maxBytes;
    while (n > 0 && (static_cast<unsigned char>(text[n]) & 0xC0) == 0x80) --n;  // never inside a character
    return text.substr(0, n);
}

Status appendBytes(const fs::path& path, const std::string& bytes) {
    std::ofstream f(path, std::ios::binary | std::ios::app);
    f << bytes;
    f.close();
    if (!f) return Status::fail("real.record_write", "cannot write " + path.filename().string());
    return okStatus();
}

Status appendToolResultRow(const fs::path& log, const Json& row) { return appendBytes(log, row.dump() + "\n"); }

Status rotateExisting(const fs::path& path) {
    std::error_code ec;
    if (!fs::exists(path, ec)) return okStatus();
    const std::string stem = path.stem().string(), ext = path.extension().string();
    fs::path target;
    int n = 1;
    do {
        target = path.parent_path() / (stem + "-" + std::to_string(n++) + ext);
    } while (fs::exists(target, ec));
    fs::rename(path, target, ec);
    if (ec) return Status::fail("real.record_write", "cannot rename the earlier " + path.filename().string());
    return okStatus();
}

Json recordNoteToJson(const RecordNote& n) {
    Json a = Json::array();
    a.push(Json(n.role));
    a.push(Json(static_cast<std::int64_t>(n.on)));
    a.push(Json(static_cast<std::int64_t>(n.off)));
    a.push(Json(n.pitch));
    a.push(Json(n.velocity));
    return a;
}

std::vector<RecordNote> recordNotesFromJson(const Json& list) {
    std::vector<RecordNote> out;
    for (const auto& n : list.asArray()) {
        if (!n.isArray() || n.size() != 5) continue;
        const auto& a = n.asArray();
        out.push_back({a[0].asString(), static_cast<Tick>(a[1].asInt()), static_cast<Tick>(a[2].asInt()), static_cast<int>(a[3].asInt()),
                       static_cast<int>(a[4].asInt())});
    }
    return out;
}

std::string TrackRoles::roleOf(const std::string& track) const {
    const auto it = byTrack.find(track);
    return it == byTrack.end() ? plainRole(track) : it->second;
}

TrackRoles trackRoles(const Composition& song, const std::vector<StudyWindow>& windows) {
    std::map<std::string, std::string> keyPart;
    for (const auto& w : windows) keyPart.emplace(w.track, w.key.substr(0, w.key.find('@')));
    TrackRoles roles;
    std::set<std::string> taken;
    for (const auto& t : song.tracks) {
        if (roles.byTrack.count(t.name)) continue;
        const auto it = keyPart.find(t.name);
        const std::string base = it == keyPart.end() ? plainRole(t.name) : it->second;
        std::string role = base;
        for (int n = 2; !taken.insert(role).second; ++n) role = base + "-" + std::to_string(n);
        roles.byTrack[t.name] = role;
    }
    return roles;
}

std::vector<RecordNote> toolResultNotes(const std::string& output, const TrackRoles& roles, const std::string& windowTrack) {
    std::vector<RecordNote> out;
    auto parsed = Json::parse(output);
    if (!parsed.ok() || !parsed.value().isObject()) return out;
    const Json& root = parsed.value();
    for (const Json* holder : {&root, &root["patch"]}) {
        if (!holder->isObject()) continue;
        for (const char* list : {"add", "notes"}) {
            for (const auto& n : (*holder)[list].asArray()) {
                if (!n.isObject() || !n["pitch"].isInt() || !n["start"].isInt() || !n["duration"].isInt()) continue;
                const Tick start = static_cast<Tick>(n["start"].asInt());
                const std::string track = n["track"].isString() ? n["track"].asString() : windowTrack;
                out.push_back({roles.roleOf(track), start, start + static_cast<Tick>(n["duration"].asInt()),
                               static_cast<int>(n["pitch"].asInt()), static_cast<int>(n["velocity"].asInt(90))});
            }
        }
    }
    return out;
}

Json toolResultRow(const ToolCallSite& site, const Json& args, bool ok, const std::string& output, const TrackRoles& roles) {
    Json j = Json::object();
    j["kind"] = "tool_result";
    j["order"] = site.order;
    j["cell"] = site.cell;
    j["window"] = site.window;
    j["attempt"] = site.attempt;
    j["tool"] = site.tool;
    j["call_id"] = "call-" + std::to_string(site.order);
    j["result_id"] = "res-" + std::to_string(site.order);
    const std::string argsText = args.dump();
    j["args"] = argsText;
    j["args_sha256"] = sha256Hex(argsText);
    j["handler_digest"] = site.handlerDigest;
    j["outcome"] = ok ? "delivered" : "refused";
    if (!ok) {
        j["refusal_code"] = refusalCodeOf(output);
        return j;
    }
    j["output_sha256"] = sha256Hex(output);
    j["output_bytes"] = static_cast<std::int64_t>(output.size());
    j["output_kept"] = keepPrefix(output);
    Json notes = Json::array();
    for (const auto& n : toolResultNotes(output, roles, site.windowTrack)) notes.push(recordNoteToJson(n));
    j["notes"] = notes;
    return j;
}

Result<std::vector<Json>> readToolResultRows(const fs::path& log) {
    using R = Result<std::vector<Json>>;
    const auto text = readFile(log);
    if (!text) return R::fail("real.tool_log_unreadable", "the tool-result log cannot be read");
    std::vector<Json> out;
    std::istringstream in(*text);
    std::string line;
    for (int n = 1; std::getline(in, line); ++n) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;
        auto j = Json::parse(line);
        if (!j.ok() || !j.value().isObject()) return R::fail("real.tool_log_unreadable", "line " + std::to_string(n) + " is not a JSON object");
        out.push_back(j.value());
    }
    return out;
}

bool windowAccepted(const WindowReport& w) { return w.outcome == JobOutcome::Merged; }

std::string windowClass(const WindowReport& w, const std::vector<RequestRecord>& requests) {
    // The offline engine sends nothing, so its part is never more than not sent.
    const auto notSent = [&]() -> std::string {
        if (!w.provider) return "not_sent";
        const WindowAttemptState s = windowAttemptState(w, requests).state;
        return s == WindowAttemptState::Attempted ? "stopped_after_sending" : s == WindowAttemptState::Unknown ? "unknown" : "not_sent";
    };
    if (windowAccepted(w)) return "accepted";
    if (w.outcome == JobOutcome::Conflict) return "conflict";
    const std::string& code = w.errorCode;
    const ai::FailureKind kind = w.attempts.empty() ? ai::FailureKind::None : w.attempts.back().failureKind;
    const bool anyText = std::any_of(w.attempts.begin(), w.attempts.end(), [](const WindowAttempt& a) { return !a.text.empty(); });
    if (code == "real.paused") return "paused";
    if (code == "real.uncertain" || kind == ai::FailureKind::Network) return "uncertain";
    if (kind == ai::FailureKind::Timeout && !anyText) return "empty_timeout";
    if (code == "response.truncated" || code == "tool.truncated" || code == "tool.arguments_truncated") return "truncated";  // MG-1954
    if (kind == ai::FailureKind::Refusal) return "refused";
    if (code == "tool.loop_limit" || code == "tool.final_turn_invalid") return "loop_limit";
    if (w.outcome == JobOutcome::BudgetExhausted || w.outcome == JobOutcome::Cancelled) return notSent();
    if (kind != ai::FailureKind::None) return w.attempts.back().beforeSending ? notSent() : "provider_error";
    return anyText ? "rejected_answer" : "provider_error";
}

std::string_view windowAttemptStateName(WindowAttemptState s) {
    switch (s) {
        case WindowAttemptState::Accepted: return "accepted";
        case WindowAttemptState::Attempted: return "attempted";
        case WindowAttemptState::NeverAttempted: return "never_attempted";
        case WindowAttemptState::Unknown: return "unknown";
    }
    return "attempted";
}

bool nothingPlanned(const WindowReport& w) {
    return w.outcome == JobOutcome::Analysis && !w.provider && w.attempts.empty() && w.patch.add.empty();
}

WindowState windowAttemptState(const WindowReport& w, const std::vector<RequestRecord>& requests, const TimeStop* timeStop) {
    WindowState s;
    if (windowAccepted(w)) {
        s.state = WindowAttemptState::Accepted;
        return s;
    }
    // The offline engine sends nothing: its window was tried unless the run ended before its turn.
    if (!w.provider && w.outcome != JobOutcome::BudgetExhausted && w.outcome != JobOutcome::Cancelled) return s;
    // Anything that left counts, whatever came after it: a recorded request, an answer, a tool call, a failure on the wire,
    // or a request that an earlier process sent and never got an answer to.
    const auto sent = [](const WindowAttempt& a) {
        if (a.failureCode == "real.uncertain" || !a.text.empty() || !a.checkedReply.empty() || a.toolCalls > 0) return true;
        if (a.requestsSent) return *a.requestsSent > 0;
        return !a.beforeSending && a.failureCode != kSongStoppedCode;
    };
    if (w.errorCode == "real.uncertain" || std::any_of(w.attempts.begin(), w.attempts.end(), sent) ||
        std::any_of(requests.begin(), requests.end(), [&w](const RequestRecord& r) { return r.window == w.window.key; }))
        return s;
    // Every attempt here ended in a refusal before sending. An earlier request of the same attempt may still have left.
    if (&requests == &kNoRequestLog && std::any_of(w.attempts.begin(), w.attempts.end(), [](const WindowAttempt& a) { return !a.requestsSent; })) {
        s.state = WindowAttemptState::Unknown;
        return s;
    }
    s.state = WindowAttemptState::NeverAttempted;
    const std::string& code = w.attempts.empty() || w.attempts.back().failureCode.empty() ? w.errorCode : w.attempts.back().failureCode;
    const auto starts = [&code](const char* p) { return code.rfind(p, 0) == 0; };
    const bool timed = timeStop && std::any_of(timeStop->remaining.begin(), timeStop->remaining.end(),
                                               [&w](const RemainingWindow& r) { return r.key == w.window.key; });
    if (timed || code == "orch.parallel.budget_time") s.notSentReason = "time_stop";
    else if (w.outcome == JobOutcome::BudgetExhausted) s.notSentReason = "budget";
    else if (w.outcome == JobOutcome::Cancelled && code != kSongStoppedCode) s.notSentReason = "cancel";
    // The run's own stops (real.*, budget.*), a song that stopped, and a window whose turn never came.
    else if (starts("real.") || starts("budget.") || code == kSongStoppedCode || code.empty()) s.notSentReason = "halt";
    else s.notSentReason = "before_sending";
    return s;
}

Json windowOutcomesJson(const std::vector<WindowReport>& windows, const std::vector<RequestRecord>& requests, const TimeStop* timeStop) {
    Json out = Json::array();
    int index = 0;
    for (const auto& w : windows) {
        Json j = Json::object();
        j["window"] = w.window.key;
        j["index"] = ++index;
        j["route"] = w.provider ? "provider" : "offline";
        j["status"] = windowAccepted(w) ? "complete" : "missing";
        j["class"] = windowClass(w, requests);
        j["attempts"] = static_cast<std::int64_t>(w.attempts.size());
        std::int64_t calls = 0;
        for (const auto& a : w.attempts) calls += a.toolCalls;
        j["tool_calls"] = calls;
        // MG-3518: attempts whose tool loop ended at its provider-call limit (an accepted window may have one)
        std::int64_t limited = 0;
        for (const auto& a : w.attempts) limited += a.stoppedAtToolLimit ? 1 : 0;
        j["stopped_at_tool_limit"] = limited;
        j["notes_added"] = windowAccepted(w) ? static_cast<std::int64_t>(w.patch.add.size()) : std::int64_t(0);
        if (nothingPlanned(w)) j["nothing_planned"] = true;
        const WindowState st = windowAttemptState(w, requests, timeStop);  // MG-3020
        j["attempt_state"] = std::string(windowAttemptStateName(st.state));
        if (st.state == WindowAttemptState::NeverAttempted) {
            j["not_sent_reason"] = st.notSentReason;
        } else if (st.state != WindowAttemptState::Unknown) {
            Json src = Json::object();
            if (!w.provider) {
                src["source"] = "offline_engine";
            } else {
                src["source"] = "provider";
                const RequestRecord* last = nullptr;
                const int passed = acceptedAttempt(w);
                if (passed >= 0) last = requestOf(requests, w.window.key, w.attempts[static_cast<std::size_t>(passed)]);
                else
                    for (const auto& r : requests)
                        if (r.window == w.window.key) last = &r;
                src["recorded"] = last != nullptr;
                if (last) {
                    src["request_id"] = last->requestId;
                    src["text_sha256"] = last->textSha256;
                    src["stop_reason"] = last->stopReason;
                    src["failure_code"] = last->failureCode;
                }
            }
            j["source_response"] = src;
        }
        out.push(j);
    }
    return out;
}

std::vector<LineageNote> buildLineage(const RecordsInput& in) {
    std::vector<LineageNote> out;
    if (!in.songCommitted) return out;
    std::vector<StudyWindow> plan;
    for (const auto& w : in.windows) plan.push_back(w.window);
    const TrackRoles roles = trackRoles(in.song, plan);

    // 1. Every merged window offers its notes with their cause.
    struct Cause {
        std::string origin, ref;
    };
    std::map<RecordNote, std::deque<Cause>> pool;
    for (const auto& w : in.windows) {
        if (!windowAccepted(w)) continue;
        if (!w.provider) {
            for (const auto& a : w.patch.add) pool[toRecordNote(a, roles)].push_back({"native_autonomous", "offline:" + w.window.key});
            continue;
        }
        const int accepted = acceptedAttempt(w);
        std::string requestId;
        if (accepted >= 0) {
            if (const auto* r = requestOf(in.requests, w.window.key, w.attempts[static_cast<std::size_t>(accepted)])) requestId = r->requestId;
        }
        std::map<RecordNote, std::string> selected;  // the latest delivered result of this attempt wins
        for (const auto& row : in.toolRows) {
            if (row["window"].asString() != w.window.key || row["attempt"].asInt(-1) != accepted) continue;
            if (row["outcome"].asString() != "delivered") continue;
            for (const auto& n : notesOfRow(row, roles, w.window.track)) selected[n] = resultIdOf(row);
        }
        for (const auto& a : w.patch.add) {
            const RecordNote n = toRecordNote(a, roles);
            const auto tool = selected.find(n);
            pool[n].push_back(tool == selected.end() ? Cause{"model_direct", requestId} : Cause{"model_selected_tool", tool->second});
        }
    }

    // 2. Every note of the final draft takes one cause; its exported form comes from the exporter's own report.
    midi::SmfExportReport report;
    (void)midi::compositionToSmf(in.song, midi::SmfExportVersion::V3, &report);
    std::map<std::pair<int, StableId>, Tick> newEnd, newStart;
    for (const auto& r : report.rewrites) {
        if (r.earlierNewEnd != r.earlierEnd) newEnd[{r.track, r.earlierId}] = r.earlierNewEnd;
        if (r.laterNewStart != r.laterStart) newStart[{r.track, r.laterId}] = r.laterNewStart;
    }
    std::map<std::tuple<int, int, RecordNote>, int> seen;
    for (std::size_t ti = 0; ti < in.song.tracks.size(); ++ti) {
        const Track& t = in.song.tracks[ti];
        const int track = static_cast<int>(ti);
        std::vector<Note> notes = t.notes;
        std::stable_sort(notes.begin(), notes.end(), [](const Note& a, const Note& b) {
            return std::tie(a.start, a.pitch, a.id) < std::tie(b.start, b.pitch, b.id);
        });
        for (const auto& n : notes) {
            const RecordNote key{roles.roleOf(t.name), n.start, n.end(), n.pitch, n.velocity};
            LineageNote l;
            l.noteId = std::to_string(ti) + ":" + std::to_string(n.id);
            l.channel = t.channel & 0x0F;
            l.track = t.name;
            if (auto it = pool.find(key); it != pool.end() && !it->second.empty() && !it->second.front().ref.empty()) {
                l.origin = it->second.front().origin;
                l.causeRef = it->second.front().ref;
                it->second.pop_front();
            } else {
                l.origin = "unattributed";
            }
            l.note = key;
            const std::pair<int, StableId> id{track, n.id};
            if (auto s = newStart.find(id); s != newStart.end()) {
                l.note.on = s->second;
                l.note.off = std::max(l.note.off, l.note.on + 1);
                l.transforms.push_back("smf_overlap_shift");
            }
            if (auto e = newEnd.find(id); e != newEnd.end()) {
                l.note.off = e->second;
                l.transforms.push_back("smf_overlap_trim");
            }
            l.multiplicityIndex = seen[{track, l.channel, l.note}]++;
            out.push_back(std::move(l));
        }
    }
    return out;
}

Result<RecordsResult> writeFullsongRecords(const fs::path& dir, const RecordsInput& in, const std::string& keptPath, const std::string& keptSha256) {
    using R = Result<RecordsResult>;
    if (auto s = rotateExisting(dir); !s.ok()) return R::fail(s.error().code, s.error().message);
    std::error_code ec;
    fs::create_directories(dir / "answers", ec);
    if (ec) return R::fail("real.record_write", "cannot create the records folder");
    std::map<std::string, std::string> files;  // path in the folder -> bytes

    std::vector<StudyWindow> plan;
    for (const auto& w : in.windows) plan.push_back(w.window);
    const TrackRoles roles = trackRoles(in.song, plan);
    std::map<std::string, int> indexOf;
    for (std::size_t i = 0; i < plan.size(); ++i) indexOf[plan[i].key] = static_cast<int>(i) + 1;

    Json song = Json::object();
    song["song_id"] = in.cellId;
    song["arm"] = in.arm;
    song["division"] = in.song.timeMap.ppq();
    song["end_tick"] = static_cast<std::int64_t>(in.song.timeMap.barToTick(in.song.totalBars()));
    song["tick_rounding"] = 1;
    Json wins = Json::array();
    for (const auto& w : in.windows) {
        Json j = Json::object();
        j["window"] = indexOf[w.window.key];
        j["key"] = w.window.key;
        j["start_tick"] = static_cast<std::int64_t>(in.song.timeMap.barToTick(w.window.fromBar - 1));
        j["end_tick"] = static_cast<std::int64_t>(in.song.timeMap.barToTick(w.window.toBar));
        j["route"] = w.provider ? "provider" : "offline";
        wins.push(j);
    }
    song["windows"] = wins;
    Json roleMap = Json::object();
    for (const auto& t : in.song.tracks) {
        Json j = Json::object();
        j["track"] = t.name;
        j["channel"] = t.channel & 0x0F;
        roleMap[roles.roleOf(t.name)] = j;
    }
    song["roles"] = roleMap;
    files["song.json"] = song.dump(1) + "\n";

    Json run = Json::object();
    run["run_label"] = in.identity.runLabel;
    run["binary_identity"] = in.identity.binaryIdentity;
    run["actual_run_label"] = in.identity.actualRunLabel;
    run["actual_binary_identity"] = in.identity.actualBinaryIdentity;
    run["events"] = Json::array();
    files["run.json"] = run.dump(1) + "\n";

    std::vector<Json> answers, native;
    std::map<std::string, int> acceptedOf;
    for (const auto& w : in.windows) {
        const int index = indexOf[w.window.key];
        if (!w.provider) {
            Json j = Json::object();
            j["kind"] = "offline_window";
            j["announced"] = true;
            j["window"] = index;
            Json notes = Json::array();
            if (windowAccepted(w))
                for (const auto& a : w.patch.add) notes.push(recordNoteToJson(toRecordNote(a, roles)));
            j["notes"] = notes;
            native.push_back(j);
            continue;
        }
        const int accepted = acceptedAttempt(w);
        acceptedOf[w.window.key] = accepted;
        for (std::size_t i = 0; i < w.attempts.size(); ++i) {
            const WindowAttempt& a = w.attempts[i];
            if (a.text.empty()) continue;
            const std::string sha = sha256Hex(a.text);
            const RequestRecord* r = requestOf(in.requests, w.window.key, a);
            const std::string name = "answers/" + std::to_string(index) + "-" + std::to_string(i + 1) + ".txt";
            files[name] = a.text;
            Json j = Json::object();
            j["window"] = index;
            j["window_key"] = w.window.key;
            j["request_id"] = r ? r->requestId : std::string();
            j["attempt"] = static_cast<std::int64_t>(i + 1);
            j["bytes_file"] = name;
            j["response_sha256"] = sha;
            j["accepted"] = static_cast<int>(i) == accepted;
            j["answer_source"] = a.fromCheck > 0 ? "check" : r && r->fromCheckpoint ? "checkpoint" : "provider";
            if (a.fromCheck > 0) j["from_check"] = a.fromCheck;  // MG-1342
            j["issues"] = stringList(a.issues);
            answers.push_back(j);
        }
    }
    files["answers.jsonl"] = lines(answers);
    files["native.jsonl"] = lines(native);

    std::vector<Json> wire;
    for (const auto& r : in.requests) {
        Json j = Json::object();
        j["request_id"] = r.requestId;
        const auto it = indexOf.find(r.window);
        j["window"] = it == indexOf.end() ? 0 : it->second;
        j["window_key"] = r.window;
        j["success"] = r.success;
        j["response_sha256"] = r.textSha256;
        j["stop_reason"] = r.stopReason;
        Json u = Json::object();  // MG-3313: unknown usage is "reported": false with null counts, never 0
        u["reported"] = r.usageReported;
        u["input_tokens"] = r.usageReported ? Json(r.inputTokens) : Json();
        u["output_tokens"] = r.usageReported ? Json(r.outputTokens) : Json();
        j["usage"] = u;
        j["wall_ms"] = r.wallMs;
        j["source"] = r.fromCheckpoint ? "checkpoint" : "provider";
        j["failure_code"] = r.failureCode;
        wire.push_back(j);
    }
    files["wire.jsonl"] = lines(wire);

    std::map<std::string, std::string> trackOf;
    for (const auto& w : plan) trackOf[w.key] = w.track;
    std::vector<Json> receipts;
    for (const auto& row : in.toolRows) {
        if (row["outcome"].asString() != "delivered") continue;
        const std::string window = row["window"].asString();
        Json j = Json::object();
        j["result_id"] = resultIdOf(row);
        j["tool"] = row["tool"];
        j["args_sha256"] = row["args_sha256"];
        j["handler_digest"] = row["handler_digest"];
        j["result_sha256"] = row["output_sha256"];
        j["delivered_before_answer"] = true;  // the loop writes the row before it asks for the next answer
        j["song_id"] = in.cellId;
        j["arm"] = in.arm;
        const auto it = indexOf.find(window);
        j["window"] = it == indexOf.end() ? 0 : it->second;
        j["attempt"] = row["attempt"].asInt() + 1;
        j["revision"] = row["snapshot_sha256"].asString();
        const auto acc = acceptedOf.find(window);
        j["draft_state"] = acc != acceptedOf.end() && acc->second == row["attempt"].asInt(-1) ? "current" : "stale";
        Json notes = Json::array();
        for (const auto& n : notesOfRow(row, roles, trackOf[window])) notes.push(recordNoteToJson(n));
        j["notes"] = notes;
        receipts.push_back(j);
    }
    files["receipts.jsonl"] = lines(receipts);
    files["snapshot.jsonl"] = "";
    files["supersede.jsonl"] = "";

    std::vector<Json> merged;
    for (const auto& t : in.song.tracks) {
        for (const auto& n : t.notes) {
            Json j = Json::object();
            j["note"] = recordNoteToJson({roles.roleOf(t.name), n.start, n.end(), n.pitch, n.velocity});
            j["transforms"] = Json::array();
            merged.push_back(j);
        }
    }
    files["merged.jsonl"] = lines(merged);

    RecordsResult result;
    std::vector<Json> sidecar;
    for (const auto& l : buildLineage(in)) {
        if (l.origin == "unattributed") ++result.unattributedNotes;
        Json j = Json::object();
        j["note_id"] = l.noteId;
        j["origin"] = l.origin;
        j["cause_ref"] = l.causeRef;
        j["transform_chain"] = stringList(l.transforms);
        j["parent_note_id"] = "";
        j["multiplicity_index"] = l.multiplicityIndex;
        j["state"] = "current";
        j["binary_identity"] = in.identity.binaryIdentity;
        j["run_label"] = in.identity.runLabel;
        Json t = Json::array();
        t.push(Json(l.note.role));
        t.push(Json(l.channel));
        t.push(Json(l.track));
        t.push(Json(static_cast<std::int64_t>(l.note.on)));
        t.push(Json(static_cast<std::int64_t>(l.note.off)));
        t.push(Json(l.note.pitch));
        t.push(Json(l.note.velocity));
        j["tuple"] = t;
        sidecar.push_back(j);
    }
    files["sidecar.jsonl"] = lines(sidecar);
    if (in.songCommitted) {
        const auto smf = midi::writeSmf(midi::compositionToSmf(in.song));
        files["song.mid"] = std::string(smf.begin(), smf.end());
    }

    Json manifest = Json::object();
    manifest["schema"] = "mg.fullsong_records/1";
    manifest["cell_id"] = in.cellId;
    manifest["model"] = in.model;
    Json list = Json::array();
    for (const auto& [name, bytes] : files) {
        if (auto s = writeFile(dir / fs::path(name), bytes); !s.ok()) return R::fail(s.error().code, s.error().message);
        Json j = Json::object();
        j["path"] = name;
        j["bytes"] = static_cast<std::int64_t>(bytes.size());
        j["sha256"] = sha256Hex(bytes);
        list.push(j);
    }
    manifest["files"] = list;
    Json kept = Json::object();
    kept["path"] = keptPath;
    kept["sha256"] = keptSha256;
    manifest["kept_song"] = in.songCommitted ? kept : Json();
    result.manifest = manifest.dump(1) + "\n";
    result.manifestSha256 = sha256Hex(result.manifest);
    if (auto s = writeFile(dir / "manifest.json", result.manifest); !s.ok()) return R::fail(s.error().code, s.error().message);
    return result;
}

std::string usageRow(const std::string& requestId, const std::string& lane, std::int64_t boundMicroUsd, const ai::TokenUsage& u) {
    std::vector<std::string> c = {requestId, lane, kUsageBoundVersion, std::to_string(boundMicroUsd)};
    if (!u.reported) {
        c.insert(c.end(), 10, "-");
    } else {
        const std::int64_t oneHour = std::clamp<std::int64_t>(u.cacheCreation1hInputTokens, 0, std::max<std::int64_t>(0, u.cacheCreationInputTokens));
        for (std::int64_t v : {u.inputTokens, u.cacheReadInputTokens, u.cacheCreationInputTokens - oneHour, oneHour, u.outputTokens})
            c.push_back(std::to_string(v));
        c.push_back(u.inputTokens + u.cacheReadInputTokens + u.cacheCreationInputTokens > kLongContextTokens ? "long_context" : "standard");
        if (u.serviceTier.empty()) {
            c.insert(c.end(), 3, "-");  // not reported: never guessed
        } else {
            c.push_back(u.serviceTier);
            c.push_back(u.serviceTier == "priority" ? "priority" : "none");
            c.push_back(u.serviceTier == "batch" ? "batch" : "none");
        }
        c.push_back("none");  // no server-side tool is ever offered
    }
    std::string row;
    for (std::size_t i = 0; i < c.size(); ++i) row += (i ? "\t" : "") + c[i];
    return row + "\n";
}

namespace {

// A path stored as UTF-8 text.
fs::path pathOf(const std::string& utf8) { return fs::path(std::u8string(utf8.begin(), utf8.end())); }

struct FileCheck {
    std::string result = "ok";  // ok | sha256_mismatch | missing_file | no_records
    std::string detail;
};

FileCheck checkFile(const fs::path& file, const std::string& name, const std::string& sha) {
    const auto bytes = readFile(file);
    if (!bytes) return {"missing_file", name};
    if (sha256Hex(*bytes) != sha) return {"sha256_mismatch", name};
    return {};
}

// Compares every file the manifest lists, and the kept song under the songs root. The first problem wins.
FileCheck checkRecordFiles(const fs::path& folder, const std::optional<fs::path>& songsRoot) {
    const auto text = readFile(folder / kRecordsFolder / "manifest.json");
    if (!text) return {"no_records", "manifest.json"};
    const auto parsed = Json::parse(*text);
    if (!parsed.ok() || !parsed.value()["files"].isArray()) return {"no_records", "manifest.json is not readable"};
    const Json& m = parsed.value();
    for (const auto& f : m["files"].asArray()) {
        const std::string name = f["path"].asString();
        FileCheck c = checkFile(folder / kRecordsFolder / pathOf(name), name, f["sha256"].asString());
        if (c.result != "ok") return c;
    }
    const Json& kept = m["kept_song"];
    if (!songsRoot || !kept.isObject()) return {};
    const std::string name = kept["path"].asString();
    return checkFile(*songsRoot / pathOf(name), name, kept["sha256"].asString());
}

}  // namespace

Result<std::vector<SummaryCell>> parseCellList(const std::string& text, const fs::path& base) {
    using R = Result<std::vector<SummaryCell>>;
    std::vector<SummaryCell> out;
    std::set<std::string> names;
    std::istringstream in(text);
    std::string line;
    for (int n = 1; std::getline(in, line); ++n) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line.front() == '#') continue;
        std::vector<std::string> f{""};
        for (char c : line) {
            if (c == '\t') f.emplace_back();
            else f.back().push_back(c);
        }
        if (f.size() != 3 || f[0].empty() || f[1].empty() || f[2].empty())
            return R::fail("real.cell_list_invalid", "line " + std::to_string(n) + " needs cell, route and run folder, separated by tabs");
        if (!names.insert(f[0]).second) return R::fail("real.cell_list_invalid", "line " + std::to_string(n) + " repeats the cell " + f[0]);
        out.push_back({f[0], f[1], base / pathOf(f[2])});  // an absolute folder replaces the base
    }
    if (out.empty()) return R::fail("real.cell_list_invalid", "the list names no cell");
    return out;
}

Json fullsongSummary(const std::vector<SummaryCell>& cells, const std::optional<fs::path>& songsRoot) {
    struct Route {
        std::int64_t planned = 0, run = 0, completed = 0, qualified = 0, flagged = 0;
    };
    std::map<std::string, Route> routes;
    Json rows = Json::array();
    std::int64_t unrun = 0, failures = 0;
    for (const auto& c : cells) {
        Route& route = routes[c.route];
        ++route.planned;
        Json j = Json::object();
        j["cell"] = c.cell;
        j["route"] = c.route;
        const auto text = readFile(c.folder / "result.json");
        if (!text) {
            ++unrun;
            j["status"] = "unrun";
            rows.push(j);
            continue;
        }
        ++route.run;
        const auto parsed = Json::parse(*text);
        const Json r = parsed.ok() ? parsed.value() : Json::object();
        const std::string status = r["generation"]["status"].asString();
        if (status.empty()) {  // not readable, or the run ended before its workflow
            j["status"] = "failed";
            j["error"] = r["error"].isString() ? r["error"] : Json("real.record_unreadable");
            rows.push(j);
            continue;
        }
        j["status"] = status;
        j["error"] = r["generation"]["error"];
        j["model"] = r["model"];
        j["effort"] = r["generation"]["effort"];
        const bool kept = r["final"]["song_kept"].asBool();
        j["song_kept"] = kept;
        std::int64_t complete = 0, missing = 0;
        for (const auto& w : r["window_outcomes"].asArray()) ++(w["status"].asString() == "complete" ? complete : missing);
        Json w = Json::object();
        w["complete"] = complete;
        w["missing"] = missing;
        j["windows"] = w;
        // MG-3020: the three attempt states, when every outcome carries one. Records from before them, and a run that ended
        // with an error and lists no window, say not_recorded: zeros would say that nothing was sent.
        std::int64_t accepted = 0, attempted = 0, never = 0;
        bool recorded = !r["window_outcomes"].asArray().empty();
        for (const auto& o : r["window_outcomes"].asArray()) {
            const std::string st = o["attempt_state"].asString();
            if (st == "accepted") ++accepted;
            else if (st == "attempted") ++attempted;
            else if (st == "never_attempted") ++never;
            else recorded = false;
        }
        if (recorded) {
            Json states = Json::object();
            states["accepted"] = accepted;
            states["attempted"] = attempted;
            states["never_attempted"] = never;
            j["attempt_states"] = states;
        } else {
            j["attempt_states"] = "not_recorded";
        }
        const FileCheck check = checkRecordFiles(c.folder, songsRoot);
        j["check"] = check.result;
        if (!check.detail.empty()) j["check_detail"] = check.detail;
        if (check.result != "ok") ++failures;
        if (status == "completed") ++route.completed;
        // MG-1982: a completed song that is flagged (no notes, a section without notes) is counted as "flagged" and not as "qualified".
        const bool flagged = r["final"]["flagged"].asBool();
        if (flagged) j["flagged"] = true;
        if (status == "completed" && kept && check.result == "ok") ++(flagged ? route.flagged : route.qualified);
        rows.push(j);
    }
    Json out = Json::object();
    out["schema"] = "mg.fullsong_summary/1";
    out["cells"] = rows;
    Json rj = Json::object();
    for (const auto& [name, r] : routes) {
        Json j = Json::object();
        j["planned"] = r.planned;
        j["run"] = r.run;
        j["completed"] = r.completed;
        j["qualified"] = r.qualified;
        if (r.flagged > 0) j["flagged"] = r.flagged;
        j["completion_rate"] = static_cast<double>(r.completed) / static_cast<double>(r.planned);
        j["qualification_rate"] = static_cast<double>(r.qualified) / static_cast<double>(r.planned);
        rj[name] = j;
    }
    out["routes"] = rj;
    out["unrun"] = unrun;
    out["check_failures"] = failures;
    return out;
}

}  // namespace mg::orch
