# MG-848 (R6-272) parity record

Old: the Python check (`python -I scripts/<file> --root DIR [args]`). New: `mg_repo_check <subcommand> --root DIR [args]`. Executable: `mg_repo_check.exe`. Defect lines (every output line except the pass/summary lines) are compared sorted, with planted roots scrubbed to `<root>`. Planted fixtures: `mg_repo_check <subcommand> --plant DIR` (the cases of the former Python harnesses and self-tests); each planted case runs on its own copy per side.

## architecture (replaces scripts/arch_check.py, tests/scripts/test_arch_check.py)

| Case | Old exit | New exit | Old defects | New defects | Equal |
|---|---|---|---|---|---|
| current-tree | 0 | 0 | 0 | 0 | yes |
| adapter_allowed_in_factory_and_comments | 0 | 0 | 0 | 0 | yes |
| adapter_declaration_outside_factory | 1 | 1 | 1 | 1 | yes |
| adapter_in_dev_tool | 1 | 1 | 1 | 1 | yes |
| adapter_new_and_make_shared | 1 | 1 | 3 | 3 | yes |
| adapter_temporary_outside_factory | 1 | 1 | 1 | 1 | yes |
| adr_must_be_accepted | 1 | 1 | 1 | 1 | yes |
| clean_tree_passes | 0 | 0 | 0 | 0 | yes |
| cli_links_gui_transitively | 1 | 1 | 6 | 6 | yes |
| cli_links_qt | 1 | 1 | 1 | 1 | yes |
| commented_include_ignored | 0 | 0 | 0 | 0 | yes |
| consent_grant_allowed_at_prompt_sites | 0 | 0 | 0 | 0 | yes |
| consent_grant_outside_user_sites | 1 | 1 | 2 | 2 | yes |
| construct_rule_must_be_listed_in_adr | 1 | 1 | 1 | 1 | yes |
| core_includes_network | 1 | 1 | 1 | 1 | yes |
| core_includes_qt | 1 | 1 | 1 | 1 | yes |
| core_includes_service_header | 1 | 1 | 2 | 2 | yes |
| core_links_qt | 1 | 1 | 2 | 2 | yes |
| network_object_allowed_in_transport | 0 | 0 | 0 | 0 | yes |
| network_object_new_and_temporary | 1 | 1 | 2 | 2 | yes |
| network_object_outside_transport | 1 | 1 | 1 | 1 | yes |
| network_object_type_checks_are_not_constructions | 0 | 0 | 0 | 0 | yes |
| pianoroll_and_timeline_are_core | 1 | 1 | 2 | 2 | yes |
| rule_must_cite_existing_adr | 1 | 1 | 2 | 2 | yes |
| service_includes_studio_header | 1 | 1 | 1 | 1 | yes |
| shell_is_core | 1 | 1 | 1 | 1 | yes |
| storage_includes_network | 1 | 1 | 1 | 1 | yes |
| storage_includes_widgets | 1 | 1 | 1 | 1 | yes |
| storage_links_network | 1 | 1 | 1 | 1 | yes |
| store_write_allowed_in_service | 0 | 0 | 0 | 0 | yes |
| store_write_outside_service | 1 | 1 | 1 | 1 | yes |
| studio_cli_core_and_mcp_links_pass | 0 | 0 | 0 | 0 | yes |
| studio_cli_links_storage_transitively | 1 | 1 | 4 | 4 | yes |
| toolservice_links_gui | 1 | 1 | 3 | 3 | yes |
| visualhost_includes_widgets | 1 | 1 | 1 | 1 | yes |
| visualhost_links_studio | 1 | 1 | 2 | 2 | yes |
| visualhost_service_and_gui_links_pass | 0 | 0 | 0 | 0 | yes |
| workspace_core_includes_qt | 1 | 1 | 1 | 1 | yes |
| workspace_open_allowed_hosts | 0 | 0 | 0 | 0 | yes |
| workspace_open_outside_hosts | 1 | 1 | 2 | 2 | yes |
| wscli_includes_provider_header | 1 | 1 | 1 | 1 | yes |
| wscli_links_gui_transitively | 1 | 1 | 2 | 2 | yes |

### architecture / adapter_declaration_outside_factory

```text
ARCH provider-adapter-factory-only src/gui/x.cpp:1 ClaudeMessagesProvider claude(
```

### architecture / adapter_in_dev_tool

