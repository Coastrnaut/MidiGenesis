#pragma once
// Canonical score: notes, controllers, tracks, sections, chords, motifs, composition (MG-012, MG-013).
#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/time.h"

namespace mg {

using StableId = std::uint64_t;

enum class Articulation : std::uint8_t { Normal, Staccato, Legato, Accent, Tenuto, Marcato };

struct Note {
    StableId id = 0;
    Tick start = 0;
    Tick duration = 0;
    int pitch = 60;     // 0..127
    int velocity = 90;  // 1..127
    Articulation articulation = Articulation::Normal;
    bool locked = false;
    std::string motifId;  // optional: which motif instance produced this note
    int releaseVelocity = 0;  // MG-3556: how fast the note ends, kept from an imported note-off; 0 = none (written as 64), else 1..127
    Tick end() const { return start + duration; }
    bool operator==(const Note&) const = default;
};

enum class ControlType : std::uint8_t { ProgramChange, ControlChange, PitchBend, ChannelPressure, PolyPressure };

struct ControlEvent {
    Tick tick = 0;
    ControlType type = ControlType::ControlChange;
    int a = 0;  // program / controller / poly key
    int b = 0;  // value (CC, pressure); pitch bend: -8192..8191
    bool operator==(const ControlEvent&) const = default;
};

enum class TrackRole : std::uint8_t {
    Drums, Bass, Piano, Lead, Pad, Strings, Arpeggio, Guitar, Winds, Brass, Chords, Percussion, Other
};
std::string roleName(TrackRole r);
Result<TrackRole> roleFromName(const std::string& s);
inline constexpr int kPercussionChannel = 9;  // GM channel 10, zero-indexed

enum class OverlapPolicy : std::uint8_t { Allow, TruncatePrevious, Reject };

struct Track {
    StableId id = 0;
    std::string name;
    TrackRole role = TrackRole::Other;
    int channel = 0;   // 0..15
    int program = 0;   // GM program 0..127
    std::string engine;  // generator/engine that produced this track
    bool locked = false;
    bool muted = false;
    bool solo = false;
    std::string group;  // MG-438 optional flat group label; serialized only when non-empty
    std::vector<Note> notes;
    std::vector<ControlEvent> controls;
    // MG-3582 optional source route (the port and channel the part came from, for exact replay); both set or both -1.
    // Serialized as "source" only when set, so songs without one keep their bytes. Port is 0-based, channel 0..15.
    int sourcePort = -1;
    int sourceChannel = -1;
    // MG-2177: 0-based SMF track index the part was imported from; -1 when not imported. Saved as "source_track" only
    // when set, so songs made otherwise keep their bytes. Plain data after import: edits keep it as is.
    int sourceTrack = -1;
    void sortEvents();
    bool operator==(const Track&) const = default;
};

struct Section {
    std::string label;   // e.g. "intro", "build", "theme"
    std::string type;    // intro/verse/chorus/bridge/build/breakdown/climax/outro/custom
    int startBar = 0;
    int bars = 0;
    double energy = 0.5;  // 0..1 target
    double tension = 0.5; // 0..1 target
    bool locked = false;
    bool operator==(const Section&) const = default;
};

struct ChordEvent {
    Tick start = 0;
    Tick duration = 0;
    std::string symbol;  // e.g. "Dm7"
    std::string roman;   // e.g. "i7"
    int root = 0;        // pitch class
    std::vector<int> pitchClasses;
    int bass = -1;       // pitch class of bass, -1 = root
    bool locked = false;
    bool estimated = false;  // MG-1602: guessed from the notes of an imported file; saved only when true
    bool operator==(const ChordEvent&) const = default;
};

struct MotifDef {
    std::string id;
    std::vector<int> degrees;   // scale-degree offsets
    std::vector<Tick> durations;
    std::string provenance;     // generator + seed
    bool operator==(const MotifDef&) const = default;
};

struct KeySignature {
    int tonic = 0;                // pitch class 0..11
    std::string scale = "major";  // scale name from theory library
    bool operator==(const KeySignature&) const = default;
};

struct KeyChange {
    int bar = 0;
    KeySignature key;
    bool operator==(const KeyChange&) const = default;
};

inline constexpr int kSchemaVersion = 1;
// MG-4303: the version of a stored song with private marks. In memory a song always has kSchemaVersion.
inline constexpr int kPrivateMarksSchemaVersion = 2;

struct Composition {
    int schemaVersion = kSchemaVersion;
    std::string title = "Untitled";
    TimeMap timeMap{480};
    KeySignature key;
    // Chore RP-178 OPP-14: whether the song itself declares its initial key (`key`) and its initial tempo (the tick-0
    // tempo of `timeMap`), or only carries the defaults (C major, 120 qpm). SMF import clears them when the file has
    // no key signature / tempo event at tick 0, and SMF export then writes no such event (readers apply the SMF
    // default). Serialized only when false, so every existing document and its hash stay unchanged.
    bool keyDeclared = true;
    bool tempoDeclared = true;
    std::vector<KeyChange> keyChanges;
    std::vector<Section> sections;
    std::vector<ChordEvent> chords;
    std::vector<MotifDef> motifs;
    std::vector<Track> tracks;
    std::uint64_t seed = 0;
    std::map<std::string, std::string> metadata;
    StableId nextId = 1;

    StableId allocateId() { return nextId++; }
    int totalBars() const;
    Tick endTick() const;  // max(note end, section end)
    Track* findTrack(StableId id);
    const Track* findTrackByRole(TrackRole r) const;
};

// Serialization (deterministic, versioned).
Json toJson(const Composition& c);
Result<Composition> compositionFromJson(const Json& j);
// Upgrades older documents to the current schema; refuses unknown/newer versions.
Result<Json> migrateCompositionJson(const Json& j);
// MG-829 (R6-253): gives every track whose id is 0 or repeats the id of an earlier track a fresh id, in stored order,
// after raising nextId above every id used by tracks and notes. Names, lock flags and everything else are unchanged.
// Returns the number of tracks given an id (0 = the song is unchanged). Used when a legacy file is imported.
std::size_t assignMissingTrackIds(Composition& c);

}  // namespace mg
