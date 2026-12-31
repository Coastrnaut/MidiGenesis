// MG-1140 (Round 8, b5 Revision 3): `studio listen packet` and `studio listen unblind` (studio family mg.studio.cli/1).
// packet: reads lp-config.json, refuses before reading any song (forbidden path, key inside the packet, existing
// outputs, a bin-manifest that does not list this executable, invalid pair/pool rows), draws with the two seeded
// streams (listening_draw.h), writes the draw to the key, renders every drawn song once through ONE render path
// (FluidSynth from the host, or the oscillator for the whole packet), cuts the excerpt (listening_excerpt.h,
// blind::cutExcerpt), encodes 16-bit WAVs, measures BS.1770-5 loudness (logged only; RMS normalisation is the rule),
// then copies the packet in trial order with one shared modification time. The key, build.log and provenance.json stay
// in the key folder; the listener folder never holds a source path, arm, lane, brief, seed label, build or version.
// unblind: joins a locked sheet v2 with the key (studio_listen_sheet.cpp); counts only, no test statistic.
// Offline, no provider, no network. Contract: specs/1140-mg-1140-listening-packet/contracts/studio-listen.md.
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <random>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "studio_listen.h"

#include "midigenesis/analysis/blind_listening.h"
#include "midigenesis/analysis/listening_draw.h"
#include "midigenesis/analysis/listening_excerpt.h"
#include "midigenesis/analysis/preference_loop.h"
#include "midigenesis/core/project.h"
#include "midigenesis/export/audio.h"
#include "midigenesis/export/loudness_bs1770.h"
#include "midigenesis/export/package.h"
#include "midigenesis/midi/smf.h"

