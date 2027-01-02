// MG-1387: see ab_loudness.h.
#include "midigenesis/export/ab_loudness.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <system_error>
#include <utility>
#include <vector>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/output_files.h"
#include "midigenesis/core/paths.h"
#include "midigenesis/export/loudness_bs1770.h"
#include "midigenesis/midi/smf.h"

namespace mg::exporter {

namespace {
namespace fs = std::filesystem;

constexpr std::size_t kWavHeaderBytes = 44;  // audio::encodeWav16
constexpr double kCloseEnoughLu = 0.05;
constexpr int kMaxGainSteps = 3;  // a gain moves quiet blocks over the standard's gates, so one step may miss a little

audio::Buffer turnedDown(const audio::Buffer& in, double gainDb) {
    audio::Buffer out = in;
    const double factor = std::pow(10.0, gainDb / 20.0);
    for (float& s : out.samples) s = static_cast<float>(double(s) * factor);
    return out;
}

constexpr const char* kFreshEnding = ".new-part";
constexpr const char* kPreviousEnding = ".old-part";

// The finished file waits beside its target; `previous` holds the file that was there before.
struct Staged {
    std::string name;  // the target as the caller wrote it
    fs::path target, fresh, previous;
    bool hadPrevious = false, placed = false;
};

Staged staged(const std::string& path) {
    Staged s;
    s.name = path;
    s.target = pathFromUtf8(path);
    s.fresh = pathFromUtf8(path + kFreshEnding);
    s.previous = pathFromUtf8(path + kPreviousEnding);
    return s;
}

// What lies at `p` itself; a link is not followed.
fs::file_type kindOf(const fs::path& p) {
    std::error_code ec;
    return fs::symlink_status(p, ec).type();
}
bool isFree(const fs::path& p) { return kindOf(p) == fs::file_type::not_found; }

// Windows drops dots and spaces at the end of a file name, so "a.wav.old-part." is the working file "a.wav.old-part".
bool hasWorkingEnding(std::string name) {
    while (!name.empty() && (name.back() == '.' || name.back() == ' ')) name.pop_back();
    for (char& c : name)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    return name.ends_with(kFreshEnding) || name.ends_with(kPreviousEnding);
}

Status checkTarget(const Staged& s) {
    if (hasWorkingEnding(s.name))
        return Status::fail("audio.ab_target", s.name + " ends like a working file of this command; choose another name");
    const auto kind = kindOf(s.target);
    if (kind != fs::file_type::not_found && kind != fs::file_type::regular)
        return Status::fail("audio.ab_target", s.name + " exists and is no ordinary file; choose another name");
    for (const char* ending : {kPreviousEnding, kFreshEnding})
        if (!isFree(pathFromUtf8(s.name + ending)))
            return Status::fail("audio.ab_leftover", s.name + ending + " exists already, perhaps from a run that was interrupted; it may be the "
                                                                      "only copy of an earlier file. Move or rename it first");
    return okStatus();
}

// Both targets are usable and are two files. Two new names can mean one file (letter case, a link in a folder name), so
// an empty working file is written for A and looked up under B's name; both are gone again before anything is rendered.
Status checkPair(const Staged& a, const Staged& b) {
    const auto oneFile = [&] { return Status::fail("audio.ab_same_file", a.name + " and " + b.name + " name the same file"); };
    if (const auto why = fileClash(pathToUtf8(b.target), {pathToUtf8(a.target)}, a.name + " and " + b.name + " name the same file"); !why.empty())
        return Status::fail("audio.ab_same_file", why);
    if (auto st = checkTarget(a); !st) return st;
    if (auto st = checkTarget(b); !st) return st;
    // Both names were free above, so whatever lies there now is this check's own file, also after a failed write (the
    // file can be in place while its folder could not be flushed).
    Status written = midi::writeFileAtomic(pathToUtf8(a.fresh), {});
    const bool same = written.ok() && isSameFile(a.fresh, b.fresh);
    if (written.ok() && !same) written = midi::writeFileAtomic(pathToUtf8(b.fresh), {});
    std::error_code ec;
    fs::remove(a.fresh, ec);
    fs::remove(b.fresh, ec);
    return same ? oneFile() : written;
}

// Puts the finished file in place. The target is looked at again: rendering takes time.
Status place(Staged& s) {
    std::error_code ec;
    const auto kind = kindOf(s.target);
    if (kind == fs::file_type::regular) {
        if (!isFree(s.previous)) return Status::fail("audio.ab_leftover", s.name + kPreviousEnding + " exists already");
        fs::rename(s.target, s.previous, ec);
        if (ec) return Status::fail("io.rename", "cannot replace " + s.name);
        s.hadPrevious = true;
    } else if (kind != fs::file_type::not_found) {
        return Status::fail("audio.ab_target", s.name + " exists and is no ordinary file");
    }
    fs::rename(s.fresh, s.target, ec);
    if (ec) return Status::fail("io.rename", "cannot write " + s.name);
    s.placed = true;
    return okStatus();
}

// Takes the new file away and puts the earlier one back. Returns a sentence for everything that could not be undone.
std::string undo(const Staged& s) {
    std::error_code ec;
    std::string left;
    if (s.hadPrevious) {
        fs::rename(s.previous, s.target, ec);  // replaces the new file
        if (ec) left += "; the earlier file of " + s.name + " could not be put back and is now " + s.name + kPreviousEnding;
    } else if (s.placed && kindOf(s.target) == fs::file_type::regular) {
        fs::remove(s.target, ec);
        if (!isFree(s.target)) left += "; the new file " + s.name + " could not be taken away";
    }
    fs::remove(s.fresh, ec);
    if (!isFree(s.fresh)) left += "; a working file is left at " + s.name + kFreshEnding;
    return left;
}
}  // namespace

std::optional<double> loudnessAsWritten(const audio::Buffer& buffer) {
    const std::vector<std::uint8_t> wav = audio::encodeWav16(buffer);
    std::vector<std::int16_t> pcm(buffer.samples.size());
    for (std::size_t i = 0; i < pcm.size(); ++i) {
        const std::size_t at = kWavHeaderBytes + 2 * i;
        pcm[i] = static_cast<std::int16_t>(static_cast<std::uint16_t>(wav[at] | (wav[at + 1] << 8)));
    }
    return audio::bs1770::integratedLoudnessPcm16(pcm.data(), buffer.frames(), buffer.channels, buffer.sampleRate).lufs;
}

Result<AbLoudness> matchAbLoudness(audio::Buffer& a, audio::Buffer& b, bool match) {
    using R = Result<AbLoudness>;
    AbLoudness out;
    out.a.lufsBefore = out.a.lufsAfter = loudnessAsWritten(a);
    out.b.lufsBefore = out.b.lufsAfter = loudnessAsWritten(b);
    const auto measureDifference = [&] {
        out.differenceLu.reset();
        if (out.a.lufsAfter && out.b.lufsAfter) out.differenceLu = std::abs(*out.a.lufsAfter - *out.b.lufsAfter);
    };
    measureDifference();
    if (!match) return out;
    if (!out.differenceLu)
        return R::fail("audio.ab_loudness_unmeasurable", std::string("side ") + (!out.a.lufsBefore ? "A" : "B") +
                                                             " has no measurable loudness (silent or shorter than 0.4 s); nothing to match");
    const bool aLouder = *out.a.lufsBefore > *out.b.lufsBefore;
    AbLoudnessSide& loud = aLouder ? out.a : out.b;
    const double target = aLouder ? *out.b.lufsBefore : *out.a.lufsBefore;
    const audio::Buffer& original = aLouder ? a : b;
    audio::Buffer adjusted = original;
    for (int step = 0; step < kMaxGainSteps && out.differenceLu && *out.differenceLu > kCloseEnoughLu; ++step) {
        loud.gainDb = std::min(0.0, loud.gainDb - (*loud.lufsAfter - target));
        adjusted = turnedDown(original, loud.gainDb);
        loud.lufsAfter = loudnessAsWritten(adjusted);
        measureDifference();
    }
    if (!out.differenceLu || *out.differenceLu > kAbLoudnessToleranceLu)
        return R::fail("audio.ab_loudness_not_reached", std::string("side ") + (aLouder ? "A" : "B") +
                                                            " could not be brought within 0.5 LU of the other side; nothing was changed");
    if (loud.gainDb < 0.0) (aLouder ? a : b) = std::move(adjusted);
    out.matched = true;
    return out;
}

Result<AbLoudness> renderAbPair(const Composition& a, const Composition& b, const std::string& pathA, const std::string& pathB, bool match,
                                const std::function<void()>& beforeSecond) {
    using R = Result<AbLoudness>;
    Staged first = staged(pathA), second = staged(pathB);
    if (auto st = checkPair(first, second); !st) return st.error();
    auto bufferA = audio::render(a);
    if (!bufferA) return bufferA.error();
    auto bufferB = audio::render(b);
    if (!bufferB) return bufferB.error();
    auto pair = matchAbLoudness(bufferA.value(), bufferB.value(), match);
    if (!pair) return pair.error();

    Status done = midi::writeFileAtomic(pathToUtf8(first.fresh), audio::encodeWav16(bufferA.value()));
    if (done) done = midi::writeFileAtomic(pathToUtf8(second.fresh), audio::encodeWav16(bufferB.value()));
    if (done) done = place(first);
    if (done && beforeSecond) beforeSecond();
    if (done)
        if (const auto why = fileClash(pathToUtf8(second.target), {pathToUtf8(first.target)}, pathA + " and " + pathB + " name the same file"); !why.empty())
            done = Status::fail("audio.ab_same_file", why);
    if (done) done = place(second);
    if (!done) {
        std::string left = undo(second);
        left += undo(first);
        return R::fail(done.error().code, done.error().message + (left.empty() ? "; nothing was changed" : left));
    }
    for (const Staged* s : {&first, &second}) {
        if (!s->hadPrevious) continue;
        std::error_code ec;
        fs::remove(s->previous, ec);
        if (!isFree(s->previous))
            pair.value().notes.push_back("the earlier file of " + s->name + " could not be deleted and is kept as " + s->name + kPreviousEnding);
    }
    return pair;
}

}  // namespace mg::exporter
