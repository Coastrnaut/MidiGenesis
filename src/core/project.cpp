#include "midigenesis/core/project.h"
#include "midigenesis/core/call_guard.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/memory_budget.h"
#include "midigenesis/core/platform.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string_view>

namespace mg {

// ---------------- SHA-256 (FIPS 180-4), self-contained so mg_core stays dependency-free ----------------
namespace {
struct Sha256 {
    std::array<std::uint32_t, 8> h{0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
    std::array<std::uint8_t, 64> buf{};
    std::size_t bufLen = 0;
    std::uint64_t total = 0;
    static std::uint32_t rotr(std::uint32_t x, int n) { return (x >> n) | (x << (32 - n)); }
    void block(const std::uint8_t* p) {
        static const std::uint32_t k[64] = {
            0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5, 0xd807aa98, 0x12835b01, 0x243185be,
            0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174, 0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa,
            0x5cb0a9dc, 0x76f988da, 0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967, 0x27b70a85,
            0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85, 0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3,
            0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070, 0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f,
            0x682e6ff3, 0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};
        std::uint32_t w[64];
        for (int i = 0; i < 16; ++i) w[i] = (std::uint32_t(p[i * 4]) << 24) | (std::uint32_t(p[i * 4 + 1]) << 16) | (std::uint32_t(p[i * 4 + 2]) << 8) | p[i * 4 + 3];
        for (int i = 16; i < 64; ++i) {
            std::uint32_t s0 = rotr(w[i - 15], 7) ^ rotr(w[i - 15], 18) ^ (w[i - 15] >> 3);
            std::uint32_t s1 = rotr(w[i - 2], 17) ^ rotr(w[i - 2], 19) ^ (w[i - 2] >> 10);
            w[i] = w[i - 16] + s0 + w[i - 7] + s1;
        }
        std::uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4], f = h[5], g = h[6], hh = h[7];
        for (int i = 0; i < 64; ++i) {
            std::uint32_t S1 = rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25);
            std::uint32_t ch = (e & f) ^ (~e & g);
            std::uint32_t t1 = hh + S1 + ch + k[i] + w[i];
            std::uint32_t S0 = rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22);
            std::uint32_t mj = (a & b) ^ (a & c) ^ (b & c);
            std::uint32_t t2 = S0 + mj;
            hh = g; g = f; f = e; e = d + t1; d = c; c = b; b = a; a = t1 + t2;
        }
        h[0] += a; h[1] += b; h[2] += c; h[3] += d; h[4] += e; h[5] += f; h[6] += g; h[7] += hh;
    }
    void update(const std::uint8_t* p, std::size_t n) {
        total += n;
        while (n > 0) {
            std::size_t take = std::min<std::size_t>(64 - bufLen, n);
            std::copy(p, p + take, buf.begin() + static_cast<std::ptrdiff_t>(bufLen));
            bufLen += take; p += take; n -= take;
            if (bufLen == 64) { block(buf.data()); bufLen = 0; }
        }
    }
    std::string hex() {
        std::uint64_t bits = total * 8;
        std::uint8_t pad = 0x80;
        update(&pad, 1);
        std::uint8_t zero = 0;
        while (bufLen != 56) update(&zero, 1);
        std::uint8_t len[8];
        for (int i = 0; i < 8; ++i) len[i] = static_cast<std::uint8_t>(bits >> (56 - 8 * i));
        update(len, 8);
        std::string out;
        char tmp[9];
        for (auto v : h) { std::snprintf(tmp, sizeof tmp, "%08x", v); out += tmp; }
        return out;
    }
};
}  // namespace

std::string sha256Hex(const std::string& data) {
    Sha256 s;
    s.update(reinterpret_cast<const std::uint8_t*>(data.data()), data.size());
    return s.hex();
}
std::string sha256Hex(const std::vector<std::uint8_t>& data) {
    Sha256 s;
    s.update(data.data(), data.size());
    return s.hex();
}

