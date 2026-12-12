// MG-1225: opt-in AI provenance mark for MIDI and MusicXML exports (owner decision PG-01: opt-in, off by default; a
// song with no model-written version is never marked). The mark holds only model labels, role names, the app version
// and the revision token: never prompts, transcripts, credentials, paths or person names. Qt-free.
#pragma once

#include <string>
#include <vector>

#include "midigenesis/midi/smf.h"

namespace mg::exporter {

struct AiProvenanceMark {
    std::vector<std::string> models;  // model labels of the model-written versions ("unknown model" when none recorded)
    std::vector<std::string> roles;   // assistant roles of those versions (empty: only approvals carried a provider)
    std::string appVersion;           // MidiGenesis version
    std::string revisionToken;        // token of the exported version
    // "MidiGenesis AI provenance: AI-assisted; models=<a>,<b>; roles=<r>; app=MidiGenesis <v>; revision=<token>",
    // models and roles sorted and listed once, a comma inside a label written as a space.
    std::string text() const;
};

// Adds the mark as one text meta event (type 0x01) at tick 0 on the first (conductor) track.
void addToSmf(const AiProvenanceMark& mark, midi::SmfFile& smf);

}  // namespace mg::exporter
