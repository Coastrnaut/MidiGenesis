// Candidate export (MG-510). Contract: specs/510-mg-510-candidate-export/contracts/candidate-export.md.
#include "midigenesis/workspace/private_present.h"
#include "midigenesis/orchestration/candidate_export.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <random>
#include <system_error>
#include <tuple>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/export/package.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/orchestration/candidate_branch.h"
#include "midigenesis/workspace/archive_container.h"
#include "midigenesis/workspace/version_diff.h"

namespace mg::orch {
namespace fs = std::filesystem;
namespace {

bool has(const std::vector<ExportFormat>& v, ExportFormat f) { return std::find(v.begin(), v.end(), f) != v.end(); }

std::string randomSuffix() {
    std::random_device rd;
    std::mt19937_64 g(rd());
    static const char* hex = "0123456789abcdef";
    std::string s;
    for (int i = 0; i < 16; ++i) s.push_back(hex[g() % 16]);
    return s;
}

// Writes `bytes` completely to a temporary file in `dir`, then publishes it as `name` without ever replacing an existing
// file: a hard link fails when the name exists; where hard links are unavailable, a checked rename is used.
Status publishNew(const fs::path& dir, const std::string& name, const std::string& bytes) {
    const fs::path target = dir / pathFromUtf8(name);
    const fs::path temp = dir / pathFromUtf8("." + name + "." + randomSuffix() + ".tmp");
    {
        std::ofstream o(temp, std::ios::binary | std::ios::trunc);
        if (!o) return Status::fail("cand.export.io", "cannot write a temporary file next to " + name);
        o.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
        o.flush();
        if (!o) {
            o.close();
            std::error_code ec;
            fs::remove(temp, ec);
            return Status::fail("cand.export.io", "writing " + name + " failed");
        }
    }
    std::error_code ec;
    fs::create_hard_link(temp, target, ec);
    if (!ec) {
        fs::remove(temp, ec);
        return okStatus();
    }
    std::error_code ex;
    if (fs::exists(target, ex) || fs::is_symlink(target, ex)) {
        fs::remove(temp, ex);
        return Status::fail("cand.export.exists", name + " already exists; nothing is overwritten");
    }
    // No hard links here (e.g. FAT or some shares): checked rename (a small race window, documented).
    fs::rename(temp, target, ec);
    if (ec) {
        fs::remove(temp, ex);
        return Status::fail("cand.export.io", "publishing " + name + " failed");
    }
    return okStatus();
}

std::string safeStem(const std::string& raw) { return exporter::safeFileName(raw); }

}  // namespace

std::string_view exportFormatName(ExportFormat f) {
    switch (f) {
        case ExportFormat::Midi: return "midi";
        case ExportFormat::Wav: return "wav";
        case ExportFormat::Bundle: return "bundle";
    }
    return "midi";
}

std::vector<std::string> exportFileNames(const std::string& baseName, const std::vector<ExportFormat>& formats) {
    const std::string stem = safeStem(baseName);
    std::vector<std::string> out;
    if (has(formats, ExportFormat::Midi)) out.push_back(stem + ".mid");
    if (has(formats, ExportFormat::Wav)) out.push_back(stem + ".wav");
    if (has(formats, ExportFormat::Bundle)) out.push_back(stem + ".bundle.zip");
    out.push_back(stem + ".manifest.json");
    return out;
}

std::string suggestFreeExportName(const std::string& directory, const std::string& baseName, const std::vector<ExportFormat>& formats) {
    const fs::path dir = pathFromUtf8(directory);
    const std::string stem = safeStem(baseName);
    for (int n = 1;; ++n) {
        const std::string candidate = n == 1 ? stem : stem + "-" + std::to_string(n);
        bool free = true;
        for (const auto& name : exportFileNames(candidate, formats)) {
            std::error_code ec;
            if (fs::exists(dir / pathFromUtf8(name), ec)) free = false;
        }
        if (free) return candidate;
    }
}

Result<CandidateExportResult> exportCandidate(ws::WorkspaceService& service, const CandidateExportRequest& req, ws::UtcTime at) {
    using R = Result<CandidateExportResult>;
    if (req.formats.empty()) return R::fail("cand.export.request", "choose at least one of MIDI, WAV or bundle");
    if (req.expectedHash.empty()) return R::fail("cand.export.request", "the content identity the person saw is required");
    const std::string stem = safeStem(req.baseName);
    if (req.baseName.empty() || stem.empty()) return R::fail("cand.export.request", "name the exported files");
    const fs::path dir = pathFromUtf8(req.directory);
    std::error_code ec;
    if (req.directory.empty() || !fs::is_directory(dir, ec)) return R::fail("cand.export.folder", "the export folder does not exist");

    auto snap = ws::resolveVersionRef(service, req.version);
    if (!snap.ok()) return snap.error();
    if (snap->revision.envelopeHash != req.expectedHash)
        return R::fail("ws.promote.hash", "version " + snap->revision.id.str() + " does not have the content that was chosen");

    // Every target name is checked before anything is written.
    const auto names = exportFileNames(stem, req.formats);
    for (const auto& n : names)
        if (fs::exists(dir / pathFromUtf8(n), ec) || fs::is_symlink(dir / pathFromUtf8(n), ec))
            return R::fail("cand.export.exists", n + " already exists in the export folder; choose another name (nothing was written)");

    const Composition score = ws::withPresentPrivateMarks(std::move(snap->envelope.score), service.presentPrivateMarks().marks);  // MG-4340
    const auto midi = midi::writeSmf(midi::compositionToSmf(score));
    const std::string midiBytes(midi.begin(), midi.end());
    std::string wavBytes;
    if (has(req.formats, ExportFormat::Wav) || has(req.formats, ExportFormat::Bundle)) {
        auto buf = audio::render(score, req.audio);
        if (!buf.ok()) return buf.error();
        const auto wav = audio::encodeWav16(buf.value());
        wavBytes.assign(wav.begin(), wav.end());
    }

    // Provenance of the exported version.
    Json m = Json::object();
    m["schema"] = Json(kCandidateExportSchema);
    m["workspace"] = Json(service.info().id.str());
    m["revision"] = Json(snap->revision.id.str());
    m["sequence"] = Json(static_cast<std::uint64_t>(snap->revision.sequence));
    m["token"] = Json(snap->token.str());
    m["branch"] = Json(snap->branch.name);
    m["branch_id"] = Json(snap->branch.id.str());
    m["content_hash"] = Json(snap->revision.envelopeHash);
    m["score_hash"] = Json(snap->revision.scoreHash);
    m["author"] = Json(snap->revision.author);
    if (auto meta = service.revisionMetadata(snap->revision.id.str()); meta.ok() && meta->provider) {
        m["provider_profile"] = Json(meta->provider->profile);
        m["provider_model"] = Json(meta->provider->model);
    }
    if (snap->revision.author.rfind("agent:", 0) == 0) {
        m["candidate"] = Json(snap->revision.id.str());
        if (auto sel = resolveSelection(service, {snap->revision.id.str(), snap->revision.envelopeHash}); sel.ok() && !sel->recordHash.empty())
            m["candidate_record"] = Json(sel->recordHash);
    }
    if (auto origin = alternativeOrigin(service, snap->branch.id.str()); origin.ok() && origin->has_value()) {
        m["origin_candidate"] = Json(origin.value()->candidate.str());
        m["origin_candidate_hash"] = Json(origin.value()->candidateHash);
    }
    if (auto main = service.snapshot("main"); main.ok()) m["main_token"] = Json(main->token.str());
    m["exported_at"] = Json(ws::formatUtc(at));
    m["instrument_set"] = Json(audio::kInstrumentSetId);
    m["generator"] = Json("MidiGenesis");

    auto entry = [](const std::string& name, const std::string& kind, const std::string& bytes) {
        Json f = Json::object();
        f["name"] = Json(name);
        f["kind"] = Json(kind);
        f["bytes"] = Json(static_cast<std::uint64_t>(bytes.size()));
        f["sha256"] = Json(sha256Hex(bytes));
        return f;
    };
    CandidateExportResult out;
    out.revision = snap->revision.id;
    out.contentHash = snap->revision.envelopeHash;
    if (has(req.formats, ExportFormat::Midi) || has(req.formats, ExportFormat::Bundle))
        out.mutedParts = exporter::mutedPartLines(score, false, false);  // MG-4292: not part of the manifest
    Json files = Json::array();
    std::vector<std::tuple<std::string, std::string, const std::string*>> toWrite;
    if (has(req.formats, ExportFormat::Midi)) toWrite.emplace_back(stem + ".mid", "midi", &midiBytes);
    if (has(req.formats, ExportFormat::Wav)) toWrite.emplace_back(stem + ".wav", "wav", &wavBytes);
    std::string bundleBytes;
    if (has(req.formats, ExportFormat::Bundle)) {
        // The bundle holds the MIDI file, the WAV and a manifest of exactly those two entries.
        Json inner = Json::parse(m.dump()).take();  // deep copy (Json copies share storage)
        Json innerFiles = Json::array();
        innerFiles.push(entry(stem + ".mid", "midi", midiBytes));
        innerFiles.push(entry(stem + ".wav", "wav", wavBytes));
        inner["files"] = innerFiles;
        const std::string innerText = inner.dump();
        // Build the container in a temporary file, read it back, then publish it like any other file.
        const fs::path tmp = dir / pathFromUtf8("." + stem + ".bundle." + randomSuffix() + ".tmp");
        auto st = ws::writeContainer(pathToUtf8(tmp), {{stem + ".mid", "", midiBytes}, {stem + ".wav", "", wavBytes}, {"manifest.json", "", innerText}});
        if (!st.ok()) {
            fs::remove(tmp, ec);
            return R::fail("cand.export.io", "the bundle could not be written (" + st.error().code + ")");
        }
        std::ifstream in(tmp, std::ios::binary);
        bundleBytes.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
        in.close();
        fs::remove(tmp, ec);
        toWrite.emplace_back(stem + ".bundle.zip", "bundle", &bundleBytes);
        Json be = Json::array();
        be.push(entry(stem + ".mid", "midi", midiBytes));
        be.push(entry(stem + ".wav", "wav", wavBytes));
        be.push(entry("manifest.json", "manifest", innerText));
        m["bundle_entries"] = be;
    }
    for (const auto& [name, kind, bytes] : toWrite) {
        files.push(entry(name, kind, *bytes));
        out.files.push_back(ExportedFile{name, kind, bytes->size(), sha256Hex(*bytes)});
    }
    m["files"] = files;
    out.manifest = m.dump();
    toWrite.emplace_back(stem + ".manifest.json", "manifest", &out.manifest);
    out.files.push_back(ExportedFile{stem + ".manifest.json", "manifest", out.manifest.size(), sha256Hex(out.manifest)});

    std::vector<std::string> created;
    for (const auto& [name, kind, bytes] : toWrite) {
        Status st = publishNew(dir, name, *bytes);
        if (st.ok()) created.push_back(name);
        if (st.ok() && name == req.failAfterFile) st = Status::fail("cand.export.io", "simulated failure after " + name);
        if (!st.ok()) {
            for (const auto& c : created) fs::remove(dir / pathFromUtf8(c), ec);  // only what this export created
            return st.error();
        }
    }
    return out;
}

ExportVerification verifyExport(const std::string& manifestPath) {
    ExportVerification v;
    const fs::path mp = pathFromUtf8(manifestPath);
    std::ifstream in(mp, std::ios::binary);
    if (!in) {
        v.problems.push_back("the manifest cannot be read");
        return v;
    }
    const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    auto j = Json::parse(text);
    if (!j.ok() || !j->isObject() || j.value()["schema"].asString() != kCandidateExportSchema) {
        v.problems.push_back("the manifest is not a candidate export manifest");
        return v;
    }
    v.revision = j.value()["revision"].asString();
    v.contentHash = j.value()["content_hash"].asString();
    const Json& files = j.value()["files"];
    if (!files.isArray()) {
        v.problems.push_back("the manifest lists no files");
        return v;
    }
    for (std::size_t i = 0; i < files.size(); ++i) {
        const Json& f = files.asArray()[i];
        const std::string name = f["name"].asString();
        if (name.empty() || name.find('/') != std::string::npos || name.find('\\') != std::string::npos || name.find("..") != std::string::npos) {
            v.problems.push_back("unsafe file name in the manifest");
            continue;
        }
        auto d = sha256File(pathToUtf8(mp.parent_path() / pathFromUtf8(name)));
        if (!d.ok()) {
            v.problems.push_back(name + " is missing");
            continue;
        }
        if (d->first != f["sha256"].asString() || static_cast<std::int64_t>(d->second) != f["bytes"].asInt(-1))
            v.problems.push_back(name + " does not match the manifest");
    }
    v.ok = v.problems.empty();
    return v;
}

}  // namespace mg::orch
