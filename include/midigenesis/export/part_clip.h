#pragma once
// MG-3482 (part 1 of 2): one part of one section as a named MIDI clip with an audition sound file. Contract:
// specs/3482-mg-3482-part-clip-and-bounce/contracts/part-clip.md. The clip holds the part's notes that start in the
// section, moved to start at tick 0, and is named "<song> - <part> - <section>". The audition is the original offline
// synthesizer (audio::render) playing that part alone at the song's own timing: lead-in silence, the section's length,
// then the tail. The song is only read. Part of mg_core: no Qt, no network, no audio device. MG-1040 section clips and
// MG-1427 loop auditions are unchanged.
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/export/audio.h"

namespace mg::exporter {

struct PartClipRequest {
    std::string part;              // track name, or its stable id written as a number
    std::string section;           // section label (the first in song order)
    std::optional<int> startBar;   // 1-based start bar of the section; when given, it picks the section instead of the label
    double leadInSeconds = 1.0;    // >= 0
    double tailSeconds = 1.0;      // >= 0
};

struct PartClip {
    std::string name;              // "<title or untitled> - <track name> - <section label>"
    Composition clip;              // one track; notes moved earlier by sectionStart
    Tick sectionStart = 0, sectionEnd = 0;
    double sectionSeconds = 0;     // song time from the section start to its end
    std::size_t leadInFrames = 0;
    audio::Buffer audio;           // leadIn + section + tail frames; the lead-in is all zero
};

// Errors (nothing made): export.part_clip.part (no part, or two parts with that name), export.part_clip.section,
// export.part_clip.bad_time (a negative or non-finite lead-in or tail), and the errors of audio::render.
Result<PartClip> makePartClip(const Composition& song, const PartClipRequest& request, const audio::RenderOptions& options = {});

struct PartClipFiles {
    std::string midi, wav;          // full paths
    std::vector<std::string> left;  // one sentence for each file that an export that was cut off left beside them
};
// Test switches only (no product caller): fail as if the disk had refused that step.
struct PartClipFaults {
    bool wavWrite = false;     // the sound file cannot be written
    bool wavReplace = false;   // the sound file cannot take its name after the clip took its own
    bool midiPutBack = false;  // ... and the earlier clip cannot be put back
    bool midiLook = false;     // it cannot be seen whether an earlier clip is there
    bool simpleDisk = false;   // the disk can't name a file in one step without the risk of replacing another one
    std::function<void()> beforeClip;  // called when both files are complete and before the clip takes its name
    std::function<void()> between;  // called after the clip took its name and before the sound file does; a throw is a program that ends there
};
// Writes "<safe name>.mid" (the clip, sequence name = clip name) and "<safe name>.wav" (16-bit PCM) into `folder`, which
// must exist. A file with one of the two names is replaced only with `overwrite`, the person's yes; without it each file takes a free name only, in one step. An earlier pair is replaced only when both new files are complete; on a failure it stays, byte for byte. When
// even putting the earlier clip back fails, the message names the file that holds it. A program that ends between the two names leaves a mixed
// pair and the earlier clip beside it (NAME.mid.old-part); the next export of this clip names it. Errors:
// export.part_clip.exists (without `overwrite`; nothing was changed), export.part_clip.write.
Result<PartClipFiles> writePartClip(const PartClip& clip, const std::string& folder, bool overwrite, const PartClipFaults& faults = {});
// The two paths that writePartClip writes, so that the caller can compare them with the files it reads.
PartClipFiles partClipFiles(const PartClip& clip, const std::string& folder);

}  // namespace mg::exporter
