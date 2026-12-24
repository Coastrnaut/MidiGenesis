// The command table of mg_evidence (cli.h builtinCommands). Order here does not matter: --help sorts by name.
#include "commands.h"
#include "history.h"

#include "entries/entry.h"
#include "journal.h"
#include "op.h"
#include "reproduce_label.h"
#include "run.h"
#include "sources.h"

namespace mgevidence {

Command cleanroomCommand();  // cleanroom.cpp (MG-953)
Command reproduceCommand();  // reproduce.cpp (MG-954)
Command releaseCommand();    // release.cpp (MG-955)
std::vector<Command> hashCommands();  // hash_commands.cpp (study400 sha256, lane-files)
std::vector<Command> briefCommands();  // brief_grammar.cpp (MG-1874)
std::vector<Command> jobTimingCommands();  // job_timing_commands.cpp (MG-1326)

std::vector<Command> builtinCommands() {
    std::vector<Command> all = {canonCommand()};
    for (auto& c : equivCommands()) all.push_back(std::move(c));
    for (auto& c : registryCommands()) all.push_back(std::move(c));
    for (auto& c : freezeCommands()) all.push_back(std::move(c));
    for (auto& c : runnerCommands()) all.push_back(std::move(c));
    for (auto& c : buildCommands()) all.push_back(std::move(c));
    for (auto& c : resultsCommands()) all.push_back(std::move(c));
    for (auto& c : bundleCommands()) all.push_back(std::move(c));
    for (auto& c : claimsCommands()) all.push_back(std::move(c));
    for (auto& c : entries::entryCommands()) all.push_back(std::move(c));  // MG-930..934 (entries/entry.h)
    for (auto& c : run::runCommands()) all.push_back(std::move(c));        // MG-951/952 (run.h)
    all.push_back(runall::runAllCommand());                                 // MG-950 (journal.h)
    all.push_back(cleanroomCommand());                                      // MG-953 (cleanroom.cpp)
    all.push_back(reproduceCommand());                                      // MG-954 (reproduce.cpp)
    all.push_back(reproduceLabelCommand());                                 // MG-1162 (reproduce_label.cpp)
    all.push_back(releaseCommand());                                        // MG-955 (release.cpp)
    all.push_back(op::opCommand());                                         // MG-956..959 (op.h)
    for (auto& c : op::opToolCommands()) all.push_back(std::move(c));      // MG-963 (op_tools.cpp)
    for (auto& c : hashCommands()) all.push_back(std::move(c));            // hash_commands.cpp
    for (auto& c : briefCommands()) all.push_back(std::move(c));           // MG-1874 (brief_grammar.cpp)
    for (auto& c : history::historyCommands()) all.push_back(std::move(c));  // MG-2082 (history.cpp)
    for (auto& c : gigaCommands()) all.push_back(std::move(c));            // MG-3709 (giga_commands.cpp)
    for (auto& c : lakhCommands()) all.push_back(std::move(c));            // MG-3704 (lakh_commands.cpp)
    all.push_back(lakhStatsCommand());                                      // MG-3705 (lakh_stats_commands.cpp)
    all.push_back(fixturesE32Command());                                    // chore C59 (fixtures_e32.cpp)
    for (auto& c : auditCommands()) all.push_back(std::move(c));           // MG-1110 (audit/audit_commands.cpp)
    for (auto& c : kitCommands()) all.push_back(std::move(c));             // MG-1042 (kit/kit_commands.cpp)
    for (auto& c : sourcesCommands()) all.push_back(std::move(c));         // MG-1017 (sources.h)
    all.push_back(listeningCheckCommand());                                 // MG-1140 (listening_check.cpp)
    all.push_back(ne6Command());                                            // MG-1150 (ne6/commands.cpp)
    all.push_back(ne6OperatorScanCommand());                                // MG-1151 (ne6_operator_scan.cpp)
    all.push_back(tokenBoundCommand());                                     // MG-1153 (token_bound.cpp)
    all.push_back(rolePassKCommand());                                      // MG-1274 (role_passk.cpp)
    all.push_back(harmoniseCompareCommand());                               // MG-1510 (harmonise.cpp)
    all.push_back(reviewServeCommand());                                    // MG-3618 (review_serve.cpp)
    for (auto& c : fidelityCommands()) all.push_back(std::move(c));        // MG-3713 (fidelity_commands.cpp)
    for (auto& c : contractOptionsCommands()) all.push_back(std::move(c)); // MG-3727 (contract_options_commands.cpp)
    for (auto& c : cliBackendCommands()) all.push_back(std::move(c));      // MG-1221 (cli_backend.cpp)
    for (auto& c : grooveReferenceCommands()) all.push_back(std::move(c)); // MG-3708 (groove_reference.cpp)
    all.push_back(libraryExportCommand());                                  // MG-1511 (musician/library_export.cpp)
    for (auto& c : issueReportCommands()) all.push_back(std::move(c));     // MG-1512 (musician/issue_report.cpp)
    all.push_back(songReportCommand());                                     // MG-1514 (musician/song_report.cpp)
    all.push_back(runReportCommand());                                      // MG-1515 (musician/run_report.cpp)
    for (auto& c : fragmentsCommands()) all.push_back(std::move(c));       // MG-1516 (musician/fragments.cpp)
    all.push_back(attemptLedgerAppendCommand());                            // MG-2092 (attempt_ledger.cpp)
    all.push_back(attemptLedgerListCommand());                              // MG-2092 (attempt_ledger.cpp)
    all.push_back(compositeRankCommand());                                  // MG-1900 (composite_rank.cpp)
    all.push_back(backupCommand());                                         // MG-1807 (backup.cpp)
    all.push_back(refusalClassesCommand());  // MG-1352 (refusal_classes.cpp)
    all.push_back(armRegistrationCommand());  // MG-1340 (arm_registration.cpp)
    all.push_back(recordScanCommand());       // MG-1324 (record_scan.cpp)
    all.push_back(benchPresentCommand());     // MG-1354 (bench_present.cpp)
    all.push_back(capPrefixCommand());       // MG-1350 (cap_prefix.cpp)
    all.push_back(provenanceCheckCommand());  // MG-1833 (provenance_check.cpp)
    all.push_back(spendStreamCommand());      // MG-1334 (spend_stream.cpp)
    all.push_back(spendReconcileCommand());   // MG-1336 (spend_reconcile.cpp)
    for (auto& c : jobTimingCommands()) all.push_back(std::move(c));  // MG-1326 (job_timing_commands.cpp)
    return all;
}

}  // namespace mgevidence
