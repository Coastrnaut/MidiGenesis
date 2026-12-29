// MG-4365: a withdrawn consent never comes back by itself. Two real processes on a consent place in the test's own folder,
// scripted providers and a planted Claude Code route; nothing is sent and no program of the person is started (FR-014).
// "Standing still" is a stop inside the change of ConsentStoreFile::update that ends when the test makes a file, never a wait
// for time. Cases (one CTest name each, backlog.mg_4365.<case>):
//   no_withdrawal_is_lost            two processes store 100 withdrawals: 100 entries, 100 numbers, none changed; also without the
//                                    one-step naming, beside a held store lock, and one that could not be stored
//   withdrawn_stays_withdrawn        an old state written after the withdrawal; no way sends; after a new yes all do
//   bytes_as_before                  without a withdrawal no file has a new byte; an entry names no key, song or path
//   in_doubt_asks                    damaged, missing, fewer than noted, unreadable: no old consent counts
//   lock_has_an_owner                a writer whose lock was taken over writes and removes nothing
//   readers_use_the_rule             every reader of a consent in the sources asks the record (research.md, section 5)
//   command_withdraws_all            `studio consent withdraw` of the built program
//   command_names_what_was_not_stored
//   command_line_obeys               the built command line after a withdrawal made elsewhere
//   held_file_delays_nothing         another program has the file with the consents in use: the withdrawal is in force at once
// Planted faults: specs/4365-mg-4365-withdrawn-consent-stays-withdrawn/quickstart.md. Qt-free, no network.
#include "mg_test_main.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include "midigenesis/ai/api_verb_route.h"
#include "midigenesis/ai/factory.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/consent_store.h"
#include "midigenesis/workspace/consent_withdrawals.h"
#include "../support/held_file.h"
#include "../support/old_consents.h"

namespace fs = std::filesystem;
using namespace mg;
using namespace mg::ws;
namespace api = mg::ai::apiroute;
namespace fac = mg::ai::factory;

namespace {

int g_failures = 0;
#define EXPECT(cond, what)                                                                                           \
    do {                                                                                                             \
        if (!(cond)) {                                                                                               \
            ++g_failures;                                                                                            \
            std::printf("FAIL %s:%d: %s\n", "mg4365_withdrawal_check.cpp", __LINE__, std::string(what).c_str());     \
        }                                                                                                            \
    } while (0)

constexpr const char* kName = "mg4365_withdrawal_check";
constexpr const char* kProvider = "claude@api.anthropic.com";
constexpr const char* kDest = "https://api.anthropic.com:443";
constexpr const char* kModel = "claude-test-model";
constexpr const char* kSong = "project-made-up-A";
const std::string kProgramSum(64, 'e');

UtcTime at(const char* text) { return parseUtc(text).value(); }

std::string readAll(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), {});
}
void writeAll(const fs::path& p, const std::string& text) {
    std::ofstream out(p, std::ios::binary | std::ios::trunc);
    out << text;
}
void waitForFile(const fs::path& p) {
    std::error_code ec;
    while (!fs::exists(p, ec)) std::this_thread::sleep_for(std::chrono::milliseconds(2));
}
fs::path fresh(const fs::path& work, const std::string& name) {
    const fs::path d = work / name;
    std::error_code ec;
    fs::remove_all(d, ec);
    fs::create_directories(d, ec);
    return d;
}
std::string entryName(int n) {
    std::string s = std::to_string(n);
    return std::string(6 - s.size(), '0') + s + ".json";
}
std::map<std::string, std::string> entriesOf(const fs::path& store) {
    std::map<std::string, std::string> all;
    std::error_code ec;
    for (const auto& e : fs::directory_iterator(store.parent_path() / kWithdrawalsFolderName, ec))
        all[pathToUtf8(e.path().filename())] = readAll(e.path());
    return all;
}

// ---- the other program ----

// A second process of this test program, running one of the child modes below.
class OtherProgram {
public:
    OtherProgram(std::string self, std::vector<std::string> args) {
        args.insert(args.begin(), kName);
        thread_ = std::thread([this, self = std::move(self), args = std::move(args)] {
            platform::BoundedOptions o;
            o.timeoutSeconds = 240;
            result_ = platform::runBounded(self, args, o);
        });
    }
    ~OtherProgram() {
        if (thread_.joinable()) thread_.join();
    }
    const platform::BoundedResult& wait() {
        if (thread_.joinable()) thread_.join();
        if (result_.kind != platform::RunKind::Exited) std::printf("the other program: %s\n", result_.message.c_str());
        return result_;
    }

private:
    std::thread thread_;
    platform::BoundedResult result_;
};

// child-withdraw <store> <count> <one-step 0|1>: stores withdrawals and prints "<number> <sha256 of the entry>" for each.
int childWithdraw(const std::vector<std::string>& a) {
    const auto record = ConsentWithdrawals::at(pathFromUtf8(a[1]));
    ConsentWithdrawals::TestSwitches t;
    t.naming.noHardLink = t.naming.noExclusiveRename = a[3] == "0";
    record->setTestSwitches(t);
    for (int i = 0; i < std::stoi(a[2]); ++i) {
        const auto n = record->withdraw(i % 2 ? Withdrawal::claudeCode("studio") : Withdrawal::all("cli"));
        if (!n.ok()) {
            std::printf("failed %s %s\n", n.error().code.c_str(), n.error().message.c_str());
            return 1;
        }
        std::printf("%lld %s\n", static_cast<long long>(n.value()), sha256Hex(readAll(record->folder() / entryName(static_cast<int>(n.value())))).c_str());
    }
    return 0;
}

// child-writer <store> <standing file> <go file> <seconds until a lock is old> <address to add or "-">: writes the shared file
// and stands still between reading it and writing it, until the go file is there. Prints the code of the write.
int childWriter(const std::vector<std::string>& a) {
    ConsentStoreOptions o;
    o.staleLock = std::chrono::seconds(std::stoi(a[4]));
    ConsentStoreFile store(pathFromUtf8(a[1]), o);
    const auto s = store.update([&](ConsentSnapshot& snap) -> Status {
        if (a[5] != "-") {
            ConsentGrant g;
            g.kind = "provider";
            g.provider = "openai-compatible@" + a[5];
            g.destination = "https://" + a[5] + ":443";
            g.model = "m";
            g.textVersion = kConsentTextVersion;
            g.actor = "studio";
            g.source = "recorded";
            g.recordedAt = "2026-01-01T00:00:00.000Z";
            g.after = kAfterAtStoring;
            snap.grants.push_back(g);
        }
        writeAll(pathFromUtf8(a[2]), "standing");
        waitForFile(pathFromUtf8(a[3]));
        return okStatus();
    });
    std::printf("%s\n", s.ok() ? "ok" : s.error().code.c_str());
    return 0;
}

// child-killed <store>: ends like a killed program while it holds the lock of the shared file.
int childKilled(const std::vector<std::string>& a) {
    ConsentStoreFile store(pathFromUtf8(a[1]));
    (void)store.update([](ConsentSnapshot&) -> Status { platform::terminateNow(9); });
    return 0;
}

// ---- the ways on which something goes to an AI ----

class Keeper final : public ai::ModelProvider {
public:
    int sent = 0;
    std::string name() const override { return "scripted-claude"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override {
        ai::ProviderCapabilities c;
        c.kind = ai::ProviderKind::Claude;
        return c;
    }
    ai::StructuredResponse send(const ai::StructuredRequest&) override {
        ++sent;
        ai::StructuredResponse r;
        r.ok = true;
        r.text = "x";
        r.usage.reported = true;
        r.isMock = true;
        return r;
    }
};

// The AI verbs of one song with the Claude API.
struct Verbs {
    std::shared_ptr<Keeper> provider = std::make_shared<Keeper>();
    std::shared_ptr<api::ApiVerbRoute> route;
    Verbs(const fs::path& store, const fs::path& folder) {
        api::Options o;
        o.model = kModel;
        o.keyLabel = "studio";
        o.capMicros = 5'000'000;
        o.maxOutputTokens = 100;
        o.folder = folder;
        o.consentStore = store;
        ai::ModelPrice p;
        p.model = kModel;
        p.inputPerMTok = 1.0;
        p.outputPerMTok = 1.0;
        (void)o.prices.set(p);
        auto r = api::ApiVerbRoute::create(provider, o);
        EXPECT(r.ok(), "the verb route is made");
        if (r.ok()) route = r.value();
    }
    bool sends() {
        const int before = provider->sent;
        const auto r = route->send(kSong, "a short text", ai::SongContent::noSong());
        EXPECT(r.ok == (provider->sent == before + 1), "a refused verb reaches nobody: " + r.failureCode);
        return provider->sent > before;
    }
};

// A song batch over a planted Claude Code route.
struct Batch {
    fs::path run, store;
    fac::Arm arm;
    std::vector<fac::Cell> cells;
    std::string plan;
    int sent = 0;
    std::int64_t clock = 1800000000;
    std::function<void()> afterSend;
    std::string code, message;

