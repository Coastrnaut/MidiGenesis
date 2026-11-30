#pragma once
// MG-128 hybrid composition harness (test tooling, not product code). Runs fixed original briefs through the
// app's own provider stack against a LOCAL OpenAI-compatible server only (loopback, MG-178): model listing
// (GET /v1/models via the guarded transport), provider settings (MG-172/178), structured plan with bounded repair
// and offline fallback (MG-173), privacy filter and payload preview (MG-179); composes the accepted plan and the
// algorithmic baseline for the same brief and seed with the offline engine and compares metric conformance
// (MG-084 prompt adherence, MG-271 structure adherence and a few registry metrics). Reasoning text is never read
// (the adapter ignores reasoning_content); only token counts are recorded. No musical-quality claims.
#include <QJsonObject>
#include <QString>
#include <QStringList>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/ai/ai.h"
#include "midigenesis/core/result.h"

namespace mghybrid {

inline constexpr int kEvidenceFormatVersion = 1;

struct Brief {
    QString id;
    QString text;
    std::uint64_t seed = 0;
};
// The three fixed original briefs used for MG-128 evidence.
std::vector<Brief> fixedBriefs();

struct HybridConfig {
    QString endpoint = QStringLiteral("http://127.0.0.1:1234/v1");
    QString model;               // must be listed by the server as a chat model
    int maxOutputTokens = 4096;  // the structured plan path caps a request at 4096
    int timeoutSeconds = 900;    // MG-178 local override, at most 15 minutes
    int maxAttempts = 2;         // structured plan: 1 send + 1 repair turn
    QString revision;            // source revision recorded in the evidence
    std::vector<Brief> briefs = fixedBriefs();
};

// One provider send (one structured-plan attempt).
struct AttemptRecord {
    int index = 0;
    qint64 wallMs = 0;
    bool ok = false;
    QString responseModel;
    QString finishReason;        // raw finish_reason
    QString stopReason;          // normalised
    bool usageReported = false;
    qint64 promptTokens = 0, completionTokens = 0, reasoningTokens = 0;
    QString failure;             // describeFailure() when !ok
    QString contentSha256;       // SHA-256 of the answer content (message.content); the content itself is not stored
    qint64 contentBytes = 0;
    QString payloadSha256;       // SHA-256 of the MG-179 payload preview body (byte-identical to the transmitted body)
    qint64 payloadBytes = 0;
    int redactions = 0;
};

struct ArmResult {
    QString arm;                 // "llm" or "baseline"
    bool accepted = false;       // llm: the model's plan was accepted; baseline: always the offline planner
    QString planSource;          // plan provenance
    QString note;                // fallback report note
    QString planJson;            // canonical plan JSON (planToJson)
    QString planSha256;
    QString midiFile;            // file name inside the run directory
    QString midiSha256;
    qint64 midiBytes = 0;
    qint64 composeMs = 0;
    QString error;               // non-empty: composition failed
    // Conformance (metric facts only)
    double tempo = 0;
    QString key;
    QString meter;
    int bars = 0;
    double durationSeconds = 0;
    QString form;                // "label:type:bars,..."
    int tracks = 0;
    int notes = 0;
    std::map<QString, int> notesByRole;
    double promptAdherence = 0;
    bool promptHardViolations = false;
    QStringList promptItems;     // "constraint requested=.. actual=.. hard/soft ok/violated"
    double structureAdherence = 0;
    int structureHardViolations = 0;
    int structureSoftViolations = 0;
    std::map<QString, double> metrics;  // selected registry metrics (unknown ones omitted)
};

struct RunRecord {
    QString briefId;
    QString brief;
    std::uint64_t seed = 0;
    QString parsedConstraints;   // compilePrompt() summary
    qint64 requestWallMs = 0;    // whole structured plan request (all attempts)
    int attempts = 0;
    bool repairNeeded = false;
    QStringList attemptFailures; // one reason per rejected attempt
    QString outcome;             // accepted | fallback | cancelled
    QString fallbackReason;
    std::vector<AttemptRecord> sends;
    ArmResult llm;
    ArmResult baseline;
};

struct Evidence {
    int formatVersion = kEvidenceFormatVersion;
    QString timestampUtc;        // ISO-8601
    QString revision;
    QString endpoint;
    QString networkMode;
    bool requiresConsent = false;
    QString capabilities;
    QString model;               // exactly as listed
    bool modelListed = false;
    bool listingOk = false;
    QString listingFailure;
    qint64 listingMs = 0;
    QStringList listedModels;
    QStringList listedChatModels;
    int maxOutputTokens = 0;
    int timeoutMs = 0;
    double temperature = 0, topP = 0;
    int contextTokens = 0;
    QString status;              // completed | blocked
    QString blockedReason;
    std::vector<RunRecord> runs;
};

QJsonObject toJson(const Evidence& e);
mg::Result<Evidence> evidenceFromJson(const QJsonObject& o);  // strict enough for round trips; code hybrid.parse
QString summaryMarkdown(const Evidence& e);

// Creates <outRoot>/<compact UTC timestamp>/ and runs everything; MIDI and plan files go into that directory.
// Never contacts anything but a loopback endpoint: a non-loopback endpoint is refused before any request.
struct RunOutput {
    Evidence evidence;
    QString runDir;
};
mg::Result<RunOutput> runHybrid(const HybridConfig& cfg, const QString& outRoot);
// Writes evidence.json and summary.md into dir.
mg::Status writeEvidence(const Evidence& e, const QString& dir);

// Shared with the MG-181 provider smoke: composes a plan with the offline engine and measures conformance (MIDI and
// plan files go into runDir as <brief id>-<arm>.mid / -plan.json; an empty runDir writes nothing), the JSON form of
// an arm, and the compiled-constraint summary of a brief.
ArmResult composeArm(const QString& arm, const mg::ai::SongPlan& plan, const Brief& b, const QString& runDir);
QJsonObject armToJson(const ArmResult& a);
QString parsedConstraintsFor(const QString& brief);

}  // namespace mghybrid
