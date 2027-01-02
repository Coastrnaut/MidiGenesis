// MG-896: one consent store for the studio CLI and the studio window (see consent_store.h).
#include "midigenesis/workspace/consent_store.h"

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <initializer_list>
#include <random>
#include <sstream>
#include <thread>
#include <tuple>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/file_identity.h"  // MG-4218
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/service.h"

#ifdef _WIN32
#include <process.h>
#else
#include <unistd.h>
#endif

namespace fs = std::filesystem;

namespace mg::ws {

namespace {

Error err(std::string code, std::string message) { return Error{std::move(code), std::move(message)}; }

bool validScope(std::string_view s) { return s == "mock" || s == "replay"; }
bool validActor(std::string_view s) { return s == "cli" || s == "studio"; }
bool validSource(std::string_view s) { return s == "recorded" || s == "imported"; }

Json grantToJson(const ConsentGrant& g) {
    Json j = Json::object();
    j["kind"] = g.kind;
    if (g.kind == "song") {
        j["project"] = g.project;
        j["anchor"] = g.anchor;
        j["scope"] = g.scope;
        if (!g.place.empty()) j["place"] = g.place;  // MG-4218: only when set
        if (!g.file.empty()) j["file"] = g.file;
    } else {
        j["provider"] = g.provider;
        j["destination"] = g.destination;
        j["model"] = g.model;
        if (g.textVersion > kFirstConsentTextVersion) j["text_version"] = Json(static_cast<std::int64_t>(g.textVersion));
        if (!g.rights.empty()) j["rights"] = g.rights;  // MG-2530: only when set (a plain grant is written as before)
    }
    j["actor"] = g.actor;
    j["recorded_at"] = g.recordedAt;
    j["source"] = g.source;
    if (g.after > 0) j["after"] = Json(g.after);  // MG-4365: without a withdrawal the bytes stay as before
    return j;
}

// A grant with a missing or invalid field is ignored (never consent).
std::optional<ConsentGrant> grantFromJson(const Json& j) {
    if (!j.isObject()) return std::nullopt;
    ConsentGrant g;
    g.kind = j["kind"].asString();
    g.actor = j["actor"].asString();
    g.recordedAt = j["recorded_at"].asString();
    g.source = j["source"].asString();
    if (!validActor(g.actor) || !validSource(g.source) || !parseUtc(g.recordedAt).ok()) return std::nullopt;
    if (!j["after"].isNull()) {  // MG-4365
        if (!j["after"].isInt() || j["after"].asInt() < 0) return std::nullopt;
        g.after = j["after"].asInt();
    }
    if (g.kind == "song") {
        g.project = j["project"].asString();
        g.anchor = j["anchor"].asString();
        g.scope = j["scope"].asString();
        if (g.project.empty() || g.anchor.size() != 32 || !validScope(g.scope)) return std::nullopt;
        g.place = j["place"].isString() ? j["place"].asString() : std::string();
        g.file = j["file"].isString() ? j["file"].asString() : std::string();
        if ((!g.place.empty() || !g.file.empty()) && (g.place.size() != 64 || g.file.size() != 64)) return std::nullopt;  // MG-4218
        return g;
    }
    if (g.kind == "provider") {
        g.provider = j["provider"].asString();
        g.destination = j["destination"].asString();
        g.model = j["model"].asString();
        if (j["text_version"].isInt()) g.textVersion = static_cast<int>(j["text_version"].asInt());
        if (j["rights"].isString()) g.rights = j["rights"].asString();
        if (g.provider.empty() || g.destination.empty()) return std::nullopt;
        return g;
    }
    return std::nullopt;
}

Json rightsToJson(const RightsAnswer& r) {
    return Json(JsonObject{{"project", Json(r.project)}, {"anchor", Json(r.anchor)}, {"origin", Json(r.origin)}, {"answer", Json(r.yes ? "yes" : "no")},
                           {"statement", Json(r.statement)}, {"actor", Json(r.actor)}, {"recorded_at", Json(r.recordedAt)}});
}

// An answer with a missing or invalid field is ignored: the question then reads as not answered.
std::optional<RightsAnswer> rightsFromJson(const Json& j) {
    if (!j.isObject()) return std::nullopt;
    RightsAnswer r;
    r.project = j["project"].asString();
    r.anchor = j["anchor"].asString();
    r.origin = j["origin"].asString();
    const std::string answer = j["answer"].asString();
    r.yes = answer == "yes";
    r.statement = j["statement"].asString();
    r.actor = j["actor"].asString();
    r.recordedAt = j["recorded_at"].asString();
    if (r.project.empty() || r.anchor.size() != 32 || r.origin.empty() || (answer != "yes" && answer != "no") || r.statement.empty() ||
        !validActor(r.actor) || !parseUtc(r.recordedAt).ok())
        return std::nullopt;
    return r;
}

Json importToJson(const ConsentImportMarker& m) {
    Json e = Json::object();
    e["item"] = m.item;
    e["imported_at"] = m.importedAt;
    return e;
}

// MG-4794: the members of `read` that `written`, this build's own text of the same entry, doesn't have. Null: none.
Json unknownMembers(const Json& read, const Json& written) {
    Json rest;
    for (const auto& [key, value] : read.asObject()) {
        if (written.contains(key)) continue;
        if (rest.isNull()) rest = Json::object();
        rest[key] = value;
    }
    return rest;
}

Json withUnknown(Json written, const Json& unknown) {
    if (unknown.isObject())
        for (const auto& [key, value] : unknown.asObject())
            if (!written.contains(key)) written[key] = value;
    return written;
}

// MG-4794: an entry this build can't read, by what it names: the same provider, address and model, or the same song and source.
bool names(const Json& entry, std::initializer_list<std::pair<const char*, std::string_view>> fields) {
    if (!entry.isObject()) return false;
    return std::all_of(fields.begin(), fields.end(), [&](const auto& f) { return entry[f.first].asString() == f.second; });
}

auto grantKey(const ConsentGrant& g) {
    return std::tie(g.kind, g.provider, g.destination, g.model, g.project, g.anchor, g.scope, g.place);
}

// MG-4794: the file's list of answers has another form than a list, so this build can neither read it nor add to it.
bool answersOfAnotherForm(const ConsentSnapshot& s) { return s.unknown.isObject() && s.unknown.contains("rights_answers"); }
Error answersNotWritten() { return err("ws.consent.store_io", "the consent store cannot be written"); }

std::string serialize(ConsentSnapshot s) {
    std::sort(s.grants.begin(), s.grants.end(), [](const ConsentGrant& a, const ConsentGrant& b) { return grantKey(a) < grantKey(b); });
    std::sort(s.imports.begin(), s.imports.end(), [](const ConsentImportMarker& a, const ConsentImportMarker& b) { return a.item < b.item; });
    Json j = Json::object();
    j["schema"] = kConsentStoreSchema;
    Json grants = Json::array();
    for (const auto& g : s.grants) grants.push(withUnknown(grantToJson(g), g.unknown));
    for (const auto& g : s.unreadGrants) grants.push(g);
    j["grants"] = grants;
    Json imports = Json::array();
    for (const auto& m : s.imports) imports.push(withUnknown(importToJson(m), m.unknown));
    for (const auto& m : s.unreadImports) imports.push(m);
    j["imports"] = imports;
    if (!s.rightsAnswers.empty() || !s.unreadAnswers.empty()) {  // MG-1290: a store without an answer keeps its bytes
        std::sort(s.rightsAnswers.begin(), s.rightsAnswers.end(), [](const RightsAnswer& a, const RightsAnswer& b) {
            return std::tie(a.project, a.anchor, a.origin) < std::tie(b.project, b.anchor, b.origin);
        });
        Json answers = Json::array();
        for (const auto& r : s.rightsAnswers) answers.push(withUnknown(rightsToJson(r), r.unknown));
        for (const auto& r : s.unreadAnswers) answers.push(r);
        j["rights_answers"] = answers;
    }
    j = withUnknown(std::move(j), s.unknown);
    return j.dump(2) + "\n";
}

// MG-4365: binary, because the owner compares the bytes it wrote with the bytes it reads.
std::FILE* openExclusive(const fs::path& p) {
#ifdef _WIN32
    std::FILE* f = nullptr;
    if (_wfopen_s(&f, p.c_str(), L"wbx") != 0) return nullptr;
    return f;
#else
    return std::fopen(p.c_str(), "wbx");
#endif
}

unsigned long processId() {
#ifdef _WIN32
    return static_cast<unsigned long>(_getpid());
#else
    return static_cast<unsigned long>(getpid());
#endif
}

std::string randomHex(std::size_t bytes) {
    std::random_device rd;
    static const char* digits = "0123456789abcdef";
    std::string s;
    for (std::size_t i = 0; i < bytes; ++i) {
        const auto b = static_cast<unsigned>(rd()) & 0xFFu;
        s.push_back(digits[b >> 4]);
        s.push_back(digits[b & 0xF]);
    }
    return s;
}

std::string lockText(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

// The lock file: exclusive create; removed on scope exit. MG-4365: it carries a random word of its owner. An owner that
// stood still for longer than staleLock may have lost it: it asks owned() directly before its file goes in place, and it
// removes only a lock with its own word. MG-4642: a look at the lock and its removal are one step for all programs (removal_),
// so of two writers that wait at one dead lock the second can't remove the lock that the first has just taken.
class StoreLock {
public:
    StoreLock(fs::path p, const ConsentStoreOptions& o) : path_(std::move(p)), text_(std::to_string(processId()) + " " + randomHex(16) + "\n"), wait_(o.lockWait) {
        const auto deadline = std::chrono::steady_clock::now() + o.lockWait;
        for (;;) {
            if (std::FILE* f = openExclusive(path_)) {
                const bool written = std::fwrite(text_.data(), 1, text_.size(), f) == text_.size();
                held_ = (std::fclose(f) == 0) && written;
                if (!held_) {  // a lock without its owner's word helps nobody
                    std::error_code ignored;
                    fs::remove(path_, ignored);
                }
                return;
            }
            if (tooOld(o.staleLock) && takeAway(o)) continue;  // a writer that died or sleeps
            if (std::chrono::steady_clock::now() >= deadline) return;
            std::this_thread::sleep_for(o.lockStep);
        }
    }
    ~StoreLock() {
        if (!held_) return;
        platform::NamedProcessLock removal(removalName());
        const auto deadline = std::chrono::steady_clock::now() + wait_;
        while (!removal.acquire(false)) {
            if (removal.createFailed()) break;                                // nobody can hold it, so nobody takes a lock away
            if (std::chrono::steady_clock::now() >= deadline) return;         // the lock stays and becomes too old
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        std::error_code ec;
        if (owned()) fs::remove(path_, ec);
    }
    StoreLock(const StoreLock&) = delete;
    StoreLock& operator=(const StoreLock&) = delete;
    bool held() const { return held_; }
    bool owned() const { return held_ && lockText(path_) == text_; }

private:
    std::string removalName() const {
        std::error_code ec;
        const fs::path full = fs::weakly_canonical(path_, ec);
        return "consent-lock-" + sha256Hex(pathToGenericUtf8(ec ? path_ : full)).substr(0, 32);
    }
    bool tooOld(std::chrono::seconds age) const {
        std::error_code ec;
        const auto when = fs::last_write_time(path_, ec);
        const auto old = fs::file_time_type::clock::now() - when;
        return !ec && (old > age || old < -age);  // or its time can't be true: the clock was set back since
    }
    // Removes a lock that is too old. False: another program is at it, or the lock is no longer the old one.
    bool takeAway(const ConsentStoreOptions& o) const {
        if (o.atTakeover) o.atTakeover(false);
        platform::NamedProcessLock removal(removalName());
        if (!removal.acquire(false)) return false;
        if (!tooOld(o.staleLock)) return false;  // the second look: the next writer's lock is new
        if (o.atTakeover) o.atTakeover(true);
        std::error_code ec;
        fs::remove(path_, ec);
        return !ec;
    }

    fs::path path_;
    std::string text_;
    std::chrono::milliseconds wait_;
    bool held_ = false;
};

std::atomic<unsigned> g_tempCounter{0};

bool sameProvider(const ConsentGrant& g, std::string_view p, std::string_view d, std::string_view m) {
    return g.kind == "provider" && g.provider == p && g.destination == d && g.model == m;
}

// MG-4365: the highest note of the file; above the last withdrawal there is, it shows that entries are gone.
std::int64_t highestNoteOf(const std::vector<ConsentGrant>& grants) {
    std::int64_t n = 0;
    for (const auto& g : grants) n = std::max(n, g.after);
    return n;
}

Error storeBusy() { return err("ws.consent.store_busy", "the consent store is busy (another program is writing it); nothing was written"); }

}  // namespace

ConsentSubject subjectOf(const ConsentGrant& g) {
    if (g.kind == "provider") return ConsentSubject::providerGrant(g.provider, g.destination, g.model);
    return ConsentSubject::sendsNothing(g.project + "\n" + g.anchor + "\n" + g.scope + "\n" + g.place);
}

bool ConsentSnapshot::hasImport(std::string_view item) const {
    return std::any_of(imports.begin(), imports.end(), [&](const ConsentImportMarker& m) { return m.item == item; });
}

// Wide on Windows, so non-ASCII folders survive.
std::optional<fs::path> environmentPath(const char* name) {
#ifdef _WIN32
    std::wstring wname(name, name + std::char_traits<char>::length(name));
    wchar_t* v = nullptr;
    std::size_t n = 0;
    if (_wdupenv_s(&v, &n, wname.c_str()) != 0 || !v) return std::nullopt;
    fs::path p(v);
    std::free(v);
    if (p.empty()) return std::nullopt;
    return p;
#else
    const char* v = std::getenv(name);
    if (!v || !*v) return std::nullopt;
    return fs::path(v);
#endif
}

namespace {
std::optional<fs::path>& givenSettingsFolder() {
    static std::optional<fs::path> folder;
    return folder;
}
}  // namespace
void setUserSettingsFolder(std::optional<fs::path> folder) { givenSettingsFolder() = std::move(folder); }
bool userSettingsFolderIsSet() { return givenSettingsFolder().has_value(); }

fs::path userSettingsFolder() {
    if (givenSettingsFolder()) return *givenSettingsFolder();
    for (const char* name : {"APPDATA", "LOCALAPPDATA", "HOME"})
        if (auto base = environmentPath(name)) return *base / "MidiGenesis";
    return fs::path("MidiGenesis");
}

fs::path studioDataFolder() {
    if (auto settings = environmentPath("MIDIGENESIS_STUDIO_SETTINGS")) return settings->parent_path();  // the studio's settings named by hand (MG-4227)
    const fs::path own = fs::path("MidiGenesis") / "MidiGenesis Studio";  // organisation and application name of the studio
#if defined(_WIN32)
    if (auto base = environmentPath("APPDATA")) return *base / own;
#elif defined(__APPLE__)
    if (auto base = environmentPath("HOME")) return *base / "Library" / "Application Support" / own;
#else
    if (auto base = environmentPath("XDG_DATA_HOME")) return *base / own;
    if (auto base = environmentPath("HOME")) return *base / ".local" / "share" / own;
#endif
    return own;
}

std::optional<int> countClaudeCodeConsents(const fs::path& cliRouteFile, const fs::path& consentStoreFile) {
    std::error_code ec;
    if (!fs::exists(cliRouteFile, ec)) return ec ? std::nullopt : std::optional<int>(0);
    const auto text = platform::readLimited(cliRouteFile, std::size_t{16} << 20);
    const auto view = ConsentWithdrawals::at(consentStoreFile)->read();
    if (!text.ok() || !view.ok()) return std::nullopt;
    const auto j = Json::parse(text.value());
    if (!j.ok() || !j.value().isObject()) return std::nullopt;
    int n = 0;
    if (const Json& consents = j.value()["consents"]; consents.isObject())
        for (const auto& [song, c] : consents.asObject()) {
            const std::int64_t after = c["after"].isNull() ? 0 : c["after"].isInt() ? c["after"].asInt() : -1;
            if (!c["withdrawn"].asBool(false) &&
                view.value().standing(ConsentSubject::claudeCode("song " + song), after, after) == ConsentStanding::Counts)
                ++n;
        }
    return n;
}

fs::path resolveConsentStorePath(const std::string& settingsFileUtf8) {
    if (!settingsFileUtf8.empty()) return pathFromUtf8(settingsFileUtf8).parent_path() / kConsentStoreFileName;
    if (auto p = environmentPath(kConsentStoreEnv); p && !userSettingsFolderIsSet()) return *p;
    return userSettingsFolder() / kConsentStoreFileName;
}

bool consentPlaceIsGiven() { return userSettingsFolderIsSet() || environmentPath(kConsentStoreEnv).has_value(); }

ConsentStoreFile::ConsentStoreFile(fs::path path, ConsentStoreOptions options)
    : path_(std::move(path)), options_(options), withdrawals_(ConsentWithdrawals::at(path_)) {}

Result<ConsentSnapshot> ConsentStoreFile::load(WhenHeld held) const {
    auto s = readFile(held);
    if (!s.ok()) return s;
    const auto view = withdrawals_->read();  // after the file: a withdrawal of this moment is seen
    if (!view.ok()) return view.error();
    const std::int64_t highest = highestNoteOf(s.value().grants);
    std::erase_if(s.value().grants, [&](const ConsentGrant& g) {
        return view.value().standing(subjectOf(g), g.after, highest) != ConsentStanding::Counts;
    });
    return s;
}

Result<ConsentSnapshot> ConsentStoreFile::loadWithoutWithdrawals(WhenHeld held) const { return readFile(held); }

Result<ConsentSnapshot> ConsentStoreFile::readFile(WhenHeld held) const {
    std::error_code ec;
    if (!fs::exists(path_, ec)) {
        if (ec) return err("ws.consent.store_io", "the consent store cannot be read: " + ec.message());
        return ConsentSnapshot{};
    }
    // MG-4201: on Windows the file cannot be opened for a moment while another program's update renames its new copy
    // over it. The open is tried again within the lock wait; a file that stays unopenable is still refused.
    std::ifstream in(path_, std::ios::binary);
    const auto deadline = std::chrono::steady_clock::now() + (held == WhenHeld::Wait ? options_.lockWait : std::chrono::milliseconds(0));
    while (!in && std::chrono::steady_clock::now() < deadline) {
        std::this_thread::sleep_for(options_.lockStep);
        in.clear();
        in.open(path_, std::ios::binary);
    }
    if (!in) return err("ws.consent.store_io", "the consent store cannot be opened");
    std::ostringstream ss;
    ss << in.rdbuf();
    const auto j = Json::parse(ss.str());  // const: a read with [] adds no key
    if (!j.ok() || !j.value().isObject() || j.value()["schema"].asString() != kConsentStoreSchema || !j.value()["grants"].isArray() ||
        !j.value()["imports"].isArray())
        return err("ws.consent.store_damaged", "the consent store is damaged (not " + std::string(kConsentStoreSchema) + "); no consent is read from it");
    ConsentSnapshot s;
    for (const auto& g : j.value()["grants"].asArray())
        if (auto grant = grantFromJson(g)) {
            grant->unknown = unknownMembers(g, grantToJson(*grant));
            s.grants.push_back(std::move(*grant));
        } else {
            s.unreadGrants.push_back(g);
        }
    for (const auto& m : j.value()["imports"].asArray())
        if (m.isObject() && m["item"].isString() && !m["item"].asString().empty()) {
            ConsentImportMarker mark{m["item"].asString(), m["imported_at"].asString()};
            mark.unknown = unknownMembers(m, importToJson(mark));
            s.imports.push_back(std::move(mark));
        } else {
            s.unreadImports.push_back(m);
        }
    if (j.value()["rights_answers"].isArray()) {
        for (const auto& r : j.value()["rights_answers"].asArray()) {
            if (auto answer = rightsFromJson(r)) {
                answer->unknown = unknownMembers(r, rightsToJson(*answer));
                s.rightsAnswers.push_back(std::move(*answer));
            } else {
                s.unreadAnswers.push_back(r);
            }
        }
    }
    const Json known(JsonObject{{"schema", Json()}, {"grants", Json()}, {"imports", Json()}});
    s.unknown = unknownMembers(j.value(), known);
    if (j.value()["rights_answers"].isArray() && s.unknown.isObject()) s.unknown.mutObject().erase("rights_answers");
    return s;
}

namespace {
ConsentSavedForTest& savedHook() {
    static ConsentSavedForTest hook;
    return hook;
}
}  // namespace
void setConsentSavedForTest(ConsentSavedForTest fn) { savedHook() = std::move(fn); }

Status ConsentStoreFile::update(const std::function<Status(ConsentSnapshot&)>& change, const std::optional<YesMoment>& yes) {
    return rewrite(change, nullptr, yes);
}

Status ConsentStoreFile::rewrite(const std::function<Status(ConsentSnapshot&)>& change, const Withdrawal* remove, const std::optional<YesMoment>& yes) {
    // MG-4365: the withdrawals there are at the person's yes. Read before any wait: one that comes during the wait is later.
    const auto atYes = yes ? Result<YesMoment>(*yes) : withdrawals_->yesNow();
    std::error_code ec;
    if (!path_.parent_path().empty()) fs::create_directories(path_.parent_path(), ec);
    if (ec) return err("ws.consent.store_io", "the consent store folder cannot be created: " + ec.message());
    fs::path lockPath = path_;
    lockPath += ".lock";
    StoreLock lock(lockPath, options_);
    if (!lock.held()) return storeBusy();
    auto snap = readFile(WhenHeld::Wait);
    if (!snap.ok()) return snap.error();
    ConsentSnapshot s = std::move(snap).take();
    // MG-4365: `change` sees the grants that count. One that was taken back is dropped here; one in doubt is kept aside.
    const std::int64_t highest = highestNoteOf(s.grants);
    std::vector<ConsentGrant> aside;
    {
        const auto view = withdrawals_->read();
        std::vector<ConsentGrant> counting;
        for (auto& g : s.grants) {
            if (remove && covers(*remove, subjectOf(g))) continue;
            const auto standing = view.ok() ? view.value().standing(subjectOf(g), g.after, highest) : ConsentStanding::InDoubt;
            if (standing == ConsentStanding::Counts) counting.push_back(std::move(g));
            else if (standing == ConsentStanding::InDoubt) aside.push_back(std::move(g));
        }
        s.grants = std::move(counting);
    }
    if (auto st = change(s); !st.ok()) return st;
    if (answersOfAnotherForm(s) && !(s.rightsAnswers.empty() && s.unreadAnswers.empty())) return answersNotWritten();  // never overwritten
    std::vector<ConsentSubject> newYes;
    for (const auto& g : s.grants)
        if (g.after == kAfterAtStoring) newYes.push_back(subjectOf(g));
    if (!newYes.empty()) {
        if (!atYes.ok()) return atYes.error();
        const auto note = withdrawals_->noteForNewConsent(highest, atYes.value().highest);  // closes a gap first
        if (!note.ok()) return note.error();
        for (auto& g : s.grants)
            if (g.after == kAfterAtStoring) g.after = note.value();
    }
    for (auto& g : aside)
        if (std::none_of(s.grants.begin(), s.grants.end(), [&](const ConsentGrant& e) { return grantKey(e) == grantKey(g); })) s.grants.push_back(std::move(g));
    fs::path tmp = path_;
    tmp += ".tmp-" + std::to_string(processId()) + "-" + std::to_string(g_tempCounter.fetch_add(1));
    {
        std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
        const std::string text = serialize(std::move(s));
        out.write(text.data(), static_cast<std::streamsize>(text.size()));
        out.flush();
        if (!out) {
            out.close();
            fs::remove(tmp, ec);
            return err("ws.consent.store_io", "the consent store cannot be written");
        }
    }
    // A reader (or a scanner) may hold the store open for a moment; the replace is retried within the lock wait.
    const auto deadline = std::chrono::steady_clock::now() + options_.lockWait;
    for (;;) {
        if (!lock.owned()) {  // MG-4365: this program stood still and another one has the store now; its state is newer
            std::error_code ignored;
            fs::remove(tmp, ignored);
            return storeBusy();
        }
        ec.clear();
        fs::rename(tmp, path_, ec);
        if (!ec || std::chrono::steady_clock::now() >= deadline) break;
        std::this_thread::sleep_for(options_.lockStep);
    }
    if (ec) {
        std::error_code ignored;
        fs::remove(tmp, ignored);
        return err("ws.consent.store_io", "the consent store cannot be replaced: " + ec.message());
    }
    for (const auto& y : newYes) withdrawals_->rememberYes(y, atYes.value().order);
    return savedHook() ? savedHook()() : okStatus();
}

std::int64_t ConsentStoreFile::highestNote() const {
    const auto s = readFile(WhenHeld::GiveUp);
    return s.ok() ? highestNoteOf(s.value().grants) : 0;
}

ConsentStoreFile::Withdrawn ConsentStoreFile::withdraw(const Withdrawal& w, const std::function<void()>& inForce) {
    Withdrawn out;
    if (auto n = withdrawals_->withdraw(w, highestNote()); !n.ok()) out.stored = n.error();
    if (inForce) inForce();
    std::error_code ec;
    // What was taken back leaves the file. Without an entry in the record it leaves all the same, so that a restart doesn't
    // bring it back; with one, a yes that another program has got since then stays.
    if (fs::exists(path_, ec) || ec) 
        out.cleared = rewrite([&w](ConsentSnapshot& s) {
            // MG-4794: also the grants this build can't read; the record of withdrawals can't be asked about those
            std::erase_if(s.unreadGrants, [&w](const Json& g) {
                return w.covers == Withdrawal::Covers::All ||
                       (w.covers == Withdrawal::Covers::Provider && names(g, {{"provider", w.provider}, {"destination", w.destination}, {"model", w.model}}));
            });
            return okStatus();
        }, out.stored.ok() ? nullptr : &w);
    return out;
}

bool consentCoversMaterial(const ConsentGrant& grant, bool importedMaterial) {
    return !importedMaterial || grant.rights == kConsentRightsStatement;
}

Result<std::optional<ConsentGrant>> ConsentStoreFile::findProvider(std::string_view provider, std::string_view destination,
                                                                   std::string_view model, int textVersion, WhenHeld held) const {
    using R = Result<std::optional<ConsentGrant>>;
    auto s = load(held);
    if (!s.ok()) return R(s.error());
    for (const auto& g : s.value().grants)
        if (sameProvider(g, provider, destination, model) && g.textVersion >= textVersion) return std::optional<ConsentGrant>(g);
    return std::optional<ConsentGrant>{};
}

Status ConsentStoreFile::recordProvider(std::string_view provider, std::string_view destination, std::string_view model,
                                        std::string_view actor, UtcTime at, std::string_view source, std::string_view importMarker,
                                        int textVersion, std::string_view rights, const std::optional<YesMoment>& yes) {
    if (provider.empty() || destination.empty()) return err("ws.consent.provider", "a provider grant needs a provider and a destination");
    if (!validActor(actor) || !validSource(source)) return err("ws.consent.actor", "unknown actor or source");
    ConsentGrant g;
    g.kind = "provider";
    g.provider = provider;
    g.destination = destination;
    g.model = model;
    g.textVersion = textVersion;
    g.rights = rights;
    g.actor = actor;
    g.recordedAt = formatUtc(at);
    g.source = source;
    if (g.source == "recorded") g.after = kAfterAtStoring;  // MG-4365: an imported grant is older than every withdrawal
    const std::string marker(importMarker);
    return update([&](ConsentSnapshot& s) -> Status {
        if (!marker.empty()) {
            if (s.hasImport(marker)) return okStatus();  // imported before (maybe revoked since): never again
            s.imports.push_back({marker, g.recordedAt});
        }
        s.grants.erase(std::remove_if(s.grants.begin(), s.grants.end(), [&](const ConsentGrant& e) { return sameProvider(e, provider, destination, model); }),
                       s.grants.end());
        std::erase_if(s.unreadGrants, [&](const Json& e) { return names(e, {{"provider", provider}, {"destination", destination}, {"model", model}}); });  // MG-4794
        s.grants.push_back(g);
        return okStatus();
    }, yes);
}

namespace {
Status firstError(const ConsentStoreFile::Withdrawn& w) { return w.stored.ok() ? w.cleared : w.stored; }
}  // namespace

Status ConsentStoreFile::revokeProvider(std::string_view provider, std::string_view destination, std::string_view model, std::string_view actor) {
    return firstError(withdraw(Withdrawal::of(std::string(provider), std::string(destination), std::string(model), std::string(actor))));
}

Status ConsentStoreFile::revokeAll(std::string_view actor) { return firstError(withdraw(Withdrawal::all(std::string(actor)))); }

Status ConsentStoreFile::forgetProvider(std::string_view provider, std::string_view destination, std::string_view model, std::string_view recordedAt) {
    return update([&](ConsentSnapshot& s) -> Status {
        s.grants.erase(std::remove_if(s.grants.begin(), s.grants.end(), [&](const ConsentGrant& e) {
                           return sameProvider(e, provider, destination, model) && (recordedAt.empty() || e.recordedAt == recordedAt);
                       }),
                       s.grants.end());
        std::erase_if(s.unreadGrants, [&](const Json& e) {  // MG-4794
            return names(e, {{"provider", provider}, {"destination", destination}, {"model", model}}) && (recordedAt.empty() || e["recorded_at"].asString() == recordedAt);
        });
        return okStatus();
    });
}

Result<std::vector<ConsentGrant>> ConsentStoreFile::providerGrants() const {
    using R = Result<std::vector<ConsentGrant>>;
    auto s = load();
    if (!s.ok()) return R(s.error());
    std::vector<ConsentGrant> out;
    for (const auto& g : s.value().grants)
        if (g.kind == "provider") out.push_back(g);
    std::sort(out.begin(), out.end(), [](const ConsentGrant& a, const ConsentGrant& b) {
        return std::tie(a.provider, a.destination, a.model) < std::tie(b.provider, b.destination, b.model);
    });
    return out;
}

namespace {
SongFileIdentityForTest& fileIdentityHook() {
    static SongFileIdentityForTest hook;
    return hook;
}
SongFileStatusForTest& fileStatusHook() {
    static SongFileStatusForTest hook;
    return hook;
}
}  // namespace

void setSongFileIdentityForTest(SongFileIdentityForTest fn) { fileIdentityHook() = std::move(fn); }
void setSongFileStatusForTest(SongFileStatusForTest fn) { fileStatusHook() = std::move(fn); }

bool oldSongConsentMayCover(std::string_view scope) { return scope == "mock" || scope == "replay"; }

Result<SongPlace> songPlaceOf(const std::string& folderUtf8, const std::string& databaseFileName) {
    if (folderUtf8.empty()) return SongPlace{};
    const std::filesystem::path db = pathFromUtf8(folderUtf8) / pathFromUtf8(databaseFileName);
    std::error_code ec;
    const auto status = fileStatusHook() ? fileStatusHook()(db, ec) : std::filesystem::status(db, ec);
    // Only a file that is not there means "no song database here" (a song held in memory). Any other failure is a place
    // that cannot be read: an empty place would match the consent of every copy of the song.
    if (status.type() == std::filesystem::file_type::not_found) return SongPlace{};
    if (ec || status.type() == std::filesystem::file_type::none || status.type() == std::filesystem::file_type::unknown)
        return err("ws.consent.place", "the song's database file cannot be read, so no consent can be shown for it");
    if (!std::filesystem::is_regular_file(status)) return SongPlace{};  // a folder of that name is no song database
    bool complete = false;
    const auto id = fileIdentityHook() ? fileIdentityHook()(db, &complete) : platform::fileIdentity(db, &complete);
    if (!id) return err("ws.consent.place", "the song's database file cannot be identified, so no consent can be shown for it");
    SongPlace p;
    p.fileKnown = complete;
    p.pathKey = sha256Hex(platform::comparablePath(pathFromUtf8(folderUtf8)));
    p.fileKey = sha256Hex(*id);
    return p;
}

std::string consentNoteSentence(std::string_view note) {
    if (note == kConsentNoteMoved) return "this song was moved since the consent was given; consent again here";
    if (note == kConsentNoteCopy)
        return "this song is a copy, a restored backup or an unpacked archive of the song you consented for; consent again here";
    return {};
}

Result<std::optional<std::string>> songConsentAnchor(WorkspaceService& song) {
    using R = Result<std::optional<std::string>>;
    auto v = song.viewPreference(kSongConsentScope, kSongConsentAnchorKey);
    if (!v.ok()) return R(v.error());
    if (!v.value() || v.value()->size() != 32) return std::optional<std::string>{};
    return v.value();
}

namespace {

Result<std::string> ensureAnchor(WorkspaceService& song) {
    auto a = songConsentAnchor(song);
    if (!a.ok()) return a.error();
    if (a.value()) return *a.value();
    std::string anchor = randomHex(16);
    if (auto st = song.setViewPreference(kSongConsentScope, kSongConsentAnchorKey, anchor); !st.ok()) return st.error();
    return anchor;
}

bool sameSong(const ConsentGrant& g, std::string_view project, std::string_view anchor, std::string_view scope) {
    return g.kind == "song" && g.project == project && g.anchor == anchor && g.scope == scope;
}

// MG-4218: the same song at the same place (a grant without a place has none).
bool samePlace(const ConsentGrant& g, const SongPlace& p) { return g.place == p.pathKey && g.file == p.fileKey; }


}  // namespace

std::string legacySongMarker(std::string_view project, std::string_view scope, std::string_view rowText) {
    return "song:" + std::string(project) + ":" + std::string(scope) + ":" + sha256Hex(std::string(rowText)).substr(0, 16);
}

Status recordSongConsent(ConsentStoreFile& store, WorkspaceService& song, std::string_view scope, std::string_view actor, UtcTime at,
                         const SongPlace& place) {
    if (!validScope(scope)) return err("ws.consent.scope", "song consent scope must be mock or replay");
    if (!validActor(actor)) return err("ws.consent.actor", "unknown actor");
    if (auto s = store.load(); !s.ok()) return s.error();  // a damaged store is refused before the song is touched
    auto anchor = ensureAnchor(song);
    if (!anchor.ok()) return anchor.error();
    ConsentGrant g;
    g.kind = "song";
    g.project = song.info().id.str();
    g.anchor = anchor.value();
    g.scope = scope;
    g.actor = actor;
    g.recordedAt = formatUtc(at);
    g.source = "recorded";
    g.after = kAfterAtStoring;
    g.place = place.pathKey;  // MG-4218
    g.file = place.fileKey;
    return store.update([&](ConsentSnapshot& s) -> Status {
        // MG-4218: only this place's grant is replaced; another place's grant and an old grant without a place stay.
        s.grants.erase(std::remove_if(s.grants.begin(), s.grants.end(),
                                      [&](const ConsentGrant& e) {
                                          // MG-4218 (lead ruling 2026-12-22): an old grant without a place may be the
                                          // original's; recording in a copy never takes it away.
                                          return sameSong(e, g.project, g.anchor, g.scope) && !e.place.empty() && samePlace(e, place);
                                      }),
                       s.grants.end());
        std::erase_if(s.unreadGrants, [&](const Json& e) {  // MG-4794: the same song at the same place
            return names(e, {{"kind", g.kind}, {"project", g.project}, {"anchor", g.anchor}, {"scope", g.scope}, {"place", g.place}, {"file", g.file}});
        });
        s.grants.push_back(g);
        return okStatus();
    });
}

namespace {
auto isAnswerOf(std::string project, std::string anchor, std::string origin) {
    return [project = std::move(project), anchor = std::move(anchor), origin = std::move(origin)](const RightsAnswer& r) {
        return r.project == project && r.anchor == anchor && r.origin == origin;
    };
}
}  // namespace

Status recordRightsAnswer(ConsentStoreFile& store, WorkspaceService& song, std::string_view origin, bool yes, std::string_view actor, UtcTime at) {
    if (origin.empty()) return err("ws.consent.not_imported", "this song is the person's own material: there is no rights question");
    if (!validActor(actor)) return err("ws.consent.actor", "unknown actor");
    if (auto s = store.loadWithoutWithdrawals(); !s.ok()) return s.error();  // a damaged store is refused before the song is touched
    else if (answersOfAnotherForm(s.value())) return answersNotWritten();     // MG-4794
    auto anchor = ensureAnchor(song);
    if (!anchor.ok()) return anchor.error();
    const RightsAnswer r{song.info().id.str(), anchor.value(), std::string(origin), yes, kConsentRightsStatement, std::string(actor), formatUtc(at)};
    return store.update([&](ConsentSnapshot& s) -> Status {
        std::erase_if(s.rightsAnswers, isAnswerOf(r.project, r.anchor, r.origin));
        std::erase_if(s.unreadAnswers, [&](const Json& e) { return names(e, {{"project", r.project}, {"anchor", r.anchor}, {"origin", r.origin}}); });  // MG-4794
        s.rightsAnswers.push_back(r);
        return okStatus();
    });
}

Result<std::optional<RightsAnswer>> findRightsAnswer(const ConsentStoreFile& store, WorkspaceService& song, std::string_view origin) {
    using R = Result<std::optional<RightsAnswer>>;
    auto snap = store.loadWithoutWithdrawals();
    if (!snap.ok()) return R(snap.error());
    auto anchor = songConsentAnchor(song);
    if (!anchor.ok()) return R(anchor.error());
    if (!anchor.value()) return std::optional<RightsAnswer>{};
    const auto& all = snap.value().rightsAnswers;
    const auto it = std::find_if(all.begin(), all.end(), isAnswerOf(song.info().id.str(), *anchor.value(), std::string(origin)));
    return it == all.end() ? std::optional<RightsAnswer>{} : std::optional<RightsAnswer>(*it);
}

Status clearRightsAnswer(ConsentStoreFile& store, WorkspaceService& song, std::string_view origin) {
    auto anchor = songConsentAnchor(song);
    if (!anchor.ok()) return anchor.error();
    if (!anchor.value()) return okStatus();  // never answered
    return store.update([&](ConsentSnapshot& s) -> Status {
        if (answersOfAnotherForm(s)) return answersNotWritten();  // MG-4794: an answer may be in it, so it isn't said to be cleared
        std::erase_if(s.rightsAnswers, isAnswerOf(song.info().id.str(), *anchor.value(), std::string(origin)));
        std::erase_if(s.unreadAnswers, [&](const Json& e) { return names(e, {{"project", song.info().id.str()}, {"anchor", *anchor.value()}, {"origin", origin}}); });  // MG-4794
        return okStatus();
    });
}

Result<std::optional<ConsentGrant>> findSongConsent(ConsentStoreFile& store, WorkspaceService& song, std::string_view scope,
                                                    bool allowImport, UtcTime importAt, const SongPlace& place, std::string* note) {
    using R = Result<std::optional<ConsentGrant>>;
    if (!validScope(scope)) return std::optional<ConsentGrant>{};
    auto snap = store.load();
    if (!snap.ok()) return R(snap.error());  // damaged: no legacy location counts either
    const std::string project = song.info().id.str();

    // A version 1 row written by an older build: import once.
    auto row = song.viewPreference(kSongConsentScope, scope);
    if (!row.ok()) return R(row.error());
    if (row.value()) {
        auto j = Json::parse(*row.value());
        const bool valid = j.ok() && j.value().isObject() && j.value()["format"].asString() == kLegacySongConsentFormat &&
                           j.value()["flag"].asString() == "--i-agree";
        const std::string marker = legacySongMarker(project, scope, *row.value());
        if (valid && !snap.value().hasImport(marker)) {
            if (!allowImport) return std::optional<ConsentGrant>{};  // dry run: nothing is written, no grant
            auto anchor = ensureAnchor(song);
            if (!anchor.ok()) return R(anchor.error());
            ConsentGrant g;
            g.kind = "song";
            g.project = project;
            g.anchor = anchor.value();
            g.scope = scope;
            g.actor = j.value()["actor"].asString();
            if (!validActor(g.actor)) g.actor = "cli";
            g.recordedAt = j.value()["recorded_at"].asString();
            if (!parseUtc(g.recordedAt).ok()) g.recordedAt = formatUtc(importAt);
            g.source = "imported";
            g.place = place.pathKey;  // MG-4218: an imported row belongs to the song where it is imported
            g.file = place.fileKey;
            auto st = store.update([&](ConsentSnapshot& s) -> Status {
                if (s.hasImport(marker)) return okStatus();
                s.imports.push_back({marker, formatUtc(importAt)});
                s.grants.erase(std::remove_if(s.grants.begin(), s.grants.end(),
                                              [&](const ConsentGrant& e) {
                                                  return sameSong(e, g.project, g.anchor, g.scope) && e.place == g.place && e.file == g.file;
                                              }),
                               s.grants.end());
                s.grants.push_back(g);
                return okStatus();
            });
            if (!st.ok()) return R(st.error());
            snap = store.load();
            if (!snap.ok()) return R(snap.error());
        }
    }

    auto anchor = songConsentAnchor(song);
    if (!anchor.ok()) return R(anchor.error());
    if (!anchor.value()) return std::optional<ConsentGrant>{};
    if (!place.known()) {  // no place known (a song held in memory): as before MG-4218
        for (const auto& g : snap.value().grants)
            if (sameSong(g, project, *anchor.value(), scope)) return std::optional<ConsentGrant>(g);
        return std::optional<ConsentGrant>{};
    }
    // MG-4218: a grant at this place covers; an old grant without a place covers and is tied to this place.
    const ConsentGrant* legacy = nullptr;
    bool moved = false, elsewhere = false;
    for (const auto& g : snap.value().grants) {
        if (!sameSong(g, project, *anchor.value(), scope)) continue;
        if (samePlace(g, place)) return std::optional<ConsentGrant>(g);
        if (g.place.empty()) {
            legacy = &g;
        } else {
            elsewhere = true;
            moved = moved || g.file == place.fileKey;
        }
    }
    if (legacy && oldSongConsentMayCover(scope)) {  // the rule: only scopes that send nothing may use an old grant
        ConsentGrant bound = *legacy;
        bound.place = place.pathKey;
        bound.file = place.fileKey;
        if (allowImport) {
            auto st = store.update([&](ConsentSnapshot& s) -> Status {
                for (auto& e : s.grants)
                    if (sameSong(e, project, *anchor.value(), scope) && e.place.empty()) {
                        e.place = bound.place;
                        e.file = bound.file;
                    }
                return okStatus();
            });
            if (!st.ok()) return R(st.error());
        }
        return std::optional<ConsentGrant>(bound);
    }
    if (elsewhere && note) *note = moved ? kConsentNoteMoved : kConsentNoteCopy;
    return std::optional<ConsentGrant>{};
}

}  // namespace mg::ws