```text
ARCH provider-adapter-factory-only tests/tools/tool_lib.cpp:1 OpenAiCompatibleProvider http{
```

### architecture / adapter_new_and_make_shared

```text
ARCH provider-adapter-factory-only src/gui/z.cpp:1 OpenAiCompatibleProvider(
ARCH provider-adapter-factory-only src/gui/z.cpp:2 make_shared<qt::ClaudeMessagesProvider
ARCH provider-adapter-factory-only src/gui/z.cpp:3 make_unique< OpenAiCompatibleProvider
```

### architecture / adapter_temporary_outside_factory

```text
ARCH provider-adapter-factory-only src/qt/y.cpp:1 OpenAiCompatibleProvider(
```

### architecture / adr_must_be_accepted

```text
ADR 0001-qt-free-network-free-core status is not Accepted
```

### architecture / cli_links_gui_transitively

```text
ARCH cli-links-core-only target:midigenesis Qt6::Core
ARCH cli-links-core-only target:midigenesis Qt6::Gui
ARCH cli-links-core-only target:midigenesis Qt6::Network
ARCH cli-links-core-only target:midigenesis Qt6::Widgets
ARCH cli-links-core-only target:midigenesis mg_gui
ARCH cli-links-core-only target:midigenesis mg_qtsupport
```

### architecture / cli_links_qt

```text
ARCH cli-links-core-only target:midigenesis Qt6::Core
```

### architecture / consent_grant_outside_user_sites

```text
ARCH consent-grant-user-sites-only src/orchestration/resume.cpp:1 .grant(
ARCH consent-grant-user-sites-only src/qt/auto.cpp:1 ->grant(
```

### architecture / construct_rule_must_be_listed_in_adr

```text
ADR 0007-unified-provider-factory does not list rule network-objects-transport-only
```

### architecture / core_includes_network

```text
ARCH core-no-network src/generators/y.cpp:1 winsock2.h
```

### architecture / core_includes_qt

```text
ARCH core-no-qt src/core/x.cpp:1 QString
```

### architecture / core_includes_service_header

```text
ARCH core-no-outer-layers src/mgl/z.cpp:1 midigenesis/qt/llm.h
ARCH orchestration-no-transport src/mgl/z.cpp:1 midigenesis/qt/llm.h
```

### architecture / core_links_qt

```text
ARCH cli-links-core-only target:midigenesis Qt6::Gui
ARCH core-links-no-qt target:mg_core Qt6::Gui
```

### architecture / network_object_new_and_temporary

```text
ARCH network-objects-transport-only src/gui/net2.cpp:1 QNetworkAccessManager(
ARCH network-objects-transport-only src/gui/net2.cpp:2 QNetworkRequest(
```

### architecture / network_object_outside_transport

```text
ARCH network-objects-transport-only src/gui/net.cpp:2 QNetworkAccessManager nam;
```

### architecture / pianoroll_and_timeline_are_core

```text
ARCH core-no-outer-layers src/timeline/t.cpp:1 midigenesis/gui/panels.h
ARCH core-no-qt src/pianoroll/p.cpp:1 QPainter
```

### architecture / rule_must_cite_existing_adr

```text
ARCH toolservice-links-no-studio rules-file cites missing ADR 9999-missing
ARCH toolservice-no-studio rules-file cites missing ADR 9999-missing
```

### architecture / service_includes_studio_header

```text
ARCH service-no-studio src/qt/bad.cpp:2 midigenesis/gui/panels.h
```

### architecture / shell_is_core

```text
ARCH core-no-qt src/shell/s.cpp:1 QWidget
```

### architecture / storage_includes_network

```text
ARCH storage-no-gui-network src/workspace_qt/n.cpp:1 QNetworkAccessManager
```

### architecture / storage_includes_widgets

```text
ARCH storage-no-gui-network src/workspace_qt/s.cpp:1 QWidget
```

### architecture / storage_links_network

```text
ARCH storage-links-core-sql-only target:mg_workspace_qt Qt6::Network
```

### architecture / store_write_outside_service

```text
ARCH workspace-writes-service-only src/gui/edit.cpp:1 .insertRevision(
```

### architecture / studio_cli_links_storage_transitively

```text
ARCH studio-cli-links-core-mcp-only target:mg_studio_cli mg_workspace_qt
ARCH studio-cli-links-core-mcp-only target:mg_studio_cli mg_ws_cli
ARCH studio-cli-links-core-mcp-only target:midigenesis_studio_core mg_workspace_qt
ARCH studio-cli-links-core-mcp-only target:midigenesis_studio_core mg_ws_cli
```