    Batch(const fs::path& consentStore, const fs::path& folder, int songs) : run(folder), store(consentStore) {
        arm = fac::parseArm(Json::parse(R"J({"schema":"mg.factory.arm/1","route":"cli","model":"claude-opus-5-5","effort":"high","max_tokens":8192,)J"
                                        R"J("pause_limit":90,"cli_version":"0.0.0-fake (Claude Code)"})J").value(), folder.parent_path()).value();
        for (int i = 1; i <= songs; ++i) cells.push_back(fac::Cell{i, "Song " + std::to_string(i), "a funk song", i});
        const auto planned = go(true);
        EXPECT(planned.ok(), "the batch is planned");
        if (planned.ok()) plan = planned.value().planSha256;
    }
    Status approve() { return fac::writeConsent(run, plan, clock, kProgramSum, store); }
    Json consent() const { return Json::parse(readAll(run / "consent.json")).value(); }

    struct Planted : fac::Route {
        Batch& b;
        explicit Planted(Batch& batch) : b(batch) {}
        std::string name() const override { return "cli"; }
        bool isMock() const override { return true; }
        bool usesSubscriptionGuard() const override { return true; }
        Json identity() const override { return Json(JsonObject{{"route", Json("planted")}}); }
        std::unique_ptr<fac::RouteSender> makeSender() override {
            struct Sender : fac::RouteSender {
                Batch& b;
                explicit Sender(Batch& batch) : b(batch) {}
                fac::SendOutcome send(const ai::StructuredRequest&, const fs::path&) override {
                    ++b.sent;
                    if (b.afterSend) b.afterSend();
                    fac::SendOutcome o;
                    o.response.ok = true;
                    o.response.text = "x";
                    return o;
                }
            };
            return std::make_unique<Sender>(b);
        }
    };
    Result<fac::RunResult> go(bool dry = false) {
        fac::RunOptions o;
        o.dryRun = dry;
        o.runDir = run;
        o.programSha256 = kProgramSum;
        o.consentStore = store;
        o.jobs = 1;
        o.clock = [this] { return clock += 5; };
        o.usage = [this]() -> std::optional<ai::UsageReading> { return ai::UsageReading{10, 10, clock, "reader"}; };
        return fac::runFactory(arm, cells, "pool-sha",
                               [this](const fac::Arm&, const fs::path&) -> Result<std::unique_ptr<fac::Route>> {
                                   return std::unique_ptr<fac::Route>(new Planted(*this));
                               }, o);
    }
    // One start of the batch; true when it sent something.
    bool sends() {
        const int before = sent;
        const auto r = go();
        code = r.ok() ? r.value().code : r.error().code;
        message = r.ok() ? r.value().message : r.error().message;
        return sent > before;
    }
};

// The settings file of Claude Code with one song's consent, as the studio writes it.
std::string cliRouteText(int after = 0) {
    Json c = Json::object();
    c["cli_version"] = "0.0.0-fake (Claude Code)";
    c["model"] = kModel;
    c["accepted_at"] = "2026-01-01T00:00:00Z";
    c["wording_sha256"] = std::string(64, 'a');
    c["withdrawn"] = false;
    if (after > 0) c["after"] = Json(after);
    Json consents = Json::object();
    consents[kSong] = c;
    Json j = Json::object();
    j["schema"] = "mg.studio_cli_route/1";
    j["consents"] = consents;
    return j.dump() + "\n";
}

// The stored Claude Code consents (one entry per key of the file) that no withdrawal covers; -1 when it can't be known.
int standingCliEntries(const fs::path& cliRouteFile, const fs::path& consentStoreFile) {
    const auto view = ConsentWithdrawals::at(consentStoreFile)->read();
    const auto j = Json::parse(readAll(cliRouteFile));
    if (!view.ok() || !j.ok()) return -1;
    int n = 0;
    for (const auto& [key, c] : j.value()["consents"].asObject()) {
        const std::int64_t after = c["after"].isInt() ? c["after"].asInt() : 0;
        if (!c["withdrawn"].asBool(false) &&
            view.value().standing(ConsentSubject::claudeCode("song " + key), after, after) == ConsentStanding::Counts)
            ++n;
    }
    return n;
}

Status giveMock(ConsentStoreFile& store) {
    return store.update([](ConsentSnapshot& s) -> Status {
        std::erase_if(s.grants, [](const ConsentGrant& g) { return g.kind == "song"; });
        ConsentGrant g;
        g.kind = "song";
        g.project = kSong;
        g.anchor = std::string(32, 'b');
        g.scope = "mock";
        g.actor = "cli";
        g.source = "recorded";
        g.recordedAt = "2026-01-01T00:00:00.000Z";
        g.after = kAfterAtStoring;
        s.grants.push_back(g);
        return okStatus();
    });
}
bool mockCounts(const ConsentStoreFile& store) {
    const auto s = store.load();
    return s.ok() && std::any_of(s.value().grants.begin(), s.value().grants.end(), [](const ConsentGrant& g) { return g.kind == "song"; });
}
bool providerCounts(const ConsentStoreFile& store) {
    const auto g = store.findProvider(kProvider, kDest, kModel);
    return g.ok() && g.value().has_value();
}

// Every way at one consent place.
struct Place {
    fs::path dir, store;
    ConsentStoreFile file;
    Verbs verbs;
    explicit Place(const fs::path& folder)
        : dir(folder), store(folder / kConsentStoreFileName), file(store, quick()), verbs(store, folder / "claude-api") {}
    static ConsentStoreOptions quick() {
        ConsentStoreOptions o;
        o.lockWait = std::chrono::milliseconds(200);
        return o;
    }
    void sayYesToAll(const char* when = "2026-01-01T00:00:00.000Z") {
        EXPECT(file.recordProvider(kProvider, kDest, kModel, "studio", at(when)).ok(), "a yes for the provider");
        EXPECT(giveMock(file).ok(), "a yes for mock");
        EXPECT(verbs.route->grantConsent(kSong).ok(), "a yes for the AI verbs");
    }
};

// ---- cases ----

int noWithdrawalIsLost(const std::string& self, const fs::path& work) {
    for (const char* oneStep : {"1", "0"}) {
        const fs::path store = fresh(work, std::string("lost_") + oneStep) / kConsentStoreFileName;
        std::vector<std::string> said;
        {
            const std::vector<std::string> args{"child-withdraw", pathToUtf8(store), "50", oneStep};
            OtherProgram one(self, args), two(self, args);
            for (OtherProgram* p : {&one, &two}) {
                const auto& r = p->wait();
                EXPECT(r.exitCode == 0, "every withdrawal was stored: " + r.out);
                std::istringstream in(r.out);
                for (std::string line; std::getline(in, line);)
                    if (!line.empty()) said.push_back(line.substr(0, line.find_last_not_of("\r\n") + 1));
            }
        }
        const auto entries = entriesOf(store);
        EXPECT(entries.size() == 100, "100 entries, got " + std::to_string(entries.size()));
        std::set<std::string> numbers;
        for (const auto& line : said) {
            const std::string number = line.substr(0, line.find(' '));
            numbers.insert(number);
            const auto e = entries.find(entryName(std::stoi(number)));
            EXPECT(e != entries.end() && sha256Hex(e->second) == line.substr(line.find(' ') + 1), "entry " + number + " is as its program wrote it");
        }
        EXPECT(numbers.size() == 100, "100 different numbers, got " + std::to_string(numbers.size()));
    }
    {  // another program takes the number between the look and the naming
        const fs::path store = fresh(work, "lost_race") / kConsentStoreFileName;
        const auto record = ConsentWithdrawals::at(store);
        ConsentWithdrawals::TestSwitches t;
        const std::string theirs = R"({"schema":"mg.consent.withdrawal/1","covers":"claude_code","actor":"cli","at":"2026-01-01T00:00:00.000Z"})";
        bool once = false;
        t.naming.beforePublish = [&] {
            if (!once) writeAll(record->folder() / entryName(1), theirs);
            once = true;
        };
        record->setTestSwitches(t);
        const auto n = record->withdraw(Withdrawal::all("studio"));
        EXPECT(n.ok() && n.value() == 2 && readAll(record->folder() / entryName(1)) == theirs, "a taken number is left alone and the next one is used");
        record->setTestSwitches({});
    }
    {  // a third program holds the lock of the shared file: the withdrawal does not wait for it
        const fs::path dir = fresh(work, "lost_lock"), store = dir / kConsentStoreFileName;
        EXPECT(ConsentStoreFile(store).recordProvider(kProvider, kDest, kModel, "studio", at("2026-01-01T00:00:00.000Z")).ok(), "a yes");
        OtherProgram holder(self, {"child-writer", pathToUtf8(store), pathToUtf8(dir / "standing"), pathToUtf8(dir / "go"), "600", "-"});
        waitForFile(dir / "standing");
        ConsentStoreFile file(store, Place::quick());
        const auto w = file.withdraw(Withdrawal::all("studio"));
        EXPECT(w.stored.ok() && !w.cleared.ok() && w.cleared.error().code == "ws.consent.store_busy", "stored beside a held lock; only the tidying waits");
        EXPECT(!providerCounts(file), "and it counts at once");
        writeAll(dir / "go", "go");
        EXPECT(holder.wait().out.rfind("ok", 0) == 0, "the holder ends as usual");
    }
    {  // a withdrawal that can't be stored counts in this program, for what it covers, until a new yes
        Place p(fresh(work, "lost_failed"));
        p.sayYesToAll();
        ConsentWithdrawals::TestSwitches t;
        t.naming.failAt = platform::SaveStep::Flush;
        p.file.withdrawals().setTestSwitches(t);
        const auto w = p.file.withdraw(Withdrawal::of(kProvider, kDest, kModel, "studio"));
        EXPECT(!w.stored.ok() && w.stored.error().code == kWithdrawalNotStored && w.cleared.ok(), "the failure is told");
        const auto left = p.file.loadWithoutWithdrawals();
        EXPECT(left.ok() && left.value().grants.size() == 1 && left.value().grants[0].kind != "provider",
               "the consent has left the file all the same, so a restart doesn't bring it back; the other one stays");
        EXPECT(!providerCounts(p.file) && !p.verbs.sends(), "it still holds here for the provider and for what builds on it");
        EXPECT(mockCounts(p.file), "and for nothing else");
        EXPECT(p.file.recordProvider(kProvider, kDest, kModel, "studio", at("2026-01-02T00:00:00.000Z")).ok() && providerCounts(p.file), "a new yes counts");
        EXPECT(!p.verbs.sends(), "a new yes for one way is no yes for another");
        EXPECT(p.verbs.route->grantConsent(kSong).ok() && p.verbs.sends(), "each way has its own new yes");
        // MG-5303: the yes was given, and before it is written the person withdraws; that can't be stored either. The withdrawal is
        // the later word, so writing the yes doesn't end it. Planted fault: 5303-yes-without-its-order.
        bool notStored = false, renewed = false;
        const auto written = p.file.update([&](ConsentSnapshot& s) {
            notStored = !p.file.withdrawals().withdraw(Withdrawal::of(kProvider, kDest, kModel, "studio")).ok();
            for (auto& g : s.grants)
                if (g.kind == "provider") g.after = kAfterAtStoring, renewed = true;
            return okStatus();
        });
        EXPECT(written.ok() && notStored && renewed && entriesOf(p.store).empty(), "the yes is written after a withdrawal that holds in this program only");
        EXPECT(!providerCounts(p.file), "a yes from before that withdrawal does not count");
        EXPECT(p.file.recordProvider(kProvider, kDest, kModel, "studio", at("2026-01-03T00:00:00.000Z")).ok() && providerCounts(p.file), "the next yes counts");
        p.file.withdrawals().setTestSwitches({});
    }
    return g_failures;
}

int withdrawnStaysWithdrawn(const std::string& self, const fs::path& work) {
    const fs::path dir = fresh(work, "stays");
    Place p(dir);
    Batch batch(p.store, dir / "run", 1), second(p.store, dir / "run2", 1);
    const fs::path cli = dir / "claude-cli" / "cli-route.json";
    fs::create_directories(cli.parent_path());
    writeAll(cli, cliRouteText());
    p.sayYesToAll("2099-01-01T00:00:00.000Z");  // a clock that is far ahead decides nothing
    EXPECT(batch.approve().ok() && second.approve().ok(), "both batches are approved");
    EXPECT(providerCounts(p.file) && mockCounts(p.file) && p.verbs.sends(), "every way counts before the withdrawal");
    EXPECT(standingCliEntries(cli, p.store) == 1, "the song's consent for Claude Code counts");

    // A second program has read the old state and stands still; the person withdraws in this one; the second writes.
    const std::string oldStore = readAll(p.store), oldVerbs = readAll(dir / "claude-api" / "projects" / api::projectKey(kSong) / "consent.json");
    {
        OtherProgram sleeper(self, {"child-writer", pathToUtf8(p.store), pathToUtf8(dir / "standing"), pathToUtf8(dir / "go"), "600", "-"});
        waitForFile(dir / "standing");
        EXPECT(p.file.withdraw(Withdrawal::all("studio")).stored.ok(), "the withdrawal is stored while the other program stands still");
        writeAll(dir / "go", "go");
        EXPECT(sleeper.wait().out.rfind("ok", 0) == 0, "the other program writes the old state");
    }
    EXPECT(readAll(p.store) == oldStore, "the old state is in the file again");
    {  // a yes waits for the lock; the person withdraws meanwhile: the yes was first, so it is over
        const fs::path waits = fresh(work, "yes_waits") / kConsentStoreFileName, lock = pathFromUtf8(pathToUtf8(waits) + ".lock");
        ConsentStoreFile other(waits, Place::quick());
        writeAll(lock, "0 a program that died\n");
        std::error_code ec;
        fs::last_write_time(lock, fs::file_time_type::clock::now() - std::chrono::minutes(10), ec);
        ConsentStoreOptions o = Place::quick();
        bool withdrawn = false;
        o.atTakeover = [&](bool looked) {
            if (looked || withdrawn) return;
            withdrawn = other.withdraw(Withdrawal::all("studio")).stored.ok();
        };
        ConsentStoreFile late(waits, o);
        const auto yes = [&] { return late.recordProvider(kProvider, kDest, kModel, "studio", at("2026-01-01T00:00:00.000Z")).ok(); };
        EXPECT(!ec && yes() && withdrawn, "the yes is written after the withdrawal");
        EXPECT(!providerCounts(other) && !providerCounts(late), "a yes from before the withdrawal does not count, however late it is written");
        EXPECT(yes() && providerCounts(other), "a new yes counts");
    }
    const auto nothingSends = [&](const std::string& when) {
        EXPECT(!providerCounts(p.file) && !providerCounts(ConsentStoreFile(p.store)), when + ": the provider");
        EXPECT(!mockCounts(p.file), when + ": the command line's own");
        EXPECT(!p.verbs.sends(), when + ": the AI verbs");
        EXPECT(standingCliEntries(cli, p.store) == 0, when + ": Claude Code");
        EXPECT(!second.sends() && second.code == "consent.stale" && second.message.find("the approval was taken back") != std::string::npos,
               when + ": the song batch, " + second.code + " " + second.message);
    };
    nothingSends("after the old state came back");
    // A version of the program from before this change writes whole files and knows no record.
    writeAll(p.store, oldStore);
    writeAll(dir / "claude-api" / "projects" / api::projectKey(kSong) / "consent.json", oldVerbs);
    writeAll(cli, cliRouteText());
    nothingSends("after an older version wrote");
    ConsentWithdrawals::forgetAllForTest();
    nothingSends("after a restart");

    // A new yes, given with a clock that was set back.
    p.sayYesToAll("2001-01-01T00:00:00.000Z");
    EXPECT(second.approve().ok(), "the batch is approved anew");
    writeAll(cli, cliRouteText(1));
    ConsentWithdrawals::forgetAllForTest();  // what the other program sees
    EXPECT(providerCounts(p.file) && mockCounts(p.file), "the new yes counts for the provider and the command line");
    EXPECT(p.verbs.sends(), "and for the AI verbs");
    EXPECT(standingCliEntries(cli, p.store) == 1, "and for Claude Code");
    EXPECT(second.sends(), "and for the song batch: " + second.code + " " + second.message);

    {  // a batch that is running: the withdrawal comes while song 1 is on its way
        Batch running(p.store, dir / "run3", 3);
        EXPECT(running.approve().ok(), "three songs are approved");
        running.afterSend = [&] { EXPECT(ConsentStoreFile(p.store, Place::quick()).withdraw(Withdrawal::claudeCode("studio")).stored.ok(), "withdrawn"); };
        (void)running.sends();
        EXPECT(running.sent == 1 && running.code == "consent.stale", "song 2 is not sent: " + std::to_string(running.sent) + " " + running.code);
        EXPECT(providerCounts(p.file) && p.verbs.sends(), "Withdraw consent for Claude Code leaves the other ways");
    }
    {  // Revoke consent for the Claude provider and model: the AI verbs build on it, mock and Claude Code do not
        writeAll(cli, cliRouteText(2));
        EXPECT(p.file.withdraw(Withdrawal::of(kProvider, kDest, kModel, "studio")).stored.ok(), "one provider is withdrawn");
        EXPECT(!providerCounts(p.file) && !p.verbs.sends(), "the provider and the AI verbs with its model ask");
        EXPECT(mockCounts(p.file) && standingCliEntries(cli, p.store) == 1, "mock and Claude Code stay");
    }
    return g_failures;
}

int bytesAsBefore(const fs::path& work) {
    const fs::path dir = fresh(work, "bytes");
    Place p(dir);
    Batch batch(p.store, dir / "run", 1);
    p.sayYesToAll();
    EXPECT(batch.approve().ok(), "the batch is approved");
    const std::string expected = std::string(R"({"schema":"mg.consent.store/1","imports":[],"grants":[{"kind":"provider","provider":")") + kProvider + R"(","destination":")" + kDest +
                                 R"(","model":")" + kModel + R"(","text_version":)" + std::to_string(kConsentTextVersion) +
                                 R"(,"actor":"studio","recorded_at":"2026-01-01T00:00:00.000Z","source":"recorded"},{"kind":"song","project":")" + kSong + R"(","anchor":")" +
                                 std::string(32, 'b') + R"(","scope":"mock","actor":"cli","recorded_at":"2026-01-01T00:00:00.000Z","source":"recorded"}]})";
    EXPECT(readAll(p.store) == Json::parse(expected).value().dump(2) + "\n", "the shared file has the bytes of before: " + readAll(p.store));
    const auto names = [](const Json& j) {
        std::set<std::string> s;
        for (const auto& [k, v] : j.asObject()) s.insert(k);
        return s;
    };
    const Json verbs = Json::parse(readAll(dir / "claude-api" / "projects" / api::projectKey(kSong) / "consent.json")).value();
    EXPECT(names(verbs) == (std::set<std::string>{"schema", "model", "cap_micros", "key_label", "wording_sha256", "at"}), "the AI verbs' consent has no new field: " + verbs.dump());
    EXPECT(!batch.consent().contains("after"), "the batch's approval has no new field");
    EXPECT(!fs::exists(dir / kWithdrawalsFolderName), "and no folder is made");

    // Answers about rights and marks of old imports are no consents.
    EXPECT(p.file.update([](ConsentSnapshot& s) -> Status {
        s.imports.push_back({"settings:old", "2026-01-01T00:00:00.000Z"});
        s.rightsAnswers.push_back({kSong, std::string(32, 'b'), "smf-import", true, kConsentRightsStatement, "cli", "2026-01-01T00:00:00.000Z"});
        return okStatus();
    }).ok(), "an import mark and an answer about rights");
    const auto w = p.file.withdraw(Withdrawal::all("cli"));
    EXPECT(w.stored.ok() && w.cleared.ok(), "withdrawn");
    const auto left = p.file.loadWithoutWithdrawals();
    EXPECT(left.ok() && left.value().grants.empty() && left.value().hasImport("settings:old") && left.value().rightsAnswers.size() == 1, "both stay; every consent went");
    EXPECT(p.file.withdraw(Withdrawal::of(kProvider, kDest, kModel, "studio")).stored.ok(), "one provider");
    for (const auto& [name, text] : entriesOf(p.store)) {
        const Json j = Json::parse(text).value();
        const std::set<std::string> fields = names(j);
        EXPECT(fields == (j["covers"].asString() == "provider" ? std::set<std::string>{"schema", "covers", "provider", "destination", "model", "actor", "at"}
                                                               : std::set<std::string>{"schema", "covers", "actor", "at"}), name + ": " + text);
        EXPECT(text.find(kSong) == std::string::npos && text.find(pathToUtf8(work.filename())) == std::string::npos && text.find("studio\"") != 0, name + " names no song and no folder");
    }
    // After a withdrawal the next yes carries its number, and only then.
    p.sayYesToAll();
    EXPECT(batch.approve().ok() && batch.consent()["after"].asInt() == 2, "the batch notes the last withdrawal");
    EXPECT(readAll(p.store).find("\"after\": 2") != std::string::npos, "the provider's consent notes it");
    return g_failures;
}

