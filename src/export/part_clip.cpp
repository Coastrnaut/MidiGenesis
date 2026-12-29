// MG-3482: one part as a named clip with an audition file (see include/midigenesis/export/part_clip.h).
#include "midigenesis/export/part_clip.h"

#include <algorithm>
#include <cmath>
#include <filesystem>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/export/package.h"
#include "midigenesis/midi/smf.h"

namespace mg::exporter {
namespace {

using R = Result<PartClip>;

std::size_t framesOf(double seconds, int rate) { return static_cast<std::size_t>(std::llround(seconds * rate)); }

namespace fs = std::filesystem;

bool isInPlace(const Status& s) { return s.ok() || s.error().code == "io.folder_flush"; }  // the second: only not confirmed by the disk

// The first name beside `target` that nothing has yet: "<target><ending>", then "<target><ending>-2" and so on. A file
// that an interrupted export left there is never overwritten (it may be the only copy of an earlier clip).
fs::path freeName(const fs::path& target, const std::string& ending) {
    std::error_code ec;
    for (int i = 1;; ++i) {
        const fs::path p = pathFromUtf8(pathToUtf8(target) + ending + (i > 1 ? "-" + std::to_string(i) : std::string()));
        const auto type = fs::symlink_status(p, ec).type();
        if (type == fs::file_type::not_found || type == fs::file_type::none) return p;  // none: it can't be looked for, and writing says why
    }
}

// One sentence for each file that an export that was cut off left beside this pair, by name.
std::vector<std::string> leftBeside(const fs::path& midiPath, const fs::path& wavPath) {
    std::vector<std::string> out;
    std::error_code ec;
    for (fs::directory_iterator it(midiPath.parent_path(), ec), end; !ec && it != end; it.increment(ec)) {
        const std::string name = pathToUtf8(it->path().filename());
        for (const fs::path& target : {midiPath, wavPath}) {
            const std::string base = pathToUtf8(target.filename());
            if (name.rfind(base + ".old-part", 0) == 0)
                out.push_back(pathToUtf8(it->path()) + " is an earlier clip from an export that was cut off; delete it if you do not need it");
            else if (name.rfind(base + ".new-part", 0) == 0)
                out.push_back(pathToUtf8(it->path()) + " is an unfinished file from an export that was cut off; you can delete it");
        }
    }
    std::sort(out.begin(), out.end());
    return out;
}

}  // namespace

Result<PartClip> makePartClip(const Composition& song, const PartClipRequest& request, const audio::RenderOptions& options) {
    for (const double t : {request.leadInSeconds, request.tailSeconds})
        if (!std::isfinite(t) || t < 0) return R::fail("export.part_clip.bad_time", "lead-in and tail must be zero or more seconds");
    // The part: by name, else by stable id.
    const Track* part = nullptr;
    int byName = 0;
    for (const auto& t : song.tracks)
        if (t.name == request.part) {
            ++byName;
            part = &t;
        }
    if (byName > 1) return R::fail("export.part_clip.part", "two parts are named '" + request.part + "'");
    if (!part)
        for (const auto& t : song.tracks)
            if (std::to_string(t.id) == request.part) part = &t;
    if (!part) return R::fail("export.part_clip.part", "the song has no part '" + request.part + "'");
    // The section: by start bar when given, else the first with the label.
    const Section* section = nullptr;
    for (const auto& s : song.sections) {
        const bool match = request.startBar ? s.startBar + 1 == *request.startBar : s.label == request.section;
        if (match && s.bars > 0) {
            section = &s;
            break;
        }
    }
    if (!section)
        return R::fail("export.part_clip.section", request.startBar ? "the song has no section starting at bar " + std::to_string(*request.startBar)
                                                                    : "the song has no section '" + request.section + "'");
    PartClip out;
    out.sectionStart = song.timeMap.barToTick(section->startBar);
    out.sectionEnd = song.timeMap.barToTick(section->startBar + section->bars);
    out.sectionSeconds = song.timeMap.tickToSeconds(out.sectionEnd) - song.timeMap.tickToSeconds(out.sectionStart);
    out.name = (song.title.empty() ? std::string("untitled") : song.title) + " - " + part->name + " - " + section->label;

    // The clip: the notes that start in the section, moved to the clip's start; tempo and metre at the section start.
    Composition& clip = out.clip;
    clip.title = out.name;
    clip.key = song.key;
    clip.keyDeclared = song.keyDeclared;
    clip.timeMap = TimeMap(song.timeMap.ppq());
    clip.timeMap.setTempoMicros(0, song.timeMap.microsAt(out.sectionStart));
    const MeterChange meter = song.timeMap.meterAtBar(section->startBar);
    clip.timeMap.setMeter(0, meter.numerator, meter.denominator);
    Track t = *part;
    t.notes.clear();
    t.controls.clear();
    t.muted = false;
    t.solo = false;
    for (const auto& n : part->notes)
        if (n.start >= out.sectionStart && n.start < out.sectionEnd) {
            Note m = n;
            m.start -= out.sectionStart;
            t.notes.push_back(m);
        }
    clip.tracks = {t};

    // The audition: the part alone at the song's timing, from the section start for section + tail, after the lead-in.
    const int rate = options.sampleRate;
    out.leadInFrames = framesOf(request.leadInSeconds, rate);
    const std::size_t body = framesOf(out.sectionSeconds, rate) + framesOf(request.tailSeconds, rate);
    out.audio.sampleRate = rate;
    out.audio.channels = 2;
    out.audio.samples.assign((out.leadInFrames + body) * 2, 0.0f);
    Composition solo = song;
    Track soloTrack = *part;
    soloTrack.muted = false;
    soloTrack.solo = false;
    solo.tracks = {soloTrack};
    if (!soloTrack.notes.empty()) {
        auto sound = audio::render(solo, options);
        if (!sound) return sound.error();
        const audio::Buffer& b = sound.value();
        const std::size_t from = framesOf(song.timeMap.tickToSeconds(out.sectionStart), rate);
        const std::size_t ch = static_cast<std::size_t>(b.channels);
        for (std::size_t f = 0; f < body && from + f < b.frames(); ++f)
            for (std::size_t c = 0; c < 2; ++c)
                out.audio.samples[(out.leadInFrames + f) * 2 + c] = b.samples[(from + f) * ch + std::min(c, ch - 1)];
    }
    return out;
}

PartClipFiles partClipFiles(const PartClip& clip, const std::string& folder) {
    const std::string base = pathToUtf8(pathFromUtf8(folder) / pathFromUtf8(safeFileName(clip.name)));
    return {base + ".mid", base + ".wav", {}};
}

// MG-3922: both files are complete under working names before an earlier clip is touched; a failure at any step leaves the
// earlier pair as it was (or, in a folder without one, no file).
Result<PartClipFiles> writePartClip(const PartClip& clip, const std::string& folder, bool overwrite, const PartClipFaults& faults) {
    using W = Result<PartClipFiles>;
    PartClipFiles files = partClipFiles(clip, folder);
    const fs::path midiPath = pathFromUtf8(files.midi), wavPath = pathFromUtf8(files.wav);
    files.left = leftBeside(midiPath, wavPath);
    const auto taken = [&](const fs::path& there) {
        std::string said = pathToUtf8(there) + " already exists and was not changed; pass --overwrite to replace it";
        for (const auto& s : files.left) said += ". " + s;
        return W::fail("export.part_clip.exists", said);
    };
    if (!overwrite)  // MG-4755
        for (const fs::path& there : {midiPath, wavPath})
            if (std::error_code ignored; fs::exists(fs::symlink_status(there, ignored))) return taken(there);
    const fs::path newMidi = freeName(midiPath, ".new-part"), newWav = freeName(wavPath, ".new-part");
    fs::path oldMidi;  // a copy of the earlier NAME.mid, kept until NAME.wav is in place too
    std::error_code ec;
    const auto clear = [&] {
        std::error_code ignored;
        fs::remove(newMidi, ignored);
        fs::remove(newWav, ignored);
    };
    const auto refuse = [&](const std::string& left) {
        clear();
        std::string said = "could not write the clip files into " + folder + (left.empty() ? "; no file was changed" : left);
        for (const auto& s : files.left) said += ". " + s;
        return W::fail("export.part_clip.write", said);
    };
    if (!isInPlace(midi::writeFileAtomic(pathToUtf8(newMidi), midi::writeSmf(midi::compositionToSmf(clip.clip)))) || faults.wavWrite ||
        !isInPlace(midi::writeFileAtomic(pathToUtf8(newWav), audio::encodeWav16(clip.audio))))
        return refuse("");
    if (!overwrite) {  // each file takes a free name only, also when another program made one since the look above
        platform::SaveOptions disk;
        disk.noHardLink = disk.noExclusiveRename = faults.simpleDisk;
        const auto place = [&](const fs::path& made, const fs::path& name) {
            const auto st = platform::placeNewFile(made, name, disk);
            if (st.ok() || st.error().code != "io.no_exclusive_rename") return st;
            const auto bytes = platform::readLimited(made, std::size_t{1} << 30);
            return bytes.ok() ? platform::writeFileIfNew(name, bytes.value()) : Status(bytes.error());
        };
        if (faults.beforeClip) faults.beforeClip();
        auto st = place(newMidi, midiPath);
        const bool clipDone = isInPlace(st);
        if (clipDone && faults.between) faults.between();
        if (clipDone) st = place(newWav, wavPath);
        if (isInPlace(st)) {
            clear();
            return files;
        }
        if (clipDone && !fs::remove(midiPath, ec) && ec) return refuse("; the new " + files.midi + " could not be removed");
        if (st.error().code != "io.exists") return refuse("");
        clear();
        return taken(clipDone ? wavPath : midiPath);
    }
    const auto there = faults.midiLook ? fs::file_type::none : fs::symlink_status(midiPath, ec).type();
    if (there == fs::file_type::none || there == fs::file_type::unknown) return refuse("");  // it can't be seen: not the same as "none there"
    const bool hadMidi = there != fs::file_type::not_found;
    if (hadMidi) {  // on the disk before NAME.mid changes: after a power cut this may be the only copy of the earlier clip
        const auto bytes = platform::readLimited(midiPath, std::size_t{1} << 30);
        if (!bytes.ok()) return refuse("");
        oldMidi = freeName(midiPath, ".old-part");
        if (!isInPlace(midi::writeFileAtomic(pathToUtf8(oldMidi), std::vector<std::uint8_t>(bytes.value().begin(), bytes.value().end())))) {
            fs::remove(oldMidi, ec);
            return refuse("");
        }
    }
    if (faults.beforeClip) faults.beforeClip();
    if (!isInPlace(platform::replaceFile(newMidi, midiPath))) {
        if (hadMidi) fs::remove(oldMidi, ec);
        return refuse("");
    }
    if (faults.between) faults.between();
    platform::SaveOptions second;
    if (faults.wavReplace) second.failAt = platform::SaveStep::Replace;
    if (!isInPlace(platform::replaceFile(newWav, wavPath, second))) {  // NAME.wav is still the earlier one: put NAME.mid back too
        if (!hadMidi) {
            fs::remove(midiPath, ec);
            return refuse(fs::exists(midiPath, ec) ? "; the new " + files.midi + " could not be removed" : "");
        }
        platform::SaveOptions back;
        if (faults.midiPutBack) back.failAt = platform::SaveStep::Replace;
        if (!isInPlace(platform::replaceFile(oldMidi, midiPath, back)))
            return refuse("; " + files.midi + " is the new clip and the earlier one is kept as " + pathToUtf8(oldMidi));
        return refuse("");
    }
    if (hadMidi) fs::remove(oldMidi, ec);  // both new files are in place
    return files;
}

}  // namespace mg::exporter
