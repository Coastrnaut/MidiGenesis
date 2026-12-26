// MG-4756: another program that changes the key ring at the same moment, and a vault in memory. No key store of the
// machine is opened; the record is a file in the test's own folder.
#pragma once

#include <algorithm>
#include <atomic>
#include <chrono>
#include <map>
#include <mutex>
#include <optional>
#include <set>
#include <string>
#include <thread>

#include "midigenesis/ai/key_ring.h"

namespace mgtest {

// Upper and lower case are one name, as in the Windows Credential Manager.
struct AnyCase {
    bool operator()(const std::string& a, const std::string& b) const {
        const auto lower = [](char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c; };
        return std::lexicographical_compare(a.begin(), a.end(), b.begin(), b.end(), [&](char x, char y) { return lower(x) < lower(y); });
    }
};

class MemoryVault : public mg::ai::KeyVault {
public:
    std::atomic<bool> unreadable{false};  // MG-4683: something is stored, but this program cannot read it
    std::atomic<bool> failPut{false}, failRemove{false};
    std::atomic<int> putsLeft{1000};  // the store refuses after this many
    // MG-4683: the store cannot be asked; it reports a fault although it stored or deleted; it says "nothing deleted".
    std::atomic<bool> silent{false}, faultAfterPut{false}, faultAfterRemove{false}, deletesNothing{false};
    std::atomic<int> puts{0};
    void place(const std::string& label, const std::string& value) {  // as if another program had stored it
        std::lock_guard<std::mutex> g(m_);
        keys_[label] = value;
    }
    mg::Status put(const std::string& label, const std::string& secret) override {
        auto v = mg::ai::validateKeySecret(secret);
        if (!v.ok()) return v.error();
        if (failPut || putsLeft-- <= 0) return mg::Status::fail("cred.write_failed", "planted: the store refused");
        std::lock_guard<std::mutex> g(m_);
        keys_[label] = v.value();
        ++puts;
        return faultAfterPut ? mg::Status::fail("cred.write_failed", "planted: stored, but a fault was reported") : mg::okStatus();
    }
    mg::Result<bool> remove(const std::string& label) override {
        if (failRemove) return mg::Result<bool>::fail("cred.delete_failed", "planted: the store refused");
        std::lock_guard<std::mutex> g(m_);
        if (deletesNothing) return false;
        const bool gone = keys_.erase(label) > 0;
        if (faultAfterRemove) return mg::Result<bool>::fail("cred.delete_failed", "planted: deleted, but a fault was reported");
        return gone;
    }
    bool has(const std::string& label) const override { return mg::ai::validateKeySecret(text(label)).ok(); }
    mg::Result<bool> stored(const std::string& label) const override {
        if (silent) return mg::Result<bool>::fail("cred.read_failed", "planted: the store is locked");
        return !text(label).empty();
    }
    bool holdsSecret(const std::string& label, const std::string& secret) const override { return !silent && !unreadable && text(label) == secret; }
    std::optional<bool> holdsMarked(const std::string& label, const std::string& mark) const override {
        const std::string key = text(label);
        if (silent || unreadable || key.empty()) return std::nullopt;
        return mg::ai::keyHasMark(key, mark);
    }
    std::string text(const std::string& label) const {
        std::lock_guard<std::mutex> g(m_);
        const auto it = keys_.find(label);
        return it == keys_.end() ? std::string() : it->second;
    }
    std::set<std::string> labels() const {
        std::lock_guard<std::mutex> g(m_);
        std::set<std::string> s;
        for (const auto& [label, key] : keys_) s.insert(label);
        return s;
    }

private:
    mutable std::mutex m_;
    std::map<std::string, std::string, AnyCase> keys_;
};

inline std::set<std::string> liveLabels(const std::string& record) {
    std::set<std::string> s;
    const auto l = mg::ai::loadKeyRingLedger(record);
    if (l.ok())
        for (const auto& k : l.value().keys)
            if (!k.removed) s.insert(k.label);
    return s;
}

// Another program is in the middle of `change`: it has read the record and holds the lock while `mine` starts. It saves
// when `mine` has ended, or after `hold` when `mine` waits for it, as it should. A program that saves without the lock, or
// from what it read before the lock, loses one of the two changes here. Returns true when the other change was saved.
template <class Mine>
bool whileAnotherProgramChanges(const std::string& record, const mg::ai::KeyRingChange& change, Mine&& mine,
                                std::chrono::milliseconds hold = std::chrono::milliseconds(400)) {
    std::atomic<bool> inside{false}, ended{false}, saved{false};
    std::thread other([&] {
        mg::ai::KeyRingChange held = change;
        held.apply = [&](mg::ai::KeyRingLedger& l) {
            auto s = change.apply(l);
            inside = true;
            const auto end = std::chrono::steady_clock::now() + hold;
            while (!ended && std::chrono::steady_clock::now() < end) std::this_thread::sleep_for(std::chrono::milliseconds(5));
            return s;
        };
        saved = mg::ai::updateKeyRingLedger(record, held).ok();
        inside = true;  // also when the change never ran
    });
    while (!inside) std::this_thread::sleep_for(std::chrono::milliseconds(1));
    mine();
    ended = true;
    other.join();
    return saved;
}

}  // namespace mgtest