int inDoubtAsks(const fs::path& work) {
    const std::string good = R"({"schema":"mg.consent.withdrawal/1","covers":"claude_code","actor":"studio","at":"2026-01-01T00:00:00.000Z"})";
    struct Doubt {
        const char* name;
        std::map<int, std::string> entries;
        int note;  // of the old consents
    };
    const std::vector<Doubt> doubts{
        {"empty", {{1, ""}}, 0},
        {"cut_off", {{1, good.substr(0, 40)}}, 0},
        {"unknown_covers", {{1, R"({"schema":"mg.consent.withdrawal/1","covers":"moon","actor":"studio","at":"2026-01-01T00:00:00.000Z"})"}}, 0},
        {"other_schema", {{1, R"({"schema":"mg.consent.withdrawal/9","covers":"claude_code"})"}}, 0},
        {"number_missing", {{1, good}, {3, good}}, 1},
        {"entries_gone", {}, 2},
    };
    for (const Doubt& d : doubts) {
        const fs::path dir = fresh(work, std::string("doubt_") + d.name);
        Place p(dir);
        // The old consents, given when `note` withdrawals were known.
        for (int i = 1; i <= d.note; ++i) EXPECT(p.file.withdrawals().withdraw(Withdrawal::all("cli")).ok(), "an earlier withdrawal");
        p.sayYesToAll();
        Batch batch(p.store, dir / "run", 1);
        EXPECT(batch.approve().ok() && providerCounts(p.file) && p.verbs.route->consentCovers(kSong), std::string(d.name) + ": the consents count first");
        std::error_code ec;
        fs::remove_all(p.file.withdrawals().folder(), ec);
        fs::create_directories(p.file.withdrawals().folder(), ec);
        for (const auto& [n, text] : d.entries) writeAll(p.file.withdrawals().folder() / entryName(n), text);
        writeAll(p.file.withdrawals().folder() / "notes.txt", "another file is ignored");
        EXPECT(!providerCounts(p.file) && !mockCounts(p.file), std::string(d.name) + ": no old consent of the shared file counts");
        EXPECT(!p.verbs.sends(), std::string(d.name) + ": no AI verb is sent");
        EXPECT(!batch.sends() && batch.code == "consent.stale", std::string(d.name) + ": no song of the batch is sent, " + batch.code);
        // "number_missing": entry 3 reads and takes Claude Code back itself.
        EXPECT(batch.message.find(std::string(d.name) == "number_missing" ? "the approval was taken back" : "the approval's own note or an entry of the withdrawals is missing or damaged") != std::string::npos,
               std::string(d.name) + ": the batch says why, " + batch.message);
        // A new yes counts; a gap at the end is closed first with an entry that covers everything.
        p.sayYesToAll();
        EXPECT(batch.approve().ok(), std::string(d.name) + ": approved anew");
        EXPECT(providerCounts(p.file) && mockCounts(p.file) && p.verbs.sends() && batch.sends(), std::string(d.name) + ": a new yes counts, " + batch.code + " " + batch.message);
        if (d.entries.empty()) {
            const auto entries = entriesOf(p.store);
            const auto closed = entries.find(entryName(d.note + 1));
            EXPECT(closed != entries.end() && Json::parse(closed->second).value()["actor"].asString() == "program" &&
                       Json::parse(closed->second).value()["covers"].asString() == "all",
                   std::string(d.name) + ": the gap is closed by an entry of the program");
        }
    }
    {  // entries are gone, and a withdrawal came after the yes: closing the gap doesn't put the consent behind that withdrawal
        // Planted fault: 4365-closed-gap-outruns-withdrawal.
        Place p(fresh(work, "doubt_gap_after_yes"));
        auto& w = p.file.withdrawals();
        EXPECT(w.withdraw(Withdrawal::all("cli")).ok() && w.withdraw(Withdrawal::all("cli")).ok(), "two withdrawals; the yes was given before the second");
        const auto note = w.noteForNewConsent(5, 1);
        EXPECT(note.ok() && note.value() == 1 && entriesOf(p.store).count(entryName(6)) == 1, "the gap is closed, and the consent keeps the note of its yes");
        const auto view = w.read();
        EXPECT(view.ok() && view.value().standing(ConsentSubject::claudeCode("song s"), 1, 5) != ConsentStanding::Counts, "so it does not count");
        const auto next = w.noteForNewConsent(5, 6);
        EXPECT(next.ok() && view.value().standing(ConsentSubject::claudeCode("song s"), next.value(), 6) == ConsentStanding::Counts, "the next yes does");
    }
    {  // the folder can't be listed: nothing counts, a new yes neither, and the reason is told
        const fs::path dir = fresh(work, "doubt_unreadable");
        Place p(dir);
        p.sayYesToAll();
        Batch batch(p.store, dir / "run", 1);
        EXPECT(batch.approve().ok(), "approved");
        ConsentWithdrawals::TestSwitches t;
        t.cannotList = true;
        p.file.withdrawals().setTestSwitches(t);
        const auto g = p.file.findProvider(kProvider, kDest, kModel);
        EXPECT(!g.ok() && g.error().code == kWithdrawalsUnreadable && g.error().message.find("no consent counts") != std::string::npos, "the reader is told why");
        EXPECT(withNothingSent(g.error()).ends_with(". Nothing was sent. Make the folder readable again, then try once more"), "and what to do: " + withNothingSent(g.error()));
        EXPECT(!p.verbs.sends() && !batch.sends() && batch.code == "consent.stale" && batch.message.find("Repair access to the folder consent-withdrawals first") != std::string::npos &&
                   batch.message.find("approve it again") == std::string::npos,
               "nothing is sent, and no new approval is asked for, which would be refused as well: " + batch.message);
        const std::string before = readAll(p.store);
        const auto yes = p.file.recordProvider(kProvider, kDest, kModel, "studio", at("2026-01-02T00:00:00.000Z"));
        EXPECT(!yes.ok() && yes.error().code == kWithdrawalsUnreadable && readAll(p.store) == before, "a new yes is not stored");
        EXPECT(!p.verbs.route->grantConsent(kSong).ok() && !batch.approve().ok(), "for no way");
        p.file.withdrawals().setTestSwitches({});
        EXPECT(providerCounts(p.file) && p.verbs.sends() && batch.sends(), "when it can be read again, the old consents count again");
    }
    return g_failures;
}

