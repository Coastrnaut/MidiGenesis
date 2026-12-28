// Claude key-ring commands (MG-872): studio keys list|add|remove|caps over the MG-871 key ring. Contract:
// specs/872-mg-872-multi-key-ui-and-cli-key-list-caps-and-rollover/contracts/studio-keys.md. Chore C34 (owner
// 2026-12-07) adds `studio keys import --file PATH`: every key line of a key file becomes its own ring entry.
// Qt-free and network-free: the secure key store, the default ledger path and the clipboard reader come from the host
// (Host::keyRing; midigenesis_ws fills it, midigenesis_studio_core has none and refuses with studio.host.no_key_store).
// A key is read from standard input or the clipboard only, never from the command line, and no output, warning or
// error message carries key text: results show labels and amounts only. The combined cap is never changed here.
// MG-4756: the ledger read by openRing is for early refusals and dry runs. What is saved is made by the shared update on
// the ledger as it is on disk then, so nothing another program saved meanwhile is undone.
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <istream>
#include <iterator>
#include <optional>
#include <string>
#include <system_error>

#include "studio_core.h"

#include "midigenesis/ai/key_ring.h"
#include "midigenesis/ai/keyfile.h"
#include "midigenesis/core/fs.h"

namespace mg::studio {

namespace {

using R = Result<Json>;

constexpr std::size_t kMaxKeyInputBytes = 4096;

std::string argWord(const Json& params, std::size_t i) {
    const Json& a = params["args"];
    if (!a.isArray() || a.size() <= i || !a.asArray()[i].isString()) return {};
    return a.asArray()[i].asString();
}

Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();
}

Json usdJson(std::int64_t micros) { return Json(static_cast<double>(micros) / 1e6); }

// --cap-usd as micro-USD: a positive number of at most one million USD (the ring rules refuse more than 200 USD per
// key without the owner flag).
Result<std::int64_t> capMicrosOf(const Json& v) {
    if (!v.isNumber()) return Result<std::int64_t>::fail("keyring.cap_invalid", "--cap-usd must be a number of US dollars");
    const double d = v.asDouble();
    if (!std::isfinite(d) || d <= 0.0 || d > 1'000'000.0)
        return Result<std::int64_t>::fail("keyring.cap_invalid", "--cap-usd must be more than 0 and at most 1000000 US dollars");
    return static_cast<std::int64_t>(std::llround(d * 1e6));
}

struct Ring {
    KeyRingAccess access;
    std::string ledgerPath;
    ai::KeyRingLedger ledger;
};

// MG-4831: with a test's store only a record inside the test's own folder is opened, never the person's, also not by
// `..`, a link or another spelling. Nothing is read from the refused file.
Status testRecordOnly(const KeyRingAccess& a, const std::string& ledger) {
    namespace fs = std::filesystem;
    if (a.testNotice.empty()) return okStatus();
    std::error_code ec;
    const auto real = [&ec](const std::string& path) {
        const fs::path absolute = ec ? fs::path() : fs::absolute(pathFromUtf8(path), ec);
        return ec ? fs::path() : fs::weakly_canonical(absolute, ec);
    };
    fs::path folder = real(a.testFolder);
    const fs::path file = real(ledger), person = a.personRecord.empty() ? fs::path() : real(a.personRecord);
    if (!folder.empty() && !folder.has_filename()) folder = folder.parent_path();  // "folder/" is "folder"
    const bool inside = !ec && !a.testFolder.empty() && file != folder &&
                        std::mismatch(folder.begin(), folder.end(), file.begin(), file.end()).first == folder.end();
    std::error_code gone;  // a file that isn't there is no second name of the person's record
    if (inside && file != person && (person.empty() || !fs::equivalent(file, person, gone))) return okStatus();
    return Status::fail("keyring.test_record_only",
                        "this is a test key store: it works only with a key-ring record inside the test's own folder, so the record was not opened. "
                        "To use your own keys, remove MIDIGENESIS_KEYRING_TEST_PREFIX from the environment");
}

// `readOnly`: keys list on a host without a key store reads an explicit --ledger file (every credential_present false).
Result<Ring> openRing(Invocation& inv, bool readOnly = false) {
    Ring r;
    if (!inv.host || !inv.host->keyRing) {
        if (readOnly && inv.params["ledger"].isString()) {
            inv.warnings.push_back("this host has no secure key store: credential_present is false for every key");
        } else {
            return Result<Ring>::fail("studio.host.no_key_store", "this host has no secure key store; manage Claude keys with midigenesis_ws");
        }
    } else {
        auto a = inv.host->keyRing();
        if (!a.ok()) return a.error();
        r.access = std::move(a).take();
        if (!r.access.vault) return Result<Ring>::fail("studio.host.no_key_store", "no secure key store is available on this computer");
        if (!r.access.testNotice.empty()) inv.warnings.push_back(r.access.testNotice);
    }
    r.ledgerPath = inv.params["ledger"].isString() ? inv.params["ledger"].asString() : r.access.defaultLedger;
    if (r.ledgerPath.empty()) return Result<Ring>::fail("studio.host.no_key_store", "no key-ring ledger location is known; give --ledger FILE");
    if (auto s = testRecordOnly(r.access, r.ledgerPath); !s.ok()) return s.error();
    auto l = ai::loadKeyRingLedger(r.ledgerPath);
    if (!l.ok()) return l.error();
    r.ledger = std::move(l).take();
    return r;
}

ai::HasCredential hasOf(const Ring& r) {
    auto vault = r.access.vault;
    return [vault](const std::string& label) { return vault && vault->has(label); };
}

void wipe(std::string& s) {
    std::fill(s.begin(), s.end(), 'x');
    s.clear();
}

// ---------------- commands ----------------
R cmdKeysList(Invocation& inv) {
    auto ring = openRing(inv, true);
    if (!ring.ok()) return ring.error();
    if (ring->access.vault)
        for (auto& notice : ai::leftoverKeyNotices(ring->ledger, *ring->access.vault)) inv.warnings.push_back(std::move(notice));
    return ai::keyRingView(ring->ledger, hasOf(ring.value()));
}

Result<std::string> readKeyInput(Invocation& inv, const Ring& ring, const std::string& from) {
    std::string text;
    if (from == "stdin") {
        if (!inv.in) return Result<std::string>::fail("studio.io.key_input", "standard input is not available to read the key from");
        char buf[512];
        while (text.size() <= kMaxKeyInputBytes && inv.in->read(buf, sizeof buf), inv.in->gcount() > 0)
            text.append(buf, static_cast<std::size_t>(inv.in->gcount()));
    } else {
        if (!ring.access.readClipboard) return Result<std::string>::fail("studio.io.key_input", "this host cannot read the clipboard");
        auto c = ring.access.readClipboard();
        if (!c.ok()) return Result<std::string>::fail("studio.io.key_input", "the clipboard could not be read");
        text = std::move(c).take();
    }
    if (text.size() > kMaxKeyInputBytes) {
        wipe(text);
        return Result<std::string>::fail("cred.too_long", "the API key is too long to be valid");
    }
    return text;
}

R cmdKeysAdd(Invocation& inv) {
    const std::string label = argWord(inv.params, 0);
    if (auto s = ai::validateKeyLabel(label); !s.ok()) return s.error();
    const std::string from = inv.params["key_from"].asString();
    if (from != "stdin" && from != "clipboard")
        return R::fail("studio.usage.key_from", "give --key-from stdin or --key-from clipboard; a key is never taken from the command line");
    std::int64_t cap = ai::kDefaultKeyCapMicros;
    if (inv.params.contains("cap_usd")) {
        auto c = capMicrosOf(inv.params["cap_usd"]);
        if (!c.ok()) return c.error();
        cap = c.value();
    }
    const bool ownerOverride = inv.params["owner_override"].isBool() && inv.params["owner_override"].asBool();
    auto ring = openRing(inv);
    if (!ring.ok()) return ring.error();
    // Every ring rule on a copy first: nothing is stored when the ring refuses the key.
    ai::KeyRingLedger next = ring->ledger;
    if (auto s = ai::addKey(next, label, cap, ownerOverride); !s.ok()) return s.error();
    auto input = readKeyInput(inv, ring.value(), from);
    if (!input.ok()) return input.error();
    std::string secret = std::move(input).take();
    auto valid = ai::validateKeySecret(secret);
    wipe(secret);
    if (!valid.ok()) return valid.error();
    std::string key = std::move(valid).take();
    if (!inv.dryRun) {
        auto saved = ai::addKeyToRing(ring->ledgerPath, *ring->access.vault, label, key, cap, ownerOverride);
        wipe(key);
        if (!saved.ok()) return saved.error();
        if (saved->alreadyStored) inv.warnings.push_back(ai::alreadyStoredNotice(label));
        next = std::move(saved->ledger);
    } else {
        const auto free = ai::askStore(*ring->access.vault, label, key);
        wipe(key);
        if (!free.ok()) return free.error();
        inv.warnings.push_back("dry run: the key was checked but neither stored nor added to the ring");
    }
    Json j = Json::object();
    j["label"] = label;
    j["cap_usd"] = usdJson(cap);
    j["active"] = next.active;
    j["stored"] = !inv.dryRun;
    return j;
}

R cmdKeysRemove(Invocation& inv) {
    const std::string label = argWord(inv.params, 0);
    if (auto s = ai::validateKeyLabel(label); !s.ok()) return s.error();
    auto ring = openRing(inv);
    if (!ring.ok()) return ring.error();
    const ai::RingKey* k = ring->ledger.find(label);
    if (!k || k->removed) return R::fail("keyring.unknown_label", "no key with this label is in the ring");
    if (inv.dryRun) {
        if (const std::string question = ai::removalQuestion(ring->ledger, label); !question.empty()) inv.warnings.push_back(question);
        inv.warnings.push_back("dry run: nothing was removed");
        Json j = Json::object();
        j["label"] = label;
        j["removed"] = false;
        j["active"] = ring->ledger.active;
        return j;
    }
    ai::KeyRingUpdateOptions options;
    options.save.failAt = ring->access.failRemovalSave;
    ai::KeyRingSession session(ring->ledger, ai::keyRingStore(ring->ledgerPath, options));
    session.setCredentialCheck(hasOf(ring.value()));
    std::string told;  // MG-4683: whether the stored key was deleted or kept
    const auto s = session.removeKey(label, *ring->access.vault, &told, inv.params["confirm_delete"].asBool(false));
    if (!s.ok() && s.error().code == "keyring.confirm_delete")  // MG-4683: said before anything is deleted
        return R::fail(s.error().code, s.error().message + "; nothing was changed. To do it, add --confirm-delete");
    if (!s.ok()) return s.error();
    if (!told.empty()) inv.warnings.push_back(told);
    for (const auto& n : session.notices()) inv.warnings.push_back(n.text);
    Json j = Json::object();
    j["label"] = label;
    j["removed"] = true;
    j["active"] = session.activeLabel();
    return j;
}

R cmdKeysCaps(Invocation& inv) {
    if (inv.params.contains("combined_usd"))
        return R::fail("studio.keys.combined_cap_fixed",
                       "the combined cap of " + ai::formatMicrosUsd(ai::kCombinedCapMicros) +
                           " (key-ring spent + reserved only; hard stop " + ai::kKeyRingHardStopText + ") is fixed by the owner and is never changed here");
    const std::string label = argWord(inv.params, 0);
    if (auto s = ai::validateKeyLabel(label); !s.ok()) return s.error();
    const bool clear = inv.params["clear_exhausted"].isBool() && inv.params["clear_exhausted"].asBool();
    if (!inv.params.contains("cap_usd") && !clear) return R::fail("studio.usage.caps", "give --cap-usd N, --clear-exhausted or both");
    std::optional<std::int64_t> cap;
    if (inv.params.contains("cap_usd")) {
        auto c = capMicrosOf(inv.params["cap_usd"]);
        if (!c.ok()) return c.error();
        cap = c.value();
    }
    const bool ownerOverride = inv.params["owner_override"].isBool() && inv.params["owner_override"].asBool();
    auto ring = openRing(inv);
    if (!ring.ok()) return ring.error();
    ai::KeyRingChange change;
    change.apply = [&](ai::KeyRingLedger& l) -> Status {
        if (cap)
            if (auto s = ai::setCap(l, label, *cap, ownerOverride); !s.ok()) return s;
        return clear ? ai::clearExhausted(l, label) : okStatus();
    };
    ai::KeyRingLedger next = ring->ledger;
    if (!inv.dryRun) {
        auto saved = ai::updateKeyRingLedger(ring->ledgerPath, change);
        if (!saved.ok()) return saved.error();
        next = std::move(saved).take();
    } else {
        if (auto s = change.apply(next); !s.ok()) return s.error();
        inv.warnings.push_back("dry run: the ledger was not changed");
    }
    const ai::RingKey* k = next.find(label);
    Json j = Json::object();
    j["label"] = label;
    j["cap_usd"] = usdJson(k ? k->capMicros : 0);
    j["exhausted"] = k && k->exhausted;
    return j;
}

// ---------------- MG-3528: keys terms ----------------
// Records the provider terms of one key (version or date, where they were read). Needs no key store: only the ledger is
// written. The values are typed by the person; a key-shaped value is refused and never echoed.
R cmdKeysTerms(Invocation& inv) {
    const std::string label = argWord(inv.params, 0);
    if (auto s = ai::validateKeyLabel(label); !s.ok()) return s.error();
    if (!inv.params["version"].isString() || !inv.params["source"].isString())
        return R::fail("studio.usage.terms", "give --version TEXT (the terms version or date) and --source TEXT (where they were read)");
    auto ring = openRing(inv, true);
    if (!ring.ok()) return ring.error();
    ai::KeyRingSession session(ring->ledger, inv.dryRun ? ai::KeyRingStore{} : ai::keyRingStore(ring->ledgerPath));
    if (auto s = session.recordTerms(label, inv.params["version"].asString(), inv.params["source"].asString()); !s.ok()) return s.error();
    if (inv.dryRun) inv.warnings.push_back("dry run: the ledger was not changed");
    const ai::KeyRingLedger saved = session.snapshot();  // kept: find() points into it
    const ai::RingKey* k = saved.find(label);
    Json t = Json::object();
    t["version"] = k->terms->version;
    t["source"] = k->terms->source;
    t["recorded_at"] = k->terms->recordedAt;
    Json j = Json::object();
    j["label"] = label;
    j["terms"] = t;
    return j;
}

// ---------------- chore C34: keys import ----------------
// One key per line. Accepted lines: a bare key, "email key" or "email,key" (the MG-169 key-file one-line form); an
// e-mail line on its own (the block form's first line), blank lines and '#' comments carry no key and are passed over.
// Anything else is refused by line number only: neither the line nor any part of it is ever echoed.
struct ImportLine {
    int line = 0;
    std::string key;   // empty: no key on this line
    std::string code;  // refusal code, empty when the line is fine
};

std::vector<ImportLine> parseImportFile(std::string& text) {
    std::vector<ImportLine> out;
    if (text.size() >= 3 && static_cast<unsigned char>(text[0]) == 0xEF && static_cast<unsigned char>(text[1]) == 0xBB &&
        static_cast<unsigned char>(text[2]) == 0xBF)
        text.erase(0, 3);
    int lineNo = 0;
    std::size_t pos = 0;
    while (pos <= text.size()) {
        const std::size_t nl = text.find('\n', pos);
        std::string_view raw(text.data() + pos, (nl == std::string::npos ? text.size() : nl) - pos);
        pos = nl == std::string::npos ? text.size() + 1 : nl + 1;
        ++lineNo;
        while (!raw.empty() && (raw.back() == '\r' || raw.back() == ' ' || raw.back() == '\t')) raw.remove_suffix(1);
        while (!raw.empty() && (raw.front() == ' ' || raw.front() == '\t')) raw.remove_prefix(1);
        if (raw.empty() || raw.front() == '#') continue;
        std::vector<std::string_view> tokens;
        std::size_t i = 0;
        while (i < raw.size()) {
            while (i < raw.size() && (raw[i] == ' ' || raw[i] == '\t' || raw[i] == ',')) ++i;
            const std::size_t b = i;
            while (i < raw.size() && raw[i] != ' ' && raw[i] != '\t' && raw[i] != ',') ++i;
            if (i > b) tokens.push_back(raw.substr(b, i - b));
        }
        std::vector<std::string_view> keys;
        bool email = false;
        for (auto t : tokens) {
            if (ai::looksLikeEmail(t)) email = true;
            else keys.push_back(t);
        }
        ImportLine l;
        l.line = lineNo;
        if (keys.empty() && email) continue;  // an e-mail line of the block form
        if (keys.size() != 1) {
            l.code = "keyring.import_malformed_line";
        } else if (auto v = ai::validateKeySecret(keys.front()); !v.ok()) {
            l.code = v.error().code;
        } else {
            l.key = std::move(v).take();
        }
        out.push_back(std::move(l));
    }
    return out;
}

R cmdKeysImport(Invocation& inv) {
    const std::string file = inv.params["file"].asString();
    if (file.empty()) return R::fail("studio.usage.file", "give --file PATH: the key file to import (it is only read, never changed)");
    const std::string prefix = inv.params["label_prefix"].isString() ? inv.params["label_prefix"].asString() : std::string("key");
    if (auto s = ai::validateKeyLabel(prefix + "-1"); !s.ok() || prefix.size() > 24)
        return R::fail("keyring.bad_label", "--label-prefix must be 1-24 characters A-Z a-z 0-9 . _ - and not start with sk-");
    std::int64_t cap = ai::kDefaultKeyCapMicros;
    if (inv.params.contains("cap_usd")) {
        auto c = capMicrosOf(inv.params["cap_usd"]);
        if (!c.ok()) return c.error();
        cap = c.value();
    }
    const bool ownerOverride = inv.params["owner_override"].isBool() && inv.params["owner_override"].asBool();
    // Read only: opened for input, never written, moved or deleted. Checked before the key store, so a missing file is
    // studio.io.key_file on every host.
    std::string text;
    {
        std::error_code ec;
        const auto path = pathFromUtf8(file);
        if (!std::filesystem::is_regular_file(path, ec)) return R::fail("studio.io.key_file", "the key file does not exist or is not a file");
        const auto size = std::filesystem::file_size(path, ec);
        if (ec) return R::fail("studio.io.key_file", "the key file could not be read");
        if (size > ai::kMaxKeyFileBytes) return R::fail("studio.io.key_file", "the key file is larger than 64 KiB");
        std::ifstream in(path, std::ios::binary);
        if (!in) return R::fail("studio.io.key_file", "the key file could not be read");
        text.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    }
    std::vector<ImportLine> lines = parseImportFile(text);
    wipe(text);
    auto ring = openRing(inv);
    if (!ring.ok()) {
        for (auto& l : lines) ai::wipeString(l.key);
        return ring.error();
    }
    Json imported = Json::array(), skipped = Json::array(), refused = Json::array();
    std::vector<ai::StoredCredential> toStore;
    ai::KeyVault& vault = *ring->access.vault;
    // Free labels, duplicates and the ring limit are judged on the ledger the import is saved to. MG-4683: a label is free
    // when the store holds nothing under it either; a key that is stored already keeps its label.
    ai::KeyRingChange change;
    change.apply = [&](ai::KeyRingLedger& next) -> Status {
        // The store is asked about at most 64 names: the one that holds this key, or else the first free one.
        auto labelFor = [&](const std::string& key) -> Result<std::string> {
            constexpr int kNamesAsked = 64;
            std::optional<Result<std::string>> first;
            std::string l;
            for (int n = 1, asked = 0; asked < kNamesAsked; ++n) {
                l = prefix + "-" + std::to_string(n);
                if (next.findAnyCase(l)) continue;
                ++asked;
                if (vault.holdsSecret(l, key)) return l;
                if (first) continue;
                if (const auto there = ai::askStore(vault, l, key); there.ok()) first = l;
                else if (there.error().code != "keyring.label_stored") first = Result<std::string>::fail(there.error().code, there.error().message + "; nothing was changed");
            }
            if (first) return *first;
            return Result<std::string>::fail("keyring.no_free_label",
                                             "no label up to \"" + l + "\" is free: another key is stored under each of the " + std::to_string(kNamesAsked) +
                                                 " labels that were tried, or one that could not be compared with yours. Give another --label-prefix; nothing was changed");
        };
        for (auto& l : lines) {
            if (!l.code.empty()) {
                Json r = Json::object();
                r["line"] = l.line;
                r["code"] = l.code;
                refused.push(r);
                continue;
            }
            if (l.key.empty()) continue;
            std::string dupOf;
            for (const auto& k : next.keys)
                if (!k.removed && ring->access.vault->holdsSecret(k.label, l.key)) dupOf = k.label;
            for (std::size_t i = 0; dupOf.empty() && i < toStore.size(); ++i)
                if (toStore[i].secret == l.key) dupOf = toStore[i].label;
            if (!dupOf.empty()) {
                Json r = Json::object();
                r["line"] = l.line;
                r["duplicate_of"] = dupOf;
                skipped.push(r);
                ai::wipeString(l.key);
                continue;
            }
            auto chosen = labelFor(l.key);
            if (!chosen.ok()) return chosen.error();
            const std::string label = std::move(chosen).take();
            if (auto s = ai::addKey(next, label, cap, ownerOverride); !s.ok()) {
                Json r = Json::object();
                r["line"] = l.line;
                r["code"] = s.error().code;
                refused.push(r);
                ai::wipeString(l.key);
                continue;
            }
            next.find(label)->mark = ai::makeKeyMark(l.key);
            Json r = Json::object();
            r["line"] = l.line;
            r["label"] = label;
            r["cap_usd"] = usdJson(cap);
            imported.push(r);
            toStore.push_back({label, l.key});
            ai::wipeString(l.key);
        }
        return okStatus();
    };
    std::vector<ai::StoredCredential> stored;
    change.credential = [&]() -> Status {
        for (const auto& [label, key] : toStore)
            if (auto put = ai::storeNewCredential(vault, label, key, stored); !put.ok()) return put;
        return okStatus();
    };
    change.takeBack = [&] { ai::takeBackCredentials(vault, stored); };  // nothing half imported
    change.tell = [&](bool putBack) { return putBack ? ai::stillStoredText(vault, stored) : ai::stillListedText(vault, toStore, stored); };
    auto wipeAll = [&]() {
        for (auto& l : lines) ai::wipeString(l.key);
        for (auto& [label, key] : toStore) ai::wipeString(key);
        for (auto& s : stored) ai::wipeString(s.secret);
    };
    ai::KeyRingLedger next = ring->ledger;
    const bool anyKey = std::any_of(lines.begin(), lines.end(), [](const ImportLine& l) { return !l.key.empty(); });
    if (!inv.dryRun && anyKey) {
        auto saved = ai::updateKeyRingLedger(ring->ledgerPath, change);
        if (!saved.ok()) {
            wipeAll();
            if (saved.error().code == "keyring.ledger_unconfirmed") return R::fail(saved.error().code, saved.error().message + "; the imported keys are stored");
            return saved.error();
        }
        next = std::move(saved).take();
        for (const auto& [label, key] : toStore)
            if (std::none_of(stored.begin(), stored.end(), [&label = label](const auto& s) { return s.label == label; })) inv.warnings.push_back(ai::alreadyStoredNotice(label));
    } else {
        if (auto s = change.apply(next); !s.ok()) {
            wipeAll();
            return s.error();
        }
        if (inv.dryRun) inv.warnings.push_back("dry run: the keys were checked but neither stored nor added to the ring");
    }
    wipeAll();
    for (const auto& r : refused.asArray())
        inv.warnings.push_back("line " + std::to_string(r["line"].asInt()) + " refused (" + r["code"].asString() + ")");
    Json j = Json::object();
    j["imported"] = imported;
    j["skipped_duplicate"] = skipped;
    j["refused"] = refused;
    Json counts = Json::object();
    counts["imported"] = static_cast<std::int64_t>(imported.size());
    counts["skipped_duplicate"] = static_cast<std::int64_t>(skipped.size());
    counts["refused"] = static_cast<std::int64_t>(refused.size());
    j["counts"] = counts;
    j["active"] = next.active;
    j["stored"] = !inv.dryRun && !toStore.empty();
    return j;
}

CatalogInfo info(const char* params, const char* output, const char* side, std::vector<CatalogExample> examples) {
    CatalogInfo c;
    c.params = schemaOf(params);
    c.output = schemaOf(output);
    c.sideEffect = side;
    c.baseRevision = "none";
    c.examples = std::move(examples);
    return c;
}

CommandRow row(std::string name, std::string summary, std::vector<int> codes, Handler h, CatalogInfo c) {
    CommandRow r;
    r.name = std::move(name);
    r.summary = std::move(summary);
    r.exitCodes = std::move(codes);
    r.handler = std::move(h);
    r.catalog = std::move(c);
    r.songOptional = true;  // the key ring is machine-wide, never part of a song
    return r;
}

constexpr const char* kLabelArgs =
    R"J("args": {"type": "array", "minItems": 1, "maxItems": 1, "items": {"type": "string", "minLength": 1, "maxLength": 32},
        "description": "the key label (1-32 characters A-Z a-z 0-9 . _ -, not starting with sk-)"})J";
