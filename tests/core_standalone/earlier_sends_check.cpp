// MG-5354: the earlier sends of a song are read from every place that records one, and a gap is said (Qt-free, no model, no network).
// One case for each argument; contract: specs/5354-mg-5354-earlier-sends-every-place/contracts/notice.md.
//   places    each of the four places holds a send of its own; another song's sends, refusals and stand-ins stay out
//   new_song  calls of the New song window belong to the song they were stored as
//   two_songs one New song window from which two songs were stored: both list its calls
//   other_answer  an unused answer of the other AI stays with the stored song, once, also when that song is deleted
//   not_sent  a request of the Claude API that never left the computer isn't listed
//   cut_off   a call or booked request without an end is listed as one that may have been sent, and nothing twice
//   gaps      each place in turn can't be read: it is named, the others stay, and "no earlier send" isn't said
//   words     the sentences of the contract
#include "mg_test_main.h"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <string>
#include <vector>

#include "midigenesis/ai/api_verb_route.h"
#include "midigenesis/ai/budget_journal.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/workspace/private_present.h"
#include "midigenesis/workspace/provider_audit.h"
#include "midigenesis/workspace/provider_budget.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/utc_time.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define SAYS(x, text) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d): %s\n", #x, __FILE__, __LINE__, (text).c_str()); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::ws;
namespace fs = std::filesystem;
namespace ar = mg::ai::apiroute;

const char* const kNone = "No earlier send of this song is recorded.";
bool has(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }

void add(const fs::path& file, const std::string& line) {
    fs::create_directories(file.parent_path());
    std::ofstream(file, std::ios::binary | std::ios::app) << line << "\n";
}

struct Yard {
    fs::path root;
    MemoryWorkspaceStore store;
    std::string id;

    explicit Yard(const std::string& name) : root(fs::current_path() / ("mg5354_" + name)) {
        std::error_code ec;
        fs::remove_all(root, ec);
        fs::create_directories(song());
        auto made = WorkspaceService::create(store, "Earlier sends");
        if (made.ok()) id = made.value().info().id.str();
    }
    ~Yard() {
        std::error_code ec;
        fs::remove_all(root, ec);
    }
    fs::path song() const { return root / "song"; }
    fs::path data() const { return root / "data"; }
    fs::path cli(const std::string& number) const { return data() / "claude-cli" / "projects" / number / "provider" / "claude-cli"; }
    fs::path api(const std::string& number) const { return data() / "claude-api" / "projects" / ar::projectKey(number); }
    EarlierSends read() { return earlierSends(store, pathToUtf8(song()), pathToUtf8(data())); }
    std::string notice() { return privateMarkNotice(read()); }

    bool exchange(const std::string& model, const std::string& at, AuditOutcome outcome = AuditOutcome::Completed, bool mock = false,
                  std::optional<ProviderAttemptId> attempt = std::nullopt) {
        ProviderAuditRecord r;
        r.attempt = attempt;
        r.sessionLabel = "s";
        r.role = "melody";
        r.providerProfile = r.providerKind = "claude";
        r.providerName = "Claude";
        r.mock = mock;
        r.model = model;
        r.schemaHash = r.requestHash = std::string(64, 'a');
        r.outcome = outcome;
        if (outcome == AuditOutcome::Completed) r.responseHash = std::string(64, 'b');
        else r.failureKind = r.failureCode = "refused";
        r.createdAt = parseUtc(at).value();
        return ProviderAuditLog(store).append(r).ok();
    }
    // One request in the cost record of the Claude API; `end`: how it was settled, none while it is open. Returns the reservation.
    std::string cost(const std::string& number, const std::string& request, std::optional<ai::SettleOutcome> end = std::nullopt) {
        fs::create_directories(api(number));
        ai::JournalHeader header;
        header.globalCapMicros = 1000000;
        header.pots["studio"] = 1000000;
        auto journal = ai::BudgetJournal::openOrCreate(api(number) / "budget-journal.jsonl", header);
        if (!journal.ok()) return {};
        auto reserved = journal.value().reserveAndDispatch("studio", 1000, {"2026-12-01", std::string(64, 'a'), {}}, std::nullopt, request);
        if (!reserved.ok() || (end && !journal.value().settle(reserved.value(), *end, 0, request).ok())) return {};
        return reserved.value();
    }
    // A booked request that was given to the network.
    std::optional<ProviderAttemptId> booked(const std::string& model, const std::string& profile = "claude") {
        ProviderBudgetLedger ledger(store);
        if (!ledger.openSession("s", {}).ok()) return std::nullopt;
        ReservationRequest r;
        r.sessionLabel = "s";
        r.role = "melody";
        r.providerProfile = profile;
        r.model = model;
        r.costMicros = 0;
        auto a = ledger.reserve(r);
        if (!a.ok() || !ledger.markDispatched(a.value().id).ok()) return std::nullopt;
        return a.value().id;
    }
};