namespace mg::studio {

namespace fs = std::filesystem;
namespace L = mg::analysis::listen;

namespace listen {

std::string lowerAscii(std::string s) {
    for (auto& c : s) c = static_cast<char>((c >= 'A' && c <= 'Z') ? c - 'A' + 'a' : c);
    return s;
}

bool forbiddenPath(const std::string& p) { return lowerAscii(p).find("holdout") != std::string::npos; }

double roundTo(double x, int digits) {
    const double f = std::pow(10.0, digits);
    return std::round(x * f) / f;
}

std::string readable(const fs::path& p) { return p.generic_string(); }

Result<std::string> readBytes(const std::string& path, std::size_t limit) {
    auto t = readText(path, limit);
    if (!t) return Result<std::string>::fail("listen.io", "cannot read " + path + ": " + t.error().message);
    return t.value();
}

Status writeBytes(const fs::path& p, const std::string& bytes) {
    std::ofstream o(p, std::ios::binary | std::ios::trunc);
    o.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    o.close();
    if (!o) return Status::fail("listen.io", "cannot write " + readable(p));
    return okStatus();
}

}  // namespace listen

namespace {

using namespace listen;
using R = Result<Json>;

constexpr const char* kLabel = "exploratory listening; round8 build, not main";
constexpr const char* kLufsMethod =
    "ITU-R BS.1770-5 integrated, K-weighting derived at 44100 Hz, abs gate -70 LUFS, rel gate -10 LU, 400 ms blocks, "
    "75% overlap, measured on the final 16-bit excerpt";
constexpr int kRate = 44100;
constexpr std::size_t kExcerptFrames = 1984500;

// README.txt (b5 section 8): fixed text; the three O8 lines and the hard-stop line (rulings section 66 G6) byte for byte.
const char* kReadme =
    "Listening session\n"
    "\n"
    "One session, 60 minutes at most. Use any audio player; no DAW is needed.\n"
    "Set a 60-minute timer when you start. Stop when it rings; items you have not answered count as not rated.\n"
    "Write the start time in session_start_est on sheet.csv.\n"
    "\n"
    "Part A: play partA.m3u8. Each trial has two files, A then B. Listen to A, then B; replays are allowed.\n"
    "For each trial write A, B or none in the choice column.\n"
    "In part A, `none` means no preference. It is a valid answer. Use it when you have no preference; do not guess.\n"
    "\n"
    "After part A, stop for 1 to 2 minutes before part B. Write the clock time when the pause starts and when it ends.\n"
    "\n"
    "Part B: play partB.m3u8. For each item write usable, weak or garbage in the rating column\n"
    "(garbage = unmusical, broken or silent). A one-line reason is optional.\n"
    "Write the clock time (HH:MM:SS) in `time_est` each time you enter an answer.\n"
    "If time runs short, stop part B and write the last item reached in part_b_stopped_after.\n"
    "Write the end time in session_end_est. Do not open any other folder.\n";

struct LaneCfg {
    std::string name, build, renderer;
    std::vector<std::string> indexFiles;
};
struct Config {
    std::string path, sha256, dir;
    std::string pairs, pool;
    std::vector<LaneCfg> lanes;
    std::uint64_t drawSeed = L::kDefaultDrawSeed, orderSeed = L::kDefaultOrderSeed;
    bool drawSeedDefaulted = false, orderSeedDefaulted = false;
    std::string rendererName, library, librarySha256, soundFont, approvalManifest;
    std::string limitationFile, reportFile;
};

std::string resolve(const std::string& p, const std::string& base) {
    if (p.empty()) return p;
    const fs::path fp = fs::path(p);
    return (fp.is_absolute() ? fp : fs::path(base) / fp).lexically_normal().generic_string();
}

std::string str(const Json& j) { return j.isString() ? j.asString() : std::string(); }

Result<Config> readConfig(const std::string& path) {
    using RC = Result<Config>;
    Config c;
    c.path = path;
    auto bytes = readBytes(path, 4u * 1024u * 1024u);
    if (!bytes) return bytes.error();
    c.sha256 = sha256Hex(bytes.value());
    auto j = Json::parse(bytes.value());
    if (!j || !j.value().isObject()) return RC::fail("listen.validation", "lp-config.json is not a JSON object");
    const Json& o = j.value();
    c.dir = fs::absolute(fs::path(path)).parent_path().generic_string();
    c.pairs = resolve(str(o["pairs"]), c.dir);
    c.pool = resolve(str(o["pool"]), c.dir);
    if (c.pairs.empty()) return RC::fail("listen.validation", "lp-config.json names no pairs file");
    if (!o["lanes"].isArray()) return RC::fail("listen.validation", "lp-config.json needs a lanes array");
    std::set<std::string> names;
    for (const auto& l : o["lanes"].asArray()) {
        LaneCfg lc;
        lc.name = str(l["name"]);
        lc.build = str(l["build"]);
        lc.renderer = str(l["renderer"]);
        if (lc.name.empty() || !names.insert(lc.name).second)
            return RC::fail("listen.validation", "lp-config.json lanes need distinct non-empty names");
        if (!l["index_files"].isArray()) return RC::fail("listen.validation", "lane " + lc.name + " needs index_files");
        for (const auto& f : l["index_files"].asArray()) lc.indexFiles.push_back(resolve(str(f), c.dir));
        c.lanes.push_back(lc);
    }
    auto seed = [&](const char* k, std::uint64_t& v, bool& defaulted) -> Status {
        if (!o.contains(k)) {
            defaulted = true;  // rulings section 34 O-h defaults
            return okStatus();
        }
        if (!o[k].isInt() || o[k].asInt() < 0) return Status::fail("listen.validation", std::string(k) + " must be a non-negative integer");
        v = static_cast<std::uint64_t>(o[k].asInt());
        return okStatus();
    };
    if (auto s = seed("draw_seed", c.drawSeed, c.drawSeedDefaulted); !s) return s.error();
    if (auto s = seed("order_seed", c.orderSeed, c.orderSeedDefaulted); !s) return s.error();
    const Json& r = o["renderer"];
    c.rendererName = str(r["name"]);
    c.library = resolve(str(r["fluidsynth_library"]), c.dir);
    c.librarySha256 = str(r["fluidsynth_sha256"]);
    c.soundFont = resolve(str(r["soundfont"]), c.dir);
    c.approvalManifest = resolve(str(r["approval_manifest"]), c.dir);
    c.limitationFile = resolve(str(o["limitation_text_file"]), c.dir);
    c.reportFile = resolve(str(o["report_table_file"]), c.dir);
    if (c.limitationFile.empty() || c.reportFile.empty())
        return RC::fail("listen.validation", "lp-config.json needs limitation_text_file and report_table_file");
    return c;
}

std::vector<std::string> configPaths(const Config& c) {
    std::vector<std::string> v = {c.pairs, c.pool, c.library, c.soundFont, c.approvalManifest, c.limitationFile, c.reportFile};
    for (const auto& l : c.lanes) v.insert(v.end(), l.indexFiles.begin(), l.indexFiles.end());
    return v;
}

bool sameOrInside(const std::string& a, const std::string& folder) { return pref::pathInsideFolder(a, folder); }

// Lane index rows: `file` or `path` and `sha256` columns only (FR-003); relative paths against the index's folder.
Result<std::vector<L::PoolRow>> laneRows(const Config& c, std::vector<std::pair<std::string, std::string>>& indexHashes) {
    using RP = Result<std::vector<L::PoolRow>>;
    std::vector<L::PoolRow> out;
    for (const auto& lane : c.lanes)
        for (const auto& f : lane.indexFiles) {
            auto b = readBytes(f, 64u * 1024u * 1024u);
            if (!b) return b.error();
            indexHashes.emplace_back(f, sha256Hex(b.value()));
            auto t = L::parseCsv(b.value(), {"file", "sha256"});
            if (!t) t = L::parseCsv(b.value(), {"path", "sha256"});
            if (!t) return RP::fail(t.error().code, f + ": " + t.error().message);
            const std::string base = fs::absolute(fs::path(f)).parent_path().generic_string();
            for (const auto& row : t.value().rows) out.push_back({lane.name, resolve(row[0], base), row[1]});
        }
    return out;
}

struct Item {  // one WAV
    std::string name, sourcePath, sha256, arm, lane, build, briefId, seedLabel;
    bool partA = false;
    Json record = Json::object();
    std::optional<double> lufs;
    std::string sectionStatus, sectionType;
    std::string wavBytes;  // in memory until staged
};

struct Rendered {
    std::string wav;
    Json record;
    std::optional<double> lufs;
    std::string sectionStatus, sectionType;
    std::vector<std::string> log;
};

Result<Rendered> renderOne(const std::string& midBytes, const exporter::SynthBackend& backend) {
    using RR = Result<Rendered>;
    Rendered out;
    const std::vector<std::uint8_t> bytes(midBytes.begin(), midBytes.end());
    auto smf = midi::readSmf(bytes);
    if (!smf) return RR::fail("listen.render_failed", "SMF read: " + smf.error().message);
    midi::ImportReport rep;
    auto comp = midi::smfToComposition(smf.value(), rep);
    if (!comp) return RR::fail("listen.render_failed", "SMF import: " + comp.error().message);
    const Composition& c = comp.value();
    int markerWarnings = 0;
    for (const auto& w : rep.warnings)
        if (w.code == "import.marker_misaligned" || w.code == "import.marker_unused") ++markerWarnings;
    const auto start = L::excerptStart(c);
    const auto section = L::sectionAtBar(c, start.startBarIndex);
    audio::Buffer whole;
    whole.sampleRate = kRate;
    whole.channels = 2;
    if (!start.noNotes) {
        audio::RenderOptions ro;
        ro.sampleRate = kRate;
        ro.tailSeconds = 1.0;
        ro.maxSeconds = 1800.0;
        auto r = backend.render(c, ro);
        if (!r) return RR::fail("listen.render_failed", r.error().code + ": " + r.error().message);
        whole = std::move(r).take();
        if (const std::string name = backend.nameFor(c, ro); name != backend.name()) out.log.push_back("renderer=" + name);  // MG-3544
        if (whole.sampleRate != kRate || whole.channels != 2)
            return RR::fail("listen.render_failed", "the renderer did not return 44100 Hz stereo");
    }
    blind::ExcerptOptions eo;
    eo.startSeconds = start.startSeconds;
    auto ex = blind::cutExcerpt(whole, eo);
    if (!ex) return RR::fail(ex.error().code == "listen.clipping" ? "listen.clipping" : "listen.render_failed", ex.error().message);
    const auto& e = ex.value();
    if (e.audio.frames() != kExcerptFrames) return RR::fail("listen.render_failed", "excerpt length differs from 1,984,500 frames");
    const auto wav = audio::encodeWav16(e.audio);
    out.wav.assign(wav.begin(), wav.end());
    std::vector<std::int16_t> pcm((wav.size() - 44) / 2);
    for (std::size_t i = 0; i < pcm.size(); ++i)
        pcm[i] = static_cast<std::int16_t>(static_cast<std::uint16_t>(wav[44 + 2 * i] | (wav[45 + 2 * i] << 8)));
    const auto loud = audio::bs1770::integratedLoudnessPcm16(pcm.data(), pcm.size() / 2, 2, kRate);
    out.lufs = loud.lufs ? std::optional<double>(roundTo(*loud.lufs, 2)) : std::nullopt;
    out.sectionStatus = section.status;
    out.sectionType = section.type;
    Json& r = out.record;
    r = Json::object();
    r["length_seconds"] = start.lengthSeconds;
    r["start_bar"] = start.startBar;
    r["start_seconds"] = start.startSeconds;
    r["start_fraction"] = roundTo(start.startFraction, 4);
    r["pad_seconds"] = roundTo(e.padSeconds, 6);
    r["gain_db"] = roundTo(e.gainDb, 4);
    r["rms_after_dbfs"] = roundTo(e.rmsAfterDbfs, 4);
    r["peak_after_dbfs"] = roundTo(e.peakAfterDbfs, 4);
    r["fade_in_frames"] = static_cast<std::int64_t>(e.fadeInFrames);
    r["fade_out_frames"] = static_cast<std::int64_t>(e.fadeOutFrames);
    Json flags = Json::object();
    flags["peak_limited"] = e.peakLimited;
    flags["silent"] = e.silent;
    flags["no_notes"] = start.noNotes;
    flags["lufs_undefined"] = !loud.lufs.has_value();
    flags["section_label_truncated"] = section.labelTruncated;
    r["flags"] = flags;
    r["wav_sha256"] = sha256Hex(out.wav);
    r["wav_bytes"] = static_cast<std::int64_t>(out.wav.size());
    r["lufs_integrated"] = out.lufs ? Json(*out.lufs) : Json();
    r["lufs_blocks_total"] = static_cast<std::int64_t>(loud.blocksTotal);
    r["lufs_blocks_kept"] = static_cast<std::int64_t>(loud.blocksKept);
    r["section_status"] = section.status;
    r["section_label"] = section.label;
    r["section_type"] = section.type;
    r["section_index"] = section.index;
    r["section_count"] = section.count;
    r["section_import_warnings"] = markerWarnings;
    char buf[400];
    std::snprintf(buf, sizeof buf,
                  "L=%.17g start_bar=%d S=%.17g pad_seconds=%.17g gain_db=%.17g rms_after=%.17g peak_after=%.17g "
                  "lufs=%s blocks=%zu/%zu section=%s",
                  start.lengthSeconds, start.startBar, start.startSeconds, e.padSeconds, e.gainDb, e.rmsAfterDbfs,
                  e.peakAfterDbfs, loud.lufs ? std::to_string(*loud.lufs).c_str() : "null", loud.blocksKept, loud.blocksTotal,
                  section.status.c_str());
    out.log.push_back(buf);
    return out;
}

std::string sheetCsv(const std::string& packetId, const L::DrawResult& d) {
    std::string s = "# midigenesis owner listening sheet v2\n";
    s += "packet_id," + packetId + "\n";
    for (const char* k : {"provenance", "session_start_est", "pause_start_est", "pause_end_est", "session_end_est", "part_b_stopped_after"})
        s += std::string(k) + ",\n";
    s += "part,item,file_a,file_b,choice,rating,time_est,reason\n";
    for (const auto& t : d.part_a) s += "A," + t.trial + "," + t.file_a + "," + t.file_b + ",,,,\n";
    for (const auto& b : d.part_b) s += "B," + b.item + "," + b.filename + ",,,,,\n";
    return s;
}

R cmdPacket(Invocation& inv) {
    const Json& p = inv.params;
    const std::string configPath = str(p["config"]), packet = str(p["packet"]), keyDir = str(p["key_dir"]),
                      binManifest = str(p["bin_manifest"]), branch = str(p["build_branch"]), commit = str(p["build_commit"]);
    const std::string rendererOpt = p.contains("renderer") ? str(p["renderer"]) : std::string("fluidsynth");
    if (configPath.empty() || packet.empty() || keyDir.empty() || binManifest.empty() || branch.empty() || commit.empty())
        return R::fail("listen.usage", "give --config, --packet, --key-dir, --bin-manifest, --build-branch and --build-commit");
    if (rendererOpt != "fluidsynth" && rendererOpt != "osc") return R::fail("listen.usage", "--renderer is fluidsynth or osc");
    // FR-002, in order, before any song is read.
    for (const auto& a : {configPath, packet, keyDir, binManifest})
        if (forbiddenPath(a)) return R::fail("listen.forbidden_path", "a given path names a forbidden folder; nothing was read");
    if (sameOrInside(keyDir, packet)) return R::fail("listen.key_inside", "the key folder must be outside the packet folder");
    auto cfg = readConfig(configPath);
    if (!cfg) return cfg.error();
    const Config& c = cfg.value();
    for (const auto& path : configPaths(c))
        if (forbiddenPath(path)) return R::fail("listen.forbidden_path", "lp-config.json names a forbidden folder; no song was read");
    std::error_code ec;
    if (fs::exists(fs::path(keyDir) / "key.json", ec) || fs::exists(fs::path(keyDir) / "provenance.json", ec))
        return R::fail("listen.exists", "the key folder already holds a key; it is never overwritten");
    if (fs::exists(fs::path(packet), ec) && !fs::is_empty(fs::path(packet), ec))
        return R::fail("listen.exists", "the packet folder is not empty");
    auto manifestBytes = readBytes(binManifest, 16u * 1024u * 1024u);
    if (!manifestBytes) return manifestBytes.error();
    const std::string exeSha = executableSha256();
    bool listed = false;
    {
        std::istringstream ls(manifestBytes.value());
        for (std::string line; std::getline(ls, line);) {
            std::istringstream ws(line);
            std::string first;
            ws >> first;
            if (!exeSha.empty() && lowerAscii(first) == exeSha) listed = true;
        }
    }
    if (!listed) return R::fail("listen.bin_manifest", "the bin-manifest does not list this executable's sha256");
    // Pairs, lanes and the optional pool (validation, FR-003).
    auto pairsBytes = readBytes(c.pairs, 16u * 1024u * 1024u);
    if (!pairsBytes) return pairsBytes.error();
    auto pairs = L::parsePairsCsv(pairsBytes.value());
    if (!pairs) return pairs.error();
    std::vector<std::pair<std::string, std::string>> indexHashes;
    auto pool = laneRows(c, indexHashes);
    if (!pool) return pool.error();
    std::string poolSha;
    if (!c.pool.empty()) {
        auto pb = readBytes(c.pool, 64u * 1024u * 1024u);
        if (!pb) return pb.error();
        poolSha = sha256Hex(pb.value());
        auto pr = L::parsePoolCsv(pb.value());
        if (!pr) return pr.error();
        std::set<std::tuple<std::string, std::string, std::string>> a, b;
        for (const auto& r : pool.value()) a.insert({r.lane, r.file, r.sha256});
        for (const auto& r : pr.value()) b.insert({r.lane, resolve(r.file, fs::absolute(fs::path(c.pool)).parent_path().generic_string()), r.sha256});
        if (a != b) return R::fail("listen.pool_mismatch", "pool.csv differs from the rows of the lane index files");
    }
    std::vector<std::string> laneNames;
    for (const auto& l : c.lanes) laneNames.push_back(l.name);
    if (auto s = L::validatePairs(pairs.value()); !s) return s.error();
    if (auto s = L::validatePool(pool.value(), laneNames); !s) return s.error();
    for (const auto& r : pairs.value())
        if (forbiddenPath(r.f_file) || forbiddenPath(r.o_file)) return R::fail("listen.forbidden_path", "a pair row names a forbidden folder");
    for (const auto& r : pool.value())
        if (forbiddenPath(r.file)) return R::fail("listen.forbidden_path", "a lane row names a forbidden folder");
    // Renderer (FR-011): one path for the whole packet, no fallback.
    if (!c.rendererName.empty() && c.rendererName != rendererOpt)
        return R::fail("listen.mixed_renderer", "lp-config.json names renderer " + c.rendererName + " but --renderer is " + rendererOpt);
    for (const auto& l : c.lanes)
        if (!l.renderer.empty() && l.renderer != rendererOpt)
            return R::fail("listen.mixed_renderer", "lane " + l.name + " names another renderer; one packet uses one renderer");
    ListenRenderer renderer;
    if (rendererOpt == "osc") {
        renderer.backend = std::make_shared<exporter::OscillatorBackend>();
        renderer.name = audio::kInstrumentSetId;
        renderer.version = audio::kInstrumentSetId;
    } else {
        if (!inv.host || !inv.host->fluidSynth)
            return R::fail("listen.renderer_unavailable", "this host has no FluidSynth; use midigenesis_ws, or --renderer osc by a dated research ruling");
        auto fr = inv.host->fluidSynth({c.library, c.librarySha256, c.soundFont, c.approvalManifest});
        if (!fr) return fr.error();
        renderer = fr.value();
    }
    auto limitation = readBytes(c.limitationFile, 1u * 1024u * 1024u);
    if (!limitation) return limitation.error();
    auto report = readBytes(c.reportFile, 4u * 1024u * 1024u);
    if (!report) return report.error();
    const std::string limitationSha = sha256Hex(limitation.value()), reportSha = sha256Hex(report.value());
    const bool limitationOneLine = !limitation.value().empty() && limitation.value().back() == '\n' &&
                                   std::count(limitation.value().begin(), limitation.value().end(), '\n') == 1;

    // Draw (never looks at song content).
    auto drawn = L::drawPacket(pairs.value(), pool.value(), laneNames, c.drawSeed, c.orderSeed);
    if (!drawn) return drawn.error();
    const L::DrawResult& d = drawn.value();
    const std::string packetId = "lp1-" + d.mapping_sha256.substr(0, 16);
    std::map<std::string, std::string> laneBuild;
    for (const auto& l : c.lanes) laneBuild[l.name] = l.build.empty() ? "unknown" : l.build;

    // Items in trial order: A01_A, A01_B, ..., then B01.. (copy order, FR-015).
    std::vector<Item> items;
    for (const auto& t : d.part_a)
        for (int side = 0; side < 2; ++side) {
            const auto& s = side == 0 ? t.side_a : t.side_b;
            Item it;
            it.name = side == 0 ? t.file_a : t.file_b;
            it.sourcePath = s.file;
            it.sha256 = s.sha256;
            it.arm = s.arm;
            it.briefId = t.brief_id;
            it.seedLabel = t.seed_label;
            it.partA = true;
            items.push_back(it);
        }
    for (const auto& b : d.part_b) {
        Item it;
        it.name = b.filename;
        it.sourcePath = b.file;
        it.sha256 = b.sha256;
        it.lane = b.lane;
        it.build = laneBuild[b.lane];
        items.push_back(it);
    }
    // FR-004: every drawn song re-hashed before any render.
    std::map<std::string, std::string> songBytes;
    for (const auto& it : items) {
        if (songBytes.count(it.sourcePath)) continue;
        auto b = readBytes(it.sourcePath, 64u * 1024u * 1024u);
        if (!b) return b.error();
        if (sha256Hex(b.value()) != it.sha256)
            return R::fail("listen.input_hash", "a drawn song's bytes no longer match its listed sha256 (" + it.name + ")");
        songBytes[it.sourcePath] = b.value();
    }

    // Build log facts (b5 section 11).
    std::vector<std::string> log;
    auto logkv = [&](const std::string& k, const std::string& v) { log.push_back(k + "=" + v); };
    logkv("label", kLabel);
    logkv("tool_host", inv.host ? inv.host->program : std::string("unknown"));
    logkv("tool_sha256", exeSha);
    logkv("build_branch", branch);
    logkv("build_commit", commit);
    logkv("bin_manifest_sha256", sha256Hex(manifestBytes.value()));
    logkv("renderer", renderer.name);
    logkv("renderer_version", renderer.version);
    logkv("renderer_library_sha256", renderer.librarySha256);
    logkv("renderer_soundfont_sha256", renderer.soundFontSha256);
    logkv("render", "sample_rate=44100 channels=2 tail_seconds=1.0 fluidsynth_gain=0.6 reverb=off chorus=off");
    logkv("excerpt", "seconds=45 frames=1984500 fade_in_ms=15.0 fade_in_frames=662 fade_out_frames=44100 short_song_seconds=60.0");
    logkv("loudness", "rms_target_dbfs=-23.0 peak_ceiling_dbfs=-1.0 silence_dbfs=-119.0 (RMS normalisation; LUFS logged only)");
    logkv("lufs_method", kLufsMethod);
    {
        const auto k = audio::bs1770::kWeighting(kRate);
        char buf[512];
        std::snprintf(buf, sizeof buf, "shelf b=[%.17g, %.17g, %.17g] a=[1, %.17g, %.17g] highpass b=[%.17g, %.17g, %.17g] a=[1, %.17g, %.17g]",
                      k.shelf.b0, k.shelf.b1, k.shelf.b2, k.shelf.a1, k.shelf.a2, k.highpass.b0, k.highpass.b1, k.highpass.b2,
                      k.highpass.a1, k.highpass.a2);
        logkv("k_weighting_44100", buf);
    }
    logkv("draw_seed", std::to_string(c.drawSeed) + (c.drawSeedDefaulted ? " (rulings 34 default)" : ""));
    logkv("order_seed", std::to_string(c.orderSeed) + (c.orderSeedDefaulted ? " (rulings 34 default)" : ""));
    logkv("config_sha256", c.sha256);
    logkv("pairs_csv_sha256", sha256Hex(pairsBytes.value()));
    if (!poolSha.empty()) logkv("pool_csv_sha256", poolSha);
    for (const auto& [f, h] : indexHashes) logkv("index_sha256", h + " " + f);
    logkv("limitation_sha256", limitationSha + (limitationOneLine ? "" : " (not one line with one final LF; logged as is)"));
    logkv("report_table_sha256", reportSha);
    logkv("selection_sha256", d.selection_sha256);
    logkv("mapping_sha256", d.mapping_sha256);
    logkv("packet_id", packetId);
    for (const auto& dup : d.duplicates_dropped) logkv("duplicate_dropped", dup.lane + " " + dup.file + " kept_in=" + dup.kept_in);
    for (const auto& it : items)
        logkv("draw", it.name + " " + it.sourcePath + " " + it.sha256 + " " + (it.partA ? "arm=" + it.arm + " brief=" + it.briefId + " seed=" + it.seedLabel : "lane=" + it.lane));

    // Key header, written with the draw before any render (FR-008).
    Json header = Json::object();
    header["packet_id"] = packetId;
    header["draw_seed"] = Json(static_cast<std::int64_t>(c.drawSeed));
    header["order_seed"] = Json(static_cast<std::int64_t>(c.orderSeed));
    header["fade_in_ms"] = 15.0;
    header["lufs_method"] = kLufsMethod;
    header["lufs_flag_threshold_lu"] = 1.0;
    header["limitation_sha256"] = limitationSha;
    header["report_table_sha256"] = reportSha;
    header["limitation_text_file"] = c.limitationFile;
    header["report_table_file"] = c.reportFile;
    header["selection_sha256"] = d.selection_sha256;
    header["mapping_sha256"] = d.mapping_sha256;
    header["config_sha256"] = c.sha256;
    Json rj = Json::object();
    rj["name"] = renderer.name;
    rj["version"] = renderer.version;
    rj["soundfont_sha256"] = renderer.soundFontSha256;
    header["renderer"] = rj;
    Json lanesJ = Json::array(), presentJ = Json::array(), dupJ = Json::array(), droppedJ = Json::array();
    for (const auto& l : c.lanes) {
        Json lj = Json::object();
        lj["name"] = l.name;
        lj["build"] = laneBuild[l.name];
        lanesJ.push(lj);
    }
    for (const auto& l : d.lanes_present) presentJ.push(l);
    for (const auto& x : d.duplicates_dropped) {
        Json dj = Json::object();
        dj["lane"] = x.lane;
        dj["file"] = x.file;
        dj["sha256"] = x.sha256;
        dj["kept_in"] = x.kept_in;
        dupJ.push(dj);
    }
    for (const auto& b : d.briefs_dropped) droppedJ.push(b);
    header["lanes"] = lanesJ;
    header["lanes_present"] = presentJ;
    header["duplicates_dropped"] = dupJ;
    header["briefs_dropped"] = droppedJ;
    header["non_mid_rows_skipped"] = static_cast<std::int64_t>(d.non_mid_rows_skipped);
    header["pool_size"] = static_cast<std::int64_t>(d.pool_size);
    auto keyJson = [&](bool withRecords) {
        Json k = Json::object();
        k["schema"] = "mg.listen.key/1";
        k["header"] = header;
        Json pa = Json::array(), pb = Json::array();
        std::size_t idx = 0;
        for (const auto& t : d.part_a) {
            Json tj = Json::object();
            tj["trial"] = t.trial;
            tj["code"] = t.code;
            tj["pair_id"] = t.pair_id;
            tj["brief_id"] = t.brief_id;
            tj["seed_label"] = t.seed_label;
            tj["o_side"] = std::string(1, t.o_side);
            tj["file_a"] = t.file_a;
            tj["file_b"] = t.file_b;
            for (int side = 0; side < 2; ++side) {
                const Item& it = items[idx + static_cast<std::size_t>(side)];
                Json sj = Json::object();
                sj["arm"] = it.arm;
                sj["source_path"] = it.sourcePath;
                sj["sha256"] = it.sha256;
                if (withRecords) sj["record"] = it.record;
                tj[side == 0 ? "side_a" : "side_b"] = sj;
            }
            if (withRecords) {
                const auto pl = audio::bs1770::pairLoudness(items[idx].lufs, items[idx + 1].lufs);
                tj["lufs_diff_lu"] = pl.diffLu ? Json(*pl.diffLu) : Json();
                tj["lufs_pair_flag"] = pl.flag;
                const bool known = items[idx].sectionStatus == "in_section" && items[idx + 1].sectionStatus == "in_section";
                tj["section_type_match"] = known ? Json(items[idx].sectionType == items[idx + 1].sectionType) : Json();
            }
            idx += 2;
            pa.push(tj);
        }
        for (const auto& b : d.part_b) {
            const Item& it = items[idx++];
            Json bj = Json::object();
            bj["item"] = b.item;
            bj["code"] = b.code;
            bj["lane"] = b.lane;
            bj["build"] = it.build;
            bj["source_path"] = b.file;
            bj["sha256"] = b.sha256;
            bj["filename"] = b.filename;
            if (withRecords) bj["record"] = it.record;
            pb.push(bj);
        }
        k["part_a"] = pa;
        k["part_b"] = pb;
        k["status"] = withRecords ? "built" : "drawn";
        return k.dump(1) + "\n";
    };
    // MG-4721: the render staging folder is <key-dir>/staging-<16 hex>, claimed by this run and the only folder it removes
    // (at the end and on every refusal below); a person's own staging folder or any other entry is never touched.
    const fs::path kd(keyDir);
    const auto put = [&inv](const fs::path& p, const std::string& bytes) { return inv.dryRun ? okStatus() : writeBytes(p, bytes); };  // MG-5008
    if (!inv.dryRun) fs::create_directories(kd, ec);
    if (ec) return R::fail("listen.io", "cannot create the key folder");
    fs::path staging;
    for (int i = 0; i < 8 && staging.empty() && !inv.dryRun; ++i) {
        std::random_device rd;
        char hex[17];
        std::snprintf(hex, sizeof hex, "%08x%08x", static_cast<unsigned>(rd()), static_cast<unsigned>(rd()));
        const fs::path name = kd / (std::string("staging-") + std::string(hex, 16));
        if (fs::create_directory(name, ec)) staging = name;
        else if (ec) break;
    }
    if (staging.empty() && ec) return R::fail("listen.io", "cannot create the key folder");
    if (staging.empty() && !inv.dryRun)  // MG-4721 (owner wording, J4721c): eight fresh names were all taken
        return R::fail("listen.io", "no free name for the build's own staging folder in the key folder; nothing was written");
    struct RunOwnedFolder {
        fs::path path;
        ~RunOwnedFolder() {
            std::error_code e;
            if (!path.empty()) fs::remove_all(path, e);
        }
    } stagingOwned{staging};
    auto writeLog = [&]() {
        std::string t;
        for (const auto& l : log) t += l + "\n";
        return put(kd / "build.log", t);
    };
    if (auto s = put(kd / "key.json", keyJson(false)); !s) return s.error();

    // Render every item once into staging (FR-011a: nothing reaches the packet on a failure).
    std::map<std::string, Rendered> bySource;
    for (auto& it : items) {
        auto found = bySource.find(it.sourcePath);
        if (found == bySource.end()) {
            auto r = renderOne(songBytes[it.sourcePath], *renderer.backend);
            if (!r) {
                logkv("refused", r.error().code + " " + it.name + ": " + r.error().message);
                (void)writeLog();
                return R::fail(r.error().code, it.name + ": " + r.error().message);
            }
            found = bySource.emplace(it.sourcePath, std::move(r).take()).first;
        }
        it.record = found->second.record;
        it.lufs = found->second.lufs;
        it.sectionStatus = found->second.sectionStatus;
        it.sectionType = found->second.sectionType;
        it.wavBytes = found->second.wav;
        for (const auto& l : found->second.log) logkv("item", it.name + " " + l);
        if (auto s = put(staging / it.name, it.wavBytes); !s) {
            (void)writeLog();
            return R::fail("listen.render_failed", "cannot stage " + it.name);
        }
    }

    // Copy into the packet in trial order, then the texts; one shared modification time.
    const auto stamp = std::chrono::floor<std::chrono::seconds>(fs::file_time_type::clock::now());
    if (!inv.dryRun) fs::create_directories(fs::path(packet), ec);
    if (ec) return R::fail("listen.io", "cannot create the packet folder");
    std::vector<std::pair<std::string, std::string>> packetFiles;  // name, bytes
    for (const auto& it : items) packetFiles.emplace_back(it.name, it.wavBytes);
    std::string partA = "#EXTM3U\n", partB = "#EXTM3U\n";
    for (const auto& t : d.part_a) partA += t.file_a + "\n" + t.file_b + "\n";
    for (const auto& b : d.part_b) partB += b.filename + "\n";
    packetFiles.emplace_back("README.txt", kReadme);
    packetFiles.emplace_back("sheet.csv", sheetCsv(packetId, d));
    packetFiles.emplace_back("partA.m3u8", partA);
    packetFiles.emplace_back("partB.m3u8", partB);
    Json mf = Json::object(), files = Json::array();
    for (const auto& [name, bytes] : packetFiles) {
        Json f = Json::object();
        f["name"] = name;
        f["bytes"] = static_cast<std::int64_t>(bytes.size());
        if (name.size() > 4 && name.substr(name.size() - 4) == ".wav") f["sha256"] = sha256Hex(bytes);
        files.push(f);
    }
    mf["files"] = files;
    const std::string manifestText = mf.dump(1) + "\n";
    packetFiles.emplace_back("packet-manifest.json", manifestText);
    for (const auto& [name, bytes] : packetFiles) {
        if (auto s = put(fs::path(packet) / name, bytes); !s) return s.error();
    }
    for (const auto& [name, bytes] : packetFiles)
        if (!inv.dryRun) fs::last_write_time(fs::path(packet) / name, stamp, ec);
    const std::string manifestSha = sha256Hex(manifestText);

    const std::string keyText = keyJson(true);
    const std::string keySha = sha256Hex(keyText);
    if (auto s = put(kd / "key.json", keyText); !s) return s.error();
    Json prov = Json::object();
    prov["schema"] = "mg.listen.provenance/1";
    prov["label"] = kLabel;
    prov["build_branch"] = branch;
    prov["build_commit"] = commit;
    prov["bin_manifest_sha256"] = sha256Hex(manifestBytes.value());
    prov["executable_sha256"] = exeSha;
    prov["packet_manifest_sha256"] = manifestSha;
    prov["key_sha256"] = keySha;
    prov["packet_id"] = packetId;
    prov["renderer"] = rj;
    if (auto s = put(kd / "provenance.json", prov.dump(1) + "\n"); !s) return s.error();
    logkv("packet_manifest_sha256", manifestSha);
    logkv("key_sha256", keySha);
    if (auto s = writeLog(); !s) return s.error();
    if (!staging.empty()) fs::remove_all(staging, ec);  // also on every earlier refusal (stagingOwned)

    Json out = Json::object();
    out["schema"] = "mg.listen.packet/1";
    out["label"] = kLabel;
    out["packet_id"] = packetId;
    out["draw_seed"] = Json(static_cast<std::int64_t>(c.drawSeed));
    out["order_seed"] = Json(static_cast<std::int64_t>(c.orderSeed));
    out["config_sha256"] = c.sha256;
    out["part_a_n"] = static_cast<std::int64_t>(d.part_a.size());
    out["o_on_side_a"] = d.o_on_side_a;
    out["part_b_n"] = static_cast<std::int64_t>(d.part_b.size());
    out["lanes_present"] = static_cast<std::int64_t>(d.lanes_present.size());
    out["duplicates_dropped"] = static_cast<std::int64_t>(d.duplicates_dropped.size());
    out["selection_sha256"] = d.selection_sha256;
    out["mapping_sha256"] = d.mapping_sha256;
    out["key_sha256"] = keySha;
    out["packet_manifest_sha256"] = manifestSha;
    out["renderer"] = renderer.name;
    return out;
}

Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();
}

CatalogInfo packetCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"js({"type": "object", "additionalProperties": false, "properties": {
        "branch": {"type": "string", "minLength": 1, "maxLength": 256, "description": "unused: the packet depends on no song"},
        "config": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "lp-config.json (pairs, lanes, seeds, renderer, limitation and report files)"},
        "packet": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "the listener folder (must be empty or absent)"},
        "key_dir": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "the key folder, outside the packet folder"},
        "bin_manifest": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "MG-1012 release-folder manifest that must list this executable's sha256"},
        "build_branch": {"type": "string", "minLength": 1, "maxLength": 256},
        "build_commit": {"type": "string", "minLength": 1, "maxLength": 64},
        "renderer": {"type": "string", "enum": ["fluidsynth", "osc"]}}})js");
    c.output = schemaOf(R"js({"type": "object", "required": ["schema", "label", "packet_id", "selection_sha256", "mapping_sha256", "key_sha256", "packet_manifest_sha256"], "properties": {
        "schema": {"type": "string", "enum": ["mg.listen.packet/1"]},
        "label": {"type": "string"}, "packet_id": {"type": "string"}, "draw_seed": {"type": "integer"}, "order_seed": {"type": "integer"},
        "config_sha256": {"type": "string"}, "part_a_n": {"type": "integer"}, "o_on_side_a": {"type": "integer"}, "part_b_n": {"type": "integer"},
        "lanes_present": {"type": "integer"}, "duplicates_dropped": {"type": "integer"}, "selection_sha256": {"type": "string"},
        "mapping_sha256": {"type": "string"}, "key_sha256": {"type": "string"}, "packet_manifest_sha256": {"type": "string"},
        "renderer": {"type": "string"}}})js");
    c.sideEffect = "write";
    c.baseRevision = "none";
    c.examples = {{{"studio", "listen", "packet", "--config", "lp-config.json", "--packet", "{outdir}/holdout/packet", "--key-dir",
                    "{outdir}/key", "--bin-manifest", "bin-manifest.txt", "--build-branch", "round8/integ", "--build-commit",
                    "0123456789ab", "--json"},
                   7, "a forbidden folder in any path is refused before anything is read (listen.forbidden_path)"},
                  {{"studio", "listen", "packet", "--json"}, 2, "the paths are required"}};
    return c;
}