### architecture / toolservice_links_gui

```text
ARCH toolservice-links-no-studio target:midigenesis_mcp Qt6::Gui
ARCH toolservice-links-no-studio target:midigenesis_mcp Qt6::Widgets
ARCH toolservice-links-no-studio target:midigenesis_mcp mg_gui
```

### architecture / visualhost_includes_widgets

```text
ARCH visualhost-no-studio src/visualhost/main.cpp:1 QWidget
```

### architecture / visualhost_links_studio

```text
ARCH visualhost-links-no-studio target:midigenesis_visualhost Qt6::Widgets
ARCH visualhost-links-no-studio target:midigenesis_visualhost mg_gui
```

### architecture / workspace_core_includes_qt

```text
ARCH core-no-qt src/workspace/w.cpp:1 QString
```

### architecture / workspace_open_outside_hosts

```text
ARCH workspace-open-hosts-only src/gui/mainwindow.cpp:1 SqliteWorkspaceStore::open(
ARCH workspace-open-hosts-only src/qt/lib.cpp:1 openWorkspaceDirectory(
```

### architecture / wscli_includes_provider_header

```text
ARCH wscli-no-gui-network src/cli_ws/c.cpp:1 midigenesis/qt/llm.h
```

### architecture / wscli_links_gui_transitively

```text
ARCH wscli-links-no-gui-network target:midigenesis_ws Qt6::Network
ARCH wscli-links-no-gui-network target:midigenesis_ws mg_qtsupport
```

## qt-free-core (replaces scripts/qt_free_core_check.py)

| Case | Old exit | New exit | Old defects | New defects | Equal |
|---|---|---|---|---|---|
| current-tree | 0 | 0 | 0 | 0 | yes |
| 00_clean_copy | 0 | 0 | 0 | 0 | yes |
| 01_src_core__include__QString_ | 1 | 1 | 1 | 1 | yes |
| 02_src_midi__include__QtCore_QObject_ | 1 | 1 | 1 | 1 | yes |
| 03_src_theory____include__QtGui_QColor_ | 1 | 1 | 1 | 1 | yes |
| 04_src_generators__include__qglobal_h_ | 1 | 1 | 1 | 1 | yes |
| 05_src_analysis__include__qobject_ | 1 | 1 | 1 | 1 | yes |
| 06_src_evolution__include__QtNetwork_QTcpSocket_ | 1 | 1 | 1 | 1 | yes |
| 07_src_export__include__winsock2_h_ | 1 | 1 | 1 | 1 | yes |
| 08_src_export__include__curl_curl_h_ | 1 | 1 | 1 | 1 | yes |
| 09_src_core__include__sys_socket_h_ | 1 | 1 | 1 | 1 | yes |
| 10_src_midi__if___has_include__QObject__ | 1 | 1 | 1 | 1 | yes |
| 11_src_theory__include__ui_mainwindow_h_ | 1 | 1 | 1 | 1 | yes |
| 12_src_generators__include__winhttp_h______comment_after | 1 | 1 | 1 | 1 | yes |
| 13_src_ai__include__QCoreApplication_ | 1 | 1 | 1 | 1 | yes |
| 14_src_mgl__include__QCoreApplication_ | 1 | 1 | 1 | 1 | yes |
| 15_src_orchestration__include__QCoreApplication_ | 1 | 1 | 1 | 1 | yes |
| 16_src_workspace__include__QCoreApplication_ | 1 | 1 | 1 | 1 | yes |
| 17_src_pianoroll__include__QCoreApplication_ | 1 | 1 | 1 | 1 | yes |
| 18_src_timeline__include__QCoreApplication_ | 1 | 1 | 1 | 1 | yes |
| 19_src_arrange__include__QCoreApplication_ | 1 | 1 | 1 | 1 | yes |
| 20_src_shell__include__QCoreApplication_ | 1 | 1 | 1 | 1 | yes |
| 21_src_composer__include__QCoreApplication_ | 1 | 1 | 1 | 1 | yes |
| 22_include_midigenesis_core_header | 1 | 1 | 1 | 1 | yes |
| 23_comments__literals__repo_q_header__excluded_dirs | 0 | 0 | 0 | 0 | yes |
| 24_MG_CORE_MODULES_without_core | 2 | 2 | 0 | 0 | yes |
| 25_MG_CORE_MODULES_with_a_missing_directory | 2 | 2 | 0 | 0 | yes |
| 26_restored_copy | 0 | 0 | 0 | 0 | yes |

