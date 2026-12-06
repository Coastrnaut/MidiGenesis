// Stable workspace identity (MG-318).
#include "midigenesis/workspace/ids.h"

#include <chrono>
#include <iterator>
#include <random>

namespace mg::ws {
namespace {

constexpr std::string_view kPrefixes[] = {"wsp", "brn", "rev", "ses", "tsk", "att", "cnd", "prp", "dec", "evt", "chk", "bdg", "pat"};
constexpr int kHyphens[] = {8, 13, 18, 23};

int hexValue(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

bool isHyphenPos(std::size_t i) {
    for (int h : kHyphens)
        if (static_cast<std::size_t>(h) == i) return true;
    return false;
}

// Adds one to the 74 random bits (byte 6 low nibble = rand_a high bits, byte 7, byte 8 low 6 bits, bytes 9..15),
// returns true on overflow of those bits (they wrap to zero).
bool incrementRandomBits(Uuid& u) {
    for (int i = 15; i >= 9; --i)
        if (++u.bytes[static_cast<std::size_t>(i)] != 0) return false;
    {
        const std::uint8_t low = static_cast<std::uint8_t>((u.bytes[8] & 0x3f) + 1);
        u.bytes[8] = static_cast<std::uint8_t>(0x80 | (low & 0x3f));
        if ((low & 0x40) == 0) return false;
    }
    if (++u.bytes[7] != 0) return false;
    const std::uint8_t a = static_cast<std::uint8_t>((u.bytes[6] & 0x0f) + 1);
    u.bytes[6] = static_cast<std::uint8_t>(0x70 | (a & 0x0f));
    return (a & 0x10) != 0;
}

void setTimestamp(Uuid& u, std::int64_t ms) {
    const auto v = static_cast<std::uint64_t>(ms) & 0xffffffffffffULL;
    for (int i = 0; i < 6; ++i) u.bytes[static_cast<std::size_t>(i)] = static_cast<std::uint8_t>(v >> (40 - 8 * i));
}

bool validTitle(const std::string& t) {
    if (t.empty() || t.size() > kMaxTitleBytes) return false;
    for (unsigned char c : t)
        if (c < 0x20 || c == 0x7f) return false;
    return true;
}

}  // namespace

std::string_view idPrefix(IdKind k) { return kPrefixes[static_cast<std::size_t>(k)]; }

std::optional<IdKind> idKindFromPrefix(std::string_view prefix) {
    for (std::size_t i = 0; i < std::size(kPrefixes); ++i)
        if (kPrefixes[i] == prefix) return static_cast<IdKind>(i);
    return std::nullopt;
}

std::string Uuid::toString() const {
    static constexpr char kHex[] = "0123456789abcdef";
    std::string out;
    out.reserve(36);
    for (std::size_t i = 0; i < 16; ++i) {
        if (i == 4 || i == 6 || i == 8 || i == 10) out.push_back('-');
        out.push_back(kHex[bytes[i] >> 4]);
        out.push_back(kHex[bytes[i] & 0x0f]);
    }
    return out;
}

Result<Uuid> Uuid::parse(std::string_view text) {
    if (text.size() != 36) return Result<Uuid>::fail("ws.id.length", "a UUID has 36 characters");
    Uuid u;
    std::size_t nib = 0;
    for (std::size_t i = 0; i < 36; ++i) {
        const char c = text[i];
        if (isHyphenPos(i)) {
            if (c != '-') return Result<Uuid>::fail("ws.id.syntax", "hyphens expected at positions 9, 14, 19 and 24");
            continue;
        }
        const int v = hexValue(c);
        if (v < 0) return Result<Uuid>::fail("ws.id.syntax", "UUID contains a non-hexadecimal character");
        u.bytes[nib / 2] = static_cast<std::uint8_t>(u.bytes[nib / 2] | (nib % 2 == 0 ? v << 4 : v));
        ++nib;
    }
    Uuid maxU;
    maxU.bytes.fill(0xff);
    if (u == Uuid{} || u == maxU) return Result<Uuid>::fail("ws.id.nil", "the nil and max UUIDs are not identifiers");
    if ((u.bytes[6] >> 4) != 7) return Result<Uuid>::fail("ws.id.version", "workspace identifiers are UUID version 7");
    if ((u.bytes[8] & 0xc0) != 0x80) return Result<Uuid>::fail("ws.id.variant", "UUID variant must be RFC 9562 (binary 10)");
    return u;
}

std::int64_t Uuid::unixMillis() const {
    std::uint64_t v = 0;
    for (int i = 0; i < 6; ++i) v = (v << 8) | bytes[static_cast<std::size_t>(i)];
    return static_cast<std::int64_t>(v);
}

Result<AnyId> parseAnyId(std::string_view text) {
    const auto us = text.find('_');
    if (us == std::string_view::npos) return Result<AnyId>::fail("ws.id.prefix", "identifier needs a '<kind>_' prefix");
    const auto kind = idKindFromPrefix(text.substr(0, us));
    if (!kind) return Result<AnyId>::fail("ws.id.prefix", "unknown identifier prefix");
    auto u = Uuid::parse(text.substr(us + 1));
    if (!u.ok()) return u.error();
    return AnyId{*kind, u.value()};
}

// ---------------- generator ----------------

IdGenerator::IdGenerator()
    : IdGenerator(
          [] {
              return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch())
                  .count();
          },
          [](std::uint8_t* out, std::size_t n) {
              try {
                  thread_local std::random_device rd;  // OS cryptographic generator on MSVC
                  for (std::size_t i = 0; i < n; i += 4) {
                      const unsigned v = rd();
                      for (std::size_t j = 0; j < 4 && i + j < n; ++j) out[i + j] = static_cast<std::uint8_t>(v >> (8 * j));
                  }
                  return true;
              } catch (...) {
                  return false;
              }
          }) {}

IdGenerator::IdGenerator(Clock clock, Random random) : clock_(std::move(clock)), random_(std::move(random)) {}

Result<Uuid> IdGenerator::nextUuid() {
    std::uint8_t rnd[10] = {};
    if (!random_ || !random_(rnd, sizeof rnd))
        return Result<Uuid>::fail("ws.id.random_unavailable", "no randomness source available for identifier minting");
    Uuid u;
    std::lock_guard lock(mutex_);
    std::int64_t ms = clock_ ? clock_() : 0;
    if (ms < 0) ms = 0;
    setTimestamp(u, ms);
    u.bytes[6] = static_cast<std::uint8_t>(0x70 | (rnd[0] & 0x0f));
    u.bytes[7] = rnd[1];
    u.bytes[8] = static_cast<std::uint8_t>(0x80 | (rnd[2] & 0x3f));
    for (int i = 0; i < 7; ++i) u.bytes[static_cast<std::size_t>(9 + i)] = rnd[3 + i];
    if (!(last_ < u)) {
        u = last_;
        if (incrementRandomBits(u)) setTimestamp(u, u.unixMillis() + 1);
    }
    last_ = u;
    return u;
}

IdGenerator& processIdGenerator() {
    static IdGenerator gen;
    return gen;
}

std::uint64_t pinnedRunSeed(std::uint64_t seed, std::uint64_t ordinal) {
    if (ordinal == 0) return seed;
    std::uint64_t z = seed ^ (ordinal * 0x9E3779B97F4A7C15ull);  // SplitMix64 finalizer of the mixed value
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    z ^= z >> 31;
    return z == seed ? z ^ 0x5bd1e995ull : z;
}

// ---------------- project identity ----------------

Result<ProjectIdentity> newProjectIdentity(IdGenerator& gen, std::string title) {
    if (!validTitle(title)) return Result<ProjectIdentity>::fail("ws.identity.title", "title must be 1..256 bytes without control characters");
    auto id = gen.next<IdKind::Workspace>();
    if (!id.ok()) return id.error();
    return ProjectIdentity{id.value(), utcNow(), std::move(title)};
}

Result<ProjectIdentity> renamed(const ProjectIdentity& p, std::string title) {
    if (!validTitle(title)) return Result<ProjectIdentity>::fail("ws.identity.title", "title must be 1..256 bytes without control characters");
    ProjectIdentity out = p;
    out.title = std::move(title);
    return out;
}

Json identityToJson(const ProjectIdentity& p) {
    Json j = Json::object();
    j["schema"] = Json(std::string(kIdentitySchema));
    j["id"] = Json(p.id.str());
    j["createdAt"] = Json(formatUtc(p.createdAt));
    j["title"] = Json(p.title);
    return j;
}

Result<ProjectIdentity> identityFromJson(const Json& j) {
    if (!j.isObject() || j["schema"].asString() != kIdentitySchema)
        return Result<ProjectIdentity>::fail("ws.identity.schema", "not a mg.workspace.identity/1 record");
    auto id = WorkspaceId::parse(j["id"].asString());
    if (!id.ok()) return id.error();
    auto at = parseUtc(j["createdAt"].asString());
    if (!at.ok()) return at.error();
    std::string title = j["title"].asString();
    if (!validTitle(title)) return Result<ProjectIdentity>::fail("ws.identity.title", "title must be 1..256 bytes without control characters");
    return ProjectIdentity{id.value(), at.value(), std::move(title)};
}

void stampProjectId(Composition& c, const WorkspaceId& id) { c.metadata[kProjectIdMetadataKey] = id.str(); }

Result<std::optional<WorkspaceId>> projectIdOf(const Composition& c) {
    const auto it = c.metadata.find(kProjectIdMetadataKey);
    if (it == c.metadata.end()) return std::optional<WorkspaceId>{};
    auto id = WorkspaceId::parse(it->second);
    if (!id.ok()) return id.error();
    return std::optional<WorkspaceId>{id.value()};
}

}  // namespace mg::ws
