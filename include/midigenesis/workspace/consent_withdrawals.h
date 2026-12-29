#pragma once
// The record of withdrawn consents (MG-4365). Contracts: specs/4365-mg-4365-withdrawn-consent-stays-withdrawn/contracts/
// withdrawal-record.md (the files) and consent-rule.md (when a consent counts). One numbered file per withdrawal in the
// folder consent-withdrawals beside the shared consent file. Entries are only ever added: no program changes or removes
// one, so no older state that another program writes can bring a withdrawn consent back. A consent notes the last number
// when it is given (`after`) and counts only while no later entry covers it; whatever can't be decided counts as "no".
// Entries hold no key, account, song name or path. Part of mg_core: no Qt, no network.
#include <cstdint>
#include <filesystem>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/platform.h"
#include "midigenesis/core/result.h"
#include "midigenesis/workspace/utc_time.h"

namespace mg::ws {

inline constexpr const char* kWithdrawalSchema = "mg.consent.withdrawal/1";
inline constexpr const char* kWithdrawalsFolderName = "consent-withdrawals";
// The folder can't be listed: no consent counts. Nothing was stored: the withdrawal holds in this program only.
inline constexpr const char* kWithdrawalsUnreadable = "ws.consent.withdrawals_unreadable";
inline constexpr const char* kWithdrawalNotStored = "ws.consent.withdrawal_not_stored";
// `why` for the person whose request was refused for it: that nothing was sent, and what to do.
inline std::string withNothingSent(const Error& why) {
    return why.message + (why.code == kWithdrawalsUnreadable ? ". Nothing was sent. Make the folder readable again, then try once more" : "; nothing was sent");
}

struct Withdrawal {
    enum class Covers { All, ClaudeCode, Provider };
    Covers covers = Covers::All;
    std::string provider, destination, model;  // only with Provider: the same values as in the consent
    std::string actor = "studio";              // studio | cli | program (a closed gap)

    static Withdrawal all(std::string actor) { return {Covers::All, {}, {}, {}, std::move(actor)}; }
    static Withdrawal claudeCode(std::string actor) { return {Covers::ClaudeCode, {}, {}, {}, std::move(actor)}; }
    static Withdrawal of(std::string provider, std::string destination, std::string model, std::string actor) {
        return {Covers::Provider, std::move(provider), std::move(destination), std::move(model), std::move(actor)};
    }
};

// What a consent lets out. `way` tells one consent from another of the same kind (a song, a batch); it is kept in memory
// only, for a withdrawal that could not be stored.
struct ConsentSubject {
    enum class Kind {
        Provider,     // "always" or "this session" for provider, address and model
        ClaudeApi,    // an AI verb of one song, or a song batch, over the Claude API: builds on the Claude consent of its model
        ClaudeCode,   // one song, or a song batch, over Claude Code
        SendsNothing  // mock and replay of the command line
    };
    Kind kind = Kind::Provider;
    std::string provider, destination, model;
    std::string way;

    static ConsentSubject providerGrant(std::string provider, std::string destination, std::string model);
    static ConsentSubject claudeApi(std::string model, std::string way) { return {Kind::ClaudeApi, {}, {}, std::move(model), std::move(way)}; }
    static ConsentSubject claudeCode(std::string way) { return {Kind::ClaudeCode, {}, {}, {}, std::move(way)}; }
    static ConsentSubject sendsNothing(std::string way) { return {Kind::SendsNothing, {}, {}, {}, std::move(way)}; }
};

// The table of consent-rule.md: which withdrawal covers which consent.
bool covers(const Withdrawal& w, const ConsentSubject& s);

enum class ConsentStanding {
    Counts,
    TakenBack,  // a later withdrawal covers it
    InDoubt     // it can't be known: entries are gone, missing or damaged; it does not count, and the person is asked
};

// MG-5303: the moment of a person's yes, for one that is stored later (connecting asks for the model list in between).
struct YesMoment {
    std::int64_t highest = 0;  // the last entry there was
    std::uint64_t order = 0;   // the same for withdrawals that could not be stored: this program's own count
};

// The record as it was found at one moment.
class WithdrawalsView {
public:
    std::int64_t highest() const { return entries_.empty() ? 0 : entries_.rbegin()->first; }
    // `after`: the note of the consent (0 = none: given before every withdrawal). `highestNote`: the highest note of all
    // consents in the same file; above highest() means that entries are gone, and then none of that file counts.
    ConsentStanding standing(const ConsentSubject& s, std::int64_t after, std::int64_t highestNote = 0) const;
    YesMoment moment() const { return {highest(), order_}; }
    // Whether a yes of that moment would still count: TakenBack when a withdrawal that covers `s` came later, stored or not.
    ConsentStanding since(const ConsentSubject& s, const YesMoment& yes) const;

private:
    friend class ConsentWithdrawals;
    struct NotStored {
        Withdrawal withdrawal;
        std::uint64_t order = 0;
    };
    std::map<std::int64_t, std::optional<Withdrawal>> entries_;  // nullopt: an entry that does not read
    std::vector<NotStored> notStored_;
    std::map<std::string, std::uint64_t> yes_;  // way -> when this program last got a yes for it
    std::uint64_t order_ = 0;
    ConsentStanding entriesAfter(const ConsentSubject& s, std::int64_t after, bool doubt) const;
};

class ConsentWithdrawals {
public:
    explicit ConsentWithdrawals(std::filesystem::path folder) : folder_(std::move(folder)) {}
    // The one object of this program for the consent place of `consentStoreFile` (consent-store.json): what could not be
    // stored holds for every reader in this program.
    static std::shared_ptr<ConsentWithdrawals> at(const std::filesystem::path& consentStoreFile);

