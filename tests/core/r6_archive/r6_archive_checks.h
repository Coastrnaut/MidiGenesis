#pragma once
// MG-676 (R6-023) shared checks of core.r6_archive_data_only and core.r6_archive_cross_version. Included by the Qt-free
// program r6_archive_check (mg_core_tests) and by the full-build program r6_archive_sqlite_check (mg_qt_tests), which
// adds the checks that need the SQLite project store (real exports, the archived snapshot of the fixture).
//
// The MIDI oracle is independent of MidiGenesis: smfNotes() below parses the Standard MIDI File itself (header chunk,
// track chunks, variable-length quantities, running status, meta and SysEx skipping, note on/off pairing first in first
// out per channel and key), so a reader without MidiGenesis code gets the notes of every render.
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <deque>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/score.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/workspace/archive.h"
#include "midigenesis/workspace/archive_container.h"
#include "midigenesis/workspace/archive_renders.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

#define R6A_CHECK(x)                                                                          \
    do {                                                                                      \
        if (!(x)) {                                                                           \
            std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__);       \
            return 1;                                                                         \
        }                                                                                     \
    } while (0)

namespace r6a {

namespace fs = std::filesystem;
using namespace mg::ws;

inline std::string readAll(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}
inline void writeAll(const fs::path& p, const std::string& s) {
    std::ofstream out(p, std::ios::binary | std::ios::trunc);
    out.write(s.data(), static_cast<std::streamsize>(s.size()));
}

// ---- independent SMF reader (no MidiGenesis code) ----
struct PlainNote {
    int track = 0;  // SMF track index
    int channel = 0, pitch = 0, velocity = 0;
    long long start = 0, duration = 0;
    bool operator==(const PlainNote&) const = default;
};
struct PlainSmf {
    bool ok = false;
    int format = -1, division = 0, tracks = 0;
    std::vector<PlainNote> notes;  // per track, sorted by start then pitch
};

inline PlainSmf smfNotes(const std::string& b) {
    PlainSmf out;
    auto u8 = [&](std::size_t i) { return static_cast<unsigned>(static_cast<unsigned char>(b[i])); };
    auto be32 = [&](std::size_t i) { return (u8(i) << 24) | (u8(i + 1) << 16) | (u8(i + 2) << 8) | u8(i + 3); };
    if (b.size() < 14 || b.compare(0, 4, "MThd") != 0 || be32(4) != 6) return out;
    out.format = static_cast<int>((u8(8) << 8) | u8(9));
    const unsigned ntrk = (u8(10) << 8) | u8(11);
    out.division = static_cast<int>((u8(12) << 8) | u8(13));
    std::size_t pos = 14;
    for (unsigned t = 0; t < ntrk; ++t) {
        if (pos + 8 > b.size() || b.compare(pos, 4, "MTrk") != 0) return out;
        const std::size_t len = be32(pos + 4), end = pos + 8 + len;
        if (end > b.size()) return out;
        std::size_t p = pos + 8;
        long long tick = 0;
        unsigned running = 0;
        std::map<std::pair<int, int>, std::deque<std::size_t>> open;
        std::vector<PlainNote> notes;
        auto vlq = [&](long long& v) {
            v = 0;
            for (int i = 0; i < 4 && p < end; ++i) {
                const unsigned c = u8(p++);
                v = (v << 7) | (c & 0x7F);
                if (!(c & 0x80)) return true;
            }
            return false;
        };
        while (p < end) {
            long long delta = 0;
            if (!vlq(delta)) return out;
            tick += delta;
            unsigned status = u8(p);
            if (status & 0x80) ++p;
            else status = running;
            if (status == 0xFF) {
                if (p >= end) return out;
                ++p;  // meta type
                long long l = 0;
                if (!vlq(l)) return out;
                p += static_cast<std::size_t>(l);
                continue;
            }
            if (status == 0xF0 || status == 0xF7) {
                long long l = 0;
                if (!vlq(l)) return out;
                p += static_cast<std::size_t>(l);
                continue;
            }
            running = status;
            const unsigned kind = status & 0xF0;
            const int ch = static_cast<int>(status & 0x0F);
            const int nbytes = (kind == 0xC0 || kind == 0xD0) ? 1 : 2;
            if (p + static_cast<std::size_t>(nbytes) > end) return out;
            const int d1 = static_cast<int>(u8(p)), d2 = nbytes > 1 ? static_cast<int>(u8(p + 1)) : 0;
            p += static_cast<std::size_t>(nbytes);
            if (kind == 0x90 && d2 > 0) {
                open[{ch, d1}].push_back(notes.size());
                notes.push_back({static_cast<int>(t), ch, d1, d2, tick, 0});
            } else if (kind == 0x80 || (kind == 0x90 && d2 == 0)) {
                auto& q = open[{ch, d1}];
                if (!q.empty()) {
                    notes[q.front()].duration = tick - notes[q.front()].start;
                    q.pop_front();
                }
            }
        }
        std::stable_sort(notes.begin(), notes.end(), [](const PlainNote& a, const PlainNote& c) {
            return a.start != c.start ? a.start < c.start : a.pitch < c.pitch;
        });
        out.notes.insert(out.notes.end(), notes.begin(), notes.end());
        pos = end;
    }
    out.tracks = static_cast<int>(ntrk);
    out.ok = pos == b.size();
    return out;
}

// Notes of an mg.archive.notes/1 document in the PlainNote shape (SMF track = score track index + 1).
inline bool notesFromJson(const std::string& text, std::vector<PlainNote>& out, int& division) {
    auto j = mg::Json::parse(text);
    if (!j.ok() || !j.value().isObject()) return false;
    const auto& o = j.value();
    if (!o["schema"].isString() || o["schema"].asString() != kArchiveNotesSchema) return false;
    division = static_cast<int>(o["ticks_per_quarter"].asInt());
    for (const auto& t : o["tracks"].asArray()) {
        const int track = static_cast<int>(t["index"].asInt()) + 1;
        const int ch = static_cast<int>(t["channel"].asInt());
        for (const auto& n : t["notes"].asArray())
            out.push_back({track, ch, static_cast<int>(n["pitch"].asInt()), static_cast<int>(n["velocity"].asInt()), n["start"].asInt(),
                           n["duration"].asInt()});
    }
    return true;
}

inline std::set<std::string> keysOf(const mg::Json& o) {
    std::set<std::string> k;
    for (const auto& [name, v] : o.asObject()) {
        (void)v;
        k.insert(name);
    }
    return k;
}

// SMF render == note list (exact) and both agree with the score (FR-005): same count; pitch, start, channel and the
// clamped velocity of every note; durations equal except the counted overlap rewrites.
inline int checkRenderAgainstScore(const std::string& midi, const std::string& notesJson, const mg::Composition* score) {
    const PlainSmf smf = smfNotes(midi);
    R6A_CHECK(smf.ok && smf.format == 1);
    std::vector<PlainNote> listed;
    int division = 0;
    R6A_CHECK(notesFromJson(notesJson, listed, division));
    R6A_CHECK(division == smf.division);
    R6A_CHECK(listed == smf.notes);
    if (!score) return 0;
    R6A_CHECK(division == score->timeMap.ppq());
    auto doc = mg::Json::parse(notesJson);
    const auto rewrites = static_cast<std::size_t>(doc.value()["overlap_rewrites"].asInt());
    std::vector<PlainNote> expected;
    for (std::size_t i = 0; i < score->tracks.size(); ++i) {
        const auto& t = score->tracks[i];
        for (const auto& n : t.notes)
            expected.push_back({static_cast<int>(i) + 1, t.channel & 0x0F, n.pitch, std::clamp(n.velocity, 1, 127), n.start, n.duration});
    }
    std::stable_sort(expected.begin(), expected.end(), [](const PlainNote& a, const PlainNote& c) {
        return a.track != c.track ? a.track < c.track : (a.start != c.start ? a.start < c.start : a.pitch < c.pitch);
    });
    R6A_CHECK(expected.size() == listed.size());
    std::size_t differing = 0;
    for (std::size_t i = 0; i < listed.size(); ++i) {
        R6A_CHECK(listed[i].track == expected[i].track && listed[i].pitch == expected[i].pitch && listed[i].channel == expected[i].channel);
        if (listed[i].start != expected[i].start || listed[i].duration != expected[i].duration || listed[i].velocity != expected[i].velocity)
            ++differing;
    }
    R6A_CHECK(differing <= 2 * rewrites);  // a rewrite touches the shortened note and at most its restarted double
    mg::midi::SmfExportReport report;
    (void)mg::midi::compositionToSmf(*score, mg::midi::SmfExportVersion::V3, &report);
    R6A_CHECK(report.rewrites.size() == rewrites);
    if (rewrites == 0) R6A_CHECK(differing == 0);
    return 0;
}

// ---- workspace fixtures ----
inline mg::Composition scoreA() {
    mg::Composition c;
    c.title = "Renders A";
    mg::Track lead;
    lead.id = c.allocateId();
    lead.name = "Lead";
    lead.channel = 0;
    lead.program = 73;
    for (int i = 0; i < 8; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 240;
        n.duration = 240;
        n.pitch = 60 + (i * 5) % 12;
        n.velocity = 70 + i;
        lead.notes.push_back(n);
    }
    // A same-key overlap the V3 export rewrites (stored scores keep velocities in 1..127).
    mg::Note over;
    over.id = c.allocateId();
    over.start = 120;
    over.duration = 480;
    over.pitch = 65;  // the note at tick 240 has pitch 65
    over.velocity = 127;
    lead.notes.push_back(over);
    c.tracks.push_back(lead);
    mg::Track bass;
    bass.id = c.allocateId();
    bass.name = "Bass";
    bass.channel = 1;
    bass.program = 33;
    for (int i = 0; i < 4; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 480;
        n.pitch = 36 + i;
        bass.notes.push_back(n);
    }
    c.tracks.push_back(bass);
    return c;
}
inline mg::Composition scoreB() {
    mg::Composition c = scoreA();
    c.title = "Renders B";
    c.tracks[1].notes.pop_back();
    c.tracks[0].notes[0].pitch = 72;
    return c;
}

inline bool commitScore(WorkspaceService& svc, const std::string& branch, mg::Composition c, ChangeKind kind = ChangeKind::ManualEdit) {
    auto head = svc.snapshot(branch);
    if (!head.ok()) return false;
    ChangeRequest r;
    r.branch = branch;
    r.baseToken = head->token.str();
    auto env = envelopeFromScore(std::move(c));
    if (!env.ok()) {
        std::fprintf(stderr, "envelope: %s %s\n", env.error().code.c_str(), env.error().message.c_str());
        return false;
    }
    r.proposed = env.value();
    r.kind = kind;
    r.reason = "MG-676 fixture";
    auto done = svc.commit(r, Actor::user());
    if (!done.ok()) std::fprintf(stderr, "commit: %s %s\n", done.error().code.c_str(), done.error().message.c_str());
    return done.ok();
}

// main (score A), "draft ✓ 1" (score B), "alt" (forked from main, same head), "zz headless" (no head).
inline int buildWorkspace(WorkspaceStore& store) {
    auto svc = WorkspaceService::create(store, "renders");
    R6A_CHECK(svc.ok());
    auto& s = svc.value();
    R6A_CHECK(commitScore(s, "main", scoreA()));
    R6A_CHECK(s.createBranch("draft \xE2\x9C\x93 1", BranchKind::Draft, "main", Actor::user()).ok());
    R6A_CHECK(commitScore(s, "draft \xE2\x9C\x93 1", scoreB()));
    R6A_CHECK(s.createBranch("alt", BranchKind::Alternative, "main", Actor::user()).ok());
    auto id = processIdGenerator().next<IdKind::Branch>();
    R6A_CHECK(id.ok());
    BranchRecord headless;
    headless.id = id.value();
    headless.name = "zz headless";
    headless.kind = BranchKind::Draft;
    headless.createdAt = utcNow();
    auto tx = store.write();
    R6A_CHECK(tx.ok());
    R6A_CHECK(tx.value()->insertBranch(headless).ok());
    R6A_CHECK(tx.value()->commit().ok());
    return 0;
}

inline const ArchiveRenderFile* fileNamed(const ArchiveRenderSet& set, const std::string& name) {
    for (const auto& f : set.files)
        if (f.name == name) return &f;
    return nullptr;
}

// Head scores by revision id, read back from the store (the oracle for FR-005).
inline std::map<std::string, mg::Composition> headScores(StoreReader& reader) {
    std::map<std::string, mg::Composition> out;
    auto branches = reader.branches();
    if (!branches.ok()) return out;
    for (const auto& b : branches.value()) {
        if (!b.head) continue;
        auto rec = reader.revision(*b.head);
        if (!rec.ok() || !rec.value()) continue;
        auto blob = reader.blobs().get(rec.value()->scoreHash, BlobKind::Score);
        if (!blob.ok()) continue;
        auto j = mg::Json::parse(blob.value());
        if (!j.ok()) continue;
        auto c = mg::compositionFromJson(j.value());
        if (c.ok()) out.emplace(b.head->str(), c.value());
    }
    return out;
}

// Checks a render set (renderHeads output, or the renders read back from an archive) against the store's heads.
inline int checkRenderSet(const std::vector<std::pair<std::string, std::string>>& files, StoreReader& reader, bool expectTruncated,
                          std::size_t expectRendered) {
    std::map<std::string, std::string> byName(files.begin(), files.end());
    R6A_CHECK(byName.count(kArchiveRenderIndexEntry));
    auto idx = mg::Json::parse(byName[kArchiveRenderIndexEntry]);
    R6A_CHECK(idx.ok());
    const auto& o = idx.value();
    R6A_CHECK((keysOf(o) == std::set<std::string>{"schema", "head_count", "rendered_heads", "truncated", "heads"}));
    R6A_CHECK(o["schema"].asString() == kArchiveRenderIndexSchema);
    R6A_CHECK(o["truncated"].asBool() == expectTruncated);
    R6A_CHECK(static_cast<std::size_t>(o["rendered_heads"].asInt()) == expectRendered);
    auto branches = reader.branches();
    R6A_CHECK(branches.ok());
    std::size_t withHead = 0;
    for (const auto& b : branches.value())
        if (b.head) ++withHead;
    R6A_CHECK(static_cast<std::size_t>(o["head_count"].asInt()) == withHead);
    const auto& heads = o["heads"].asArray();
    R6A_CHECK(heads.size() == withHead);  // the headless branch is not listed
    const auto scores = headScores(reader);
    std::string prev;
    std::set<std::string> renderedRevs;
    for (const auto& h : heads) {
        R6A_CHECK((keysOf(h) == std::set<std::string>{"branch", "kind", "revision", "score_hash", "midi", "notes"}));
        R6A_CHECK(prev.empty() || prev < h["branch"].asString());  // sorted by branch name
        prev = h["branch"].asString();
        if (h["midi"].isNull()) continue;
        const std::string rev = h["revision"].asString();
        R6A_CHECK(h["midi"].asString() == "renders/" + rev + ".mid" && h["notes"].asString() == "renders/" + rev + ".notes.json");
        R6A_CHECK(byName.count(h["midi"].asString()) && byName.count(h["notes"].asString()));
        R6A_CHECK(scores.count(rev));
        const std::string& notes = byName[h["notes"].asString()];
        auto nj = mg::Json::parse(notes);
        R6A_CHECK(nj.ok());
        // FR-012: nothing beyond notes, track fields, ids and hashes.
        R6A_CHECK((keysOf(nj.value()) == std::set<std::string>{"schema", "revision", "score_hash", "smf_export_version", "ticks_per_quarter",
                                                               "overlap_rewrites", "tempos", "tracks"}));
        for (const auto& t : nj.value()["tracks"].asArray()) {
            R6A_CHECK((keysOf(t) == std::set<std::string>{"index", "name", "channel", "program", "notes"}));
            for (const auto& n : t["notes"].asArray()) R6A_CHECK((keysOf(n) == std::set<std::string>{"pitch", "start", "duration", "velocity"}));
        }
        R6A_CHECK(nj.value()["revision"].asString() == rev && nj.value()["score_hash"].asString() == h["score_hash"].asString());
        if (checkRenderAgainstScore(byName[h["midi"].asString()], notes, &scores.at(rev)) != 0) return 1;
        renderedRevs.insert(rev);
    }
    R6A_CHECK(renderedRevs.size() == expectRendered);
    // Exactly the index plus one pair per rendered head.
    R6A_CHECK(byName.size() == 1 + 2 * expectRendered);
    return 0;
}

inline std::vector<std::pair<std::string, std::string>> asPairs(const ArchiveRenderSet& set) {
    std::vector<std::pair<std::string, std::string>> v;
    for (const auto& f : set.files) v.emplace_back(f.name, f.bytes);
    return v;
}

// A container laid out like an archive (manifest first; dummy snapshot entries) holding the given render files.
// `unlisted` adds an entry the manifest does not list; `alter` packs different bytes than the manifest's hash.
inline int writeTestArchive(const fs::path& target, const std::vector<std::pair<std::string, std::string>>& renders,
                            const std::string& unlisted = {}, const std::string& alter = {}) {
    ArchiveManifest m;
    m.archiveId = "test";
    m.createdAt = utcNow();
    m.workspaceId = "ws_test";
    m.schemaVersion = 1;
    std::vector<ContainerSource> sources;
    auto add = [&](const std::string& name, const std::string& bytes) {
        m.entries.push_back({name, mg::sha256Hex(bytes), static_cast<std::uint64_t>(bytes.size())});
        sources.push_back({name, {}, name == alter ? bytes + "x" : bytes});
    };
    add(kArchiveBackupManifestEntry, "{}");
    add(kArchiveDatabaseEntry, "not a database");
    for (const auto& [n, b] : renders) add(n, b);
    std::sort(m.entries.begin(), m.entries.end(), [](const auto& a, const auto& b) { return a.name < b.name; });
    if (alter.size()) {
        for (auto& s : sources)
            if (s.name == alter) {
                for (auto& e : m.entries)
                    if (e.name == alter) e.bytes = s.bytes.size();  // same size, so only the hash differs
            }
    }
    if (!unlisted.empty()) sources.push_back({unlisted, {}, "x"});
    sources.insert(sources.begin(), ContainerSource{kArchiveManifestEntry, {}, archiveManifestToJson(m)});
    R6A_CHECK(writeContainer(mg::pathToUtf8(target), sources).ok());
    return 0;
}

// ---- core.r6_archive_data_only, Qt-free part ----
inline int dataOnlyCore(const fs::path& work) {
    MemoryWorkspaceStore store;
    if (buildWorkspace(store) != 0) return 1;
    auto reader = store.read();
    R6A_CHECK(reader.ok());
    auto set = renderHeads(*reader.value());
    R6A_CHECK(set.ok());
    // main and alt share a head: 2 distinct heads, 3 branches with a head.
    R6A_CHECK(set->renderedHeads == 2 && set->headCount == 3 && !set->truncated);
    R6A_CHECK(set->files.size() == 5 && set->files.back().name == kArchiveRenderIndexEntry);
    for (const auto& f : set->files) R6A_CHECK(validArchiveRenderName(f.name));
    R6A_CHECK(set->bytes() > 0);
    if (checkRenderSet(asPairs(set.value()), *reader.value(), false, 2) != 0) return 1;
    // Deterministic: the same snapshot renders the same bytes.
    auto again = renderHeads(*reader.value());
    R6A_CHECK(again.ok() && asPairs(again.value()) == asPairs(set.value()));
    // The overlap of score A is counted.
    {
        auto r = renderScore(scoreA(), "rev_x", "h");
        R6A_CHECK(r.overlapRewrites >= 1 && r.notes == 13);
        if (checkRenderAgainstScore(r.midi, r.notesJson, nullptr) != 0) return 1;
        const mg::Composition a = scoreA();
        if (checkRenderAgainstScore(r.midi, r.notesJson, &a) != 0) return 1;
    }
    // Empty score: a valid MIDI file without notes and an empty note list.
    {
        mg::Composition empty;
        auto r = renderScore(empty, "rev_x", "h");
        const auto smf = smfNotes(r.midi);
        R6A_CHECK(smf.ok && smf.notes.empty() && r.notes == 0);
        if (checkRenderAgainstScore(r.midi, r.notesJson, &empty) != 0) return 1;
    }
    // Cap: one head; main is rendered although it is the oldest (MG-4921), and alt with the same version; the draft is listed with
    // null entries and returned by name.
    {
        auto capped = renderHeads(*reader.value(), 1);
        R6A_CHECK(capped.ok() && capped->truncated && capped->renderedHeads == 1 && capped->headCount == 3);
        auto branches = reader.value()->branches();
        for (const auto& b : branches.value())
            if (b.kind == BranchKind::Main) R6A_CHECK(fileNamed(capped.value(), "renders/" + b.head->str() + ".mid"));
        R6A_CHECK(capped->withoutCopy.size() == 1 && capped->withoutCopy[0].branch == "draft \xE2\x9C\x93 1" && capped->withoutCopy[0].reason == "room");
        if (checkRenderSet(asPairs(capped.value()), *reader.value(), true, 1) != 0) return 1;
    }
    // MG-4921: a version with a file one byte above the size limit gets no files and takes no place; at the limit it gets them.
    {
        R6A_CHECK(set->withoutCopy.empty());
        std::size_t largest = 0, smaller = 0;  // scoreA has one note more than scoreB, so its note list is the larger one
        for (const auto& f : set->files)
            if (f.name != kArchiveRenderIndexEntry) largest = std::max(largest, f.bytes.size());
        for (const auto& f : set->files)
            if (f.name != kArchiveRenderIndexEntry && f.bytes.size() < largest && f.name.find(".notes.json") != std::string::npos) smaller = f.bytes.size();
        R6A_CHECK(smaller > 0 && smaller < largest);
        auto fits = renderHeads(*reader.value(), 2, largest);
        R6A_CHECK(fits.ok() && fits->withoutCopy.empty() && asPairs(fits.value()) == asPairs(set.value()));
        auto big = renderHeads(*reader.value(), 1, largest - 1);
        R6A_CHECK(big.ok() && big->renderedHeads == 1 && big->withoutCopy.size() == 2);  // alt and main share the larger version
        R6A_CHECK(big->withoutCopy[0].branch == "alt" && big->withoutCopy[1].branch == "main" && big->withoutCopy[1].reason == "size");
        if (checkRenderSet(asPairs(big.value()), *reader.value(), true, 1) != 0) return 1;
        const auto lines = headsWithoutCopyLines(big->withoutCopy);
        R6A_CHECK(lines.size() == 1 && lines[0] == "the readable copies (MIDI file and list of notes) of 2 branches, because a file would be larger than 16 MiB: "
                                                   "'alt', 'main'; a restore returns these branches with every version");
    }
    // Names.
    R6A_CHECK(validArchiveRenderName("renders/index.json"));
    R6A_CHECK(!validArchiveRenderName("renders/evil.txt") && !validArchiveRenderName("renders/rev_x.mid") &&
              !validArchiveRenderName("renders/../x.mid") && !validArchiveRenderName("renders/") && !validArchiveRenderName("index.json"));
    // Database-free read of an archive container (FR-006).
    std::error_code ec;
    fs::create_directories(work, ec);
    const fs::path good = work / "renders.mgarchive";
    fs::remove(good, ec);
    if (writeTestArchive(good, asPairs(set.value())) != 0) return 1;
    auto read = readArchiveRenders(mg::pathToUtf8(good));
    R6A_CHECK(read.ok());
    R6A_CHECK(read->files == asPairs(set.value()) || [&] {
        auto a = asPairs(set.value());
        std::sort(a.begin(), a.end());
        return read->files == a;
    }());
    R6A_CHECK(!read->index.empty());
    if (checkRenderSet(read->files, *reader.value(), false, 2) != 0) return 1;
    // An archive without renders: empty, not an error.
    const fs::path none = work / "none.mgarchive";
    fs::remove(none, ec);
    if (writeTestArchive(none, {}) != 0) return 1;
    auto empty = readArchiveRenders(mg::pathToUtf8(none));
    R6A_CHECK(empty.ok() && empty->empty() && empty->index.empty());
    // Planted faults (SC-004).
    const std::string someMidi = set->files.front().name;
    const fs::path altered = work / "altered.mgarchive";
    fs::remove(altered, ec);
    if (writeTestArchive(altered, asPairs(set.value()), {}, someMidi) != 0) return 1;
    auto bad = readArchiveRenders(mg::pathToUtf8(altered));
    R6A_CHECK(!bad.ok() && bad.error().code == "ws.archive.hash");
    const fs::path unlisted = work / "unlisted.mgarchive";
    fs::remove(unlisted, ec);
    if (writeTestArchive(unlisted, asPairs(set.value()), "renders/rev_00000000-0000-0000-0000-000000000000.mid") != 0) return 1;
    auto bad2 = readArchiveRenders(mg::pathToUtf8(unlisted));
    R6A_CHECK(!bad2.ok() && bad2.error().code == "ws.archive.entries");
    const fs::path misnamed = work / "misnamed.mgarchive";
    fs::remove(misnamed, ec);
    auto withBadName = asPairs(set.value());
    withBadName.emplace_back("renders/evil.txt", "x");
    if (writeTestArchive(misnamed, withBadName) != 0) return 1;
    auto bad3 = readArchiveRenders(mg::pathToUtf8(misnamed));
    R6A_CHECK(!bad3.ok() && bad3.error().code == "ws.archive.entries");
    // A raw byte flip inside a render is caught by the container checksum (ws.archive.crc) before the hash.
    {
        std::string bytes = readAll(good);
        const auto at = bytes.find("MThd");
        R6A_CHECK(at != std::string::npos);
        bytes[at + 20] = static_cast<char>(bytes[at + 20] ^ 0x01);
        const fs::path flipped = work / "flipped.mgarchive";
        writeAll(flipped, bytes);
        auto bad4 = readArchiveRenders(mg::pathToUtf8(flipped));
        R6A_CHECK(!bad4.ok() && (bad4.error().code == "ws.archive.crc" || bad4.error().code == "ws.archive.hash"));
    }
    // The archive manifest keeps accepting render entries.
    auto dir = readContainerDirectory(mg::pathToUtf8(good));
    R6A_CHECK(dir.ok());
    auto mtext = readContainerEntry(mg::pathToUtf8(good), dir.value().front(), kMaxArchiveManifestBytes);
    R6A_CHECK(mtext.ok() && archiveManifestFromJson(mtext.value()).ok());
    return 0;
}

// ---- core.r6_archive_cross_version, Qt-free part ----
// Opens the committed fixture: container and manifest, every entry's size and SHA-256, the renders without the
// database, the MidiGenesis MIDI reader and the independent reader against the note list, and expected.json.
inline int crossVersionCore(const fs::path& fixtureDir, const fs::path& work) {
    const fs::path expectedPath = fixtureDir / "expected.json";
    auto ej = mg::Json::parse(readAll(expectedPath));
    R6A_CHECK(ej.ok() && ej.value()["schema"].asString() == "mg.r6.archive_fixture/1");
    const auto& e = ej.value();
    const fs::path archive = fixtureDir / e["archive"].asString();
    const std::string bytes = readAll(archive);
    R6A_CHECK(!bytes.empty() && mg::sha256Hex(bytes) == e["archive_sha256"].asString());
    // The fixture song it was written from is unchanged.
    const fs::path song = fixtureDir / e["song"].asString();
    R6A_CHECK(mg::sha256Hex(readAll(song)) == e["song_sha256"].asString());
    auto dir = readContainerDirectory(mg::pathToUtf8(archive));
    R6A_CHECK(dir.ok());
    auto mtext = readContainerEntry(mg::pathToUtf8(archive), dir.value().front(), kMaxArchiveManifestBytes);
    R6A_CHECK(mtext.ok());
    auto manifest = archiveManifestFromJson(mtext.value());
    R6A_CHECK(manifest.ok());
    R6A_CHECK(manifest->entries.size() + 1 == dir.value().size());
    std::error_code ec;
    const fs::path scratch = work / "entries";
    fs::remove_all(scratch, ec);
    fs::create_directories(scratch, ec);
    std::size_t i = 0;
    for (std::size_t k = 1; k < dir.value().size(); ++k) {
        const auto& entry = dir.value()[k];
        const fs::path out = scratch / ("e" + std::to_string(i++));
        R6A_CHECK(extractContainerEntry(mg::pathToUtf8(archive), entry, mg::pathToUtf8(out)).ok());
        auto h = mg::sha256File(mg::pathToUtf8(out));
        R6A_CHECK(h.ok());
        bool found = false;
        for (const auto& r : manifest->entries)
            if (r.name == entry.name) {
                R6A_CHECK(r.sha256 == h.value().first && r.bytes == h.value().second);
                found = true;
            }
        R6A_CHECK(found);
    }
    auto renders = readArchiveRenders(mg::pathToUtf8(archive));
    R6A_CHECK(renders.ok() && !renders->empty());
    auto idx = mg::Json::parse(renders->index);
    R6A_CHECK(idx.ok() && idx.value()["schema"].asString() == kArchiveRenderIndexSchema);
    const auto& heads = e["heads"].asArray();
    R6A_CHECK(heads.size() == idx.value()["heads"].asArray().size());
    for (const auto& h : heads) {
        const std::string rev = h["revision"].asString();
        const std::string* midi = renders->find("renders/" + rev + ".mid");
        const std::string* notes = renders->find("renders/" + rev + ".notes.json");
        R6A_CHECK(midi && notes);
        R6A_CHECK(mg::sha256Hex(*midi) == h["midi_sha256"].asString() && mg::sha256Hex(*notes) == h["notes_sha256"].asString());
        if (checkRenderAgainstScore(*midi, *notes, nullptr) != 0) return 1;
        // The current build's MIDI reader reads the archived render to the same notes.
        auto smf = mg::midi::readSmf(std::vector<std::uint8_t>(midi->begin(), midi->end()));
        R6A_CHECK(smf.ok());
        std::size_t count = 0;
        for (const auto& t : smf.value().tracks)
            for (const auto& ev : t.events)
                if (!ev.isMeta() && !ev.isSysEx() && ev.kind() == 0x90 && ev.data.size() == 2 && ev.data[1] > 0) ++count;
        R6A_CHECK(count == static_cast<std::size_t>(h["notes"].asInt()));
        R6A_CHECK(smfNotes(*midi).notes.size() == count);
        R6A_CHECK(static_cast<std::size_t>(smf.value().tracks.size()) == static_cast<std::size_t>(h["tracks"].asInt()) + 1);
    }
    // One render byte changed in place: the open fails, never a silent pass.
    {
        std::string flipped = bytes;
        const auto at = flipped.find("MThd");
        R6A_CHECK(at != std::string::npos);
        flipped[at + 30] = static_cast<char>(flipped[at + 30] ^ 0x01);
        const fs::path copy = work / "flipped.mgarchive";
        writeAll(copy, flipped);
        auto bad = readArchiveRenders(mg::pathToUtf8(copy));
        R6A_CHECK(!bad.ok() && (bad.error().code == "ws.archive.crc" || bad.error().code == "ws.archive.hash"));
    }
    return 0;
}

}  // namespace r6a