### qt-free-core / 01_src_core__include__QString_

```text
REFUSED src/core/build_provenance.cpp:81: includes <QString> (Qt header); mg_core must stay Qt- and network-free
```

### qt-free-core / 02_src_midi__include__QtCore_QObject_

```text
REFUSED src/midi/live.cpp:78: includes <QtCore/QObject> (Qt header); mg_core must stay Qt- and network-free
```

### qt-free-core / 03_src_theory____include__QtGui_QColor_

```text
REFUSED src/theory/harmony.cpp:453: includes <QtGui/QColor> (Qt header); mg_core must stay Qt- and network-free
```

### qt-free-core / 04_src_generators__include__qglobal_h_

```text
REFUSED src/generators/accompaniment_textures.cpp:252: includes <qglobal.h> (Qt header); mg_core must stay Qt- and network-free
```

### qt-free-core / 05_src_analysis__include__qobject_

```text
REFUSED src/analysis/analysis.cpp:756: includes <qobject> (Qt header); mg_core must stay Qt- and network-free
```

### qt-free-core / 06_src_evolution__include__QtNetwork_QTcpSocket_

```text
REFUSED src/evolution/campaign.cpp:441: includes <QtNetwork/QTcpSocket> (network header); mg_core must stay Qt- and network-free
```

### qt-free-core / 07_src_export__include__winsock2_h_

```text
REFUSED src/export/ab_audition.cpp:82: includes <winsock2.h> (network header); mg_core must stay Qt- and network-free
```

### qt-free-core / 08_src_export__include__curl_curl_h_

```text
REFUSED src/export/ab_audition.cpp:82: includes <curl/curl.h> (network header); mg_core must stay Qt- and network-free
```

### qt-free-core / 09_src_core__include__sys_socket_h_

```text
REFUSED src/core/build_provenance.cpp:81: includes <sys/socket.h> (network header); mg_core must stay Qt- and network-free
```

### qt-free-core / 10_src_midi__if___has_include__QObject__

```text
REFUSED src/midi/live.cpp:78: includes <QObject> (Qt header); mg_core must stay Qt- and network-free
```

### qt-free-core / 11_src_theory__include__ui_mainwindow_h_

```text
REFUSED src/theory/harmony.cpp:453: includes <ui_mainwindow.h> (Qt header); mg_core must stay Qt- and network-free
```

### qt-free-core / 12_src_generators__include__winhttp_h______comment_after

```text
REFUSED src/generators/accompaniment_textures.cpp:252: includes <winhttp.h> (network header); mg_core must stay Qt- and network-free
```

### qt-free-core / 13_src_ai__include__QCoreApplication_

```text
REFUSED src/ai/ai.cpp:864: includes <QCoreApplication> (Qt header); mg_core must stay Qt- and network-free
```

### qt-free-core / 14_src_mgl__include__QCoreApplication_

```text
REFUSED src/mgl/arrangement.cpp:354: includes <QCoreApplication> (Qt header); mg_core must stay Qt- and network-free
```

### qt-free-core / 15_src_orchestration__include__QCoreApplication_

```text
REFUSED src/orchestration/agent_filters.cpp:257: includes <QCoreApplication> (Qt header); mg_core must stay Qt- and network-free
```

### qt-free-core / 16_src_workspace__include__QCoreApplication_

```text
REFUSED src/workspace/album_store.cpp:299: includes <QCoreApplication> (Qt header); mg_core must stay Qt- and network-free
```

### qt-free-core / 17_src_pianoroll__include__QCoreApplication_

```text
REFUSED src/pianoroll/accessible_notes.cpp:176: includes <QCoreApplication> (Qt header); mg_core must stay Qt- and network-free
```

### qt-free-core / 18_src_timeline__include__QCoreApplication_

```text
REFUSED src/timeline/cues.cpp:146: includes <QCoreApplication> (Qt header); mg_core must stay Qt- and network-free
```

### qt-free-core / 19_src_arrange__include__QCoreApplication_

```text
REFUSED src/arrange/accessible_arrangement.cpp:136: includes <QCoreApplication> (Qt header); mg_core must stay Qt- and network-free
```

### qt-free-core / 20_src_shell__include__QCoreApplication_