int lockHasAnOwner(const std::string& self, const fs::path& work) {
    const fs::path dir = fresh(work, "lock"), store = dir / kConsentStoreFileName, lock = dir / (std::string(kConsentStoreFileName) + ".lock");
    ConsentStoreFile file(store, Place::quick());
    EXPECT(file.recordProvider(kProvider, kDest, kModel, "studio", at("2026-01-01T00:00:00.000Z")).ok(), "the store is there");
    const auto addressCounts = [&](const std::string& host) {
        const auto g = file.findProvider("openai-compatible@" + host, "https://" + host + ":443", "m");
        return g.ok() && g.value().has_value();
    };
    const auto writer = [&](const std::string& name, const char* staleSeconds) {
        return std::vector<std::string>{"child-writer", pathToUtf8(store), pathToUtf8(dir / (name + "-standing")), pathToUtf8(dir / (name + "-go")), staleSeconds, name + ".example"};
    };
    {
        OtherProgram first(self, writer("first", "600"));
        waitForFile(dir / "first-standing");
        const std::string firstLock = readAll(lock);
        OtherProgram second(self, writer("second", "0"));  // finds the lock too old and takes it over
        waitForFile(dir / "second-standing");
        const std::string secondLock = readAll(lock), before = readAll(store);
        EXPECT(!secondLock.empty() && secondLock != firstLock, "the lock is the second one's now");
        writeAll(dir / "first-go", "go");
        EXPECT(first.wait().out.rfind("ws.consent.store_busy", 0) == 0, "the first one is told that the store was busy: " + first.wait().out);
        EXPECT(readAll(store) == before, "it has written nothing");
        EXPECT(readAll(lock) == secondLock, "the second one's lock is still there");
        const auto third = file.recordProvider(kProvider, kDest, "third", "studio", at("2026-01-01T00:00:00.000Z"));
        EXPECT(!third.ok() && third.error().code == "ws.consent.store_busy", "a third one does not get in beside it");
        writeAll(dir / "second-go", "go");
        EXPECT(second.wait().out.rfind("ok", 0) == 0, "the second one writes: " + second.wait().out);
        EXPECT(addressCounts("second.example") && !addressCounts("first.example") && !fs::exists(lock), "its consent is there, the first one's is not");
    }
    {  // the second one is finished before the first one wakes
        OtherProgram third(self, writer("third", "600"));
        waitForFile(dir / "third-standing");
        writeAll(dir / "fourth-go", "go");
        OtherProgram fourth(self, writer("fourth", "0"));
        EXPECT(fourth.wait().out.rfind("ok", 0) == 0, "the fourth one writes: " + fourth.wait().out);
        const std::string bytes = readAll(store);
        writeAll(dir / "third-go", "go");
        EXPECT(third.wait().out.rfind("ws.consent.store_busy", 0) == 0 && readAll(store) == bytes, "a writer without any lock writes nothing");
        EXPECT(addressCounts("fourth.example") && !addressCounts("third.example"), "the newer state stays");
    }
    // MG-4642: two writers wait at one dead lock.
    const auto deadLock = [&] {
        writeAll(lock, "0 a program that died\n");
        std::error_code ec;
        fs::last_write_time(lock, fs::file_time_type::clock::now() - std::chrono::minutes(10), ec);
        EXPECT(!ec, "the lock is ten minutes old");
    };
    const auto record = [&](ConsentStoreFile& f, const char* model) {
        const auto r = f.recordProvider(kProvider, kDest, model, "studio", at("2026-01-01T00:00:00.000Z"));
        return r.ok() ? std::string("ok") : r.error().code;
    };
    const auto modelCounts = [&](const char* model) {
        const auto g = file.findProvider(kProvider, kDest, model);
        return g.ok() && g.value().has_value();
    };
    {  // one has found it too old; before it acts, the other has taken it over and a third writer has a lock of its own
        deadLock();
        std::optional<OtherProgram> newWriter;
        std::string newLock;
        ConsentStoreOptions o = Place::quick();
        o.atTakeover = [&](bool looked) {
            if (looked || newWriter) return;
            EXPECT(record(file, "other-waiter") == "ok", "the other waiter takes the dead lock over");
            newWriter.emplace(self, writer("fifth", "600"));
            waitForFile(dir / "fifth-standing");
            newLock = readAll(lock);
        };
        ConsentStoreFile late(store, o);
        EXPECT(record(late, "late-waiter") == "ws.consent.store_busy", "the late waiter finds a new lock and waits");
        EXPECT(!newLock.empty() && readAll(lock) == newLock, "the new writer's lock is still there");
        writeAll(dir / "fifth-go", "go");
        EXPECT(newWriter && newWriter->wait().out.rfind("ok", 0) == 0, "the new writer writes");
        EXPECT(addressCounts("fifth.example") && modelCounts("other-waiter") && !modelCounts("late-waiter"), "nobody's consent is lost");
    }
    {  // one stands between its look and the removal: the other does not get in there
        deadLock();
        std::string meanwhile;
        ConsentStoreOptions o = Place::quick();
        o.atTakeover = [&](bool looked) {
            if (looked && meanwhile.empty()) std::thread([&] { meanwhile = record(file, "between"); }).join();  // a lock belongs to a thread
        };
        ConsentStoreFile first(store, o);
        EXPECT(record(first, "first-waiter") == "ok" && meanwhile == "ws.consent.store_busy", "only one takes the dead lock away: " + meanwhile);
        EXPECT(modelCounts("first-waiter") && !modelCounts("between") && !fs::exists(lock), "its consent is there and its lock is gone");
    }
    // A program was killed while it held the lock, or an older version left its lock ("<number>\r\n"): a withdrawal holds at
    // once all the same, and a yes gets in as soon as the lock is older than 60 seconds or its time can't be true.
    struct Left {
        const char* name;
        std::function<void()> leave;
    };
    const std::vector<Left> leftLocks{
        {"killed", [&] {
             OtherProgram dead(self, {"child-killed", pathToUtf8(store)});
             EXPECT(dead.wait().exitCode == 9, "the other program is killed while it holds the lock");
         }},
        {"older version", [&] { writeAll(lock, "4242\r\n"); }},
        {"older version, no Windows", [&] { writeAll(lock, "4242\n"); }},
        {"a word with the line end of Windows", [&] { writeAll(lock, "4242 0123456789abcdef0123456789abcdef\r\n"); }},
        {"empty", [&] { writeAll(lock, ""); }},
    };
    for (const Left& l : leftLocks) {
        const std::string name = l.name;
        std::error_code ec;
        fs::remove(lock, ec);
        EXPECT(record(file, "before") == "ok" && modelCounts("before"), name + ": a consent stands");
        l.leave();
        EXPECT(fs::exists(lock), name + ": the lock is left");
        const auto w = file.withdraw(Withdrawal::all("cli"));
        EXPECT(w.stored.ok() && !modelCounts("before"), name + ": a withdrawal holds at once, beside the lock");
        EXPECT(record(file, "early") == "ws.consent.store_busy", name + ": a new lock may belong to a program that is writing");
        for (const auto age : {std::chrono::seconds(61), std::chrono::seconds(-7200)}) {  // the second: the clock was set back since
            const std::string when = name + (age.count() > 0 ? ", old" : ", from the future");
            if (!fs::exists(lock)) l.leave();
            fs::last_write_time(lock, fs::file_time_type::clock::now() - age, ec);
            EXPECT(!ec, when + ": the lock has that time");
            const std::string model = "after " + std::to_string(age.count());
            EXPECT(record(file, model.c_str()) == "ok" && modelCounts(model.c_str()) && !fs::exists(lock), when + ": a yes takes the lock over");
            EXPECT(file.withdraw(Withdrawal::all("cli")).cleared.ok() && !modelCounts(model.c_str()), when + ": and a withdrawal clears the file again");
        }
    }
    return g_failures;
}