Result<std::pair<std::string, std::uint64_t>> sha256File(const std::string& path) {
    using R = Result<std::pair<std::string, std::uint64_t>>;
    {
        // MG-1026: a folder or other non-regular path is a read failure, never a digest.
        std::error_code ec;
        const auto st = std::filesystem::status(pathFromUtf8(path), ec);
        if (!ec && std::filesystem::exists(st) && !std::filesystem::is_regular_file(st))
            return R::fail("io.read", "not a regular file");
    }
    std::ifstream in;
    const auto file = pathFromUtf8(path);
    const bool open = platform::tryWhileHeld({file}, [&] {  // MG-5245
        in.clear();
        in.open(file, std::ios::binary);
        return static_cast<bool>(in);
    });
    if (!open) return R::fail("io.read", "the file cannot be opened");
    Sha256 s;
    std::vector<char> buf(std::size_t(1) << 20);
    std::uint64_t total = 0;
    while (in) {
        in.read(buf.data(), static_cast<std::streamsize>(buf.size()));
        const auto n = static_cast<std::size_t>(in.gcount());
        if (n == 0) break;
        s.update(reinterpret_cast<const std::uint8_t*>(buf.data()), n);
        total += n;
    }
    if (in.bad()) return R::fail("io.read", "the file could not be read completely");
    return std::make_pair(s.hex(), total);
}

// ---------------- file helpers ----------------
// MG-1025: both forward to the shared platform routines and keep their own codes and messages (research R4).
Status writeTextAtomic(const std::string& path, const std::string& text, bool keepBackup) {
    // MG-1146: no file write inside a GEN tool call.
    if (core::guardWrite("file.save")) return Status::fail("gen.not_read_only", "a GEN tool call may not write files");
    const std::filesystem::path target = mg::pathFromUtf8(path);
    platform::SaveOptions options;
    options.keepBackup = keepBackup;
    auto st = platform::saveAtomic(target, text, options);
    if (st.ok()) return st;
    const Error& e = st.error();
    if (e.code == "io.open") return Status::fail("io.open", "cannot create temporary file for '" + path + "'");
    if (e.code == "io.write") return Status::fail("io.write", "write failed; original preserved");
    // MG-1092b (F40-19): names the target, in the form of the io.open message above.
    if (e.code == "io.backup")  // MG-4859: and says when another program has the file
        return Status::fail("io.backup", "cannot create backup of '" + path + "'; original preserved" + (e.message.ends_with(platform::kHeldText) ? ": " + std::string(platform::kHeldText) : std::string()));
    if (e.code == "io.folder_flush") return st;  // MG-1282: the new file is in place, so this is no failed replace
    // io.rename: the system message of the shared result, as std::error_code::message() gave it before.
    const std::string prefix = "cannot replace '" + mg::pathToUtf8(target) + "': ";
    const bool own = e.message.rfind(prefix, 0) == 0;
    return Status::fail("io.rename", "atomic replace failed: " + (own ? e.message.substr(prefix.size()) : e.message));
}

Result<std::string> readText(const std::string& path, std::size_t maxBytes) {
    auto r = platform::readLimited(mg::pathFromUtf8(path), maxBytes);
    if (r.ok()) return r;
    const std::string& code = r.error().code;
    if (code == "io.not_found") {
        // A folder whose size the standard library reports (MSVC: 0) was an empty success before MG-1025 (T025).
        std::error_code ec;
        const std::filesystem::path p = mg::pathFromUtf8(path);
        if (std::filesystem::is_directory(p, ec)) {
            [[maybe_unused]] const auto size = std::filesystem::file_size(p, ec);
            if (!ec) return std::string();
        }
        return Result<std::string>::fail("io.not_found", "cannot read '" + path + "'");
    }
    if (code == "io.too_large") return Result<std::string>::fail("io.too_large", "file exceeds size limit");
    return Result<std::string>::fail("io.read", "short read");  // io.open / io.read: the old code read short here
}

// ---------------- project ----------------
Composition withoutStoredOnly(Composition c) {
    c.metadata.erase(kStoredVersionsOnlyKey);
    return c;
}