```text
REFUSED src/shell/aux_windows.cpp:80: includes <QCoreApplication> (Qt header); mg_core must stay Qt- and network-free
```

### qt-free-core / 21_src_composer__include__QCoreApplication_

```text
REFUSED src/composer/ai_song_flow.cpp:139: includes <QCoreApplication> (Qt header); mg_core must stay Qt- and network-free
```

### qt-free-core / 22_include_midigenesis_core_header

```text
REFUSED include/midigenesis/core/build_provenance.h:33: includes <QVariant> (Qt header); mg_core must stay Qt- and network-free
```

## qt-forward-decl (replaces scripts/qt_forward_decl_check.py)

| Case | Old exit | New exit | Old defects | New defects | Equal |
|---|---|---|---|---|---|
| current-tree | 0 | 0 | 0 | 0 | yes |
| bad | 1 | 1 | 5 | 5 | yes |
| good | 0 | 0 | 0 | 0 | yes |

### qt-forward-decl / bad

```text
ERROR src/bad.h:11: elaborated 'class QLabel*' inside a namespace declares a namespace-local QLabel; forward-declare 'class QLabel;' at global scope and use 'QLabel*'
ERROR src/bad.h:12: elaborated 'class QPoint*' inside a namespace declares a namespace-local QPoint; forward-declare 'class QPoint;' at global scope and use 'QPoint*'
ERROR src/bad.h:14: elaborated 'class QTimer*' inside a namespace declares a namespace-local QTimer; forward-declare 'class QTimer;' at global scope and use 'QTimer*'
ERROR src/bad.h:21: elaborated 'class QAction*' inside a namespace declares a namespace-local QAction; forward-declare 'class QAction;' at global scope and use 'QAction*'
ERROR src/bad.h:35: elaborated 'class QTabWidget*' inside a namespace declares a namespace-local QTabWidget; forward-declare 'class QTabWidget;' at global scope and use 'QTabWidget*'
```

## workspace-access (replaces scripts/workspace_access_check.py)

| Case | Old exit | New exit | Old defects | New defects | Equal |
|---|---|---|---|---|---|
| current-tree | 0 | 0 | 0 | 0 | yes |
| arg_spliced_prepare | 1 | 1 | 2 | 2 | yes |
| clean | 0 | 0 | 0 | 0 | yes |
| core_sqlite_call | 1 | 1 | 1 | 1 | yes |
| database_file_name_in_mcp | 1 | 1 | 1 | 1 | yes |
| direct_db_fixture | 1 | 1 | 2 | 2 | yes |
| missing_command | 1 | 1 | 1 | 1 | yes |
| missing_commands_file | 1 | 1 | 1 | 1 | yes |
| spliced_sql_fixture | 1 | 1 | 3 | 3 | yes |

### workspace-access / arg_spliced_prepare

```text
ERROR SQL text built from values in src/workspace_qt/a.cpp:2 (bind values as parameters)
ERROR SQL text built from values in src/workspace_qt/a.cpp:3 (bind values as parameters)
```

### workspace-access / core_sqlite_call

```text
ERROR direct database access 'sqlite3_open' in src/core/x.h:1 (use the workspace service command contract)
```

### workspace-access / database_file_name_in_mcp

```text
ERROR direct database access 'workspace.sqlite' in src/mcp/m.cpp:1 (use the workspace service command contract)
```

### workspace-access / direct_db_fixture

```text
ERROR direct database access 'QSqlQuery' in src/gui/direct_db.cpp.txt:4 (use the workspace service command contract)
ERROR src/workspace/commands.cpp missing (shared command contract)
```

### workspace-access / missing_command

```text
ERROR command 'history.list' of the MG-322 contract is not implemented in src/workspace/commands.cpp
```

### workspace-access / missing_commands_file

```text
ERROR src/workspace/commands.cpp missing (shared command contract)
```

### workspace-access / spliced_sql_fixture

```text
ERROR SQL text built from values in src/workspace_qt/spliced.cpp:4 (bind values as parameters)
ERROR SQL text built from values in src/workspace_qt/spliced.cpp:6 (bind values as parameters)
ERROR src/workspace/commands.cpp missing (shared command contract)
```

## accessibility-claims (replaces scripts/accessibility_claims_check.py)

