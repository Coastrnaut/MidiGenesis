// MG-3522: the SoundFont record beside a sound file (see the header).
#include "midigenesis/export/soundfont_record.h"

#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/text.h"

namespace mg::exporter {

namespace {

// Cuts at `max` bytes without splitting a UTF-8 character (continuation bytes are 10xxxxxx).
std::string cutUtf8(const std::string& s, std::size_t max) {
    if (s.size() <= max) return s;
    std::size_t n = max;
    while (n > 0 && (static_cast<unsigned char>(s[n]) & 0xC0u) == 0x80u) --n;
    return s.substr(0, n);
}

bool isHex64(const std::string& s) {
    if (s.size() != 64) return false;
    for (char c : s)
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return false;
    return true;
}

}  // namespace

std::string soundFontRecordText(const SoundFontUse& use, const std::string& rendererName, const std::string& soundFileName,
                                const std::vector<std::uint8_t>& soundBytes) {
    Json sound = Json::object();
    sound["name"] = soundFileName;
    sound["sha256"] = sha256Hex(soundBytes);
    sound["bytes"] = static_cast<std::int64_t>(soundBytes.size());
    const bool known = !text::trim(use.licence).empty();
    const std::string licence = known ? cutUtf8(use.licence, kSoundFontLicenceMaxBytes) : std::string("unknown");
    Json sf = Json::object();
    sf["name"] = use.name;
    sf["sha256"] = text::asciiLower(use.sha256);
    sf["licence"] = licence;
    sf["licence_known"] = known;
    sf["licence_truncated"] = known && licence.size() < use.licence.size();
    Json r = Json::object();
    r["schema"] = kSoundFontRecordSchema;
    r["renderer"] = rendererName;
    r["sound_file"] = sound;
    r["soundfont"] = sf;
    return r.dump(1) + "\n";
}

Status checkSoundFontRecord(const std::string& recordText, const std::vector<std::uint8_t>& soundBytes) {
    const auto invalid = [](const std::string& why) { return Status::fail("soundfont_record.invalid", why); };
    auto j = Json::parse(recordText);
    if (!j || !j.value().isObject()) return invalid("the text is not a JSON object");
    const Json& r = j.value();
    if (!r["schema"].isString() || r["schema"].asString() != kSoundFontRecordSchema)
        return invalid(std::string("the schema is not ") + kSoundFontRecordSchema);
    const Json& sound = r["sound_file"];
    if (!sound.isObject() || !sound["sha256"].isString() || !isHex64(sound["sha256"].asString()) || !sound["bytes"].isInt() ||
        sound["bytes"].asInt() < 0)
        return invalid("sound_file needs a 64-hex sha256 and a whole number of bytes");
    const std::string want = sound["sha256"].asString();
    const std::int64_t wantBytes = sound["bytes"].asInt();
    const std::string got = sha256Hex(soundBytes);
    const auto gotBytes = static_cast<std::int64_t>(soundBytes.size());
    if (want != got || wantBytes != gotBytes)
        return Status::fail("soundfont_record.mismatch", "the record names sound " + want + " (" + std::to_string(wantBytes) +
                                                             " bytes) but the file is " + got + " (" + std::to_string(gotBytes) + " bytes)");
    return okStatus();
}

Status writeSoundFontRecord(const SynthBackend& backend, const std::string& rendererName, const std::string& soundPath,
                            const std::vector<std::uint8_t>& soundBytes) {
    const auto use = backend.soundFont();
    if (!use) return okStatus();
    const std::string name = pathToUtf8(pathFromUtf8(soundPath).filename());
    const std::string text = soundFontRecordText(*use, rendererName, name, soundBytes);
    auto st = midi::writeFileAtomic(soundPath + kSoundFontRecordSuffix, std::vector<std::uint8_t>(text.begin(), text.end()));
    if (!st) return Status::fail("soundfont_record.io", "the SoundFont record beside " + name + " could not be written: " + st.error().message);
    return okStatus();
}

}  // namespace mg::exporter
