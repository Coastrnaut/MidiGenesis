#include "midigenesis/composer/album_stage.h"

#include <cmath>
#include <algorithm>
#include <set>

#include "midigenesis/composer/album_metrics.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"

namespace mg::album {
namespace {

std::string keyName(const KeySignature& k) {
    static const char* const kNames[12] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
    return std::string(kNames[((k.tonic % 12) + 12) % 12]) + " " + k.scale;
}

Json bibleToJson(const Bible& b) {
    Album a;
    a.bible = b;
    return albumToJson(a)["bible"];
}

// The bible is read by the album schema, inside an album without songs.
Result<Bible> bibleFromJson(const Json& j) {
    Album a;
    a.title = "bible";
    Json album = albumToJson(a);
    album["bible"] = j;
    auto read = albumFromJson(album);
    if (!read.ok()) return read.error();
    return read->bible;
}

Json strings(const std::vector<std::string>& v) {
    Json out = Json::array();
    for (const auto& s : v) out.push(s);
    return out;
}

Json songToJson(const SongReceipt& s, std::size_t position) {
    Json declared = Json::object();
    declared["tempo"] = s.tempo;
    declared["key"] = s.key;
    Json j = Json::object();
    j["id"] = s.id;
    j["position"] = static_cast<std::int64_t>(position);
    j["bible_sha256"] = s.bibleSha256;
    j["declared"] = declared;
    if (!s.realised) {
        j["realised"] = "missing";
        return j;
    }
    Json programs = Json::array();
    for (int p : s.realised->programs) programs.push(p);
    Json realised = Json::object();
    realised["tempo_start"] = s.realised->tempoStart;
    realised["tempo_end"] = s.realised->tempoEnd;
    realised["keys"] = strings(s.realised->keys);
    realised["programs"] = programs;
    realised["motifs"] = strings(s.realised->motifs);
    j["realised"] = realised;
    return j;
}

Json seamToJson(const StageRecord& r, std::size_t i) {
    const auto &from = r.songs[i], &to = r.songs[i + 1];
    Json tempo = Json::object();
    if (!from.realised || !to.realised) {
        tempo["outcome"] = "missing";
    } else {
        // A stored tempo is a whole number of microseconds per beat, so 84 BPM reads back as 83.99997: judge 0.01 BPM.
        const auto inBand = [&](double exact) {
            const double bpm = std::round(exact * 100.0) / 100.0;
            return bpm >= r.bible.tempoBand.minBpm && bpm <= r.bible.tempoBand.maxBpm;
        };
        tempo["end"] = from.realised->tempoEnd;
        tempo["start"] = to.realised->tempoStart;
        tempo["outcome"] = inBand(from.realised->tempoEnd) && inBand(to.realised->tempoStart) ? "within_band" : "outside_band";
    }
    Json j = Json::object();
    j["from"] = from.id;
    j["to"] = to.id;
    j["tempo"] = tempo;
    j["key"] = i < r.keyRelations.size() ? r.keyRelations[i] : std::string("undeclared");
    return j;
}

// The record without its sha256.
Json body(const StageRecord& r) {
    Json j = Json::object();
    j["schema"] = kAlbumStageSchema;
    j["album_revision"] = r.albumRevision;
    j["binary_sha256"] = r.binarySha256;
    j["bible"] = bibleToJson(r.bible);
    std::vector<std::string> notDeclared;
    if (r.bible.harmonicSignature.empty()) notDeclared.push_back("harmonic_signature");
    if (r.bible.motifs.empty()) notDeclared.push_back("motifs");
    if (r.bible.palette.empty()) notDeclared.push_back("palette");
    j["not_declared"] = strings(notDeclared);
    j["seam_tempo_rule"] = "album tempo band";
    Json songs = Json::array(), seams = Json::array();
    for (std::size_t i = 0; i < r.songs.size(); ++i) songs.push(songToJson(r.songs[i], i + 1));
    for (std::size_t i = 0; i + 1 < r.songs.size(); ++i) seams.push(seamToJson(r, i));
    j["songs"] = songs;
    j["seams"] = seams;
    return j;
}

Error refuse(const std::string& reason, const std::string& message) { return Error{"album_stage." + reason, message}; }
Error lacks(const std::string& field) { return refuse("truncated", "the record lacks the field " + field + " or it has the wrong type"); }

Result<std::vector<std::string>> readStrings(const Json& j, const std::string& field) {
    if (!j.isArray()) return lacks(field);
    std::vector<std::string> out;
    for (const auto& x : j.asArray()) {
        if (!x.isString()) return lacks(field);
        out.push_back(x.asString());
    }
    return out;
}

Result<SongReceipt> readSong(const Json& j) {
    if (!j.isObject()) return lacks("songs");
    if (j.contains("bible")) return refuse("duplicate_bible", "a song receipt holds a second bible");
    const Json &declared = j["declared"], &realised = j["realised"];
    if (!j["id"].isString() || !j["bible_sha256"].isString() || !declared["tempo"].isInt() || !declared["key"].isString()) return lacks("songs");
    SongReceipt s;
    s.id = j["id"].asString();
    s.bibleSha256 = j["bible_sha256"].asString();
    s.tempo = static_cast<int>(declared["tempo"].asInt());
    s.key = declared["key"].asString();
    if (realised.isString() && realised.asString() == "missing") return s;
    if (!realised["tempo_start"].isNumber() || !realised["tempo_end"].isNumber() || !realised["programs"].isArray()) return lacks("realised");
    RealisedSong x;
    x.tempoStart = realised["tempo_start"].asDouble();
    x.tempoEnd = realised["tempo_end"].asDouble();
    for (const auto& p : realised["programs"].asArray()) {
        if (!p.isInt()) return lacks("programs");
        x.programs.push_back(static_cast<int>(p.asInt()));
    }
    auto keys = readStrings(realised["keys"], "keys"), motifs = readStrings(realised["motifs"], "motifs");
    if (!keys.ok()) return keys.error();
    if (!motifs.ok()) return motifs.error();
    x.keys = keys.value();
    x.motifs = motifs.value();
    s.realised = std::move(x);
    return s;
}

bool bibleTwice(std::string_view text) {
    constexpr std::string_view kField = "\"bible\":";
    const auto first = text.find(kField);
    return first != std::string_view::npos && text.find(kField, first + 1) != std::string_view::npos;
}

}  // namespace

std::string bibleSha256(const Bible& b) { return sha256Hex(bibleToJson(b).dump()); }

Result<StageRecord> buildStageRecord(const Album& a, std::string albumRevision, std::string binarySha256,
                                     const std::vector<const Composition*>& scores) {
    if (auto valid = validateAlbum(a); !valid.ok()) return valid.error();
    std::vector<TrackReadings> readings;
    for (const auto& t : a.tracks) readings.push_back(plannedReadings(t));
    auto metrics = measureAlbum(a, readings, scores);  // the motif search; also checks the sizes
    if (!metrics.ok()) return metrics.error();
    StageRecord r;
    r.albumRevision = std::move(albumRevision);
    r.binarySha256 = std::move(binarySha256);
    r.bible = a.bible;
    const std::string bible = bibleSha256(a.bible);
    for (std::size_t i = 0; i < a.tracks.size(); ++i) {
        SongReceipt s{a.tracks[i].id, bible, a.tracks[i].tempo, a.tracks[i].key, std::nullopt};
        if (const Composition* c = scores[i]) {
            RealisedSong x;
            x.tempoStart = c->timeMap.bpmAt(0);
            x.tempoEnd = c->timeMap.bpmAt(std::max<Tick>(0, c->endTick() - 1));
            x.keys.push_back(keyName(c->key));
            for (const auto& k : c->keyChanges) x.keys.push_back(keyName(k.key));
            std::set<int> programs;
            for (const auto& t : c->tracks)
                if (t.role != TrackRole::Drums && t.role != TrackRole::Percussion && t.channel != 9) programs.insert(t.program);
            x.programs.assign(programs.begin(), programs.end());
            for (const auto& m : metrics->motifs)
                if (m.tracks[i].hits > 0) x.motifs.push_back(m.name);
            s.realised = std::move(x);
        }
        r.songs.push_back(std::move(s));
    }
    for (std::size_t i = 0; i + 1 < a.tracks.size(); ++i)
        r.keyRelations.push_back(a.relations && i < a.relations->pairs.size() ? a.relations->pairs[i].key : "undeclared");
    return r;
}

std::string stageRecordText(const StageRecord& r) {
    Json j = body(r);
    j["sha256"] = sha256Hex(j.dump());
    return j.dump();
}

Result<StageRecord> readStageRecord(std::string_view text) {
    auto parsed = Json::parse(text);
    if (!parsed.ok()) {
        if (parsed.error().code != "json.duplicate_key") return refuse("truncated", "the record is cut or damaged: " + parsed.error().message);
        if (bibleTwice(text)) return refuse("duplicate_bible", "the record holds two bibles");
        return refuse("duplicate_field", "the record holds a field twice");
    }
    const Json& j = parsed.value();
    if (!j["schema"].isString()) return lacks("schema");
    if (j["schema"].asString() != kAlbumStageSchema)
        return refuse("unknown_version", "unknown record version '" + j["schema"].asString() + "' (this build reads " + kAlbumStageSchema + ")");
    if (!j.contains("bible")) return refuse("missing_bible", "the record holds no bible");
    for (const char* field : {"album_revision", "binary_sha256", "sha256", "seam_tempo_rule"})
        if (!j[field].isString()) return lacks(field);
    for (const char* field : {"songs", "seams", "not_declared"})
        if (!j[field].isArray()) return lacks(field);
    StageRecord r;
    r.albumRevision = j["album_revision"].asString();
    r.binarySha256 = j["binary_sha256"].asString();
    for (const auto& x : j["songs"].asArray()) {
        auto song = readSong(x);
        if (!song.ok()) return song.error();
        r.songs.push_back(song.value());
    }
    for (const auto& x : j["seams"].asArray()) {
        if (!x["key"].isString()) return lacks("seams");
        r.keyRelations.push_back(x["key"].asString());
    }
    JsonObject unsignedBody = j.asObject();
    unsignedBody.erase("sha256");
    if (sha256Hex(Json(unsignedBody).dump()) != j["sha256"].asString()) return refuse("digest_mismatch", "the record was changed after it was written");
    auto bible = bibleFromJson(j["bible"]);
    if (!bible.ok()) return refuse("truncated", "the bible is not valid: " + bible.error().message);
    r.bible = bible.value();
    const std::string own = bibleSha256(r.bible);
    for (const auto& s : r.songs)
        if (s.bibleSha256 != own) return refuse("other_bible", "song " + s.id + " was made under another bible");
    if (stageRecordText(r) != text) return refuse("not_canonical", "the record is not in its canonical form");
    return r;
}

}  // namespace mg::album