| Case | Old exit | New exit | Old defects | New defects | Equal |
|---|---|---|---|---|---|
| current-tree | 0 | 0 | 0 | 0 | yes |
| archive | 0 | 0 | 0 | 0 | yes |
| doc_compliance | 1 | 1 | 1 | 1 | yes |
| doc_conforms | 1 | 1 | 1 | 1 | yes |
| doc_full | 1 | 1 | 1 | 1 | yes |
| doc_narrator | 1 | 1 | 1 | 1 | yes |
| exempt | 0 | 0 | 0 | 0 | yes |
| high_contrast | 1 | 1 | 1 | 1 | yes |
| negated | 0 | 0 | 0 | 0 | yes |
| other_spec | 0 | 0 | 0 | 0 | yes |
| quoted_mention | 0 | 0 | 0 | 0 | yes |
| spec_claim | 1 | 1 | 1 | 1 | yes |
| ui_string | 1 | 1 | 1 | 1 | yes |

### accessibility-claims / doc_compliance

```text
ERROR docs/lab/engineering/rounds/round3/ux/x.md: unsupported accessibility claim: The studio is WCAG 2.2 compliant.
```

### accessibility-claims / doc_conforms

```text
ERROR README.md: unsupported accessibility claim: MidiGenesis conforms to WCAG.
```

### accessibility-claims / doc_full

```text
ERROR docs/guides/x.md: unsupported accessibility claim: The editor is fully accessible.
```

### accessibility-claims / doc_narrator

```text
ERROR docs/lab/engineering/rounds/round3/evaluation/x.md: unsupported accessibility claim: Narrator verified the whole journey.
```

### accessibility-claims / high_contrast

```text
ERROR docs/lab/engineering/rounds/round3/ux/y.md: unsupported accessibility claim: High contrast verified on all themes.
```

### accessibility-claims / spec_claim

```text
ERROR specs/541-mg-541-accessibility-gate/x.md: unsupported accessibility claim: The gate passes accessibility.
```

### accessibility-claims / ui_string

```text
ERROR src/gui/x.cpp: unsupported accessibility claim: This studio is accessible to everyone
```

## provider-privacy (replaces scripts/provider_privacy_check.py, tests/scripts/test_provider_privacy_check.py)

| Case | Old exit | New exit | Old defects | New defects | Equal |
|---|---|---|---|---|---|
| current-tree | 0 | 0 | 0 | 0 | yes |
| blanket_in_review_body | 1 | 1 | 1 | 1 | yes |
| claude_section_missing_S415 | 1 | 1 | 2 | 2 | yes |
| clean | 0 | 0 | 0 | 0 | yes |
| e-mail_in_notice | 1 | 1 | 1 | 1 | yes |
| follow-up_claims_code_change | 1 | 1 | 1 | 1 | yes |
| follow-up_without_owner | 1 | 1 | 1 | 1 | yes |
| key-shaped_text | 1 | 1 | 1 | 1 | yes |
| local_section_missing_S419 | 1 | 1 | 2 | 2 | yes |
| missing_check_date | 1 | 1 | 1 | 1 | yes |
| missing_labelled_line | 1 | 1 | 1 | 1 | yes |
| missing_notice_section | 1 | 1 | 1 | 1 | yes |
| missing_review_marker | 1 | 1 | 1 | 1 | yes |
| never_stored_without_source | 1 | 1 | 1 | 1 | yes |
| no_unknown_in_a_section | 1 | 1 | 1 | 1 | yes |
| offline_without_no_provider | 1 | 1 | 1 | 1 | yes |
| ok_attributed_provider_quote | 0 | 0 | 0 | 0 | yes |
| profile_path_in_notice | 1 | 1 | 1 | 1 | yes |
| source_id_but_no_attribution | 1 | 1 | 1 | 1 | yes |
| stays_on_this_computer_unattributed | 1 | 1 | 1 | 1 | yes |
| too_few_recipient_rows | 1 | 1 | 1 | 1 | yes |
| unattributed_fully_private | 1 | 1 | 1 | 1 | yes |
| unattributed_zero_retention | 1 | 1 | 1 | 1 | yes |
| unknown_source | 1 | 1 | 1 | 1 | yes |

### provider-privacy / blanket_in_review_body

```text
ERROR docs/lab/engineering/rounds/round3/research/provider-privacy-review.md: blanket claim 'completely private' without an attributed provider statement and source ID: MidiGenesis is completely private.
```

### provider-privacy / claude_section_missing_S415

