// MG-1235: album shared-bible arm. See include/midigenesis/composer/album_bible_arm.h.
#include "midigenesis/composer/album_bible_arm.h"

#include <algorithm>

#include "midigenesis/ai/audit.h"
#include "midigenesis/core/project.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"

namespace mg::album {

namespace {

Json optString(const std::optional<std::string>& s) { return s ? Json(*s) : Json(); }

std::string firstError(const std::vector<mgl::Diagnostic>& ds) {
    for (const auto& d : ds)
        if (d.severity == mgl::Severity::Error) return d.code + ": " + d.message;
    return "unknown error";
}

}  // namespace

Json BibleArmSongResult::toJson() const {
    Json j = Json::object();
    j["track"] = track;
    j["bible_id"] = optString(bibleId);
    j["request_hash"] = requestHash;
    j["song_sha256"] = songSha256;
    Json a = Json::array();
    for (const auto& s : applied) a.push(Json(s));
    j["applied"] = a;
    j["key"] = key;
    Json t = Json::array();
    for (double v : tempos) t.push(Json(v));
    j["tempos"] = t;
    gen::addEngineSwapList(j, engineSwaps);
    return j;
}

Json BibleArmResult::toJson() const {
    Json j = Json::object();
    j["schema"] = kBibleArmSchema;
    j["arm"] = bibleId ? "shared_bible" : "no_bible";
    j["bible_id"] = optString(bibleId);
    Json s = Json::array();
    for (const auto& r : songs) s.push(r.toJson());
    j["songs"] = s;
    return j;
}

std::string albumBibleId(const Bible& b) {
    Album a;
    a.bible = b;
    return "bible-" + sha256Hex(albumToJson(a)["bible"].dump()).substr(0, 16);
}

std::string bibleSystemBlock(const Bible& b) {
    std::string s = "Album bible " + albumBibleId(b) + ": keys ";
    for (std::size_t i = 0; i < b.keys.size(); ++i) s += (i ? ", " : "") + b.keys[i];
    s += "; tempo band " + std::to_string(b.tempoBand.minBpm) + "-" + std::to_string(b.tempoBand.maxBpm) + " BPM";
    if (!b.harmonicSignature.empty()) s += "; harmonic signature " + b.harmonicSignature;
    if (!b.palette.empty()) {
        s += "; palette ";
        for (std::size_t i = 0; i < b.palette.size(); ++i) s += (i ? ", " : "") + b.palette[i].part + "=" + std::to_string(b.palette[i].program);
    }
    if (!b.motifs.empty()) {
        s += "; motifs ";
        for (std::size_t i = 0; i < b.motifs.size(); ++i) s += (i ? "; " : "") + b.motifs[i].name + ": " + b.motifs[i].mgl;
    }
    return s + ". Every song of this album follows this bible.";
}

std::vector<std::string> applyBibleToPlan(mgl::Document& doc, const Bible& b) {
    std::vector<std::string> applied;
    if (doc.key && !b.keys.empty()) {
        const std::string current = albumKeyName(*doc.key);
        auto cur = parseAlbumKey(current);
        const bool inSet = std::find(b.keys.begin(), b.keys.end(), current) != b.keys.end();
        if (cur.ok() && !inSet) {
            int best = -1, bestDist = 1000;
            for (std::size_t i = 0; i < b.keys.size(); ++i) {
                auto k = parseAlbumKey(b.keys[i]);
                if (!k.ok()) continue;
                const int d = keyFlowDistance(cur.value(), k.value());
                if (d < bestDist) bestDist = d, best = static_cast<int>(i);  // strict: ties keep the earlier key
            }
            if (best >= 0) {
                const std::string& name = b.keys[static_cast<std::size_t>(best)];
                const auto sp = name.find(' ');
                doc.key->tonic = name.substr(0, sp);
                doc.key->mode = sp == std::string::npos ? std::string("major") : name.substr(sp + 1);
                applied.push_back("key");
            }
        }
    }
    bool tempoChanged = false;
    for (auto& t : doc.tempos) {
        const double clamped = std::clamp(t.bpm, static_cast<double>(b.tempoBand.minBpm), static_cast<double>(b.tempoBand.maxBpm));
        if (clamped != t.bpm) t.bpm = clamped, tempoChanged = true;
    }
    if (tempoChanged) applied.push_back("tempo");
    return applied;
}

Result<BibleArmResult> realiseBibleArm(const BibleArmOptions& o, ai::ModelProvider& provider) {
    using R = Result<BibleArmResult>;
    if (o.songs.empty()) return R::fail("album.bible_arm.songs", "the arm needs at least one song");
    BibleArmResult out;
    if (o.bible) out.bibleId = albumBibleId(*o.bible);
    const std::string block = o.bible ? bibleSystemBlock(*o.bible) : std::string();
    for (const auto& song : o.songs) {
        ai::StructuredRequest req;
        req.model = o.model;
        req.system = block.empty() ? o.system : o.system + "\n\n" + block;
        ai::ChatTurn turn;
        turn.role = "user";
        turn.text = "Write the MGL plan for album track " + song.id + ".";
        req.turns = {turn};
        req.maxTokens = 2048;
        BibleArmSongResult r;
        r.track = song.id;
        r.bibleId = out.bibleId;
        r.requestHash = ai::requestHash(req);
        const ai::StructuredResponse resp = provider.send(req);
        if (!resp.ok) return R::fail("album.bible_arm.provider", "track " + song.id + ": " + resp.failure.code + " " + resp.failure.message);
        const std::string& planText = resp.text.empty() ? song.plan : resp.text;
        auto parsed = mgl::parseText(planText);
        if (!parsed.ok()) return R::fail("album.bible_arm.mgl", "track " + song.id + ": " + firstError(parsed.diagnostics));
        mgl::Document doc = *parsed.document;
        if (o.bible) r.applied = applyBibleToPlan(doc, *o.bible);
        if (doc.key) r.key = albumKeyName(*doc.key);
        for (const auto& t : doc.tempos) r.tempos.push_back(t.bpm);
        mgl::CompileOptions co;
        co.seed = o.seed;
        auto compiled = mgl::compile(doc, co);
        if (!compiled.ok()) return R::fail("album.bible_arm.mgl", "track " + song.id + ": " + firstError(compiled.diagnostics));
        r.engineSwaps = mgl::engineSwaps(compiled);
        r.songSha256 = sha256Hex(midi::writeSmf(midi::compositionToSmf(*compiled.composition)));
        out.songs.push_back(std::move(r));
    }
    return out;
}

}  // namespace mg::album
