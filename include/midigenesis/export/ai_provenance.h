// MG-1225: opt-in AI provenance mark for MIDI and MusicXML exports (owner decision PG-01: opt-in, off by default; a
// song with no model-written version is never marked). The mark holds only model labels, role names, the app version
// and the revision token: never prompts, transcripts, credentials, paths or person names. Qt-free.
#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/midi/smf.h"

namespace mg::exporter {

struct AiProvenanceMark {
    std::vector<std::string> models;  // model labels of the model-written versions ("unknown model" when none recorded)
    std::vector<std::string> roles;   // assistant roles of those versions (empty: only approvals carried a provider)
    std::string appVersion;           // MidiGenesis version
    std::string revisionToken;        // token of the exported version
    std::string licence;              // MG-2120: the person's licence text ("" = none); named at the end of the mark
    // "MidiGenesis AI provenance: AI-assisted; models=<a>,<b>; roles=<r>; app=MidiGenesis <v>; revision=<token>",
    // models and roles sorted and listed once, a comma inside a label written as a space. MG-2120: with a licence the text
    // ends in "; licence=<text>" (a ';' in the licence written as ',').
    std::string text() const;
};

// Adds the mark as one text meta event (type 0x01) at tick 0 on the first (conductor) track.
void addToSmf(const AiProvenanceMark& mark, midi::SmfFile& smf);

// MG-2120: the licence of an export, 1..kMaxLicenceBytes bytes of the person's text (never chosen by MidiGenesis).
inline constexpr std::size_t kMaxLicenceBytes = 256;
// Adds the licence as the copyright meta event (type 0x02) at tick 0 at the very front of the first (conductor) track, so
// it comes before the AI mark. An empty licence adds nothing.
void addLicenceToSmf(const std::string& licence, midi::SmfFile& smf);

// MG-2120: what a MIDI file cannot carry, shown by every MIDI export (never written into the music).
struct ExportNotice {
    std::string code;  // midi_no_timbre | polymeter
    std::string text;
};
const std::vector<ExportNotice>& exportNotices();

// MG-2723 (AC-2..AC-5): the AI provenance mark (MG-1225) and licence (MG-2120) of a written file, read back into fields so a
// program can tell AI involvement and licence without guessing. `marked` is false and involvement, models, roles, app and
// revision are empty when the file holds no mark; a licence without a mark is still given.
struct ReadProvenance {
    bool marked = false;
    std::string involvement;  // "AI-assisted"
    std::vector<std::string> models, roles;
    std::string app, revision, licence;
    // {"app","involvement","licence","marked","models","revision","roles"}
    Json toJson() const;
};
// MIDI: the first mark text event (0x01) of any track and the copyright event (0x02) at tick 0 of the first track (else the
// mark's "licence=" part).
ReadProvenance readAiProvenance(const midi::SmfFile& smf);
// MusicXML: the midigenesis-ai-provenance miscellaneous field and the first non-empty <rights>.
ReadProvenance readAiProvenanceXml(const std::string& musicXml);

}  // namespace mg::exporter