```text
ERROR docs/guides/provider-privacy-notice.md: cited source S000 missing from docs/lab/engineering/research/register
ERROR docs/guides/provider-privacy-notice.md: section '## Claude (Anthropic API)' does not cite S415
```

### provider-privacy / e-mail_in_notice

```text
ERROR docs/guides/provider-privacy-notice.md: e-mail address in the document
```

### provider-privacy / follow-up_claims_code_change

```text
ERROR docs/lab/engineering/rounds/round3/research/provider-privacy-review.md: follow-up F1 must be marked 'not changed in MG-495' (no code change)
```

### provider-privacy / follow-up_without_owner

```text
ERROR docs/lab/engineering/rounds/round3/research/provider-privacy-review.md: follow-up F1 names no owning MG feature
```

### provider-privacy / key-shaped_text

```text
ERROR docs/guides/provider-privacy-notice.md: API key-shaped text in the document
```

### provider-privacy / local_section_missing_S419

```text
ERROR docs/guides/provider-privacy-notice.md: cited source S000 missing from docs/lab/engineering/research/register
ERROR docs/guides/provider-privacy-notice.md: section '## Local server on this computer (LM Studio and Qwen example)' does not cite S419
```

### provider-privacy / missing_check_date

```text
ERROR docs/guides/provider-privacy-notice.md: check date 2026-11-30 missing
```

### provider-privacy / missing_labelled_line

```text
ERROR docs/guides/provider-privacy-notice.md: section '## Claude (Anthropic API)' lacks 'What is never sent'
```

### provider-privacy / missing_notice_section

```text
ERROR docs/guides/provider-privacy-notice.md: missing section '## Offline native algorithms'
```

### provider-privacy / missing_review_marker

```text
ERROR docs/lab/engineering/rounds/round3/research/provider-privacy-review.md: Evidence status lacks the marker sentence 'No statement in this review is observed provider behaviour; all provider facts are the providers' own statements.'
```

### provider-privacy / never_stored_without_source

```text
ERROR docs/guides/provider-privacy-notice.md: blanket claim 'never stored' without an attributed provider statement and source ID: Anthropic states "prompts are never stored".
```

### provider-privacy / no_unknown_in_a_section

```text
ERROR docs/guides/provider-privacy-notice.md: section '## Claude (Anthropic API)' lacks 'What MidiGenesis does not know'
```

### provider-privacy / offline_without_no_provider

```text
ERROR docs/guides/provider-privacy-notice.md: offline section must say that no provider receives data ('no provider')
```

### provider-privacy / profile_path_in_notice

```text
ERROR docs/guides/provider-privacy-notice.md: user profile path in the document
```

### provider-privacy / source_id_but_no_attribution

```text
ERROR docs/guides/provider-privacy-notice.md: blanket claim 'never stored' without an attributed provider statement and source ID: Prompts are never stored (S414).
```

### provider-privacy / stays_on_this_computer_unattributed

```text
ERROR docs/guides/provider-privacy-notice.md: blanket claim 'stay on this computer' without an attributed provider statement and source ID: Your requests stay on this computer.
```

### provider-privacy / too_few_recipient_rows

```text
ERROR docs/lab/engineering/rounds/round3/research/provider-privacy-review.md: data recipients table needs 4 provider rows (has 3)
```

### provider-privacy / unattributed_fully_private

```text
ERROR docs/guides/provider-privacy-notice.md: blanket claim 'fully private' without an attributed provider statement and source ID: The local server is fully private.
```

### provider-privacy / unattributed_zero_retention

```text
ERROR docs/guides/provider-privacy-notice.md: blanket claim 'zero retention' without an attributed provider statement and source ID: Claude offers zero retention for MidiGenesis users.
```

### provider-privacy / unknown_source

```text
ERROR docs/lab/engineering/rounds/round3/research/provider-privacy-review.md: cited source S000 missing from docs/lab/engineering/research/register
```

## threat-model (replaces scripts/threat_check.py, tests/scripts/test_threat_check.py)