// T018: who reads a consent, and how it asks the record. A new reader fails here until it is named with its way to the rule.
int readersUseTheRule(const fs::path& root) {
    const std::map<std::string, std::vector<std::string>> readers{
        {"src/workspace/consent_store.cpp", {"withdrawals_->read()", "ConsentStoreFile::load("}},
        {"src/qt/consent.cpp", {"withdrawals()"}},
        {"src/ai/api_verb_route.cpp", {"stillStands(o_.consentStore"}},
        {"src/ai/factory/factory_run.cpp", {"why = consentTakenBack("}},
        {"src/qt/cli_studio_route.cpp", {"withdrawals().read()"}},
        {"src/cli/studio/studio_provider.cpp", {"ws::findSongConsent(", "store.withdraw(ws::Withdrawal::all("}},
        {"src/cli/studio/studio_critique.cpp", {"store.findProvider("}},
        {"src/cli/studio/studio_critique_s5a.cpp", {"store.findProvider("}},
    };
    // The words by which a stored consent is read. Reading past the rule is allowed for the rights answers and marks only.
    const std::vector<std::string> marks{"\"consents\"]", "\"consent.json\"", "loadWithoutWithdrawals(", "mg.studio_api_consent", "ConsentStoreFile store(", "wording_sha256\"]", "consentStale(*c"};
    // Files with such a word that read no consent for a send.
    // factory_guards reads the cap and the lost records that the approval names; factory_run asks the record before each song.
    const std::set<std::string> noReaders{"src/workspace/consent_withdrawals.cpp", "src/ai/factory/factory_guards.cpp", "src/ai/factory/factory_watch.cpp",
                                          "src/ai/factory/factory_interleave.cpp",
                                          "src/cli/factory_batch_cli.cpp", "src/gui/factory_run_page.cpp", "src/gui/factory_ask_view.cpp",
                                          "src/gui/ai_connection.cpp"};  // the last one only names the file that could not be deleted
    for (const auto& [file, words] : readers) {
        const std::string text = readAll(root / pathFromUtf8(file));
        EXPECT(!text.empty(), file + " is there");
        for (const auto& w : words) EXPECT(text.find(w) != std::string::npos, file + " asks the record: " + w);
    }
    std::error_code ec;
    int looked = 0;
    for (auto it = fs::recursive_directory_iterator(root / "src", ec); !ec && it != fs::recursive_directory_iterator(); it.increment(ec)) {
        if (!it->is_regular_file() || (it->path().extension() != ".cpp" && it->path().extension() != ".h")) continue;
        ++looked;
        const std::string file = pathToUtf8(it->path().lexically_relative(root).generic_string());
        if (readers.count(file) || noReaders.count(file)) continue;
        const std::string text = readAll(it->path());
        for (const auto& m : marks)
            EXPECT(text.find(m) == std::string::npos, file + " reads a consent (" + m + "): use the rule of consent-rule.md and name the file in this test");
    }
    EXPECT(looked > 100, "the sources were read");
    return g_failures;
}

