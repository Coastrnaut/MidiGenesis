// MG-3449 send rights confirmation (see include/midigenesis/ai/send_rights.h).
#include "midigenesis/ai/send_rights.h"

#include <cstdio>
#include <random>
#include <system_error>

#include "midigenesis/core/provenance_rights.h"
#include "midigenesis/core/record_append.h"

namespace mg::ai::sendrights {

Material materialOf(const Composition* song, const std::string& scoreHash, const std::string& songId) {
    Material m;
    if (!song) return m;
    // MG-4036: any source is imported material; an unknown origin, or one that cannot be read, never counts as the person's own.
    const auto origin = importOrigin(*song);
    if (!origin) return m;
    m.origin = *origin;
    m.scoreHash = scoreHash;
    if (!scoreHash.empty()) m.importMark = importMarks().markOf(scoreHash);
    m.songKey = !songId.empty() ? "song:" + songId : scoreHash.empty() ? std::string() : "score:" + scoreHash;
    return m;
}

std::string newImportMark() {
    std::random_device rd;
    std::string out;
    for (int i = 0; i < 4; ++i) {
        char b[9];
        std::snprintf(b, sizeof b, "%08x", static_cast<unsigned>(rd()));
        out += b;
    }
    return out;
}

void ImportMarks::remember(const std::string& scoreHash, const std::string& mark) {
    if (scoreHash.empty() || mark.empty()) return;
    std::lock_guard lock(m_);
    for (auto& [h, m] : marks_)
        if (h == scoreHash) {
            m = mark;  // the newest import of these notes
            return;
        }
    marks_.emplace_back(scoreHash, mark);
}

std::string ImportMarks::markOf(const std::string& scoreHash) const {
    std::lock_guard lock(m_);
    for (const auto& [h, m] : marks_)
        if (h == scoreHash) return m;
    return {};
}

void ImportMarks::clear() {
    std::lock_guard lock(m_);
    marks_.clear();
}

ImportMarks& importMarks() {
    static ImportMarks marks;
    return marks;
}

Status checkSend(const Material& material, const std::optional<Confirmation>& confirmation, std::string_view requestTextSha256) {
    if (!material.imported()) return okStatus();
    if (!confirmation || requestTextSha256.empty() || confirmation->requestTextSha256 != requestTextSha256 ||
        confirmation->statementVersion != kStatementVersion)
        return Status::fail(kUnconfirmedCode,
                            "this song was imported from a file and the person has not confirmed they may send it; nothing was sent");
    return okStatus();
}

Json recordLine(const Material& material, const Confirmation& confirmation, const std::string& routeLabel) {
    JsonObject o{{"schema", Json(std::string(kSchema))},
                 {"origin", Json(material.origin)},
                 {"score_hash", Json(material.scoreHash)},
                 {"request_sha256", Json(confirmation.requestTextSha256)},
                 {"statement", Json(confirmation.statementVersion)},
                 {"route", Json(routeLabel)},
                 {"at", Json(confirmation.at)}};
    return Json(std::move(o));
}

namespace {
Status appendRightsLine(const std::filesystem::path& dir, const std::string& line, std::chrono::milliseconds lockWait) {
    std::error_code ec;
    std::filesystem::create_directories(dir, ec);
    RecordAppendOptions options;
    options.lockWait = lockWait;
    auto s = appendRecordLine(dir / kFileName, line, options);
    if (!s.ok()) return Status::fail(kRecordFailedCode, "the send confirmation could not be saved (" + s.error().message + "); nothing was sent");
    return okStatus();
}
}  // namespace

Status appendRecord(const std::filesystem::path& dir, const Material& material, const Confirmation& confirmation,
                    const std::string& routeLabel, std::chrono::milliseconds lockWait) {
    return appendRightsLine(dir, recordLine(material, confirmation, routeLabel).dump(), lockWait);
}

// ---- MG-4036 ----

void RightsBook::grant(const Material& material, const std::string& route, std::int64_t at) {
    if (!material.imported() || material.songKey.empty()) return;  // nothing to confirm, or no identity to tie it to
    std::lock_guard lock(m_);
    grants_.push_back(SongGrant{material.songKey, material.origin, kStatementVersion, route, at, material.importMark, material.scoreHash});
}

bool RightsBook::covers(const Material& material) const {
    if (!material.imported()) return true;
    if (material.songKey.empty()) return false;  // an unknown song is never confirmed
    std::lock_guard lock(m_);
    for (const auto& g : grants_)
        if (g.songKey == material.songKey && g.origin == material.origin && g.statementVersion == kStatementVersion &&
            (material.importMark.empty() ? g.importMark.empty() && !g.scoreHash.empty() && g.scoreHash == material.scoreHash
                                         : g.importMark == material.importMark))
            return true;
    return false;
}

void RightsBook::clear() {
    std::lock_guard lock(m_);
    grants_.clear();
}

std::size_t RightsBook::size() const {
    std::lock_guard lock(m_);
    return grants_.size();
}

RightsBook& rightsBook() {
    static RightsBook book;
    return book;
}

Status checkRequest(const std::optional<Material>& material, const RightsBook& book) {
    if (!material || !material->imported()) return okStatus();
    if (book.covers(*material)) return okStatus();
    return Status::fail(kUnconfirmedCode,
                        "this song was imported from a file and the person has not confirmed they may send it; nothing was sent");
}

Json songRecordLine(const Material& material, const std::string& routeLabel, std::int64_t at) {
    JsonObject o{{"schema", Json(std::string(kSchema))},
                 {"origin", Json(material.origin)},
                 {"score_hash", Json(material.scoreHash)},
                 {"song_key", Json(material.songKey)},
                 {"statement", Json(std::string(kStatementVersion))},
                 {"route", Json(routeLabel)},
                 {"at", Json(at)}};
    if (!material.importMark.empty()) o["import_mark"] = Json(material.importMark);
    return Json(std::move(o));
}

Status appendSongRecord(const std::filesystem::path& dir, const Material& material, const std::string& routeLabel, std::int64_t at,
                        std::chrono::milliseconds lockWait) {
    return appendRightsLine(dir, songRecordLine(material, routeLabel, at).dump(), lockWait);
}

StructuredResponse MaterialTaggingProvider::send(const StructuredRequest& req) {
    StructuredRequest tagged = req;
    tagged.material = material_;
    return inner_->send(tagged);
}

std::string questionText(const Material& material, const std::string& routeLabel, const std::string& songName, YesCovers covers) {
    const std::string from = material.origin == "song-text-import" ? "a song text" : material.origin == "smf-import" ? "a MIDI file" : "a file";
    return "The song \"" + songName + "\" was imported from " + from +
           ". It may hold material that someone else made.\n\nDo you have the right to send this imported material to " + routeLabel +
           "?\n\nNothing is sent unless you choose Yes. " +
           (covers == YesCovers::ThisSend
                ? "You are asked again for each send."
                : "Your Yes covers this song for the AI actions in the editors and for composer sessions, with any AI you connect, until you "
                  "close MidiGenesis. The AI verbs tab still asks for each send. You are asked again after another import, and in a version "
                  "that MidiGenesis cannot match to this import.");
}

}  // namespace mg::ai::sendrights
