// Reading MusicXML scores (MG-1603), checking their notation (MG-1529) and listing what a score lost of a song (MG-2117).
// Plain .musicxml / .xml files in UTF-8 whose parts hold the measures (score-partwise); .mxl archives are not read. The
// reader opens no other file: a document type with its own declarations and any entity beyond the five of XML are refused.
// Qt-free, no network.
#pragma once

#include <ostream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"

namespace mg::exporter {

// One thing found in a score. `part` counts from 1 (0: the whole score), `bar` from 1 (0: no bar).
struct ScoreFinding {
    std::string kind;
    int part = 0;
    std::string partName;
    int bar = 0;
    std::string detail;
    std::string text() const;  // 'bar 3, part 1 "Lead": <detail>'
    Json toJson() const;
};
Json scoreFindingsJson(const std::vector<ScoreFinding>& findings);

struct ScoreImport {
    Composition song;
    // What the reader did not take over: grace_note, microtone, repeat, unpitched, rounded, meter, key, chord_symbol, tempo,
    // pitch, length, and not_read for markings that a song does not hold (cue notes, lyrics, slurs, hairpins, ...), one entry
    // per part and marking. MG-4264: part_missing for a part that the part list names and the file has no music for (part 0, its
    // name or else its identifier in partName).
    std::vector<ScoreFinding> notRead;
    // Mistakes in the notation: spelling (a note of the key written on another note's line, such as F for E# in F# major),
    // overfull_bar (a voice holds more than the bar) and broken_tie (a tie that does not reach a note of the same pitch).
    std::vector<ScoreFinding> notation;
};
// Notes joined by ties become one note. Codes: musicxml.too_large, musicxml.syntax, musicxml.encoding, musicxml.doctype,
// musicxml.entity, musicxml.too_deep, musicxml.not_partwise, musicxml.no_notes, musicxml.divisions, musicxml.compressed.
Result<ScoreImport> readMusicXml(const std::string& xml);

// Whether a file's ending says that it is a score: .musicxml, .xml or .mxl in any letter case. A compressed score counts too,
// so that it is refused as one and not read as a MIDI file.
bool isScorePath(const std::string& path);
// The song of a score file. What was not taken over goes to `notes`, one line each starting with "score_not_read:", 20 at most.
Result<Composition> loadScoreFile(const std::string& path, std::ostream& notes);

// What `score` (the MusicXML of `song`) no longer says, found by reading it back. Kinds: note_missing, note_added,
// note_start, note_length, broken_tie, dynamics, tempo, articulation, controllers.
struct ScoreLossReport {
    int notes = 0;  // notes of the song
    int kept = 0;   // of these, read back with the same pitch, start and length
    int other = 0;  // notes of the score that are no such note
    std::vector<ScoreFinding> losses;
    double f1() const;  // 2 * kept / (notes of the song + notes of the score); 1 for a song without notes
    Json toJson() const;
};
Result<ScoreLossReport> musicXmlLosses(const Composition& song, const std::string& score);

}  // namespace mg::exporter