CatalogInfo unblindCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"js({"type": "object", "additionalProperties": false, "properties": {
        "branch": {"type": "string", "minLength": 1, "maxLength": 256, "description": "unused: unblinding depends on no song"},
        "packet_id": {"type": "string", "minLength": 1, "maxLength": 64},
        "key_dir": {"type": "string", "minLength": 1, "maxLength": 4096},
        "sheet": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "the returned sheet.csv (sheet v2)"},
        "locked_sha256": {"type": "string", "minLength": 64, "maxLength": 64, "description": "the sheet sha256 research locked before unblinding"},
        "of_record": {"type": "boolean", "description": "refuse anything but an owner-run sheet"},
        "overwrite": {"type": "boolean", "description": "refused here (MG-5012, ruling 363): listen unblind never replaces a result; use save_as"},
        "save_as": {"type": "string", "maxLength": 4096, "description": "MG-5012: 1 to 40 letters, digits, - or _; write results-NAME.csv and counts-NAME.json instead of results.csv and counts.json (not results or counts)"}}})js");
    c.output = schemaOf(R"js({"type": "object", "required": ["schema", "label", "synthetic", "packet_id"], "properties": {
        "schema": {"type": "string", "enum": ["mg.listen.unblind/1"]}, "label": {"type": "string"}, "synthetic": {"type": "boolean"},
        "packet_id": {"type": "string"}, "counts_sha256": {"type": "string"}, "results_sha256": {"type": "string"},
        "written": {"type": "boolean", "description": "MG-5012: false when the key folder already held this same result"},
        "results_file": {"type": "string"}, "counts_file": {"type": "string"}}})js");
    c.sideEffect = "write";
    c.baseRevision = "none";
    c.examples = {{{"studio", "listen", "unblind", "--packet-id", "lp1-0123456789abcdef", "--key-dir", "{outdir}/holdout/key", "--sheet",
                    "sheet.csv", "--locked-sha256", "0000000000000000000000000000000000000000000000000000000000000000", "--json"},
                   7, "a forbidden folder in any path is refused before anything is read (listen.forbidden_path)"},
                  {{"studio", "listen", "unblind", "--json"}, 2, "the packet id, key folder, sheet and locked sha256 are required"}};
    return c;
}

}  // namespace

void addListenCommands(Registry& r) {
    CommandRow packet{"listen packet",
                      "experimental research command: the blind listening packet of b5 Revision 3 (draw, excerpts, WAVs, sheet) with the key outside the folder",
                      nullptr, false, {0, 1, 2, 3, 5, 7}, cmdPacket};
    packet.catalog = packetCatalog();
    packet.songOptional = true;
    r.add(std::move(packet));
    CommandRow unblind{"listen unblind",
                       "experimental research command: join a locked listening sheet with the key; counts only (no test statistic); an earlier "
                       "different result is never replaced (--overwrite is refused); --save-as NAME keeps a second result",
                       nullptr, false, {0, 1, 2, 3, 5, 7}, cmdUnblind};
    unblind.catalog = unblindCatalog();
    unblind.songOptional = true;
    r.add(std::move(unblind));
}

}  // namespace mg::studio
