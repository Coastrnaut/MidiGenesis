#pragma once
// MG-5429: the Claude account that pays, as a page has named it. This class alone decides whether it still is the same one, asks the
// person when it isn't, and answers the last check before a request. It holds no key. Without a reader the AI has no Claude account
// (a model on this computer, a compatible server): nothing is compared.
#include <QCoreApplication>
#include <QString>
#include <cstdint>
#include <functional>
#include <string>
#include <utility>

#include "midigenesis/ai/keyfile.h"

namespace mg::gui {

class AccountInUse {
    Q_DECLARE_TR_FUNCTIONS(AccountInUse)
public:
    static constexpr const char* kChangedCode = "ai.account_changed";
    using Read = std::function<mg::ai::PayingAccount()>;  // the account of now, from any thread
    using NameOf = std::function<QString(const std::string& mark)>;  // among the accounts that the studio knows now; "" = none fits
    using Changes = std::function<std::uint64_t()>;  // ruling 639: how often this program has changed the stored key; never the key
    using Ask = std::function<bool(const QString& question)>;  // the window's thread; No is preset

    AccountInUse() = default;
    AccountInUse(Read read, Ask ask, NameOf nameOf = {})
        : read_(std::move(read)), ask_(std::move(ask)), nameOf_(std::move(nameOf)), shown_(mg::ai::shownAccount(read_())) {}
    // Ruling 620: an account named from the stored settings only, before the person presses. Its key is read first by the press
    // (agreed()); until then it has no mark, and its name is the one shown. Ruling 639: a key that was replaced since counts as another
    // account, also under the same name.
    static AccountInUse namedOnly(Read read, Ask ask, NameOf nameOf, std::string name, Changes changes) {
        AccountInUse a;
        a.read_ = std::move(read);
        a.ask_ = std::move(ask);
        a.nameOf_ = std::move(nameOf);
        a.shown_.name = std::move(name);
        a.changes_ = std::move(changes);
        a.changesShown_ = a.changes_();
        a.unread_ = true;
        return a;
    }
    // Only what a song has stored: it can't be compared until agreedWith() puts it beside the account of now.
    static AccountInUse stored(std::string mark) {
        AccountInUse a;
        a.shown_.mark = std::move(mark);
        return a;
    }
    // The account of now, to be compared with one that a song has stored ("" = none, which equals no account).
    AccountInUse agreedWith(std::string mark) const {
        AccountInUse a = *this;
        a.shown_ = {{}, std::move(mark)};
        a.unread_ = false;
        return a;
    }

    const std::string& mark() const { return shown_.mark; }
    bool named() const { return !shown_.mark.empty() || (unread_ && !shown_.name.empty()); }
    // Ruling 620: the press reads the key of an account that was named from the settings only; the same name and an unchanged
    // key keep it, without a question. Another account stays for agreed() to ask about.
    void readAtPress() {
        if (!unread_ || !read_) return;
        const mg::ai::ShownAccount now = mg::ai::shownAccount(read_());
        if (!stillNamed(now)) return;
        shown_ = now;
        unread_ = false;
    }
    // Beside the name of the AI; "" for an AI without a Claude account.
    QString text() const {
        if (!read_) return {};
        return QLatin1Char(' ') + (!named() ? tr("Account: can't be determined.") : tr("Account: %1.").arg(QString::fromStdString(shown_.name)));
    }
    bool canPay() const { return !read_ || !read_().key.empty(); }  // false: the account of now can't be determined
    bool same() const {
        if (!read_) return true;
        if (unread_) {  // ruling 620: the account of that name, with the key it has at the press
            const mg::ai::ShownAccount now = mg::ai::shownAccount(read_());
            return stillNamed(now);
        }
        return mg::ai::sameAccount(shown_.mark, read_());
    }
    // Directly before a request, from any thread.
    Status still() const { return same() ? okStatus() : changed(); }
    // StructuredRequest::keyCheck: the key that leaves is the key of this account. Empty for an AI without a Claude account.
    std::function<Status(const std::string& key)> keyCheck() const {
        if (!read_) return {};
        mg::ai::ShownAccount named = shown_;
        if (unread_)  // ruling 620: read first here, directly before the request
            if (const mg::ai::ShownAccount now = mg::ai::shownAccount(read_()); stillNamed(now)) named = now;
        return [shown = named](const std::string& key) {
            mg::ai::PayingAccount paying{shown.name, key};
            const bool agreed = mg::ai::sameAccount(shown.mark, paying);
            mg::ai::wipeString(paying.key);
            return agreed ? okStatus() : changed();
        };
    }
    // The window's thread. True: the account of now may pay, because it is the same one or the person chose Yes; from then on it is the one
    // compared with. An account that only its mark is known of gets its name from the
    // accounts of now, and `earlier` describes it when none fits. False: `why` ends a sentence.
    bool agreed(QString* why, const QString& earlier = {}) {
        if (!read_) return true;
        const mg::ai::PayingAccount now = read_();
        const bool namedOnly = std::exchange(unread_, false);
        if (namedOnly) {  // ruling 620: the press reads the key of the account that was named
            if (now.key.empty()) {  // no key is stored at all: the connection says so (as canPay() lets it), and nothing is sent
                unread_ = true;
                return true;
            }
            const mg::ai::ShownAccount first = mg::ai::shownAccount(now);
            if (stillNamed(first)) {
                shown_ = first;
                return true;
            }
        }
        if (mg::ai::sameAccount(shown_.mark, now)) {
            shown_.name = now.name;  // a stored mark has none
            return true;
        }
        const mg::ai::ShownAccount next = mg::ai::shownAccount(now);
        if (next.mark.empty()) {
            *why = tr("the Claude account that would pay can't be determined");
            unread_ = namedOnly;
            return false;
        }
        const QString name = QString::fromStdString(next.name);
        QString was = QString::fromStdString(shown_.name);
        if (was.isEmpty() && !shown_.mark.empty() && nameOf_) was = nameOf_(shown_.mark);
        const QString before = shown_.mark.empty() && !(namedOnly && !was.isEmpty()) ? tr("not known") : was.isEmpty() ? earlier : was;
        const QString question = tr("Another Claude account would pay.\n\nBefore: %1\nNow: %2\n\nGo on with the account of now? Nothing is sent before you choose Yes.")
                                     .arg(before, was == name ? tr("%1, with another key").arg(name) : name);
        if (!ask_ || !ask_(question)) {
            *why = tr("you didn't agree that %1 pays").arg(name);
            unread_ = namedOnly;  // the next press names the account from before again
            return false;
        }
        shown_ = next;
        if (same()) return true;
        *why = tr("the Claude account changed again while the question was open");
        return false;
    }

private:
    // `now` was read before this looks at the number, so a key that is replaced in between is noticed.
    bool stillNamed(const mg::ai::ShownAccount& now) const { return !now.mark.empty() && now.name == shown_.name && changes_() == changesShown_; }
    static Status changed() { return Status::fail(kChangedCode, "another Claude account would pay than the one you agreed to; nothing was sent"); }
    Read read_;
    Ask ask_;
    NameOf nameOf_;
    mg::ai::ShownAccount shown_;
    Changes changes_;
    std::uint64_t changesShown_ = 0;
    bool unread_ = false;  // ruling 620: named from the settings; no key was read yet
};

}  // namespace mg::gui
