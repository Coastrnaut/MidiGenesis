#pragma once
// MG-3449: before imported or third-party material is sent to a provider, the person confirms they may send it.
// A song read from a MIDI file or a song text (metadata `source` = `smf-import` or `song-text-import`, MG-1060/MG-3545)
// is imported material. The verb panel asks the person once per send (default No); a Yes puts a Confirmation on the
// request. Every verb transport runs checkSend first and refuses an imported request without a matching confirmation
// before any provider call; the sending transport then writes one `mg.send_rights/1` line to `send-rights.jsonl` beside
// its call records. Separate from cloud consent: no consent file or call record changes. Qt-free, no network.
// Contract: specs/3449-mg-3449-send-rights-prompt/contracts/send-rights.md.
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/ai/send_material.h"

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::ai::sendrights {

inline constexpr const char* kSchema = "mg.send_rights/1";
inline constexpr const char* kStatementVersion = "send-rights-v1";
inline constexpr const char* kFileName = "send-rights.jsonl";
inline constexpr const char* kDeclinedCode = "send.rights_declined";
inline constexpr const char* kUnconfirmedCode = "send.rights_unconfirmed";
inline constexpr const char* kRecordFailedCode = "send.rights_record_failed";


// The person's Yes for one request.
struct Confirmation {
    std::string requestTextSha256;
    std::string statementVersion = kStatementVersion;
    std::int64_t at = 0;  // Unix seconds
};

// null song: own material (Create sends no notes). MG-4036: any `source` is imported material (an unknown origin, or one
// that cannot be read, never counts as the person's own); songId "" names the song by its score hash.
Material materialOf(const Composition* song, const std::string& scoreHash = {}, const std::string& songId = {});
// MG-4036: a fresh import mark (32 hex characters, random).
std::string newImportMark();
// The process's import marks, by score hash (canonical event hash): the studio window remembers the mark of every
// imported version it shows (a fresh mark for an import, the current one for an edit, the known one when Undo returns to
// a version seen before). materialOf takes the mark from here; nothing of it is written into the song.
class ImportMarks {
public:
    void remember(const std::string& scoreHash, const std::string& mark);
    std::string markOf(const std::string& scoreHash) const;  // "" = unknown
    void clear();                                             // tests only

private:
    mutable std::mutex m_;
    std::vector<std::pair<std::string, std::string>> marks_;
};
ImportMarks& importMarks();

// ok for own material; for imported material ok only when the confirmation names this request's text sha256 and the
// current statement version; else send.rights_unconfirmed.
Status checkSend(const Material& material, const std::optional<Confirmation>& confirmation, std::string_view requestTextSha256);

// The record line (keys in contract order); holds no notes, no request text and no key.
Json recordLine(const Material& material, const Confirmation& confirmation, const std::string& routeLabel);

// Appends recordLine + "\n" durably to dir/send-rights.jsonl (creating dir); failure: send.rights_record_failed.
// `lockWait`: how long it waits for another program that uses the file; kWindowRecordWait in the window's own thread.
Status appendRecord(const std::filesystem::path& dir, const Material& material, const Confirmation& confirmation,
                    const std::string& routeLabel, std::chrono::milliseconds lockWait = std::chrono::seconds(10));

// What a Yes covers, as the last sentences of the question say it. ThisSend: the verb panel, which asks before every send.
// ThisRun: the AI action dialog and the composer session, which share the run's rights book (one Yes for one import).
enum class YesCovers { ThisSend, ThisRun };
// The question shown to the person (plain text, statement send-rights-v1; the statement is the same for both endings).
std::string questionText(const Material& material, const std::string& routeLabel, const std::string& songName,
                         YesCovers covers = YesCovers::ThisSend);

// ---- MG-4036: one confirmation per song, on every way ----

// The person's Yes for one song in this run of the program (or this command, or this MCP host).
struct SongGrant {
    std::string songKey;
    std::string origin;
    std::string statementVersion = kStatementVersion;
    std::string route;
    std::int64_t at = 0;  // Unix seconds
    std::string importMark;  // the import confirmed; empty = an import that cannot be told apart
    std::string scoreHash;   // with no import mark, the only score confirmed
};

// The confirmations of this run, shared by every way (thread-safe). Never saved: after a restart the person is asked
// again. A grant covers only the same song key, origin and statement version.
class RightsBook {
public:
    void grant(const Material& material, const std::string& route, std::int64_t at);
    bool covers(const Material& material) const;  // true for own material
    void clear();                                 // tests only
    std::size_t size() const;

private:
    mutable std::mutex m_;
    std::vector<SongGrant> grants_;
};
RightsBook& rightsBook();  // the process-wide book

// The common check of every send (the provider chain, the consent gate, the hosts): ok when the request carries no
// song material or own material; imported material passes only when `book` covers its song (an empty song key never
// does); else send.rights_unconfirmed.
Status checkRequest(const std::optional<Material>& material, const RightsBook& book = rightsBook());

// The song form of the record line (keys in contract order): schema, origin, score_hash, song_key, statement, route, at.
Json songRecordLine(const Material& material, const std::string& routeLabel, std::int64_t at);
// Appends songRecordLine + "\n" durably to dir/send-rights.jsonl (creating dir); failure: send.rights_record_failed.
Status appendSongRecord(const std::filesystem::path& dir, const Material& material, const std::string& routeLabel, std::int64_t at,
                        std::chrono::milliseconds lockWait = std::chrono::seconds(10));

// Puts one song's material on every request it forwards (a way that sends an opened song wraps its provider in it).
class MaterialTaggingProvider : public ModelProvider {
public:
    MaterialTaggingProvider(std::shared_ptr<ModelProvider> inner, Material material)
        : inner_(std::move(inner)), material_(std::move(material)) {}
    std::string name() const override { return inner_->name(); }
    bool isMock() const override { return inner_->isMock(); }
    ProviderCapabilities capabilities() const override { return inner_->capabilities(); }
    StructuredResponse send(const StructuredRequest& req) override;
    void cancel() override { inner_->cancel(); }
    void resetCancel() override { inner_->resetCancel(); }
    bool sharesTrackNames() const override { return inner_->sharesTrackNames(); }
    std::int64_t waitBeforeSendMs() const override { return inner_->waitBeforeSendMs(); }  // MG-4822
    std::int64_t pauseBeforeNextMs() const override { return inner_->pauseBeforeNextMs(); }
    const Material& material() const { return material_; }

private:
    std::shared_ptr<ModelProvider> inner_;
    Material material_;
};

}  // namespace mg::ai::sendrights