// ---- the command of the built program ----

struct Run {
    int code = -1;
    std::string out, err;
    Json env;
};

class Command {
public:
    using Env = std::vector<std::pair<std::string, std::string>>;
    Command(std::string exe, fs::path dir)
        : Command(std::move(exe), Env{{kConsentStoreEnv, pathToUtf8(dir / kConsentStoreFileName)}, {"MIDIGENESIS_STUDIO_SETTINGS", pathToUtf8(dir / "studio-settings.ini")}}) {}
    Command(std::string exe, Env env) : exe_(std::move(exe)), env_(std::move(env)) {}
    Run run(std::vector<std::string> args) const {
        platform::BoundedOptions o;
        o.timeoutSeconds = 120;
        o.stdinText = "";  // nobody can answer a question
        o.env = env_;
        const auto r = platform::runBounded(exe_, args, o);
        Run x;
        x.code = r.exitCode.value_or(-1);
        x.out = r.out;
        x.err = r.err + r.message;
        if (auto j = Json::parse(r.out); j.ok()) x.env = j.value();
        return x;
    }

private:
    std::string exe_;
    Env env_;
};
std::string describe(const Run& r) { return "exit " + std::to_string(r.code) + " " + r.out.substr(0, 600) + r.err.substr(0, 300); }
void namesNothingPrivate(const Run& r, const fs::path& dir) {
    for (const std::string& secret : {std::string(kSong), pathToUtf8(dir), pathToUtf8(dir.filename()), std::string("api.anthropic.com")})
        EXPECT((r.out + r.err).find(secret) == std::string::npos, "the answer does not name " + secret + ": " + describe(r));
}
std::map<std::string, std::optional<std::int64_t>> kindsOf(const Run& r) {
    std::map<std::string, std::optional<std::int64_t>> m;
    const Json kinds = r.env["result"]["kinds"];
    for (const auto& k : kinds.asArray()) m[k["kind"].asString()] = k.contains("count") ? std::optional<std::int64_t>(k["count"].asInt()) : std::nullopt;
    return m;
}

int commandWithdrawsAll(const std::string& exe, const fs::path& work) {
    const fs::path dir = fresh(work, "command_all");
    const Command program(exe, dir);
    const std::vector<std::string> withdraw{"studio", "consent", "withdraw", "--json"};
    {
        const Run none = program.run({"studio", "consent", "withdraw"});
        EXPECT(none.code == 0 && none.out.find("There was no consent to withdraw. Approvals of song batches, if there are any, no longer count.") != std::string::npos,
               "no consent: " + describe(none));
        EXPECT(entriesOf(dir / kConsentStoreFileName).size() == 1, "the entry is written all the same");
    }
    Place p(dir);
    Batch batch(p.store, dir / "run", 1);
    p.sayYesToAll();
    EXPECT(p.file.recordProvider("openai-compatible@one.example", "https://one.example:443", "m", "studio", at("2026-01-01T00:00:00.000Z")).ok(), "a second provider");
    EXPECT(batch.approve().ok(), "the batch is approved");
    fs::create_directories(dir / "claude-cli");
    writeAll(dir / "claude-cli" / "cli-route.json", cliRouteText(1));
    const std::string before = readAll(p.store);

    const Run dry = program.run({"studio", "consent", "withdraw", "--dry-run", "--json"});
    EXPECT(dry.code == 0 && !dry.env["result"]["withdrawn"].asBool(true) && kindsOf(dry).at("provider") == 2, "--dry-run shows what would go: " + describe(dry));
    EXPECT(readAll(p.store) == before && entriesOf(p.store).size() == 1 && providerCounts(p.file) && p.verbs.sends(), "--dry-run writes nothing");

    const Run done = program.run(withdraw);
    EXPECT(done.code == 0 && done.env["result"]["withdrawn"].asBool(false) && done.env["result"]["not_stored"].asArray().empty(), "withdrawn: " + describe(done));
    const std::map<std::string, std::optional<std::int64_t>> want{{"provider", 2}, {"mock_replay", 1}, {"ai_verbs", 1}, {"claude_code", 1}, {"song_batch", std::nullopt}};
    EXPECT(kindsOf(done) == want, "each kind with its number: " + describe(done));
    EXPECT(done.env["result"]["text"].asString() ==
               "All consents were withdrawn: 2 for AI providers, 1 for mock and replay, 1 song for the AI verbs, 1 song for Claude Code, and every approved song batch. "
               "The next request asks again. A request that is already on its way in another program is not stopped.",
           "in these words: " + describe(done));
    namesNothingPrivate(done, dir);
    const auto entries = entriesOf(p.store);
    const std::string last = entries.empty() ? std::string("{}") : entries.rbegin()->second;
    EXPECT(entries.size() == 2 && Json::parse(last).value()["covers"].asString() == "all" && Json::parse(last).value()["actor"].asString() == "cli", "one entry for everything");
    // This process is the window that was open all the time.
    EXPECT(!providerCounts(p.file) && !mockCounts(p.file), "the open window asks for the provider");
    EXPECT(!p.verbs.sends() && !batch.sends() && batch.code == "consent.stale", "and for the AI verbs and the batch");
    EXPECT(countClaudeCodeConsents(dir / "claude-cli" / "cli-route.json", p.store) == 0, "and for Claude Code");
    // `studio consent show` shows a withdrawn consent as not recorded (FR-012).
    const std::string song = pathToUtf8(dir / "song");
    EXPECT(program.run({"create", song, "--title", "Made up", "--json"}).code == 0, "a song folder");
    EXPECT(program.run({"studio", "consent", "record", "--project", song, "--scope", "mock", "--i-agree", "--json"}).code == 0, "a new yes on the command line");
    const auto shown = [&] {
        const Run r = program.run({"studio", "consent", "show", "--project", song, "--json"});
        EXPECT(r.code == 0, "consent show: " + describe(r));
        const Json consents = r.env["result"]["consents"];
        return std::any_of(consents.asArray().begin(), consents.asArray().end(), [](const Json& c) { return c["scope"].asString() == "mock" && c["recorded"].asBool(false); });
    };
    EXPECT(shown(), "it is shown as recorded");
    EXPECT(program.run(withdraw).code == 0 && !shown(), "and after the withdrawal as not recorded");
    return g_failures;
}