namespace {
std::string projectTextWith(const Composition& c, const std::string& mglPlan) {
    if (c.metadata.count(kStoredVersionsOnlyKey)) return projectTextWith(withoutStoredOnly(c), mglPlan);  // MG-4263
    std::string body = toJson(c).dump(1);
    Json wrapper = Json::object();
    wrapper["format"] = "midigenesis.project";
    wrapper["formatVersion"] = 1;
    wrapper["contentSha256"] = sha256Hex(body);
    if (!mglPlan.empty()) wrapper["mglPlan"] = mglPlan;  // MG-1398
    std::string header = wrapper.dump();
    return header + "\n" + body + "\n";
}

// The header object of a project file's text; `bodyStart` is the first byte after the header line.
Result<Json> projectHeader(const std::string& s, std::size_t& bodyStart) {
    const auto nl = s.find('\n');
    if (nl == std::string::npos) return Result<Json>::fail("project.corrupt", "missing project header");
    auto header = Json::parse(std::string_view(s).substr(0, nl), projectJsonLimits());
    if (!header) return Result<Json>::fail("project.corrupt", "invalid project header: " + header.error().message);
    if (header.value()["format"].asString() != "midigenesis.project")
        return Result<Json>::fail("project.wrong_format", "not a MidiGenesis project");
    if (header.value()["formatVersion"].asInt() != 1)
        return Result<Json>::fail("project.unknown_version", "unsupported project format version");
    bodyStart = nl + 1;
    return header;
}
std::atomic<std::size_t> g_projectFileLimit{kMaxProjectFileBytes};

Status saveProjectText(const std::string& path, const std::string& text) {
    if (auto st = checkProjectText(text); !st.ok()) return st;
    return writeTextAtomic(path, text);
}
}  // namespace

void setProjectFileLimitForTest(std::size_t bytes) { g_projectFileLimit = bytes == 0 ? kMaxProjectFileBytes : bytes; }

std::string mebibytesText(std::uint64_t bytes) {
    const std::uint64_t tenths = (bytes / kMiB) * 10 + ((bytes % kMiB) * 10 + kMiB - 1) / kMiB;
    return std::to_string(tenths / 10) + (tenths % 10 ? "." + std::to_string(tenths % 10) : std::string()) + " MiB";
}

Status checkProjectText(const std::string& text) {
    const std::size_t limit = g_projectFileLimit;
    if (text.size() <= limit) return okStatus();
    return Status::fail("project.too_large", "the project file would be " + mebibytesText(text.size()) + ", and a project file can hold at most " +
                                                 mebibytesText(limit) + "; nothing was written");
}

std::string projectText(const Composition& c) { return projectTextWith(c, {}); }
std::string projectText(const Composition& c, const std::string& mglPlan) { return projectTextWith(c, mglPlan); }

Status saveProject(const std::string& path, const Composition& c) { return saveProjectText(path, projectText(c)); }
Status saveProject(const std::string& path, const Composition& c, const std::string& mglPlan) {
    return saveProjectText(path, projectTextWith(c, mglPlan));
}

Result<std::string> projectPlan(const std::string& path) {
    auto text = readText(path, kMaxProjectFileBytes);
    if (!text) return text.error();
    std::size_t bodyStart = 0;
    auto header = projectHeader(text.value(), bodyStart);
    if (!header) return header.error();
    return header.value()["mglPlan"].asString();
}

Json::Limits projectJsonLimits() {
    Json::Limits lim;
    lim.maxBytes = kMaxProjectFileBytes;
    lim.maxDepth = 128;
    lim.maxElements = kMaxProjectJsonElements;
    return lim;
}

Result<Composition> loadProject(const std::string& path) {
    auto text = readText(path, kMaxProjectFileBytes);
    if (!text) return text.error();
    return loadProjectText(text.value());
}

Result<Composition> loadProjectText(const std::string& s) {
    std::size_t bodyStart = 0;
    auto header = projectHeader(s, bodyStart);
    if (!header) return header.error();
    std::string body = s.substr(bodyStart);
    if (!body.empty() && body.back() == '\n') body.pop_back();
    if (sha256Hex(body) != header.value()["contentSha256"].asString())
        return Result<Composition>::fail("project.hash_mismatch", "project content hash mismatch (corrupted or truncated)");
    auto j = Json::parse(body, projectJsonLimits());
    if (!j) return j.error();
    return compositionFromJson(j.value());
}

