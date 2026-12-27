// The commands mg_evidence registers (MG-906 and later features). Each feature adds its factory here and one line in
// commands.cpp.
#pragma once

#include "cli.h"

#include <vector>

namespace mgevidence {

Command canonCommand();                // MG-906
std::vector<Command> equivCommands();  // MG-907 (equiv.h)
std::vector<Command> registryCommands();  // MG-908 (registry_commands.cpp)
std::vector<Command> freezeCommands();    // MG-914 (freeze_commands.cpp)
std::vector<Command> runnerCommands();    // MG-915 (runner_commands.cpp)
std::vector<Command> buildCommands();     // MG-916 (build_commands.cpp)
std::vector<Command> resultsCommands();   // MG-912 (results_commands.cpp: results, cards)
std::vector<Command> bundleCommands();    // MG-910 (bundle_commands.cpp: bundle, lineage)
std::vector<Command> claimsCommands();    // MG-911 (claims_commands.cpp: claims, tables)
Command fixturesE32Command();             // chore C59 (fixtures_e32.cpp: E32 album fixtures)
std::vector<Command> auditCommands();     // MG-1110 (audit/audit_commands.cpp: brief overlap audit)
std::vector<Command> kitCommands();       // MG-1042 (kit/kit_commands.cpp: kit definitions)
Command listeningCheckCommand();          // MG-1140 (listening_check.cpp)
Command ne6Command();                     // MG-1150 (ne6/commands.cpp: NE6' pair driver)
Command ne6OperatorScanCommand();         // MG-1151 (ne6_operator_scan.cpp)
Command tokenBoundCommand();              // MG-1153 (token_bound.cpp)
Command rolePassKCommand();               // MG-1274 (role_passk.cpp)
Command harmoniseCompareCommand();        // MG-1510 (harmonise.cpp)
Command reviewServeCommand();             // MG-3618 (review_serve.cpp: review package hashing and canonical JSON)
std::vector<Command> gigaCommands();         // MG-3709 (giga_commands.cpp: GigaMIDI known released songs, de-duplicated against Lakh)
std::vector<Command> lakhCommands();         // MG-3704 (lakh_commands.cpp: Lakh corpus selection, counts-only summary)
Command lakhStatsCommand();               // MG-3705 (lakh_stats_commands.cpp)
std::vector<Command> contractOptionsCommands();  // MG-3727 (contract_options_commands.cpp)
std::vector<Command> fidelityCommands();    // MG-3713 (fidelity_commands.cpp: translation fidelity set)
std::vector<Command> cliBackendCommands();  // MG-1221 (cli_backend.cpp: backend-fields)
std::vector<Command> grooveReferenceCommands();  // MG-3708 (groove_reference.cpp: groove-reference list|stats)
Command libraryExportCommand();           // MG-1511 (musician/library_export.cpp)
std::vector<Command> issueReportCommands();  // MG-1512 (musician/issue_report.cpp)
Command songReportCommand();              // MG-1514 (musician/song_report.cpp)
Command runReportCommand();               // MG-1515 (musician/run_report.cpp)
std::vector<Command> fragmentsCommands();  // MG-1516 (musician/fragments.cpp)
Command attemptLedgerAppendCommand();     // MG-2092 (attempt_ledger.cpp)
Command attemptLedgerListCommand();       // MG-2092 (attempt_ledger.cpp)
Command compositeRankCommand();           // MG-1900 (composite_rank.cpp)
Command backupCommand();  // backup.cpp (MG-1807)
Command refusalClassesCommand();  // MG-1352 (refusal_classes.cpp)
Command armRegistrationCommand();  // MG-1340 (arm_registration.cpp)
Command recordScanCommand();       // MG-1324 (record_scan.cpp)
Command benchPresentCommand();     // MG-1354 (bench_present.cpp)
Command capPrefixCommand();       // MG-1350 (cap_prefix.cpp)
Command provenanceCheckCommand();  // MG-1833 (provenance_check.cpp)
Command spendStreamCommand();      // MG-1334 (spend_stream.cpp: stream create|show|lock-check|hold)
Command spendReconcileCommand();   // MG-1336 (spend_reconcile.cpp)

}  // namespace mgevidence