int commandNamesWhatWasNotStored(const std::string& exe, const fs::path& work) {
    {  // the withdrawals can't be stored: a file stands where their folder belongs
        const fs::path dir = fresh(work, "command_failed");
        Place p(dir);
        p.sayYesToAll();
        writeAll(dir / kWithdrawalsFolderName, "in the way");
        const Run r = Command(exe, dir).run({"studio", "consent", "withdraw", "--json"});
        const std::string said = r.env["error"]["message"].asString();
        EXPECT(r.code == 8 && r.env["error"]["code"].asString() == "studio.consent.withdrawal_not_stored", "exit 8: " + describe(r));
        EXPECT(said.rfind("The withdrawal was not stored: ", 0) == 0 &&
                   said.find("The consents for AI providers and for mock and replay were removed; those for the AI verbs, for Claude Code and for song "
                             "batches still count. When the cause is gone, run the command again.") != std::string::npos,
               "in these words: " + said);
        namesNothingPrivate(r, dir);
        EXPECT(!providerCounts(p.file) && !mockCounts(p.file) && p.verbs.sends(), "and that is so");
        const Run plain = Command(exe, dir).run({"studio", "consent", "withdraw"});
        EXPECT(plain.code == 8 && (plain.out + plain.err).find("All consents were withdrawn") == std::string::npos, "it never says that they were withdrawn: " + describe(plain));
        writeAll(dir / (std::string(kConsentStoreFileName) + ".lock"), "another program\n");  // now neither works
        const Run neither = Command(exe, dir).run({"studio", "consent", "withdraw", "--json"});
        EXPECT(neither.code == 8 && neither.env["error"]["message"].asString().find("Your consents still count.") != std::string::npos, "both failures: " + describe(neither));
        std::error_code ec;
        fs::remove(dir / (std::string(kConsentStoreFileName) + ".lock"), ec);
        fs::remove(dir / kWithdrawalsFolderName, ec);
        EXPECT(Command(exe, dir).run({"studio", "consent", "withdraw", "--json"}).code == 0 && !p.verbs.sends(), "when the cause is gone, the command works");
    }
    {  // the entry is stored, the old consents can't be tidied away: another program holds the shared file
        const fs::path dir = fresh(work, "command_leftover");
        Place p(dir);
        p.sayYesToAll();
        writeAll(dir / (std::string(kConsentStoreFileName) + ".lock"), "another program\n");
        const Run r = Command(exe, dir).run({"studio", "consent", "withdraw", "--json"});
        EXPECT(r.code == 0 && r.env["result"]["withdrawn"].asBool(false), "exit 0: " + describe(r));
        std::set<std::string> named;
        const Json notStored = r.env["result"]["not_stored"];
        for (const auto& e : notStored.asArray()) named.insert(e["what"].asString());
        EXPECT(named == (std::set<std::string>{"provider", "mock_replay"}), "both kinds of old entries are named: " + describe(r));
        const std::string text = r.env["result"]["text"].asString();
        EXPECT(text.find("Old entries for AI providers could not be removed: consent-store.json: ") != std::string::npos &&
                   text.find("This version no longer uses them; an older version of MidiGenesis might.") != std::string::npos, "in these words: " + text);
        namesNothingPrivate(r, dir);
        EXPECT(!providerCounts(p.file) && !mockCounts(p.file) && !p.verbs.sends(), "and nothing sends");
    }
    return g_failures;
}

// The window withdraws; the command line, another program, shows the consent as not recorded and sends nothing (FR-012).
int commandLineObeys(const std::string& exe, const std::string& mockFile, const fs::path& work) {
    const fs::path dir = fresh(work, "command_line");
    const Command program(exe, dir);
    ConsentStoreFile window(dir / kConsentStoreFileName);
    const std::string song = pathToUtf8(dir / "song");
    EXPECT(program.run({"create", song, "--title", "Made up", "--json"}).code == 0, "a song folder");
    const auto yes = [&] {
        const Run r = program.run({"studio", "consent", "record", "--project", song, "--scope", "mock", "--i-agree", "--json"});
        EXPECT(r.code == 0, "a yes on the command line: " + describe(r));
    };
    const auto shown = [&] {
        const Run r = program.run({"studio", "consent", "show", "--project", song, "--json"});
        EXPECT(r.code == 0, "consent show: " + describe(r));
        const Json consents = r.env["result"]["consents"];
        return std::any_of(consents.asArray().begin(), consents.asArray().end(), [](const Json& c) { return c["scope"].asString() == "mock" && c["recorded"].asBool(false); });
    };
    const auto send = [&] { return program.run({"studio", "provider", "send", "--project", song, "--provider", "mock:" + mockFile, "--prompt", "hello", "--json"}); };
    yes();
    const Run budget = program.run({"studio", "budget", "set", "--project", song, "--session", "studio", "--max-requests", "100", "--json"});
    EXPECT(budget.code == 0, "a budget for the sends: " + describe(budget));
    EXPECT(shown() && send().code == 0, "the consent is shown and the mock answers");
    EXPECT(window.withdraw(Withdrawal::all("studio")).stored.ok(), "everything is taken back in the window");
    EXPECT(!shown(), "it is shown as not recorded");
    const Run refused = send();
    EXPECT(refused.code == 8 && refused.env["error"]["code"].asString() == "studio.consent.required", "and the send is refused: " + describe(refused));
    yes();
    EXPECT(shown() && send().code == 0, "a new yes works at once");
    return g_failures;
}

// A store that grew for weeks: one command takes all of it back, at once and in one short sentence.
int manyOldEntries(const std::string& exe, const fs::path& work) {
    const auto old = testsupport::oldConsents();
    EXPECT(old.songs == 170 && old.unreadable == 102, "the planted store");
    const auto rawGrants = [](const fs::path& store) {
        const auto j = Json::parse(readAll(store));
        return j.ok() ? static_cast<int>(j.value()["grants"].size()) : -1;
    };
    const auto standing = [](const ConsentStoreFile& s) {
        const auto all = s.load();
        return all.ok() ? static_cast<int>(all.value().grants.size()) : -1;
    };
    const auto shortAnswer = [](const Run& r) {
        const std::string text = r.env["result"]["text"].asString();
        EXPECT(!text.empty() && text.size() < 900 && text.find('\n') == std::string::npos && r.out.size() < 4000, "the answer is short: " + describe(r));
    };
    {
        const fs::path dir = fresh(work, "many_command"), file = dir / kConsentStoreFileName;
        writeAll(file, old.text);
        const ConsentStoreFile open(file);  // another program that was open all the time
        EXPECT(standing(open) == old.songs + 1 && rawGrants(file) == 273, "they count before");
        const Run r = Command(exe, dir).run({"studio", "consent", "withdraw", "--json"});
        const std::map<std::string, std::optional<std::int64_t>> want{{"provider", 1}, {"mock_replay", old.songs}, {"song_batch", std::nullopt}};
        EXPECT(r.code == 0 && r.env["result"]["withdrawn"].asBool(false) && r.env["result"]["not_stored"].asArray().empty() && kindsOf(r) == want,
               "all are withdrawn: " + describe(r));
        shortAnswer(r);
        EXPECT(standing(open) == 0 && rawGrants(file) == 0, "none is left, not even those that this version can't read");
        EXPECT(entriesOf(file).size() == 1, "one entry for all of them");
        writeAll(file, old.text);  // an older copy of the file comes back
        EXPECT(standing(open) == 0 && standing(ConsentStoreFile(file)) == 0, "the old entries stay withdrawn");
    }
    {   // The time, without the start of a program.
        const fs::path file = fresh(work, "many_time") / kConsentStoreFileName;
        writeAll(file, old.text);
        ConsentStoreFile store(file);
        const auto from = std::chrono::steady_clock::now();
        const auto done = store.withdraw(Withdrawal::all("studio"));
        const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - from).count();
        std::printf("273 old entries withdrawn in %lld ms\n", static_cast<long long>(ms));
        EXPECT(done.stored.ok() && done.cleared.ok() && ms < 2000, "it takes no noticeable time");
    }
    {   // The file can't be read at all: the withdrawal holds, and the answer names what stayed.
        const fs::path dir = fresh(work, "many_damaged"), file = dir / kConsentStoreFileName;
        const std::string half = old.text.substr(0, old.text.size() / 2);
        writeAll(file, half);
        const Run r = Command(exe, dir).run({"studio", "consent", "withdraw", "--json"});
        EXPECT(r.code == 0 && r.env["result"]["withdrawn"].asBool(false) && r.env["result"]["not_stored"].size() == 2, "withdrawn: " + describe(r));
        shortAnswer(r);
        EXPECT(readAll(file) == half, "the damaged file is left as it is");
        writeAll(file, old.text);  // it is repaired by hand
        EXPECT(standing(ConsentStoreFile(file)) == 0, "and nothing in it counts");
    }
    return g_failures;
}