constexpr const char* kLedgerProp =
    R"J("ledger": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "key-ring ledger file (default: the studio ledger)"})J";

std::string obj(std::initializer_list<const char*> props, const char* required) {
    std::string s = R"J({"type": "object", "additionalProperties": false, )J";
    if (required) s += std::string(R"J("required": )J") + required + ", ";
    s += R"J("properties": {)J";
    bool first = true;
    for (const char* p : props) {
        s += (first ? "" : ", ") + std::string(p);
        first = false;
    }
    return s + "}}";
}

}  // namespace

void addKeysCommands(Registry& r) {
    static const std::string listParams = obj({kLedgerProp}, nullptr);
    static const std::string addParams = obj(
        {kLabelArgs,
         R"J("key_from": {"type": "string", "enum": ["stdin", "clipboard"], "description": "where the key is read from; never the command line"})J",
         R"J("cap_usd": {"type": "number", "description": "per-key cap in US dollars (default 200; more only with owner_override)"})J",
         R"J("owner_override": {"type": "boolean", "description": "the owner allows a per-key cap above 200 US dollars"})J", kLedgerProp},
        R"J(["args", "key_from"])J");
    static const std::string removeParams = obj(
        {kLabelArgs, R"J("confirm_delete": {"type": "boolean", "description": "remove an entry from an older version although its key is deleted for every ring on this computer"})J",
         kLedgerProp},
        R"J(["args"])J");
    static const std::string capsParams = obj(
        {kLabelArgs, R"J("cap_usd": {"type": "number", "description": "new per-key cap in US dollars"})J",
         R"J("owner_override": {"type": "boolean", "description": "the owner allows a per-key cap above 200 US dollars"})J",
         R"J("clear_exhausted": {"type": "boolean", "description": "clear the credit-exhausted mark of the key (a person action)"})J",
         R"J("combined_usd": {"type": "number", "description": "always refused: the combined cap is fixed"})J", kLedgerProp},
        nullptr);  // no required parameter: --combined-usd is refused before the label is checked
    static const std::string termsParams = obj(
        {kLabelArgs, R"J("version": {"type": "string", "minLength": 1, "maxLength": 200, "description": "the version or date of the provider terms that apply to the key"})J",
         R"J("source": {"type": "string", "minLength": 1, "maxLength": 200, "description": "where the terms were read (a URL or a document name); never key text"})J",
         kLedgerProp},
        R"J(["args", "version", "source"])J");
    static const std::string importParams = obj(
        {R"J("file": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "the key file: one key per line (a bare key, 'email key' or 'email,key'; e-mail lines, blank lines and # comments carry no key); only read, never changed"})J",
         R"J("label_prefix": {"type": "string", "minLength": 1, "maxLength": 24, "description": "labels are PREFIX-1, PREFIX-2, ... (the next free numbers; default key)"})J",
         R"J("cap_usd": {"type": "number", "description": "per-key cap in US dollars for every imported key (default 200; more only with owner_override)"})J",
         R"J("owner_override": {"type": "boolean", "description": "the owner allows a per-key cap above 200 US dollars"})J", kLedgerProp},
        R"J(["file"])J");
    const std::vector<int> readCodes = {0, 1, 2, 3, 4, 7};
    const std::vector<int> writeCodes = {0, 1, 2, 3, 4, 5, 7};
    r.add(row("keys list", "the Claude key ring: labels, caps, spend, the active key and the rollover log (never key text)", readCodes, cmdKeysList,
              info(listParams.c_str(),
                   R"J({"type": "object", "required": ["keys", "active", "combined_cap_usd", "combined_spent_usd", "combined_reserved_usd",
                       "combined_remaining_usd", "rollovers"], "properties": {
                       "keys": {"type": "array", "items": {"type": "object", "required": ["label", "active", "cap_usd", "spent_usd", "reserved_usd",
                           "remaining_usd", "exhausted", "removed", "credential_present"], "properties": {"label": {"type": "string"},
                           "active": {"type": "boolean"}, "cap_usd": {"type": "number"}, "spent_usd": {"type": "number"},
                           "reserved_usd": {"type": "number"}, "remaining_usd": {"type": "number"}, "exhausted": {"type": "boolean"},
                           "removed": {"type": "boolean"}, "credential_present": {"type": "boolean"},
                           "terms": {"type": "object", "description": "MG-3528: the provider terms recorded for the key (version, source, recorded_at); absent when none"}}}},
                       "active": {"type": "string"}, "combined_cap_usd": {"type": "number"}, "combined_spent_usd": {"type": "number"},
                       "combined_reserved_usd": {"type": "number"}, "combined_remaining_usd": {"type": "number"},
                       "rollovers": {"type": "array", "items": {"type": "object"}},
                       "carryovers": {"type": "array", "description": "MG-1377: requests a key refused for credit, one row each; absent when none",
                           "items": {"type": "object", "required": ["id", "from", "to", "state", "refused_at", "used_at", "released_usd",
                               "reserved_usd", "charged_usd", "outcome"], "properties": {"id": {"type": "string"}, "from": {"type": "string"},
                               "to": {"type": "string"}, "state": {"type": "string"}, "refused_at": {"type": "string"}, "used_at": {"type": "string"},
                               "released_usd": {"type": "number"}, "reserved_usd": {"type": "number"}, "charged_usd": {"type": "number"},
                               "outcome": {"type": "string"}}}}}})J",
                   "read", {{{"studio", "keys", "list", "--ledger", "{outdir}/keyring-ledger.json", "--json"}, 0, "an empty ring in a new ledger"}})));
    r.add(row("keys add", "add a Claude key under a label; the key is read from --key-from stdin or clipboard, never from the command line",
              writeCodes, cmdKeysAdd,
              info(addParams.c_str(),
                   R"J({"type": "object", "required": ["label", "cap_usd", "active", "stored"], "properties": {"label": {"type": "string"},
                       "cap_usd": {"type": "number"}, "active": {"type": "string"}, "stored": {"type": "boolean"}}})J",
                   "write",
                   {{{"studio", "keys", "add", "sk-pasted", "--key-from", "stdin", "--ledger", "{outdir}/keyring-ledger.json", "--json"}, 5,
                     "a label that looks like a key is refused with keyring.bad_label"},
                    {{"studio", "keys", "add", "k1", "--key-from", "stdin", "--cap-usd", "250", "--ledger", "{outdir}/keyring-ledger.json", "--json"},
                     7, "a per-key cap above 200 US dollars without --owner-override is refused with keyring.cap_above_default"}})));
    r.add(row("keys import",
              "import every key of a key file (--file PATH) as its own ring entry with the per-key cap; duplicates are skipped, a malformed "
              "line is refused by its line number; the file is only read and no key text is ever shown, not even a part of it (MG-4535: lines by number, label and cap)",
              writeCodes, cmdKeysImport,
              info(importParams.c_str(),
                   R"J({"type": "object", "required": ["imported", "skipped_duplicate", "refused", "counts", "active", "stored"], "properties": {
                       "imported": {"type": "array", "items": {"type": "object", "required": ["line", "label", "cap_usd"], "additionalProperties": false, "properties": {
                           "line": {"type": "integer"}, "label": {"type": "string"}, "cap_usd": {"type": "number"}}}},
                       "skipped_duplicate": {"type": "array", "items": {"type": "object", "required": ["line", "duplicate_of"], "properties": {
                           "line": {"type": "integer"}, "duplicate_of": {"type": "string"}}}},
                       "refused": {"type": "array", "items": {"type": "object", "required": ["line", "code"], "properties": {
                           "line": {"type": "integer"}, "code": {"type": "string"}}}},
                       "counts": {"type": "object", "required": ["imported", "skipped_duplicate", "refused"], "properties": {
                           "imported": {"type": "integer"}, "skipped_duplicate": {"type": "integer"}, "refused": {"type": "integer"}}},
                       "active": {"type": "string"}, "stored": {"type": "boolean"}}})J",
                   "write",
                   {{{"studio", "keys", "import", "--file", "{outdir}/absent-keys.txt", "--ledger", "{outdir}/keyring-ledger.json", "--json"}, 3,
                     "a missing key file is refused with studio.io.key_file and nothing is stored"}})));
    r.add(row("keys remove", "remove a Claude key: its credential is deleted, its spend stays in the ledger; the next key becomes active",
              writeCodes, cmdKeysRemove,
              info(removeParams.c_str(),
                   R"J({"type": "object", "required": ["label", "removed", "active"], "properties": {"label": {"type": "string"},
                       "removed": {"type": "boolean"}, "active": {"type": "string"}}})J",
                   "write",
                   {{{"studio", "keys", "remove", "nosuch", "--ledger", "{outdir}/keyring-ledger.json", "--json"}, 7,
                     "an unknown label is refused with keyring.unknown_label"}})));
    r.add(row("keys caps", "set a key's cap (--cap-usd, above 200 US dollars only with --owner-override) or clear its exhausted mark; the combined cap is fixed",
              writeCodes, cmdKeysCaps,
              info(capsParams.c_str(),
                   R"J({"type": "object", "required": ["label", "cap_usd", "exhausted"], "properties": {"label": {"type": "string"},
                       "cap_usd": {"type": "number"}, "exhausted": {"type": "boolean"}}})J",
                   "write",
                   {{{"studio", "keys", "caps", "k1", "--combined-usd", "600", "--ledger", "{outdir}/keyring-ledger.json", "--json"}, 7,
                     "the combined cap is never changed: studio.keys.combined_cap_fixed"}})));
    r.add(row("keys terms",
              "record the provider terms that apply to a key: --version (version or date) and --source (where they were read); a paid "
              "request on the key ring refuses a key without terms (keyring.terms_missing). Never key text",
              writeCodes, cmdKeysTerms,
              info(termsParams.c_str(),
                   R"J({"type": "object", "required": ["label", "terms"], "properties": {"label": {"type": "string"},
                       "terms": {"type": "object", "required": ["version", "source", "recorded_at"], "properties": {"version": {"type": "string"},
                           "source": {"type": "string"}, "recorded_at": {"type": "string"}}}}})J",
                   "write",
                   {{{"studio", "keys", "terms", "nosuch", "--version", "2026-11-01", "--source", "terms-page", "--ledger",
                      "{outdir}/keyring-ledger.json", "--json"}, 7, "an unknown label is refused with keyring.unknown_label"}})));
}

}  // namespace mg::studio