std::string cliCall(const std::string& model, const std::string& at, const std::string& startId = {}, bool mock = false) {
    return "{\"schema\":\"mg.studio_cli_call/1\",\"model\":\"" + model + "\",\"started_at\":\"" + at + "\",\"mock\":" + (mock ? "true" : "false") +
           (startId.empty() ? std::string() : ",\"start_id\":\"" + startId + "\"") + "}";
}
std::string cliStart(const std::string& startId, const std::string& model, const std::string& at, bool mock = false) {
    return "{\"schema\":\"mg.studio_cli_start/1\",\"event\":\"start\",\"id\":\"" + startId + "\",\"model\":\"" + model + "\",\"mock\":" + (mock ? "true" : "false") +
           ",\"at\":\"" + at + "\"}";
}
std::string cliEvent(const std::string& event, const std::string& startId, const std::string& song = {}) {
    return "{\"schema\":\"mg.studio_cli_start/1\",\"event\":\"" + event + "\",\"id\":\"" + startId + "\"" +
           (song.empty() ? std::string() : ",\"song\":\"" + song + "\"") + ",\"at\":\"2026-12-01T10:00:00Z\"}";
}
std::string apiOpen(int call, const std::string& model, const std::string& at, bool mock = false) {
    return "{\"schema\":\"mg.studio_api_call/1\",\"event\":\"open\",\"call\":" + std::to_string(call) + ",\"id\":\"api-call-" + std::to_string(call) +
           "\",\"model\":\"" + model + "\",\"mock\":" + (mock ? "true" : "false") + ",\"at\":" + std::to_string(parseUtc(at).value().ms) + "}";
}
// The opening line as the studio writes it: with its reservation in the cost record of `number`.
std::string apiBooked(int call, const std::string& model, const std::string& at, const std::string& number, const std::string& reservation) {
    std::string line = apiOpen(call, model, at);
    line.pop_back();
    return line + ",\"no_stored_song\":true,\"journal\":\"project\",\"project\":\"" + ar::projectKey(number) + "\",\"reservation\":\"" + reservation + "\"}";
}
std::string apiClose(int call) {
    return "{\"schema\":\"mg.studio_api_call/1\",\"event\":\"close\",\"call\":" + std::to_string(call) + ",\"id\":\"api-call-" + std::to_string(call) + "\",\"outcome\":\"ok\"}";
}

