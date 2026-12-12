// MG-1110: the audit rules file (mg.audit.rules/1, checked by sha256), the custodian key and HMAC-SHA256. See audit.h.
#include "audit.h"

#include "canonjson.h"
#include "cli.h"
#include "files.h"

#include <algorithm>
#include <system_error>

namespace mgevidence::audit {

bool fracGreater(const Frac& a, const Frac& b) {
    if (a.na) return false;
    if (b.na) return true;
    if (a.u == 0 || b.u == 0) return a.u != 0 && b.u == 0 ? a.i > 0 : false;
    return a.i * b.u > b.i * a.u;
}

namespace {

[[noreturn]] void bad(const std::string& field, const std::string& why) {
    throw EvidenceError(kExitValidation, "evidence.validation.rules", "rules field " + field + ": " + why);
}

bool isHex64(const std::string& s) {
    return s.size() == 64 && std::all_of(s.begin(), s.end(), [](char c) {
               return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
           });
}

void onlyKeys(const mg::Json& o, const std::string& where, const std::set<std::string>& allowed) {
    if (!o.isObject()) bad(where, "must be an object");
    for (const auto& [k, v] : o.asObject()) {
        (void)v;
        if (!allowed.count(k)) bad(where.empty() ? k : where + "." + k, "unknown field");
    }
    for (const auto& k : allowed)
        if (!o.contains(k)) bad(where.empty() ? k : where + "." + k, "missing");
}

std::int64_t posInt(const mg::Json& v, const std::string& field, std::int64_t min) {
    if (!v.isInt() || v.asInt() < min) bad(field, "must be an integer >= " + std::to_string(min));
    return v.asInt();
}

void line(const mg::Json& v, const std::string& field, std::int64_t& p, std::int64_t& q) {
    if (!v.isArray() || v.size() != 2 || !v.asArray()[0].isInt() || !v.asArray()[1].isInt() ||
        v.asArray()[0].asInt() < 0 || v.asArray()[1].asInt() <= 0 || v.asArray()[0].asInt() > v.asArray()[1].asInt())
        bad(field, "must be [p, q] with 0 <= p <= q and q > 0");
    p = v.asArray()[0].asInt();
    q = v.asArray()[1].asInt();
}

const std::vector<std::string> kMaskOrder = {"key_of", "key_quality", "note_octave", "digits", "number_words", "collapse"};

std::string hexDecode(const std::string& hex) {
    std::string out;
    out.reserve(hex.size() / 2);
    auto nib = [](char c) { return c <= '9' ? c - '0' : c - 'a' + 10; };
    for (std::size_t i = 0; i + 1 < hex.size(); i += 2) out.push_back(static_cast<char>(nib(hex[i]) * 16 + nib(hex[i + 1])));
    return out;
}

}  // namespace

Rules loadRules(const std::filesystem::path& file, const std::string& expectedSha) {
    const auto bytes = readBytes(file);
    if (!bytes) throw EvidenceError(kExitIo, "evidence.io.read", "cannot read the rules file " + pathToUtf8(file));
    Rules r;
    r.sha256 = sha256(*bytes);
    if (r.sha256 != expectedSha)
        throw EvidenceError(kExitRefused, "evidence.refused.rules_sha256",
                            "the rules file's sha256 " + r.sha256 + " is not the expected " + expectedSha +
                                "; nothing was read or written");
    std::string why;
    const auto doc = parseJson(*bytes, &why);
    if (!doc) bad("(document)", why);
    onlyKeys(*doc, "", {"schema", "rules_version", "rules_doc_sha256", "text", "melody", "corpus"});
    if ((*doc)["schema"].asString() != "mg.audit.rules/1") bad("schema", "must be mg.audit.rules/1");
    if (!(*doc)["rules_version"].isString() || (*doc)["rules_version"].asString().empty())
        bad("rules_version", "must be a non-empty string");
    r.version = (*doc)["rules_version"].asString();
    r.docSha256 = (*doc)["rules_doc_sha256"].asString();
    if (!isHex64(r.docSha256)) bad("rules_doc_sha256", "must be 64 lowercase hex characters");

    const mg::Json& t = (*doc)["text"];
    onlyKeys(t, "text", {"line", "t5_line", "t3_hard_min_words", "t5_enabled", "mask_steps"});
    line(t["line"], "text.line", r.lineP, r.lineQ);
    line(t["t5_line"], "text.t5_line", r.t5P, r.t5Q);
    r.t3HardMinWords = posInt(t["t3_hard_min_words"], "text.t3_hard_min_words", 0);
    if (!t["t5_enabled"].isBool()) bad("text.t5_enabled", "must be true or false");
    r.t5Enabled = t["t5_enabled"].asBool();
    if (!t["mask_steps"].isArray()) bad("text.mask_steps", "must be a list");
    std::size_t lastPos = 0;
    for (const auto& s : t["mask_steps"].asArray()) {
        const auto it = std::find(kMaskOrder.begin(), kMaskOrder.end(), s.asString());
        if (!s.isString() || it == kMaskOrder.end()) bad("text.mask_steps", "unknown step " + s.dump());
        const std::size_t pos = static_cast<std::size_t>(it - kMaskOrder.begin()) + 1;
        if (pos <= lastPos) bad("text.mask_steps", "steps must be distinct and in the order " + std::string("key_of, key_quality, note_octave, digits, number_words, collapse"));
        lastPos = pos;
        r.maskSteps.push_back(s.asString());
    }

    const mg::Json& m = (*doc)["melody"];
    onlyKeys(m, "melody", {"window_notes", "m2a_hard_notes", "m2a_review_notes", "m2b_review_notes", "m2b_chain_min",
                           "m2b_chain_max", "m2c_window_notes", "e3_chords"});
    r.windowNotes = static_cast<int>(posInt(m["window_notes"], "melody.window_notes", 2));
    if (r.windowNotes != 6) bad("melody.window_notes", "must be 6 (the exemption window of RULES section 3)");
    r.m2aHardNotes = static_cast<int>(posInt(m["m2a_hard_notes"], "melody.m2a_hard_notes", 6));
    r.m2aReviewNotes = static_cast<int>(posInt(m["m2a_review_notes"], "melody.m2a_review_notes", 6));
    r.m2bReviewNotes = static_cast<int>(posInt(m["m2b_review_notes"], "melody.m2b_review_notes", 6));
    r.m2bChainMin = static_cast<int>(posInt(m["m2b_chain_min"], "melody.m2b_chain_min", 6));
    r.m2bChainMax = static_cast<int>(posInt(m["m2b_chain_max"], "melody.m2b_chain_max", r.m2bChainMin));
    r.m2cWindowNotes = static_cast<int>(posInt(m["m2c_window_notes"], "melody.m2c_window_notes", 6));
    if (!m["e3_chords"].isArray() || m["e3_chords"].size() == 0) bad("melody.e3_chords", "must be a non-empty list");
    for (const auto& ch : m["e3_chords"].asArray()) {
        if (!ch.isArray() || ch.size() < 3) bad("melody.e3_chords", "each chord is a list of at least 3 pitch classes");
        std::vector<int> pcs;
        for (const auto& pc : ch.asArray()) {
            if (!pc.isInt() || pc.asInt() < 0 || pc.asInt() > 11) bad("melody.e3_chords", "pitch classes are 0..11");
            pcs.push_back(static_cast<int>(pc.asInt()));
        }
        if (pcs[0] != 0) bad("melody.e3_chords", "each chord starts at its root 0");
        r.e3Chords.push_back(std::move(pcs));
    }

    const mg::Json& c = (*doc)["corpus"];
    onlyKeys(c, "corpus", {"run_notes", "rest_bridge_ticks"});
    r.corpusRunNotes = static_cast<int>(posInt(c["run_notes"], "corpus.run_notes", 6));
    r.corpusBridgeTicks = posInt(c["rest_bridge_ticks"], "corpus.rest_bridge_ticks", 0);
    return r;
}

Key::~Key() {
    volatile unsigned char* p = bytes.data();
    for (std::size_t i = 0; i < bytes.size(); ++i) p[i] = 0;
}

void readKey(const std::filesystem::path& file, Key& key) {
    std::error_code ec;
    std::filesystem::path abs = std::filesystem::absolute(file, ec);
    if (ec) throw EvidenceError(kExitIo, "evidence.io.read", "cannot resolve the key file path");
    abs = abs.lexically_normal();
    for (std::filesystem::path dir = abs.parent_path(); !dir.empty(); dir = dir.parent_path()) {
        if (std::filesystem::exists(dir / ".git", ec))
            throw EvidenceError(kExitRefused, "evidence.refused.key_in_tree",
                                "the key file is inside a git working tree; keep the custodian key outside every "
                                "repository (it was not read)");
        if (dir == dir.root_path()) break;
    }
    auto bytes = readBytes(abs);
    if (!bytes) throw EvidenceError(kExitIo, "evidence.io.read", "cannot read the key file");
    std::string& b = *bytes;
    auto wipe = [&b] {
        for (auto& ch : b) ch = 0;
    };
    if (b.size() == 32) {
        std::copy(b.begin(), b.end(), key.bytes.begin());
        wipe();
        return;
    }
    std::string hex = b;
    while (!hex.empty() && (hex.back() == '\n' || hex.back() == '\r')) hex.pop_back();
    std::transform(hex.begin(), hex.end(), hex.begin(), [](char ch) { return (ch >= 'A' && ch <= 'F') ? static_cast<char>(ch + 32) : ch; });
    const bool ok = isHex64(hex);
    if (ok) {
        const std::string raw = hexDecode(hex);
        std::copy(raw.begin(), raw.end(), key.bytes.begin());
    }
    for (auto& ch : hex) ch = 0;
    wipe();
    if (!ok)
        throw EvidenceError(kExitValidation, "evidence.validation.key",
                            "the key file must hold exactly 32 bytes or 64 hex characters");
}

std::string hmacHexRaw(std::string_view keyIn, std::string_view message) {
    std::string k(keyIn);
    if (k.size() > 64) k = hexDecode(sha256(k));
    k.resize(64, '\0');
    std::string inner(64, '\0'), outer(64, '\0');
    for (std::size_t i = 0; i < 64; ++i) {
        inner[i] = static_cast<char>(static_cast<unsigned char>(k[i]) ^ 0x36);
        outer[i] = static_cast<char>(static_cast<unsigned char>(k[i]) ^ 0x5c);
    }
    inner.append(message.data(), message.size());
    outer += hexDecode(sha256(inner));
    const std::string result = sha256(outer);
    for (auto& ch : k) ch = 0;
    for (std::size_t i = 0; i < 64; ++i) inner[i] = outer[i] = 0;
    return result;
}

std::string hmacHex(const Key& key, std::string_view message) {
    return hmacHexRaw(std::string_view(reinterpret_cast<const char*>(key.bytes.data()), key.bytes.size()), message);
}

void hmacSelfTest() {
    // RFC 4231 section 4.3, test case 2 (an independent published value).
    if (hmacHexRaw("Jefe", "what do ya want for nothing?") !=
        "5bdcc146bf60754e6a042426089575c75a003f089d2739839dec58b964ec3843")
        throw EvidenceError(kExitInternal, "evidence.internal.hmac_kat", "the HMAC-SHA256 known-answer check failed");
}

}  // namespace mgevidence::audit