// Another program has consent-store.json open and lets nobody read it. The command's withdrawal is in force at once; only the
// old entries wait: they go when the file is free in time, else they stay and are named.
int heldFileDelaysNothing(const std::string& exe, const fs::path& work) {
    using namespace std::chrono_literals;
    for (const bool freedInTime : {true, false}) {
        const std::string which = freedInTime ? "freed in time" : "held to the end";
        const fs::path dir = fresh(work, freedInTime ? "held_short" : "held_long"), file = dir / kConsentStoreFileName, entry = dir / kWithdrawalsFolderName / entryName(1);
        Place p(dir);
        p.sayYesToAll();
        test::HeldFile held(file, test::Shares::Nothing, freedInTime ? 4000ms : 120000ms);
        EXPECT(held.held(), which + ": the file is held");
        const auto from = std::chrono::steady_clock::now();
        const auto since = [&from] { return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - from).count(); };
        std::optional<Run> r;
        std::thread command([&] { r = Command(exe, dir).run({"studio", "consent", "withdraw", "--json"}); });
        std::error_code ec;
        while (!fs::exists(entry, ec) && since() < 60000) std::this_thread::sleep_for(5ms);
        const auto stored = since();
        const bool sent = p.verbs.sends();  // this process is the other program
        command.join();
        held.release();
        std::printf("%s: in force after %lld ms, answered after %lld ms\n", which.c_str(), static_cast<long long>(stored), static_cast<long long>(since()));
        EXPECT(stored < 3000 && !sent, which + ": nothing is sent any more, long before the file is free");
        EXPECT(r->code == 0 && r->env["result"]["withdrawn"].asBool(false), which + ": exit 0: " + describe(*r));
        const std::string text = r->env["result"]["text"].asString();
        EXPECT(text.rfind("All consents were withdrawn: ", 0) == 0, which + ": in these words: " + text);
        const bool stays = test::kHoldsBlock && !freedInTime;
        EXPECT((text.find("could not be removed: consent-store.json: ") != std::string::npos) == stays && r->env["result"]["not_stored"].size() == (stays ? 2u : 0u),
               which + ": what stayed is named: " + describe(*r));
        EXPECT((Json::parse(readAll(file)).value()["grants"].size() == 0) == !stays, which + ": and that is so");
        EXPECT(!providerCounts(p.file) && !mockCounts(p.file) && !p.verbs.sends(), which + ": nothing counts");
        namesNothingPrivate(*r, dir);
    }
    return g_failures;
}

// A consent place given by MIDIGENESIS_CONSENT_STORE is the only one: the command never writes to, and never counts in, the
// place of the user who runs it. That user is planted here: every folder of their own that a program could ask for.
int givenPlaceIsNeverLeft(const std::string& exe, const fs::path& work) {
    const fs::path dir = fresh(work, "given_place"), home = dir / "home", given = dir / "given" / "deeper" / kConsentStoreFileName;
    const fs::path settings = dir / "studio" / "studio-settings.ini";
    const auto program = [&](const std::string& place) {
        Command::Env env{{kConsentStoreEnv, place}, {"MIDIGENESIS_STUDIO_SETTINGS", pathToUtf8(settings)}};
        for (const char* name : {"APPDATA", "LOCALAPPDATA", "USERPROFILE", "HOME", "XDG_DATA_HOME", "XDG_CONFIG_HOME"}) env.emplace_back(name, pathToUtf8(home));
        return Command(exe, env);
    };
    const fs::path own = home / "MidiGenesis" / kConsentStoreFileName;
    std::error_code ec;
    fs::create_directories(home, ec);
    const auto homeHasConsents = [&] {
        for (const auto& e : fs::recursive_directory_iterator(home))
            if (pathToUtf8(e.path().filename()).find("consent") != std::string::npos) return true;
        return false;
    };
    const std::string song = pathToUtf8(dir / "song");
    const std::vector<std::string> yes{"studio", "consent", "record", "--project", song, "--scope", "mock", "--i-agree", "--json"};
    const std::vector<std::string> count{"studio", "consent", "withdraw", "--dry-run", "--json"};
    EXPECT(program(pathToUtf8(given)).run({"create", song, "--title", "Made up", "--json"}).code == 0, "a song folder");
    fs::create_directories(settings.parent_path() / "claude-cli", ec);
    writeAll(settings.parent_path() / "claude-cli" / "cli-route.json", cliRouteText());

    // Without a given place the consent goes to the planted user, and their songs are counted: the plant is seen.
    const Run plain = program("").run(yes);
    EXPECT(plain.code == 0 && fs::exists(own), "no place given: " + describe(plain));
    const auto plainKinds = kindsOf(program("").run(count));
    EXPECT(plainKinds.count("claude_code") == 1 && plainKinds.count("mock_replay") == 1, "their consents are counted");
    fs::remove_all(home / "MidiGenesis", ec);
    EXPECT(!homeHasConsents(), "the planted user has no consents again");

    // Its folder isn't there yet, and is gone a second time: it is made there.
    for (int i = 0; i < 2; ++i) {
        const Run r = program(pathToUtf8(given)).run(yes);
        EXPECT(r.code == 0 && fs::exists(given) && !homeHasConsents(), "the folder is missing: " + describe(r));
        const auto kinds = kindsOf(program(pathToUtf8(given)).run(count));
        EXPECT(kinds.count("mock_replay") == 1 && kinds.count("claude_code") == 0, "only the given place is counted");
        fs::remove_all(dir / "given", ec);
    }
    // It can't be written: a file stands where its folder belongs, then a folder where the file belongs.
    for (const bool folderInTheWay : {false, true}) {
        if (folderInTheWay) fs::create_directories(given / "in the way", ec);
        else writeAll(dir / "given", "in the way");
        const Run r = program(pathToUtf8(given)).run(yes);
        const std::string code = r.env["error"]["code"].asString();
        EXPECT(r.code == 8 && code.rfind("studio.consent.", 0) == 0, "it is refused: " + describe(r));
        EXPECT(!homeHasConsents(), "and nothing goes to the user's own place");
        fs::remove_all(dir / "given", ec);
    }
    return g_failures;
}

}  // namespace

MG_TEST_MAIN_ARGS(mg4365_withdrawal_check, int argc, char** argv) {
    const std::vector<std::string> a(argv + 1, argv + argc);
    if (a.size() == 4 && a[0] == "child-withdraw") return childWithdraw(a);
    if (a.size() == 6 && a[0] == "child-writer") return childWriter(a);
    if (a.size() == 2 && a[0] == "child-killed") return childKilled(a);
    if (a.size() < 2) return 2;
    const std::string self = argv[0], which = a[0];
    const fs::path work = pathFromUtf8(a[1]) / which;
    std::error_code ec;
    fs::create_directories(work, ec);
    int failed = -1;
    if (which == "no_withdrawal_is_lost") failed = noWithdrawalIsLost(self, work);
    if (which == "withdrawn_stays_withdrawn") failed = withdrawnStaysWithdrawn(self, work);
    if (which == "bytes_as_before") failed = bytesAsBefore(work);
    if (which == "in_doubt_asks") failed = inDoubtAsks(work);
    if (which == "lock_has_an_owner") failed = lockHasAnOwner(self, work);
    if (which == "readers_use_the_rule" && a.size() == 3) failed = readersUseTheRule(pathFromUtf8(a[2]));
    if (which == "command_withdraws_all" && a.size() == 3) failed = commandWithdrawsAll(a[2], work);
    if (which == "command_names_what_was_not_stored" && a.size() == 3) failed = commandNamesWhatWasNotStored(a[2], work);
    if (which == "given_place_is_never_left" && a.size() == 3) failed = givenPlaceIsNeverLeft(a[2], work);
    if (which == "many_old_entries" && a.size() == 3) failed = manyOldEntries(a[2], work);
    if (which == "held_file_delays_nothing" && a.size() == 3) failed = heldFileDelaysNothing(a[2], work);
    if (which == "command_line_obeys" && a.size() == 4) failed = commandLineObeys(a[2], a[3], work);
    if (failed < 0) return 2;
    if (failed == 0) std::printf("%s: OK %s\n", kName, which.c_str());
    return failed == 0 ? 0 : 1;
}