int places() {
    Yard y("places");
    CHECK(!y.id.empty());
    SAYS(has(y.notice(), kNone), y.notice());  // every place read, all empty: the sentence of before, word for word

    CHECK(y.exchange("model-store", "2026-12-01T10:00:00.000Z"));
    add(y.song() / "provider" / "claude-cli" / "calls.jsonl", cliCall("model-folder", "2026-12-02T10:00:00Z"));
    add(y.cli(y.id) / "calls.jsonl", cliCall("model-panel", "2026-12-03T10:00:00Z"));
    add(y.api(y.id) / "calls.jsonl", apiOpen(1, "model-api", "2026-12-04T10:00:00.250Z"));
    add(y.api(y.id) / "calls.jsonl", apiClose(1));
    // None of these is a send of this song.
    CHECK(y.exchange("model-refused", "2026-12-05T10:00:00.000Z", AuditOutcome::Refused) && y.exchange("model-stand-in", "2026-12-05T10:00:00.000Z", AuditOutcome::Completed, true));
    add(y.cli(y.id) / "calls.jsonl", cliCall("model-stand-in", "2026-12-05T10:00:00Z", {}, true));
    add(y.cli("another-song") / "calls.jsonl", cliCall("model-other", "2026-12-05T10:00:00Z"));
    add(y.api(y.id) / "calls.jsonl", apiOpen(2, "model-stand-in", "2026-12-05T10:00:00.000Z", true));
    add(y.api("another-song") / "calls.jsonl", apiOpen(1, "model-other", "2026-12-05T10:00:00.000Z"));

    const EarlierSends all = y.read();
    const std::string text = privateMarkNotice(all);
    SAYS(all.sends.size() == 4 && all.unread.empty() && all.damagedLines == 0 && !all.noFolder, text);
    SAYS(has(text, "Sent earlier: 2026-12-04T10:00:00Z to Claude API model-api; 2026-12-03T10:00:00Z to Claude Code model-panel; "
                   "2026-12-02T10:00:00Z to Claude Code model-folder; 2026-12-01T10:00:00Z to Claude model-store."), text);
    SAYS(!has(text, "cut off") && !has(text, "model-other") && !has(text, "stand-in") && !has(text, "model-refused"), text);
    return 0;
}

int newSong() {
    Yard y("new_song");
    add(y.cli("new-window-1") / "started.jsonl", cliStart("a", "model-cli", "2026-12-01T10:00:00Z"));
    add(y.cli("new-window-1") / "calls.jsonl", cliCall("model-cli", "2026-12-01T10:00:00Z", "a"));
    add(y.cli("new-window-2") / "started.jsonl", cliStart("b", "model-elsewhere", "2026-12-01T11:00:00Z"));
    add(y.cli("new-window-2") / "started.jsonl", cliEvent("song_stored", "", "another-song"));
    add(y.api("new-window-1") / "calls.jsonl", apiOpen(1, "model-api", "2026-12-02T10:00:00.000Z"));
    add(y.api("new-window-1") / "calls.jsonl", apiClose(1));
    SAYS(has(y.notice(), kNone), y.notice());  // nothing says yet that it is this song

    add(y.cli("new-window-1") / "started.jsonl", cliEvent("song_stored", "", y.id));
    CHECK(ar::markSongStoring(y.data() / "claude-api", ar::projectKey("new-window-1"), y.id).ok());
    const auto listed = [&] {
        const std::string text = y.notice();
        return has(text, "2026-12-02T10:00:00Z to Claude API model-api; 2026-12-01T10:00:00Z to Claude Code model-cli.") && !has(text, "model-elsewhere") ? std::string() : text;
    };
    SAYS(listed().empty(), listed());  // also when the program stops while the song is stored
    CHECK(ar::markSongStored(y.data() / "claude-api", ar::projectKey("new-window-1"), y.id).ok());
    SAYS(listed().empty(), listed());
    return 0;
}