    const std::filesystem::path& folder() const { return folder_; }

    // Lists the folder now. No folder: no withdrawal. Error: ws.consent.withdrawals_unreadable.
    Result<WithdrawalsView> read() const;
    Result<YesMoment> yesNow() const;  // read(), for a yes that is given now

    // Stores a withdrawal as the next entry; no lock is used and none is waited for. `highestNote`: the highest note of the
    // consents in the shared file, so that a number of a lost entry is not used again. Returns the entry's number once it is
    // safely on the disk. Error: ws.consent.withdrawal_not_stored; the withdrawal then holds in this program, for what it
    // covers, until rememberYes() for a way or until it is stored.
    Result<std::int64_t> withdraw(const Withdrawal& w, std::int64_t highestNote = 0);

    // A withdrawal that could not be stored still holds in this program only.
    bool holdsUnstored() const;

    // The note for a consent: the highest number there is, or was at the person's yes (`atYes`), when the consent had to wait
    // since then: a withdrawal of that time is later than the yes. When `highestNote` (of the same file) is
    // above it, entries are gone: the gap is closed first with an entry of the program that covers everything before; the note is
    // that entry's number, or still `atYes` when a withdrawal came after the yes, and then the consent does not count.
    // Errors: ws.consent.withdrawals_unreadable, ws.consent.withdrawal_not_stored; the consent must then not be stored.
    Result<std::int64_t> noteForNewConsent(std::int64_t highestNote = 0, std::optional<std::int64_t> atYes = std::nullopt);

    // A new yes was given and stored (or remembered) in this program: a withdrawal that could not be stored no longer
    // holds for this one way. `order`: that of an earlier moment of the yes; a withdrawal since then goes on holding.
    void rememberYes(const ConsentSubject& s, std::optional<std::uint64_t> order = std::nullopt);

    // Test switches: placeNewFile's switches for the naming step, and a folder that can't be listed. No product caller.
    struct TestSwitches {
        platform::SaveOptions naming;
        bool cannotList = false;
    };
    void setTestSwitches(TestSwitches t);
    // A restart of the program: what could not be stored is forgotten. Tests only.
    static void forgetAllForTest();

private:
    Result<std::int64_t> add(const Withdrawal& w, std::int64_t highestNote);
    std::optional<Withdrawal> readEntry(std::int64_t number, const std::filesystem::directory_entry& file) const;
    std::filesystem::path entryPath(std::int64_t number) const;

    std::filesystem::path folder_;
    mutable std::mutex m_;
    // Entries already read; they never change. Time and size are looked at all the same: when somebody deleted the folder by
    // hand, a number can come again with other words.
    struct Known {
        std::filesystem::file_time_type written;
        std::uintmax_t size = 0;
        Withdrawal withdrawal;
    };
    mutable std::map<std::int64_t, Known> known_;
    std::vector<WithdrawalsView::NotStored> notStored_;
    std::map<std::string, std::uint64_t> yes_;
    std::uint64_t order_ = 0;
    TestSwitches test_;
};

}  // namespace mg::ws