// ---------------- undo ----------------
void UndoHistory::push(const Composition& c, std::string label) {
    if (!states_.empty() && cursor_ + 1 < states_.size()) {
        for (std::size_t i = cursor_ + 1; i < states_.size(); ++i) bytes_ -= states_[i].bytes;
        states_.erase(states_.begin() + static_cast<std::ptrdiff_t>(cursor_ + 1), states_.end());
    }
    const std::uint64_t b = estimateBytes(c);
    states_.push_back({c, std::move(label), b});
    bytes_ += b;
    cursor_ = states_.size() - 1;
    if (states_.size() > capacity_) dropOldest();
    enforceCap();
}
// MG-548: the oldest entry goes; the cursor keeps pointing at the same state.
void UndoHistory::dropOldest() {
    bytes_ -= states_.front().bytes;
    states_.erase(states_.begin());
    ++dropped_;  // MG-4465
    if (cursor_ > 0) --cursor_;
}
void UndoHistory::enforceCap() {
    if (byteCap_ == 0) return;
    // Drop from the oldest end while above the cap, never the current state (and never states after it: redo steps
    // newer than the current one are dropped only by a new push).
    while (bytes_ > byteCap_ && states_.size() > 1 && cursor_ > 0) {
        dropOldest();
        ++droppedForMemory_;
    }
    // Still above the cap with redo steps after the current state: drop the newest redo steps.
    while (bytes_ > byteCap_ && cursor_ + 1 < states_.size()) {
        bytes_ -= states_.back().bytes;
        states_.pop_back();
        ++droppedForMemory_;
    }
}
void UndoHistory::setByteCap(std::uint64_t bytes) {
    byteCap_ = bytes;
    enforceCap();
}
const Composition* UndoHistory::undo() {
    if (!canUndo()) return nullptr;
    --cursor_;
    return &states_[cursor_].comp;
}
const Composition* UndoHistory::redo() {
    if (!canRedo()) return nullptr;
    ++cursor_;
    return &states_[cursor_].comp;
}

// ---------------- journal ----------------
// Record: "MGJ1 <length> <sha256>\n<json>\n"
namespace {
std::string journalRecord(std::string_view body) {
    const std::string text(body);
    return "MGJ1 " + std::to_string(text.size()) + " " + sha256Hex(text) + "\n" + text + "\n";
}

// The last `count` bytes of the file (all of it when it is shorter). A file that another program holds is waited for (MG-5245).
Result<std::string> lastBytes(const std::string& path, std::size_t count) {
    using R = Result<std::string>;
    std::ifstream in;
    const auto file = mg::pathFromUtf8(path);
    const bool open = platform::tryWhileHeld({file}, [&] {
        in.clear();
        in.open(file, std::ios::binary | std::ios::ate);
        return static_cast<bool>(in);
    });
    if (!open) return R::fail("io.open", "cannot open recovery journal");
    const auto size = static_cast<std::uint64_t>(in.tellg());
    const auto take = static_cast<std::size_t>(std::min<std::uint64_t>(size, count));
    std::string text(take, '\0');
    in.seekg(static_cast<std::streamoff>(size - take));
    in.read(text.data(), static_cast<std::streamsize>(take));
    if (!in || static_cast<std::size_t>(in.gcount()) != take) return R::fail("io.read", "short read");
    return text;
}

// MG-4496: a journal above the reading limit is read from its end, where the newest song stands.
Result<std::string> journalText(const std::string& path, std::size_t limit) {
    auto text = readText(path, limit);
    if (!text && text.error().code == "io.too_large") return lastBytes(path, limit);
    return text;
}

// The body of the last whole record of a journal's text; empty when there is none.
std::string_view newestJournalBody(std::string_view all) {
    // MG-3913: a damaged or torn record does not end the search. MG-4202: length and sha256 alone decide whether a record
    // counts, whatever follows its body, and after it the search goes on right behind the body, because the next header may
    // start there when only the line break was lost. The last record that counts wins.
    // What bounds the work: a header must have its line break before the next "MGJ1 " text, and a body, which append()
    // writes as one line, must end within its line. So each line is hashed for one header at most.
    static constexpr std::string_view kMagic = "MGJ1 ";
    std::string_view lastGood;
    std::size_t pos = all.find(kMagic);
    while (pos != std::string_view::npos) {
        std::size_t next = all.find(kMagic, pos + kMagic.size());
        const std::string_view piece = all.substr(pos, next == std::string_view::npos ? next : next - pos);
        if (const auto headerEnd = piece.find('\n'); headerEnd != std::string_view::npos) {
            std::istringstream header{std::string(piece.substr(kMagic.size(), headerEnd - kMagic.size()))};
            std::size_t length = 0;
            std::string hash;
            if ((header >> length >> hash) && length > 0) {
                const std::string_view rest = all.substr(pos + headerEnd + 1);
                const std::string_view line = rest.substr(0, rest.find('\n'));
                if (length <= line.size() && sha256Hex(std::string(line.substr(0, length))) == hash) {
                    lastGood = line.substr(0, length);
                    const std::size_t behind = pos + headerEnd + 1 + length;
                    if (next < behind) next = all.find(kMagic, behind);  // that header text was part of the body
                }
            }
        }
        pos = next;
    }
    return lastGood;
}
}  // namespace