int twoSongs() {
    Yard first("two_songs_a"), second("two_songs_b");
    const fs::path data = first.data(), api = data / "claude-api";
    const std::string window = "new-window", key = ar::projectKey(window);
    add(first.api(window) / "calls.jsonl", apiOpen(1, "model-api", "2026-12-02T10:00:00.000Z"));
    add(first.api(window) / "calls.jsonl", apiClose(1));
    const auto store = [&](const Yard& y) { return ar::linkStoredSong(api, key, y.id).ok() && ar::markSongStoring(api, key, y.id).ok(); };
    const auto lists = [&](Yard& y) {
        const std::string text = privateMarkNotice(earlierSends(y.store, pathToUtf8(y.song()), pathToUtf8(data)));
        return has(text, "Sent earlier: 2026-12-02T10:00:00Z to Claude API model-api.") && !has(text, "can't read");
    };
    CHECK(store(first) && ar::markSongStored(api, key, first.id).ok() && lists(first) && !lists(second));
    CHECK(store(second));  // the program can stop here, or storing the second song can fail
    CHECK(lists(first) && lists(second));
    CHECK(ar::markSongStored(api, key, second.id).ok() && lists(first) && lists(second));

    // A record whose mark an earlier version wrote: the song it names isn't lost when the next one is stored.
    fs::remove(first.api(window) / "stored-songs.jsonl");
    CHECK(ar::markSongStored(api, key, first.id).ok() && store(second) && lists(first) && lists(second));

    // While an answer is taken for the second song, the mark stays; the first song's calls are found all the same.
    add(first.api(window) / "replies" / "api-call-1.5.taken.txt", "CHART");
    fs::remove(first.api(window) / "stored-songs.jsonl");
    CHECK(ar::linkStoredSong(api, key, first.id).ok() && !ar::markSongStoring(api, key, first.id).ok() && lists(first) && lists(second));

    // Only a number is written, one line for each song, and a song is named once.
    CHECK(ar::linkStoredSong(api, key, first.id).ok() && !ar::linkStoredSong(api, key, "C:/Songs/one").ok() && !ar::linkStoredSong(api, "../x", first.id).ok());
    std::ifstream in(first.api(window) / "stored-songs.jsonl");
    int lines = 0;
    for (std::string line; std::getline(in, line); ++lines) {
        const auto j = Json::parse(line);
        SAYS(j.ok() && j.value().asObject().size() == 2 && (j.value()["song"].asString() == first.id || j.value()["song"].asString() == second.id), line);
    }
    CHECK(lines == 2);
    CHECK(ar::linkStoredSong(api, ar::projectKey("asked-nothing"), first.id).ok() && !fs::exists(first.api("asked-nothing")));  // no record, no line
    return 0;
}

// The Claude API was asked first and its answer not used; then the answer of Claude Code became the song.
int otherAnswer() {
    Yard y("other_answer");
    const std::string window = "new-window", key = ar::projectKey(window), booked = y.cost(window, "api-call-1", ai::SettleOutcome::Charged);
    const fs::path api = y.data() / "claude-api", file = y.api(window) / "replies" / "api-call-1.txt";
    CHECK(!booked.empty());
    add(y.api(window) / "calls.jsonl", apiBooked(1, "model-api", "2026-12-02T10:00:00.000Z", window, booked));
    add(y.api(window) / "calls.jsonl", apiClose(1));
    add(file, "CHART unused");
    CHECK(ar::newSongAnswers(api).size() == 1);
    CHECK(ar::linkStoredSong(api, key, y.id).ok() && ar::markSongStoring(api, key, y.id).ok());
    CHECK(ar::newSongAnswers(api).size() == 1 && ar::storedSongAnswers(api, y.id).empty());  // in one place, never in both
    CHECK(ar::markSongStored(api, key, y.id).ok());
    CHECK(ar::newSongAnswers(api).empty() && ar::unusedAnswers(api, y.id).empty());
    CHECK(ar::storedSongAnswers(api, y.id).size() == 1);  // the song offers it once
    fs::remove_all(y.song());  // the person deletes the song: nobody offers the answer, and its file is kept
    CHECK(ar::newSongAnswers(api).empty() && ar::newSongAnswersUnread(api).count == 0 && fs::exists(file));
    return 0;
}

