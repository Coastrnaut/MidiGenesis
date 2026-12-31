// MG-4365: the record of withdrawn consents (see consent_withdrawals.h).
#include "midigenesis/workspace/consent_withdrawals.h"

#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <fstream>
#include <random>
#include <system_error>

#include "midigenesis/core/json.h"

namespace fs = std::filesystem;

namespace mg::ws {

namespace {

constexpr std::size_t kMaxEntryBytes = 64 * 1024;

const char* nameOf(Withdrawal::Covers c) {
    switch (c) {
        case Withdrawal::Covers::ClaudeCode: return "claude_code";
        case Withdrawal::Covers::Provider: return "provider";
        case Withdrawal::Covers::All: break;
    }
    return "all";
}

std::string entryText(const Withdrawal& w) {
    Json j = Json::object();
    j["schema"] = kWithdrawalSchema;
    j["covers"] = nameOf(w.covers);
    if (w.covers == Withdrawal::Covers::Provider) {
        j["provider"] = w.provider;
        j["destination"] = w.destination;
        j["model"] = w.model;
    }
    j["actor"] = w.actor;
    j["at"] = formatUtc(utcNow());  // for people only, never compared
    return j.dump() + "\n";
}

std::optional<Withdrawal> entryFrom(const std::string& text) {
    auto parsed = Json::parse(text);
    if (!parsed.ok() || !parsed.value().isObject()) return std::nullopt;
    const Json& j = parsed.value();
    if (j["schema"].asString() != kWithdrawalSchema) return std::nullopt;
    Withdrawal w;
    w.actor = j["actor"].asString();
    const std::string what = j["covers"].asString();
    if (what == "all") return w;
    if (what == "claude_code") {
        w.covers = Withdrawal::Covers::ClaudeCode;
        return w;
    }
    if (what != "provider" || !j["provider"].isString() || !j["destination"].isString() || !j["model"].isString()) return std::nullopt;
    w.covers = Withdrawal::Covers::Provider;
    w.provider = j["provider"].asString();
    w.destination = j["destination"].asString();
    w.model = j["model"].asString();
    if (w.provider.empty() || w.destination.empty()) return std::nullopt;
    return w;
}

std::string fileName(std::int64_t number) {
    std::string digits = std::to_string(number);
    if (digits.size() < 6) digits.insert(0, 6 - digits.size(), '0');
    return digits + ".json";
}

// The number of an entry's file name; nullopt for every other file in the folder.
std::optional<std::int64_t> numberOf(const fs::path& file) {
    const auto name = file.filename().native();
    if (name.size() < 11 || name.size() > 20) return std::nullopt;  // 6 to 15 digits and ".json"
    std::int64_t n = 0;
    for (std::size_t i = 0; i + 5 < name.size(); ++i) {
        const auto c = name[i];
        if (c < '0' || c > '9') return std::nullopt;
        n = n * 10 + static_cast<std::int64_t>(c - '0');
    }
    if (n <= 0 || file.filename() != fs::path(fileName(n))) return std::nullopt;
    return n;
}

// "<way of one consent>": provider, address and model, or the song or batch.
std::string wayOf(const ConsentSubject& s) {
    return std::to_string(static_cast<int>(s.kind)) + "\n" + s.provider + "\n" + s.destination + "\n" + s.model + "\n" + s.way;
}

// Everything that `inner` covers is covered by `outer` too.
bool coversAtLeast(const Withdrawal& outer, const Withdrawal& inner) {
    if (outer.covers == Withdrawal::Covers::All) return true;
    return outer.covers == inner.covers && outer.provider == inner.provider && outer.destination == inner.destination && outer.model == inner.model;
}

// The system's own reason, which follows ": " in the messages of platform.h; those texts name no path, and neither does this.
std::string reasonOf(const Status& s) {
    const std::string& m = s.error().message;
    return m.empty() ? s.error().code : m;
}

Error notStored(const std::string& why) {
    return Error{kWithdrawalNotStored, std::string(kWithdrawalsFolderName) + ": " + why};
}

// Creates `path` only when nothing has the name, and fills it. 0 ok, 1 the name is taken, 2 failed.
int createAndFill(const fs::path& path, const std::string& text, std::string& why) {
#ifdef _WIN32
    std::FILE* f = nullptr;
    const errno_t e = _wfopen_s(&f, path.c_str(), L"wbx");
#else
    std::FILE* f = std::fopen(path.c_str(), "wbx");
    const int e = f ? 0 : errno;
#endif
    if (!f) {
        std::error_code ec;
        if (fs::exists(path, ec)) return 1;
        why = std::generic_category().message(e);
        return 2;
    }
    std::fclose(f);
    if (auto s = platform::appendDurable(path, text); !s.ok()) {
        const auto cut = s.error().message.rfind("': ");  // the text before it names the path
        why = cut == std::string::npos ? s.error().code : s.error().message.substr(cut + 3);
        return 2;  // the entry stays; one that does not read covers everything before it
    }
    return 0;
}

std::string randomWord() {
    std::random_device rd;
    static const char* digits = "0123456789abcdef";
    std::string s;
    for (int i = 0; i < 16; ++i) s.push_back(digits[static_cast<unsigned>(rd()) & 0xFu]);
    return s;
}

std::mutex& placesMutex() {
    static std::mutex m;
    return m;
}
std::map<fs::path, std::shared_ptr<ConsentWithdrawals>>& places() {
    static std::map<fs::path, std::shared_ptr<ConsentWithdrawals>> p;
    return p;
}

}  // namespace

ConsentSubject ConsentSubject::providerGrant(std::string provider, std::string destination, std::string model) {
    return {Kind::Provider, std::move(provider), std::move(destination), std::move(model), {}};
}

bool covers(const Withdrawal& w, const ConsentSubject& s) {
    switch (w.covers) {
        case Withdrawal::Covers::All: return true;
        case Withdrawal::Covers::ClaudeCode: return s.kind == ConsentSubject::Kind::ClaudeCode;
        case Withdrawal::Covers::Provider: break;
    }
    if (s.kind == ConsentSubject::Kind::Provider) return w.provider == s.provider && w.destination == s.destination && w.model == s.model;
    // What builds on the Claude consent of a model: the songs' consents for the AI verbs, and a batch over the API.
    return s.kind == ConsentSubject::Kind::ClaudeApi && w.provider.rfind("claude@", 0) == 0 && w.model == s.model;
}

ConsentStanding WithdrawalsView::standing(const ConsentSubject& s, std::int64_t after, std::int64_t highestNote) const {
    const auto yes = yes_.find(wayOf(s));
    for (const NotStored& n : notStored_)
        if (covers(n.withdrawal, s) && (yes == yes_.end() || yes->second < n.order)) return ConsentStanding::TakenBack;
    return entriesAfter(s, after, after < 0 || std::max(after, highestNote) > highest());
}

ConsentStanding WithdrawalsView::since(const ConsentSubject& s, const YesMoment& yes) const {
    for (const NotStored& n : notStored_)
        if (n.order > yes.order && covers(n.withdrawal, s)) return ConsentStanding::TakenBack;
    return entriesAfter(s, yes.highest, yes.highest > highest());
}

ConsentStanding WithdrawalsView::entriesAfter(const ConsentSubject& s, std::int64_t after, bool doubt) const {
    std::int64_t expected = after + 1;
    for (auto it = entries_.upper_bound(after); it != entries_.end(); ++it) {
        if (it->first != expected) doubt = true;  // a number is missing: it may have covered this consent
        expected = it->first + 1;
        if (!it->second) doubt = true;
        else if (covers(*it->second, s)) return ConsentStanding::TakenBack;
    }
    return doubt ? ConsentStanding::InDoubt : ConsentStanding::Counts;
}

std::shared_ptr<ConsentWithdrawals> ConsentWithdrawals::at(const fs::path& consentStoreFile) {
    std::error_code ec;
    fs::path base = fs::absolute(consentStoreFile, ec);
    if (ec) base = consentStoreFile;
    const fs::path folder = (base.parent_path() / kWithdrawalsFolderName).lexically_normal();
    std::lock_guard<std::mutex> l(placesMutex());
    auto& p = places()[folder];
    if (!p) p = std::make_shared<ConsentWithdrawals>(folder);
    return p;
}

void ConsentWithdrawals::setTestSwitches(TestSwitches t) {
    std::lock_guard<std::mutex> l(m_);
    test_ = std::move(t);
}

void ConsentWithdrawals::forgetAllForTest() {
    std::lock_guard<std::mutex> l(placesMutex());
    for (auto& [folder, w] : places()) {
        std::lock_guard<std::mutex> inner(w->m_);
        w->notStored_.clear();
        w->yes_.clear();
        w->known_.clear();
    }
}

fs::path ConsentWithdrawals::entryPath(std::int64_t number) const { return folder_ / fileName(number); }

std::optional<Withdrawal> ConsentWithdrawals::readEntry(std::int64_t number, const fs::directory_entry& file) const {
    std::error_code noTime, noSize;
    const auto written = file.last_write_time(noTime);
    const auto size = file.file_size(noSize);
    const bool look = !noTime && !noSize;
    if (const auto it = known_.find(number); look && it != known_.end() && it->second.written == written && it->second.size == size)
        return it->second.withdrawal;
    auto text = platform::readLimited(entryPath(number), kMaxEntryBytes);
    if (!text.ok()) return std::nullopt;
    auto w = entryFrom(text.value());
    if (w && look) known_.insert_or_assign(number, Known{written, size, *w});
    return w;
}

Result<WithdrawalsView> ConsentWithdrawals::read() const {
    using R = Result<WithdrawalsView>;
    std::lock_guard<std::mutex> l(m_);
    WithdrawalsView v;
    v.notStored_ = notStored_;
    v.yes_ = yes_;
    v.order_ = order_;
    const auto unreadable = [](const std::string& why) {
        return R(Error{kWithdrawalsUnreadable, "the record of withdrawn consents (folder " + std::string(kWithdrawalsFolderName) +
                                                   ") can't be read, so no consent counts: " + why});
    };
    if (test_.cannotList) return unreadable("test switch");
    std::error_code ec;
    const auto status = fs::status(folder_, ec);
    if (status.type() == fs::file_type::not_found) return v;
    if (ec) return unreadable(ec.message());
    if (status.type() == fs::file_type::regular) return v;  // a plain file has the name: no folder, so no entry was ever put there
    auto it = fs::directory_iterator(folder_, ec);
    if (ec) return unreadable(ec.message());
    for (const auto end = fs::directory_iterator(); it != end; it.increment(ec)) {
        if (const auto n = numberOf(it->path())) v.entries_[*n] = readEntry(*n, *it);
        if (ec) break;
    }
    if (ec) return unreadable(ec.message());
    return v;
}

Result<YesMoment> ConsentWithdrawals::yesNow() const {
    const auto view = read();
    if (!view.ok()) return Result<YesMoment>(view.error());
    return view.value().moment();
}

Result<std::int64_t> ConsentWithdrawals::add(const Withdrawal& w, std::int64_t highestNote) {
    using R = Result<std::int64_t>;
    auto view = read();
    if (!view.ok()) return R(notStored(view.error().message));
    std::error_code ec;
    fs::create_directories(folder_, ec);
    if (ec) return R(notStored(ec.message()));
    if (!fs::is_directory(folder_, ec)) return R(notStored("a file with this name stands in the way of the folder"));
    platform::SaveOptions naming;
    {
        std::lock_guard<std::mutex> l(m_);
        naming = test_.naming;
    }
    const std::string text = entryText(w);
    const fs::path tmp = folder_ / ("new-" + randomWord() + ".tmp");
    {
        std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
        out.write(text.data(), static_cast<std::streamsize>(text.size()));
        out.flush();
        if (!out) {
            const std::string why = std::generic_category().message(errno);
            out.close();
            fs::remove(tmp, ec);
            return R(notStored(why));
        }
    }
    const auto discard = [&tmp] {
        std::error_code ignored;
        fs::remove(tmp, ignored);
    };
    for (std::int64_t n = std::max(view.value().highest(), highestNote) + 1;; ++n) {
        const auto s = platform::placeNewFile(tmp, entryPath(n), naming);
        if (s.ok()) return n;
        const std::string& code = s.error().code;
        if (code == "io.exists") continue;  // another program's withdrawal has this number
        if (code == "io.no_exclusive_rename") {
            std::string why;
            const int made = createAndFill(entryPath(n), text, why);
            if (made == 1) continue;
            discard();
            if (made == 0) return n;
            return R(notStored(why));
        }
        discard();
        return R(notStored(reasonOf(s)));  // io.folder_flush: in place and counted by every reader, but not confirmed
    }
}

Result<std::int64_t> ConsentWithdrawals::withdraw(const Withdrawal& w, std::int64_t highestNote) {
    auto n = add(w, highestNote);
    std::lock_guard<std::mutex> l(m_);
    if (n.ok()) {
        std::erase_if(notStored_, [&](const WithdrawalsView::NotStored& e) { return coversAtLeast(w, e.withdrawal); });
        return n;
    }
    notStored_.push_back({w, ++order_});
    return n;
}

bool ConsentWithdrawals::holdsUnstored() const {
    std::lock_guard<std::mutex> l(m_);
    return !notStored_.empty();
}

Result<std::int64_t> ConsentWithdrawals::noteForNewConsent(std::int64_t highestNote, std::optional<std::int64_t> atYes) {
    auto view = read();
    if (!view.ok()) return Result<std::int64_t>(view.error());
    if (highestNote <= view.value().highest()) return atYes.value_or(view.value().highest());
    const auto closing = add(Withdrawal::all("program"), highestNote);
    // A withdrawal that came after the yes stays the later one: the closing entry must not put the consent behind it.
    if (closing.ok() && atYes && (*atYes < view.value().highest() || closing.value() != highestNote + 1)) return *atYes;
    return closing;
}

void ConsentWithdrawals::rememberYes(const ConsentSubject& s, std::optional<std::uint64_t> order) {
    std::lock_guard<std::mutex> l(m_);
    if (notStored_.empty()) return;
    std::uint64_t& yes = yes_[wayOf(s)];
    yes = std::max(yes, order ? *order : ++order_);
}

}  // namespace mg::ws
