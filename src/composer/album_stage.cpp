#include "midigenesis/composer/album_stage.h"

#include <cmath>
#include <algorithm>
#include <set>

#include "midigenesis/analysis/album_hook_links.h"
#include "midigenesis/analysis/album_relations.h"
#include "midigenesis/composer/album_metrics.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"

namespace mg::album {
namespace {

const char* const kNames[12] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};

std::string keyName(const KeySignature& k) {
    return std::string(kNames[((k.tonic % 12) + 12) % 12]) + " " + k.scale;
}

// The key of a name written by keyName.
KeySignature keyOf(const std::string& name) {
    const auto space = name.find(' ');
    KeySignature k;
    for (int i = 0; i < 12; ++i)
        if (name.substr(0, space) == kNames[i]) k.tonic = i;
    k.scale = space == std::string::npos ? "" : name.substr(space + 1);
    return k;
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

Json songToJson(const SongReceipt& s, std::size_t position, int version) {
    Json declared = Json::object();
    declared["tempo"] = s.tempo;
    declared["key"] = s.key;
    if (version > 1) declared["title"] = s.title;
    Json j = Json::object();
    j["id"] = s.id;
    j["position"] = static_cast<std::int64_t>(position);
    j["bible_sha256"] = s.bibleSha256;
    j["declared"] = declared;
    if (version > 2 && s.realised && s.songVersion) j["song_version"] = *s.songVersion;  // MG-4117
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
    if (version > 1) {
        realised["title"] = s.realised->title;
        realised["hooks"] = strings(s.realised->hooks);
    }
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
    if (r.version > 1) j["key_outcome"] = seamKeyOutcome(r, i);
    return j;
}

// The record without its sha256.
Json body(const StageRecord& r) {
    Json j = Json::object();
    j["schema"] = r.version > 2 ? kAlbumStageSchema3 : r.version > 1 ? kAlbumStageSchema2 : kAlbumStageSchema;
    j["album_revision"] = r.albumRevision;
    if (r.version > 2) {  // MG-4117
        j["album_head"] = r.albumHead;
        j["songs_read"] = kStageSongsRead;
    }
    j["binary_sha256"] = r.binarySha256;
    j["bible"] = bibleToJson(r.bible);
    std::vector<std::string> notDeclared;
    if (r.bible.harmonicSignature.empty()) notDeclared.push_back("harmonic_signature");
    if (r.bible.motifs.empty()) notDeclared.push_back("motifs");
    if (r.bible.palette.empty()) notDeclared.push_back("palette");
    j["not_declared"] = strings(notDeclared);
    j["seam_tempo_rule"] = "album tempo band";
    Json songs = Json::array(), seams = Json::array();
    for (std::size_t i = 0; i < r.songs.size(); ++i) songs.push(songToJson(r.songs[i], i + 1, r.version));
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

Result<SongReceipt> readSong(const Json& j, int version) {
    if (!j.isObject()) return lacks("songs");
    if (j.contains("bible")) return refuse("duplicate_bible", "a song receipt holds a second bible");
    const Json &declared = j["declared"], &realised = j["realised"];
    if (!j["id"].isString() || !j["bible_sha256"].isString() || !declared["tempo"].isInt() || !declared["key"].isString()) return lacks("songs");
    SongReceipt s;
    s.id = j["id"].asString();
    s.bibleSha256 = j["bible_sha256"].asString();
    s.tempo = static_cast<int>(declared["tempo"].asInt());
    s.key = declared["key"].asString();
    if (version > 1) {
        if (!declared["title"].isString()) return lacks("title");
        s.title = declared["title"].asString();
    }
    if (realised.isString() && realised.asString() == "missing") return s;
    if (version > 2) {  // MG-4117: a realised song names the version that was measured
        if (!j["song_version"].isString()) return lacks("song_version");
        s.songVersion = j["song_version"].asString();
    }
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
    if (version > 1) {
        auto hooks = readStrings(realised["hooks"], "hooks");
        if (!hooks.ok()) return hooks.error();
        if (!realised["title"].isString()) return lacks("title");
        x.hooks = hooks.value();
        x.title = realised["title"].asString();
    }
    s.realised = std::move(x);
    return s;
}

bool hex64(const std::string& s) {
    return s.size() == 64 && s.find_first_not_of("0123456789abcdef") == std::string::npos;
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

Status addStageFacts(StageRecord& r, const Album& a, const std::vector<const Composition*>& scores) {
    if (r.songs.size() != a.tracks.size() || scores.size() != a.tracks.size())
        return Status::fail("ws.album.metrics", "the record, the album and the songs do not have the same number of songs");
    analysis::AlbumMotifOptions options;
    options.chanceDraws = 1;  // only the hooks are read, not their links to other songs
    for (std::size_t i = 0; i < scores.size(); ++i) {
        r.songs[i].title = a.tracks[i].title;
        if (!scores[i] || !r.songs[i].realised) continue;
        std::vector<analysis::AlbumMotifInput> motifs;
        for (const auto& m : a.bible.motifs) {
            auto shape = motifShape(m);
            if (!shape.ok()) return Status(shape.error());
            motifs.push_back({m.name, motifNotes(shape.value(), scores[i]->timeMap.ppq())});
        }
        RealisedSong& x = *r.songs[i].realised;
        x.title = scores[i]->title;
        x.hooks.clear();
        for (const auto& h : analysis::albumHookLinks({{r.songs[i].id, scores[i]}}, motifs, options).hooks) {
            if (h.heldOut) continue;  // a figure of an album motif
            Json steps = Json::array();
            for (const auto& s : h.figure) {
                steps.push(s.interval);
                steps.push(s.rhythm);
            }
            x.hooks.push_back(sha256Hex(steps.dump()));
        }
    }
    r.version = 2;
    return okStatus();
}

std::vector<SongSource> songSources(const std::vector<const Album*>& history, const Album& a, const std::vector<std::string>& versions) {
    std::vector<SongSource> out(a.tracks.size());
    for (std::size_t i = 0; i < a.tracks.size(); ++i) {
        if (i >= versions.size() || versions[i].empty()) continue;
        out[i].version = versions[i];
        for (const Album* h : history) {
            if (!h) continue;
            const bool stored = std::any_of(h->tracks.begin(), h->tracks.end(), [&](const Track& t) {
                return t.id == a.tracks[i].id && t.song && t.song->revision == versions[i];
            });
            if (stored) {
                out[i].bibleSha256 = bibleSha256(h->bible);
                break;
            }
        }
    }
    return out;
}

Status addStageVersions(StageRecord& r, const std::vector<SongSource>& sources, std::string albumHead) {
    if (r.version != 2) return Status::fail("ws.album.metrics", "version 3 is made from a version 2 record");
    if (sources.size() != r.songs.size()) return Status::fail("ws.album.metrics", "the record and the song versions do not have the same number of songs");
    if (albumHead.empty()) return Status::fail("ws.album.metrics", "the record needs the head album revision");
    for (std::size_t i = 0; i < r.songs.size(); ++i) {
        SongReceipt& s = r.songs[i];
        s.songVersion.reset();
        if (!s.realised) continue;  // a missing song keeps the record's bible
        if (!sources[i].version || sources[i].version->empty())
            return Status::fail("ws.album.metrics", "song " + s.id + " has a realisation but no song version");
        s.songVersion = *sources[i].version;
        s.bibleSha256 = sources[i].bibleSha256.value_or(kStageBibleUnknown);
    }
    r.albumHead = std::move(albumHead);
    r.version = 3;
    return okStatus();
}

std::string seamKeyOutcome(const StageRecord& r, std::size_t i) {
    const std::string relation = i < r.keyRelations.size() ? r.keyRelations[i] : "undeclared";
    if (relation == "undeclared" || relation == "free") return "undeclared";
    const auto &from = r.songs[i].realised, &to = r.songs[i + 1].realised;
    if (!from || !to || from->keys.empty() || to->keys.empty()) return "missing";
    return analysis::keyRelationHolds(relation, keyOf(from->keys.back()), keyOf(to->keys.front())) ? "holds" : "violated";
}

const std::vector<StageField>& stageRecordFields() {
    static const std::vector<StageField> fields = {
        {"schema", "name and version of this record format"},
        {"album_revision", "the album revision the record describes"},
        {"album_head", "the newest album revision when the record was written"},
        {"songs_read", "which version of each song was measured: always the newest version of each song, also for an older album revision"},
        {"binary_sha256", "SHA-256 of the program that wrote the record"},
        {"bible", "what the whole album declares; the record holds it once"},
        {"bible.motifs[].name", "name of an album motif"},
        {"bible.motifs[].mgl", "the motif's notes and rhythm in MGL"},
        {"bible.harmonic_signature", "the chord sequence the album declares, as roman numerals; empty if none"},
        {"bible.palette[].part", "name of a part in the instrument palette"},
        {"bible.palette[].program", "General MIDI program of that part, 0 to 127"},
        {"bible.tempo_band.min", "slowest tempo the album allows, in beats per minute"},
        {"bible.tempo_band.max", "fastest tempo the album allows, in beats per minute"},
        {"bible.keys[]", "the keys the album allows"},
        {"not_declared[]", "the parts of the bible that are empty; they are never counted as kept"},
        {"seam_tempo_rule", "what the tempo at a join is compared with"},
        {"songs[].id", "id of the song in the album"},
        {"songs[].position", "place of the song in the album, from 1"},
        {"songs[].bible_sha256", "SHA-256 of the bible of the album revision that stored the measured song version, or unknown; a song without a version names the record's bible"},
        {"songs[].song_version", "the song version that was measured (rev_...); absent when the song has no version yet"},
        {"songs[].declared.title", "title the album gives the song"},
        {"songs[].declared.tempo", "tempo the album plans for the song, in beats per minute"},
        {"songs[].declared.key", "key the album plans for the song"},
        {"songs[].realised", "what the stored song really holds, or the word missing when the song has no version yet"},
        {"songs[].realised.title", "title stored in the song"},
        {"songs[].realised.tempo_start", "tempo at the first note position, in beats per minute"},
        {"songs[].realised.tempo_end", "tempo at the end of the song, in beats per minute"},
        {"songs[].realised.keys[]", "key at the start of the song, then every later key change"},
        {"songs[].realised.programs[]", "General MIDI programs of the pitched parts, each once"},
        {"songs[].realised.motifs[]", "the album motifs found in the song"},
        {"songs[].realised.hooks[]", "fingerprints of the song's hooks: figures of six notes the song states at least twice and that are no album motif; the same in every key and tempo"},
        {"seams[].from", "id of the song before the join"},
        {"seams[].to", "id of the song after the join"},
        {"seams[].tempo.end", "tempo at the end of the song before the join; absent when a song is missing"},
        {"seams[].tempo.start", "tempo at the start of the song after the join; absent when a song is missing"},
        {"seams[].tempo.outcome", "within_band, outside_band, or missing when a song has no version yet"},
        {"seams[].key", "the key relation the album declares for this join, or undeclared"},
        {"seams[].key_outcome", "holds, violated, undeclared (nothing is demanded) or missing (a song has no version yet)"},
        {"sha256", "SHA-256 of the record without this field; it shows damage"}};
    return fields;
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
    const std::string schema = j["schema"].asString();
    if (schema != kAlbumStageSchema && schema != kAlbumStageSchema2 && schema != kAlbumStageSchema3)
        return refuse("unknown_version", "unknown record version '" + schema + "' (this build reads " + kAlbumStageSchema + ", " + kAlbumStageSchema2 +
                                             " and " + kAlbumStageSchema3 + ")");
    if (!j.contains("bible")) return refuse("missing_bible", "the record holds no bible");
    for (const char* field : {"album_revision", "binary_sha256", "sha256", "seam_tempo_rule"})
        if (!j[field].isString()) return lacks(field);
    for (const char* field : {"songs", "seams", "not_declared"})
        if (!j[field].isArray()) return lacks(field);
    StageRecord r;
    r.version = schema == kAlbumStageSchema3 ? 3 : schema == kAlbumStageSchema2 ? 2 : 1;
    r.albumRevision = j["album_revision"].asString();
    if (r.version > 2) {  // MG-4117
        for (const char* field : {"album_head", "songs_read"})
            if (!j[field].isString()) return lacks(field);
        r.albumHead = j["album_head"].asString();
    }
    r.binarySha256 = j["binary_sha256"].asString();
    for (const auto& x : j["songs"].asArray()) {
        auto song = readSong(x, r.version);
        if (!song.ok()) return song.error();
        r.songs.push_back(song.value());
    }
    for (const auto& x : j["seams"].asArray()) {
        if (!x["key"].isString()) return lacks("seams");
        if (r.version > 1 && !x["key_outcome"].isString()) return lacks("key_outcome");
        r.keyRelations.push_back(x["key"].asString());
    }
    JsonObject unsignedBody = j.asObject();
    unsignedBody.erase("sha256");
    if (sha256Hex(Json(unsignedBody).dump()) != j["sha256"].asString()) return refuse("digest_mismatch", "the record was changed after it was written");
    auto bible = bibleFromJson(j["bible"]);
    if (!bible.ok()) return refuse("truncated", "the bible is not valid: " + bible.error().message);
    r.bible = bible.value();
    const std::string own = bibleSha256(r.bible);
    for (const auto& s : r.songs) {
        if (s.bibleSha256 == own) continue;
        // MG-4117: in version 3 a realised song may name the earlier bible it was made under, or say unknown.
        if (r.version > 2 && s.realised) {
            if (s.bibleSha256 == kStageBibleUnknown || hex64(s.bibleSha256)) continue;
            return lacks("songs[].bible_sha256");
        }
        return refuse("other_bible", "song " + s.id + " was made under another bible");
    }
    if (stageRecordText(r) != text) return refuse("not_canonical", "the record is not in its canonical form");
    return r;
}

}  // namespace mg::album