int notSent() {
    Yard y("not_sent");
    const auto call = [&](int n, const std::string& model, std::optional<ai::SettleOutcome> end, bool closed) {
        const std::string booked = y.cost(y.id, "api-call-" + std::to_string(n), end);
        add(y.api(y.id) / "calls.jsonl", apiBooked(n, model, "2026-12-0" + std::to_string(n) + "T10:00:00.000Z", y.id, booked));
        if (closed) add(y.api(y.id) / "calls.jsonl", apiClose(n));
        return !booked.empty();
    };
    CHECK(call(1, "model-no-connection", ai::SettleOutcome::NotSent, true));
    CHECK(call(2, "model-no-connection", ai::SettleOutcome::NotSent, false));  // stopped before the closing line: the cost record says it
    SAYS(has(y.notice(), kNone), y.notice());
    CHECK(call(3, "model-refused-there", ai::SettleOutcome::RateLimited, true));  // it reached the provider
    CHECK(call(4, "model-unknown", ai::SettleOutcome::Uncertain, true));
    CHECK(call(5, "model-paid", ai::SettleOutcome::Charged, true));
    const std::string text = y.notice();
    SAYS(y.read().sends.size() == 3 && !has(text, "model-no-connection") && has(text, "model-refused-there") && has(text, "model-unknown") && has(text, "model-paid"), text);
    fs::remove(y.api(y.id) / "budget-journal.jsonl");  // without the cost record it can't be told: listed
    CHECK(y.read().sends.size() == 5);
    return 0;
}

int cutOff() {
    Yard y("cut_off");
    const fs::path starts = y.cli(y.id) / "started.jsonl";
    add(starts, cliStart("ended", "model-ended", "2026-12-01T10:00:00Z"));
    add(y.cli(y.id) / "calls.jsonl", cliCall("model-ended", "2026-12-01T10:00:00Z", "ended"));
    add(starts, cliStart("open", "model-open", "2026-12-02T10:00:00Z"));
    add(starts, cliStart("told", "model-told", "2026-12-03T10:00:00Z"));
    add(starts, cliEvent("told", "told"));  // the notice of MG-5228 was closed; the call may still have been sent
    add(starts, cliStart("never", "model-never", "2026-12-04T10:00:00Z"));
    add(starts, cliEvent("not_started", "never"));
    add(starts, cliStart("fake", "model-stand-in", "2026-12-04T10:00:00Z", true));
    add(y.api(y.id) / "calls.jsonl", apiOpen(1, "model-api", "2026-12-05T10:00:00.000Z"));
    std::string text = y.notice();
    SAYS(has(text, "2026-12-01T10:00:00Z to Claude Code model-ended.") && has(text, "2026-12-02T10:00:00Z to Claude Code model-open (cut off, may have been sent)"), text);
    SAYS(has(text, "to Claude Code model-told (cut off, may have been sent)") && has(text, "2026-12-05T10:00:00Z to Claude API model-api (cut off, may have been sent)"), text);
    SAYS(!has(text, "model-never") && !has(text, "stand-in") && y.read().sends.size() == 4, text);

    // A booked request that was given to the network: alone it is cut off; with its exchange the send is listed once.
    Yard b("cut_off_booked");
    const auto lost = b.booked("model-lost"), known = b.booked("model-known"), unsent = b.booked("model-unsent"), replay = b.booked("model-replay", "cli-replay");
    CHECK(lost && known && unsent && replay && b.exchange("model-known", "2026-12-06T10:00:00.000Z", AuditOutcome::Completed, false, known));
    Settlement none;
    none.outcome = SettleOutcome::FailedUnsent;
    none.failureCode = "refused";
    CHECK(ProviderBudgetLedger(b.store).settle(*unsent, none).ok());
    text = b.notice();
    SAYS(b.read().sends.size() == 2 && has(text, "to claude model-lost (cut off, may have been sent)") && has(text, "2026-12-06T10:00:00Z to Claude model-known"), text);
    return 0;
}

