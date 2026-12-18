#pragma once
// MG-3608: per-cell audibility proof for velocity widening (owner decisions 108 and 110). A cell is one exact sound to
// prove: a template (REAPER project sha256), a title mix, a lane (track), a trigger key, a velocity, the controller
// context (CC7, CC11 and bend at the attack, the CC11 curve inside the note) and the gate. The REAPER host script
// tools/daw/audibility_probe.lua renders each planned cell to a WAV and writes a raw measurement; this module measures
// the WAV (sample peak, EBU R128 momentary loudness, pre-roll floor) and gives one receipt per cell with a verdict
// pass | fail | unavailable. A candidate MIDI may lower a key's velocity below the parent's minimum only when every new
// low velocity has a passing receipt on the same template. Qt-free, network-free, deterministic.
// Contract: specs/3608-mg-3608-audibility-receipts/contracts/audibility.md.
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::analysis::audibility {

inline constexpr const char* kCellSchema = "mg.audibility.cell/1";
inline constexpr const char* kCellsSchema = "mg.audibility.cells/1";
inline constexpr const char* kSetupSchema = "mg.audibility.setup/1";
inline constexpr const char* kMeasurementSchema = "mg.audibility.measurement/1";
inline constexpr const char* kReceiptSchema = "mg.audibility.receipt/1";
inline constexpr const char* kRuleSchema = "mg.audibility.rule/2";

// The pass rule. Defaults are owner decision 110 (2026-12-16) with the window of owner decision 138 (option A,
// "Include the ringing tail"): rule version 2. Every value is recorded in each receipt and may be changed only by a
// rule file (--rule), never by code. Version 1 receipts (window min(gate, 3 s)) stay distinguishable by their rule schema.
struct Rule {
    double peakAboveDbfs = -60.0;        // pass needs sample peak over the window strictly above this
    double momentaryMaxMinLufs = -55.0;  // pass needs max momentary loudness >= this
    double frameAboveLufs = -60.0;       // a momentary frame counts when strictly above this
    int framesMin = 3;                   // pass needs at least this many counted frames
    double windowMinS = 0.4;             // window = attack .. attack + max(gate, min) (decision 138)
    double blockS = 0.4;                 // momentary block (EBU R128)
    double hopS = 0.1;                   // one momentary frame every hop, block ending inside the window
    double prerollMaxDbfs = -60.0;       // pre-roll (render start .. attack) peak must be at or below this
};
// The measurement window length after the attack for a note of gate `gateS` (decision 138: max(gate, windowMinS)).
inline double windowFor(double gateS, const Rule& r) { return gateS > r.windowMinS ? gateS : r.windowMinS; }
Json ruleJson(const Rule& r);
Result<Rule> ruleFromJson(const Json& j);

// A validated cell. `json` is the canonical cell object; `id` is sha256 of json.dump().
struct Cell {
    Json json;
    std::string id;
    std::string templateSha;
    std::string track;
    int key = 0;
    int trigger = 0;
    int velocity = 0;
    double gateS = 0;
    std::optional<double> plateauS;  // CC11 plateau time after the attack; nullopt = unknown
    std::optional<int> keyswitch;
};
// Checks the closed cell schema (see the contract) and computes the id.
Result<Cell> cellFromJson(const Json& j);
Result<std::vector<Cell>> cellsFromJson(const Json& list);  // {"schema": kCellsSchema, "cells": [...]}

// What the analysis needs from a rendered WAV.
struct Pcm {
    int sampleRate = 0;
    int channels = 0;
    int bits = 0;
    bool isFloat = false;
    std::vector<std::vector<double>> samples;  // [channel][frame], full scale = 1.0
};
Result<Pcm> readWav(const std::vector<std::uint8_t>& bytes);
// 16-bit, 24-bit or float WAV writer (tests and synthetic fixtures).
std::vector<std::uint8_t> writeWav(const Pcm& pcm);

// Levels measured over the window (or recorded ones from older evidence).
struct Levels {
    double peakDbfs = -180.0;               // -180 = digital silence (the floor)
    bool silent = true;
    std::optional<double> prerollPeakDbfs;  // nullopt when not measured
    std::vector<double> momentaryLufs;      // one per frame; -inf frames reported as null in JSON
    std::int64_t railSamples = 0;
    double renderedAfterAttackS = 0;        // how much audio exists after the attack
    bool loudnessKnown = true;              // false for recorded evidence without momentary frames
    std::optional<double> prerollS;         // measured audio before the attack (nullopt for recorded evidence)
};
// Measures `pcm` with the attack at `attackOffsetS` seconds into the file; the window is attack .. attack + windowS.
// Momentary frames: one 0.4 s block (blockS) ending at attack + k * hopS for k = 1 .. floor(windowS / hopS), so a 0.4 s
// window has 4 frames (block ends 0.1, 0.2, 0.3, 0.4 s after the attack). The first three blocks reach back before the
// attack; judge() therefore needs at least blockS - hopS of measured pre-roll at or below prerollMaxDbfs, so a frame can
// count only sound that starts at the attack (a neighbour's tail ringing into the window makes the pre-roll loud and the
// cell unavailable). The render holds the probed note alone (tools/daw/audibility_probe.lua), so nothing else can start
// inside the window.
Levels measure(const Pcm& pcm, double attackOffsetS, double windowS, const Rule& rule);

struct Verdict {
    std::string verdict;               // pass | fail | unavailable
    std::vector<std::string> reasons;  // why (empty only for pass)
    double windowS = 0;
    double maxMomentaryLufs = 0;       // -inf when none
    int framesAbove = 0;
};
// `problems`: readback or format problems found before measuring (each makes the cell unavailable).
Verdict judge(const Cell& cell, const Levels& levels, const Rule& rule, const std::vector<std::string>& problems);

// The receipt body (no timestamp) and its content address sha256(body.dump()).
struct Receipt {
    Json body;
    std::string contentSha;
};
// `binarySha`: sha256 of the measuring binary (the probe's analysis program); recorded in the receipt's pins with the rule
// version, kit (FX state) sha, project sha, REAPER version and mix sha. A receipt without a binary sha never proves a key.
Receipt makeReceipt(const Cell& cell, const Levels& levels, const Verdict& v, const Rule& rule, const Json& render,
                    const std::string& measuredFrom, const std::string& wavSha, const std::string& binarySha = "");

// Candidate check: every note whose velocity is below the parent's minimum on the same track and written key (or on a
// key the parent never plays) is a new low velocity and becomes a cell under `setup`.
struct NewLow {
    std::string track;
    std::int64_t tick = 0;
    int key = 0;
    int velocity = 0;
    std::optional<int> parentMin;  // nullopt: the parent never plays this key on this track
    Cell cell;
};
// setup: {"schema": kSetupSchema, "template": {"rpp_sha256", ...}, "title", "mix_sha256", "lanes": {track: {"shift",
// "keyswitches": [..]}}}. Errors: audibility.midi, audibility.setup, audibility.track.
Result<std::vector<NewLow>> newLows(const std::vector<std::uint8_t>& candidate, const std::vector<std::uint8_t>& parent,
                                    const Json& setup);

// Probe cells (any velocity 1..127) of one existing note, found by track name, written key and onset tick (and its
// length in ticks when given), keeping the note's gate and controller context. Errors: audibility.probe, .midi, .setup.
// tick nullopt (owner decision 140, key cells): the first note on that track and written key.
// gateTicks (owner decision 141): probe the note held for this many ticks instead of its own length (>= 1).
Result<std::vector<Cell>> probeCells(const std::vector<std::uint8_t>& midi, const Json& setup, const std::string& track, int key,
                                     std::optional<std::int64_t> tick, std::optional<std::int64_t> length, const std::vector<int>& velocities,
                                     std::optional<std::int64_t> gateTicks = std::nullopt);

// A receipt file as stored under receipts/<first 16 hex of the cell id>/<sha256>.json: the body (without created_utc)
// when the file name is the sha256 of that body, the schema is kReceiptSchema, the folder matches the cell id and the
// cell id is the sha256 of the cell; nullopt otherwise.
std::optional<Json> validReceipt(const std::vector<std::uint8_t>& bytes, const std::string& fileStem, const std::string& folderName);

// Owner decision 140: a note moved onto a key or range the kit may not sound needs a receipt. A key cell is (title,
// track, written key, velocity); any receipt for exactly that key cell counts, under the same pass rule as `check`:
// proven needs at least one passing receipt measured from a WAV and no other verdict for that key cell on the template.
// Scope (Codex review of MG-3608): a receipt proves only the context it was rendered in, so the asked-for key cell also
// states that context and proof() refuses on any difference: mix sha, trigger shift, CC7 and CC11 at the attack (null = no
// controller event before the attack), the keyswitch (articulation; null = none) and, when asked, the gate in ticks.
struct KeyCell {
    std::string title;
    std::string track;
    int key = 0;
    int velocity = 0;
    std::string mixSha;                     // required
    std::optional<int> shift;               // required
    // Owner decision 141: optional. Given, a receipt proves the cell only when measured at this gate within +-1 tick (a
    // note more than 1 tick shorter than its lane's shortest note needs a gate receipt; a longer gate never proves it).
    // Absent, the gate is not asked about.
    std::optional<std::int64_t> gateTicks;
    Json cc7, cc11, keyswitch;              // null or 0..127
};
struct KeyProof {
    std::string status;  // proven | refused
    std::string reason;  // empty when proven
    int receipts = 0;    // receipts of this key cell on the template
};
class KeyReceipts {
public:
    void add(const Json& receiptBody);
    // Refused unless: the cell states its whole context; a receipt of this key cell exists on the template, pins the
    // binary, rule version, kit, REAPER version and mix, and matches every context field; at least one such receipt passes
    // from a WAV; none of them has another verdict or repeat renders more than 1 dB apart.
    // templ: the setup's {"rpp_sha256", "fx_state_sha256", "reaper_version"}; null Json = any template.
    KeyProof proof(const KeyCell& cell, const Json& templ) const;
    std::size_t size() const { return count_; }
    // The probe Lua every counted receipt must pin (pins.probe_script_sha256): a receipt with no script hash or another
    // one never counts. Empty = only require that some script hash is pinned.
    void requireScript(std::string sha256) { script_ = std::move(sha256); }

private:
    std::map<std::string, std::vector<Json>> byKey_;
    std::size_t count_ = 0;
    std::string script_;
};
// Every valid receipt below `dirUtf8` (the receipt folder of `studio audibility receipt`); `invalid` counts the others.
KeyReceipts loadKeyReceipts(const std::string& dirUtf8, int* invalid, const std::string& requiredScriptSha = "");

// MG-3608 amendment 002 (T021, SC-005): the legacy adapter. Reads an mg.calibration-evidence events.tsv export (a header
// row naming at least title, track, written, trigger, velocity, controllers, peak_dbfs, gate_seconds, opening_swell, plateau
// and id) into one recorded measurement per row, which `studio audibility receipt --legacy` judges with the same rules as
// every other receipt. The export holds no template, kit or mix, so each cell names the export itself (sourceSha, the
// sha256 of its bytes) as template, kit and mix with reaper_version "legacy-calibration": such a receipt never proves a
// key on a real template. The export records no render length, so renderedAfterAttackS (how much the calibration rendered
// after each attack) comes from the caller, and it records no momentary loudness, so every legacy row is unavailable.
// The CC11 plateau is known (0 s) only for a row with no opening swell whose plateau was "within measured interval".
// Errors: audibility.legacy (a missing column, a malformed row or a row without a numeric peak).
struct LegacyRow {
    Json cell;         // an mg.audibility.cell/1 object
    Json measurement;  // an mg.audibility.measurement/1 object with "recorded" and "source"
};
Result<std::vector<LegacyRow>> legacyRows(const std::string& tsv, const std::string& sourceSha, double renderedAfterAttackS);

bool isSha256(const std::string& s);

}  // namespace mg::analysis::audibility
