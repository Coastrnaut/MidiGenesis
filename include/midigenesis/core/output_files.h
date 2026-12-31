#pragma once
// MG-4754, MG-4755, MG-4759: the output files of one command. Compares their names with what the command reads, and
// writes several of them so that either all are new or all are as before. Pure C++20, no Qt.
#include <cstddef>
#include <functional>
#include <string>
#include <vector>

#include "midigenesis/core/paths.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/result.h"

namespace mg {

// A file as a message names it: "--out" / "song.mid", "the plan" / "song.mgl". Paths are UTF-8 as typed.
struct NamedFile {
    std::string what;
    std::string path;
    bool keepsBackup = false;  // an output that, when it exists, is first copied to "<path>.bak": that name counts too
};

// Empty when every output is a file of its own. Otherwise the reason to refuse, for the first output that is an input
// ("--out is the plan: song.mgl; nothing was written") or another output. One file under another spelling, a hard
// link or a symbolic link counts as the same (isSameFile). An empty path is skipped; the .bak that an output would leave is
// "the backup of --project". When the system cannot say whether two are one file, that is a reason too (MG-4870); only a
// test gives `ask`. Writes nothing.
std::string outputClash(const std::vector<NamedFile>& outputs, const std::vector<NamedFile>& inputs, FileIdentityQuestion ask = nullptr);

// MG-5327: why a command may not write MIDI to `out`, or empty when it may: the name ends in .mgproj, .mgl or .mgchart (in any
// case), or the file that is there now is a MidiGenesis project whatever its name (its first bytes say so; a damaged one counts), or
// the name leads to a file with such an ending: a link or a short Windows name. On Windows "song.mgl." and "song.mgl::$DATA" are song.mgl.
// "--out song.mgproj would be a MIDI file with the ending of a project (.mgproj); nothing was written. Choose a name that ends in
// .mid" and then `projectWay`, the command's own way to save a project ("; --project FILE.mgproj also saves a project"). Writes nothing.
std::string midiOverSong(const NamedFile& out, const std::string& projectWay = {});

// Empty when `output` is none of `others` (an empty name among them is skipped). `same` when it is one of them or has no name;
// when the system cannot say, a sentence that says so and what to do (MG-4870). Only a test gives `ask`.
std::string fileClash(const std::string& output, const std::vector<std::string>& others, const std::string& same, FileIdentityQuestion ask = nullptr);

// The sentence of a refused place in a folder: `inside` when `answer` is Yes, else that it cannot be told, and what to do.
std::string placeText(SameFile answer, const std::filesystem::path& target, const std::string& inside);

// True when `file` lies in `folder` or below it, by its own name or by the file that its links lead to. False when there is no
// such folder. True also when the system cannot say where the folder or the file is (MG-4870); only a test gives `ask`.
bool insideFolder(const std::string& file, const std::string& folder, FileIdentityQuestion ask = nullptr);

// Those of `paths` that exist, in the given order.
std::vector<std::string> existingFiles(const std::vector<std::string>& paths);

struct FileToWrite {
    std::string path;
    std::string bytes;
    bool keepBackup = false;  // an existing file is copied to "<path>.bak" as part of the set
};

// Test switch only (no product caller sets it): the step at which replacing `path` (or, with `puttingBack`, giving it its
// earlier content again) fails as if the system call had failed.
using ReplaceFault = std::function<platform::SaveStep(const std::string& path, bool puttingBack)>;

// Writes the files as one set. All are prepared in full beside their targets first, then the targets are replaced in the
// given order. When one fails, those already replaced get their earlier content back and new ones are removed.
// The message names the file that failed and ends with "; no file was changed", or, when putting back failed too, with
// "; new: ...; as before: ..." and where the earlier content of each new file is kept.
// Codes: gen.not_read_only, io.same_file (two of the files, a backup included, are one), io.open, io.write, io.backup,
// io.flush, io.rename; io.folder_flush: every file is in place, but the disk did not confirm it.
// filesInPlace(status) is true for success and for io.folder_flush: say then what was replaced, also before an error exit.
Status writeFilesTogether(const std::vector<FileToWrite>& files, const ReplaceFault& fault = {});
bool filesInPlace(const Status& st);

// The message of a failed writeFilesTogether for a person who gave the names: "no file was changed" is followed by them, and
// so is "all files are new", which io.folder_flush gets.
std::string withFileNames(const Error& error, const std::vector<FileToWrite>& files);

}  // namespace mg