| Case | Old exit | New exit | Old defects | New defects | Equal |
|---|---|---|---|---|---|
| current-tree | 0 | 0 | 0 | 0 | yes |
| allowlist_needs_justification | 1 | 1 | 1 | 1 | yes |
| bad_category | 1 | 1 | 1 | 1 | yes |
| bad_scale | 1 | 1 | 1 | 1 | yes |
| clean_passes | 0 | 0 | 0 | 0 | yes |
| commented_and_string_ignored | 0 | 0 | 0 | 0 | yes |
| duplicate_id | 1 | 1 | 1 | 1 | yes |
| gui_not_scanned | 0 | 0 | 0 | 0 | yes |
| implemented_without_tests | 1 | 1 | 1 | 1 | yes |
| missing_area_coverage | 1 | 1 | 1 | 1 | yes |
| missing_category_coverage | 1 | 1 | 1 | 1 | yes |
| missing_field | 1 | 1 | 1 | 1 | yes |
| missing_test_function_named | 1 | 1 | 1 | 1 | yes |
| missing_test_named | 1 | 1 | 1 | 1 | yes |
| model_shows_weakest_status | 0 | 0 | 0 | 0 | yes |
| planned_feature_missing | 1 | 1 | 1 | 1 | yes |
| planned_needs_valid_feature | 1 | 1 | 1 | 1 | yes |
| seeded_raw_socket | 1 | 1 | 2 | 2 | yes |
| seeded_shell_call | 1 | 1 | 2 | 2 | yes |
| seeded_unallowlisted_process | 1 | 1 | 2 | 2 | yes |
| shell_program_string_in_allowlisted_file | 1 | 1 | 1 | 1 | yes |
| stale_model | 1 | 1 | 1 | 1 | yes |
| too_few_entries | 1 | 1 | 1 | 1 | yes |
| unused_allowlist_entry | 1 | 1 | 1 | 1 | yes |

### threat-model / allowlist_needs_justification

```text
ALLOWLIST src/qt/worker.cpp QProcess missing justification
```

### threat-model / bad_category

```text
THREAT T03 bad category 'X'
```

### threat-model / bad_scale

```text
THREAT T03 bad likelihood 'critical' (scale low/medium/high)
```

### threat-model / duplicate_id

```text
THREAT T01 duplicate id
```

### threat-model / implemented_without_tests

```text
THREAT T01 implemented mitigation cites no test
```

### threat-model / missing_area_coverage

```text
REGISTER no threat in area supply-chain
```

### threat-model / missing_category_coverage

```text
REGISTER no threat in category R
```

### threat-model / missing_field

```text
THREAT T03 missing field 'asset'
```

### threat-model / missing_test_function_named

```text
THREAT T01 test test_foo::gone is not a registered CTest
```

### threat-model / missing_test_named

```text
THREAT T01 test test_nothere is not a registered CTest
```

### threat-model / planned_feature_missing

```text
THREAT T02 planned mitigation needs feature MG-137..MG-301, got ''
```

### threat-model / planned_needs_valid_feature

```text
THREAT T02 planned mitigation needs feature MG-137..MG-301, got 'MG-136'
```

### threat-model / seeded_raw_socket

```text
SURFACE src/ai/net.cpp:1 network winsock2.h
SURFACE src/ai/net.cpp:2 network socket(
```

### threat-model / seeded_shell_call

```text
SURFACE src/orchestration/bad.cpp:1 shell cmd /c in string literal
SURFACE src/orchestration/bad.cpp:1 shell system(
```

### threat-model / seeded_unallowlisted_process

```text
SURFACE src/mcp/tool.cpp:1 process QProcess
SURFACE src/mcp/tool.cpp:2 process QProcess
```

### threat-model / shell_program_string_in_allowlisted_file

```text
SURFACE src/qt/worker.cpp:2 shell powershell.exe in string literal
```

### threat-model / stale_model

```text
STALE docs/lab/engineering/security/threat-model.md differs from the register; run with --write
```

### threat-model / too_few_entries

```text
REGISTER needs at least 20 threats, has 19
```

### threat-model / unused_allowlist_entry

```text
ALLOWLIST src/qt/gone.cpp QProcess unused (no matching call; remove it)
```

## Built-in self-tests

| Check | Old `--self-test` exit | New `--self-test` exit | Equal |
|---|---|---|---|
| qt-free-core | 0 | 0 | yes |
| qt-forward-decl | 0 | 0 | yes |
| accessibility-claims | 0 | 0 | yes |

Threat model rendering (SC-003): `mg_repo_check threat-model --root <copy> --write` on a copy of the committed register writes a threat-model.md byte-identical to the committed blob `git show HEAD:docs/lab/engineering/security/threat-model.md`, which the Python renderer wrote (both write LF, `newline="
"`; the CRLF of a Windows checkout is git's autocrlf).

Overall: every case agrees.