// Every record gone bad in turn, with a send in another place.
int gaps() {
    struct Gap {
        const char* what;
        const char* named;
        std::function<void(Yard&)> make;
    };
    const auto folderAt = [](const fs::path& file) { fs::create_directories(file); };  // a folder in the place of the file
    const std::vector<Gap> all = {
        {"the song folder's calls", "the record of Claude Code calls", [&](Yard& y) { folderAt(y.song() / "provider" / "claude-cli" / "calls.jsonl"); }},
        {"the panel's calls", "the record of Claude Code calls", [&](Yard& y) { folderAt(y.cli(y.id) / "calls.jsonl"); }},
        {"the panel's starts", "the record of Claude Code calls", [&](Yard& y) { folderAt(y.cli(y.id) / "started.jsonl"); }},
        {"the starts of another number", "the record of Claude Code calls", [&](Yard& y) { folderAt(y.cli("new-window") / "started.jsonl"); }},
        {"the folder of all Claude Code calls", "the record of Claude Code calls", [](Yard& y) { add(y.data() / "claude-cli" / "projects", "a file"); }},
        {"the Claude API calls", "the record of Claude API calls", [&](Yard& y) { folderAt(y.api(y.id) / "calls.jsonl"); }},
        {"the song's Claude API folder", "the record of Claude API calls", [](Yard& y) { add(y.api(y.id), "a file"); }},
        {"the folder of all Claude API calls", "the record of Claude API calls", [](Yard& y) { add(y.data() / "claude-api" / "projects", "a file"); }},
        {"the Claude API calls gone, their costs damaged", "the record of Claude API calls", [](Yard& y) { add(y.api(y.id) / "budget-journal.jsonl", "{\"damag"); }},
        {"the Claude API calls empty, their costs show a request", "the record of Claude API calls",
         [](Yard& y) {
             (void)y.cost(y.id, "api-call-1", ai::SettleOutcome::Charged);
             std::ofstream(y.api(y.id) / "calls.jsonl", std::ios::binary).flush();
         }},
        {"an older copy of the Claude API calls", "the record of Claude API calls",
         [](Yard& y) {
             const std::string first = y.cost(y.id, "api-call-1", ai::SettleOutcome::NotSent);
             (void)y.cost(y.id, "api-call-2", ai::SettleOutcome::Uncertain);
             add(y.api(y.id) / "calls.jsonl", apiBooked(1, "model-never-left", "2026-12-01T10:00:00.000Z", y.id, first));
         }},
        {"the opening line of a Claude API call gone", "the record of Claude API calls", [](Yard& y) { add(y.api(y.id) / "calls.jsonl", apiClose(1)); }},
        {"the stored songs of a new song", "the record of Claude API calls", [](Yard& y) { add(y.api("new-window") / "stored-songs.jsonl", "?"); }},
        {"the mark of a new song", "the record of Claude API calls", [](Yard& y) { add(y.api("new-window") / "song-stored", "?"); }},
    };
    for (const Gap& g : all) {
        std::fprintf(stderr, "gap: %s\n", g.what);
        Yard y("gaps");
        g.make(y);
        std::string text = y.notice();
        SAYS(has(text, std::string("MidiGenesis can't read ") + g.named + ", so sends may be missing here.") && !has(text, kNone), text);
        CHECK(y.exchange("model-store", "2026-12-01T10:00:00.000Z"));
        text = y.notice();
        SAYS(has(text, "2026-12-01T10:00:00Z to Claude model-store.") && has(text, g.named), text);
    }

    Yard y("gaps_lines");  // single damaged lines are counted over all records, a newer version's line too
    add(y.cli(y.id) / "calls.jsonl", "{\"schema\":\"mg.stud");
    add(y.cli(y.id) / "started.jsonl", "{\"schema\":\"mg.studio_cli_start/2\",\"event\":\"start\"}");
    add(y.api(y.id) / "calls.jsonl", "{\"schema\":\"mg.studio_api_call/2\",\"event\":\"open\"}");
    std::string text = y.notice();
    SAYS(has(text, "3 lines of the record of earlier sends can't be read, so sends may be missing here.") && !has(text, kNone), text);

    // A store that doesn't even say which song it is: all is named, and the send of the song's folder stays.
    MemoryWorkspaceStore blank;
    add(y.song() / "provider" / "claude-cli" / "calls.jsonl", cliCall("model-folder", "2026-12-02T10:00:00Z"));
    text = privateMarkNotice(earlierSends(blank, pathToUtf8(y.song()), pathToUtf8(y.data())));
    SAYS(has(text, "MidiGenesis can't read this song's own record, the record of Claude Code calls and") && has(text, "to Claude Code model-folder."), text);
    fs::remove(y.song() / "provider" / "claude-cli" / "calls.jsonl");

    // The place of the data folder isn't known: never "no earlier send".
    text = privateMarkNotice(earlierSends(y.store, pathToUtf8(y.song()), {}));
    SAYS(has(text, "MidiGenesis can't read the record of Claude Code calls and the record of Claude API calls, so sends may be missing here.") && !has(text, kNone), text);
    return 0;
}

