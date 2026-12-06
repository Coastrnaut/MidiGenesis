// Claude key-ring commands (MG-872): studio keys list|add|remove|caps over the MG-871 key ring. Contract:
// specs/872-mg-872-multi-key-ui-and-cli-key-list-caps-and-rollover/contracts/studio-keys.md.
// Qt-free and network-free: the secure key store, the default ledger path and the clipboard reader come from the host
// (Host::keyRing; midigenesis_ws fills it, midigenesis_studio_core has none and refuses with studio.host.no_key_store).
// A key is read from standard input or the clipboard only, never from the command line, and no output, warning or
// error message carries key text: results show labels and amounts only. The combined cap is never changed here.
#include <algorithm>
#include <cmath>
#include <istream>
#include <iterator>
#include <string>

#include "studio_core.h"

#include "midigenesis/ai/key_ring.h"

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
    }
    r.ledgerPath = inv.params["ledger"].isString() ? inv.params["ledger"].asString() : r.access.defaultLedger;
    if (r.ledgerPath.empty()) return Result<Ring>::fail("studio.host.no_key_store", "no key-ring ledger location is known; give --ledger FILE");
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
        auto put = ring->access.vault->put(label, key);
        wipe(key);
        if (!put.ok()) return put.error();
        if (auto s = ai::saveKeyRingLedger(ring->ledgerPath, next); !s.ok()) {
            (void)ring->access.vault->remove(label);  // rollback: no credential without a ledger entry
            return s.error();
        }
    } else {
        wipe(key);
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
        inv.warnings.push_back("dry run: nothing was removed");
        Json j = Json::object();
        j["label"] = label;
        j["removed"] = false;
        j["active"] = ring->ledger.active;
        return j;
    }
    const std::string path = ring->ledgerPath;
    ai::KeyRingSession session(ring->ledger, [path](const ai::KeyRingLedger& l) { return ai::saveKeyRingLedger(path, l); });
    session.setCredentialCheck(hasOf(ring.value()));
    if (auto s = session.removeKey(label, *ring->access.vault); !s.ok()) return s.error();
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
                       "the combined cap of " + ai::formatMicrosUsd(ai::kCombinedCapMicros) + " is fixed by the owner and is never changed here");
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
    ai::KeyRingLedger next = ring->ledger;
    if (cap)
        if (auto s = ai::setCap(next, label, *cap, ownerOverride); !s.ok()) return s.error();
    if (clear)
        if (auto s = ai::clearExhausted(next, label); !s.ok()) return s.error();
    if (!inv.dryRun) {
        if (auto s = ai::saveKeyRingLedger(ring->ledgerPath, next); !s.ok()) return s.error();
    } else {
        inv.warnings.push_back("dry run: the ledger was not changed");
    }
    const ai::RingKey* k = next.find(label);
    Json j = Json::object();
    j["label"] = label;
    j["cap_usd"] = usdJson(k ? k->capMicros : 0);
    j["exhausted"] = k && k->exhausted;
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
    static const std::string removeParams = obj({kLabelArgs, kLedgerProp}, R"J(["args"])J");
    static const std::string capsParams = obj(
        {kLabelArgs, R"J("cap_usd": {"type": "number", "description": "new per-key cap in US dollars"})J",
         R"J("owner_override": {"type": "boolean", "description": "the owner allows a per-key cap above 200 US dollars"})J",
         R"J("clear_exhausted": {"type": "boolean", "description": "clear the credit-exhausted mark of the key (a person action)"})J",
         R"J("combined_usd": {"type": "number", "description": "always refused: the combined cap is fixed"})J", kLedgerProp},
        nullptr);  // no required parameter: --combined-usd is refused before the label is checked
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
                           "removed": {"type": "boolean"}, "credential_present": {"type": "boolean"}}}},
                       "active": {"type": "string"}, "combined_cap_usd": {"type": "number"}, "combined_spent_usd": {"type": "number"},
                       "combined_reserved_usd": {"type": "number"}, "combined_remaining_usd": {"type": "number"},
                       "rollovers": {"type": "array", "items": {"type": "object"}}}})J",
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
}

}  // namespace mg::studio