// MG-4496: an unchanged song is not written again, and a file above the trim limit keeps its newest record and the new one.
Status RecoveryJournal::append(const Composition& c) {
    const std::string body = toJson(c).dump();
    const std::string record = journalRecord(body);
    // FR-007: a song that reading couldn't give back is refused before anything else, so a cut never drops the earlier readable song.
    if (const std::size_t most = std::min<std::size_t>(limits_.maxBytes, g_projectFileLimit); record.size() > most)  // MG-4922: said with the sizes
        return Status::fail("journal.too_large", "this state of the song needs " + mebibytesText(record.size()) + ", and the recovery journal can hold at most " +
                                                     mebibytesText(most) + "; it was not added");
    bool tooLarge = false;
    // Ruling 510, R2: reading also counts elements. Each takes at least one byte and one more between two, so a body of n elements
    // has at least 2n - 1 bytes: below 2 x maxElements bytes the limit can't be passed and the parse is left out.
    if (!tooLarge && body.size() + 1 > 2 * limits_.maxElements) tooLarge = !Json::parse(body, limits_).ok();
    if (tooLarge) return Status::fail("journal.too_large", "the song is too large for the recovery journal");
    std::error_code ec;
    const std::uint64_t onDisk = std::filesystem::file_size(mg::pathFromUtf8(path_), ec);
    const std::uint64_t size = ec ? 0 : onDisk;
    if (size >= record.size()) {
        const auto end = lastBytes(path_, record.size());
        if (end && end.value() == record) return okStatus();
    }
    if (size > 0 && size + record.size() > kRecoveryTrimBytes) {
        // The new file replaces the old one in one step: a stop at any moment leaves one of the two whole.
        if (const auto text = journalText(path_, limits_.maxBytes)) {
            const std::string_view newest = newestJournalBody(text.value());
            if (!newest.empty()) {
                const Status st = writeTextAtomic(path_, journalRecord(newest) + record, false);
                if (st.ok() || st.error().code == "io.folder_flush") return okStatus();  // the new file is in place
            }
        }
        // Nothing whole to keep, or the file could not be replaced: add to it as usual. It is trimmed at a later save.
    }
    std::ofstream out(mg::pathFromUtf8(path_), std::ios::binary | std::ios::app);
    if (!out) return Status::fail("io.open", "cannot open recovery journal");
    out << record;
    out.flush();
    if (!out) return Status::fail("io.write", "journal write failed");
    return okStatus();
}

Result<Composition> RecoveryJournal::recoverLatest() const {
    const auto text = journalText(path_, limits_.maxBytes);
    if (!text) return text.error();
    const std::string_view newest = newestJournalBody(text.value());
    if (newest.empty()) return Result<Composition>::fail("journal.empty", "no complete snapshot in recovery journal");
    auto j = Json::parse(newest, limits_);  // the limits of a project file (projectJsonLimits() in the product), as for a saved song
    if (!j) return j.error();
    return compositionFromJson(j.value());
}

Status RecoveryJournal::clear() {
    std::error_code ec;
    std::filesystem::remove(mg::pathFromUtf8(path_), ec);
    return okStatus();
}

}  // namespace mg