int words() {
    EarlierSends all;
    all.unread = {"this song's own record", "the record of Claude Code calls", "the record of Claude API calls"};
    std::string text = privateMarkNotice(all);
    SAYS(has(text, "MidiGenesis can't read this song's own record, the record of Claude Code calls and the record of Claude API calls, so sends may be missing here."), text);
    EarlierSends none;
    none.noFolder = true;
    text = privateMarkNotice(none);
    SAYS(text.ends_with("This song has no song folder, so sends of it aren't recorded under its name.") && !has(text, kNone), text);
    none.lastLocal = {"2026-12-31T10:00:00Z", "a-model"};  // MG-4878
    text = privateMarkNotice(none);
    SAYS(text.ends_with(" Requests to a model on this computer are recorded for all such songs together; the last one: 2026-12-31T10:00:00Z to a-model."), text);
    EarlierSends command;  // `studio private add` doesn't know a studio that was started with --profile
    command.otherStudios = true;
    const std::string gap = "The records of a studio that was started with --profile aren't read here, so sends may be missing here.";
    text = privateMarkNotice(command);
    SAYS(text.ends_with(gap) && !has(text, kNone), text);
    command.sends.push_back({"2026-12-01T10:00:00Z", "Claude Code m"});
    text = privateMarkNotice(command);
    SAYS(has(text, "to Claude Code m.") && text.ends_with(gap), text);
    EarlierSends many;
    for (int i = 1; i <= 7; ++i) many.sends.push_back({"2026-12-0" + std::to_string(i) + "T10:00:00Z", "Claude Code m", i == 7});
    text = privateMarkNotice(many);
    SAYS(has(text, "Sent earlier: 2026-12-07T10:00:00Z to Claude Code m (cut off, may have been sent); 2026-12-06T10:00:00Z to Claude Code m;") && text.ends_with("; and 2 more."), text);
    SAYS(has(text, "isn't encrypted"), text);
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(earlier_sends_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    int bad = 2;
    if (which == "places") bad = places();
    else if (which == "new_song") bad = newSong();
    else if (which == "two_songs") bad = twoSongs();
    else if (which == "other_answer") bad = otherAnswer();
    else if (which == "not_sent") bad = notSent();
    else if (which == "cut_off") bad = cutOff();
    else if (which == "gaps") bad = gaps();
    else if (which == "words") bad = words();
    else std::fprintf(stderr, "usage: earlier_sends_check places|new_song|two_songs|other_answer|not_sent|cut_off|gaps|words\n");
    if (bad == 0) std::printf("earlier_sends_check %s: OK\n", which.c_str());
    return bad;
}
