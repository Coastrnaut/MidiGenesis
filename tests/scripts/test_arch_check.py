"""MG-143: the architecture checker rejects forbidden include and link edges (written before the checker)."""
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TOOL = ROOT / "scripts" / "arch_check.py"

BASE_CMAKE = {
    "src/CMakeLists.txt": "add_library(mg_core STATIC ${SOURCES})\ntarget_link_libraries(midigenesis PRIVATE mg_core)\n",
    "src/qt/CMakeLists.txt": "target_link_libraries(mg_qtsupport PUBLIC mg_core Qt6::Core Qt6::Network)\n",
    "src/gui/CMakeLists.txt": "target_link_libraries(mg_gui PUBLIC mg_qtsupport Qt6::Widgets Qt6::Gui)\ntarget_link_libraries(midigenesis_studio PRIVATE mg_gui)\n",
}


class ArchCheckTest(unittest.TestCase):
    def setUp(self):
        self.root = Path(tempfile.mkdtemp(prefix="mg_arch_"))
        (self.root / "docs" / "architecture").mkdir(parents=True)
        shutil.copy(ROOT / "docs" / "architecture" / "dependency-rules.json", self.root / "docs" / "architecture")
        shutil.copytree(ROOT / "docs" / "architecture" / "adr", self.root / "docs" / "architecture" / "adr")
        for rel, text in BASE_CMAKE.items():
            self.write(rel, text)
        self.write("src/core/ok.cpp", '#include <vector>\n#include "midigenesis/core/score.h"\n')
        self.write("src/qt/ok.cpp", "#include <QString>\n#include <QNetworkAccessManager>\n")

    def tearDown(self):
        shutil.rmtree(self.root, ignore_errors=True)

    def write(self, rel, text):
        p = self.root / rel
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_text(text, encoding="utf-8")

    def check(self):
        return subprocess.run([sys.executable, "-I", str(TOOL), "--root", str(self.root)], capture_output=True, text=True)

    def assertViolation(self, *needles):
        r = self.check()
        self.assertEqual(r.returncode, 1, r.stdout + r.stderr)
        for n in needles:
            self.assertIn(n, r.stdout)

    def test_clean_tree_passes(self):
        r = self.check()
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)
        self.assertIn("architecture clean", r.stdout)

    def test_core_includes_qt(self):
        self.write("src/core/x.cpp", "#include <QString>\n")
        self.assertViolation("src/core/x.cpp", "QString")

    def test_core_includes_network(self):
        self.write("src/generators/y.cpp", "#include <winsock2.h>\n")
        self.assertViolation("src/generators/y.cpp", "winsock2.h")

    def test_core_includes_service_header(self):
        self.write("src/mgl/z.cpp", '#include "midigenesis/qt/llm.h"\n')
        self.assertViolation("src/mgl/z.cpp", "midigenesis/qt/llm.h")

    def test_cli_links_qt(self):
        self.write("src/CMakeLists.txt", "target_link_libraries(midigenesis PRIVATE mg_core Qt6::Core)\n")
        self.assertViolation("midigenesis", "Qt6::Core")

    def test_core_links_qt(self):
        self.write("src/CMakeLists.txt", "target_link_libraries(mg_core PUBLIC Qt6::Gui)\ntarget_link_libraries(midigenesis PRIVATE mg_core)\n")
        self.assertViolation("mg_core", "Qt6::Gui")

    def test_toolservice_links_gui(self):
        self.write("src/mcp/CMakeLists.txt", "target_link_libraries(midigenesis_mcp PRIVATE mg_core mg_gui)\n")
        self.assertViolation("midigenesis_mcp", "mg_gui")

    def test_cli_links_gui_transitively(self):
        self.write("src/CMakeLists.txt", "target_link_libraries(\n    midigenesis\n    PRIVATE mg_gui)\n")
        self.assertViolation("midigenesis", "mg_gui")

    def test_service_includes_studio_header(self):
        self.write("src/qt/bad.cpp", '#include "../gui/mainwindow.h"\n#include "midigenesis/gui/panels.h"\n')
        self.assertViolation("src/qt/bad.cpp", "midigenesis/gui/panels.h")

    def test_commented_include_ignored(self):
        self.write("src/core/c.cpp", '// #include <QString>\n/* #include <winsock2.h> */\nconst char* s = "#include <QWidget>";\n')
        r = self.check()
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)

    # MG-482: provider adapters are constructed only by the factory; network objects only in the guarded transport.
    def test_adapter_declaration_outside_factory(self):
        self.write("src/gui/x.cpp", "void f(){ qt::ClaudeMessagesProvider claude(cfg); }\n")
        self.assertViolation("provider-adapter-factory-only", "src/gui/x.cpp:1")

    def test_adapter_temporary_outside_factory(self):
        self.write("src/qt/y.cpp", "bool b = OpenAiCompatibleProvider(c).capabilities().requiresConsent;\n")
        self.assertViolation("provider-adapter-factory-only", "src/qt/y.cpp:1")

    def test_adapter_new_and_make_shared(self):
        self.write("src/gui/z.cpp", "auto* p = new mg::qt::OpenAiCompatibleProvider(cfg);\n"
                   "auto s = std::make_shared<qt::ClaudeMessagesProvider>(cfg);\n"
                   "auto u = std::make_unique< OpenAiCompatibleProvider >(cfg);\n")
        r = self.check()
        self.assertEqual(r.returncode, 1, r.stdout)
        for line in (1, 2, 3):
            self.assertIn(f"src/gui/z.cpp:{line}", r.stdout)

    def test_adapter_in_dev_tool(self):
        self.write("tests/tools/tool_lib.cpp", "mg::qt::OpenAiCompatibleProvider http{llmCfg};\n")
        self.assertViolation("provider-adapter-factory-only", "tests/tools/tool_lib.cpp:1")

    def test_adapter_allowed_in_factory_and_comments(self):
        self.write("src/qt/provider_factory.cpp", "auto p = std::make_unique<ClaudeMessagesProvider>(cfg);\n")
        self.write("src/gui/doc.cpp", "// ClaudeMessagesProvider claude(cfg);\nconst char* s = \"new OpenAiCompatibleProvider(c)\";\n"
                   "void g(qt::ClaudeMessagesProvider* p, const OpenAiCompatibleProvider& q);\n")
        r = self.check()
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)

    def test_network_object_outside_transport(self):
        self.write("src/gui/net.cpp", "#include <QNetworkAccessManager>\nvoid h(){ QNetworkAccessManager nam; }\n")
        self.assertViolation("network-objects-transport-only", "src/gui/net.cpp:2")

    def test_network_object_type_checks_are_not_constructions(self):
        # Asserting that no network object exists (e.g. a UX inventory tool) names the type without creating one.
        self.write("tests/tools/scan.cpp", "bool none = w.findChildren<QNetworkAccessManager*>().isEmpty();\n"
                   "void k(QNetworkReply* reply, const QNetworkRequest& rq);\n")
        r = self.check()
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)

    def test_network_object_new_and_temporary(self):
        self.write("src/gui/net2.cpp", "auto* m = new QNetworkAccessManager(this);\nauto r = QNetworkRequest(QUrl(u));\n")
        r = self.check()
        self.assertEqual(r.returncode, 1, r.stdout)
        self.assertIn("src/gui/net2.cpp:1", r.stdout)
        self.assertIn("src/gui/net2.cpp:2", r.stdout)

    def test_network_object_allowed_in_transport(self):
        self.write("src/qt/llm.cpp", "void t(){ QNetworkAccessManager nam; QNetworkRequest rq; }\n")
        r = self.check()
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)

    # MG-486: consent grants are written only where the user answered the consent prompt (never on resume/by agents).
    def test_consent_grant_outside_user_sites(self):
        self.write("src/orchestration/resume.cpp", "void r(Store& s){ s.grant(req, ConsentScope::Session); }\n")
        self.write("src/qt/auto.cpp", "void a(Store* s){ s->grant(req, ConsentScope::Persistent); }\n")
        r = self.check()
        self.assertEqual(r.returncode, 1, r.stdout)
        self.assertIn("consent-grant-user-sites-only", r.stdout)
        self.assertIn("src/orchestration/resume.cpp:1", r.stdout)
        self.assertIn("src/qt/auto.cpp:1", r.stdout)

    def test_consent_grant_allowed_at_prompt_sites(self):
        self.write("src/gui/consentdialog.cpp", "void g(Store& s){ s.grant(req, scope); }\n")
        self.write("src/gui/mainwindow.cpp", "void g(){ consent_->grant(request, scope); }\n")
        self.write("src/gui/x.cpp", "// store.grant(r, s) only in comments\nbool granted = true;\n")
        r = self.check()
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)

    def test_construct_rule_must_be_listed_in_adr(self):
        adr = self.root / "docs" / "architecture" / "adr" / "0007-unified-provider-factory.md"
        adr.write_text(adr.read_text(encoding="utf-8").replace("- network-objects-transport-only", ""), encoding="utf-8")
        self.assertViolation("ADR 0007-unified-provider-factory", "network-objects-transport-only")

    def test_adr_must_be_accepted(self):
        adr = next((self.root / "docs" / "architecture" / "adr").glob("0001-*.md"))
        adr.write_text(adr.read_text(encoding="utf-8").replace("Accepted", "Proposed"), encoding="utf-8")
        self.assertViolation("ADR", "0001")

    def test_rule_must_cite_existing_adr(self):
        p = self.root / "docs" / "architecture" / "dependency-rules.json"
        p.write_text(p.read_text(encoding="utf-8").replace("0005-mcp-tool-service-process", "9999-missing"), encoding="utf-8")
        self.assertViolation("9999-missing")

    # MG-336: Round 3 workspace boundaries (ADR 0008).
    def test_workspace_core_includes_qt(self):
        self.write("src/workspace/w.cpp", "#include <QString>\n")
        self.assertViolation("core-no-qt", "src/workspace/w.cpp")

    def test_pianoroll_and_timeline_are_core(self):
        self.write("src/pianoroll/p.cpp", "#include <QPainter>\n")
        self.write("src/timeline/t.cpp", '#include "midigenesis/gui/panels.h"\n')
        r = self.check()
        self.assertEqual(r.returncode, 1, r.stdout)
        self.assertIn("src/pianoroll/p.cpp", r.stdout)
        self.assertIn("src/timeline/t.cpp", r.stdout)

    def test_shell_is_core(self):
        self.write("src/shell/s.cpp", "#include <QWidget>\n")
        self.assertViolation("core-no-qt", "src/shell/s.cpp")

    def test_studio_cli_links_storage_transitively(self):
        self.write("src/CMakeLists.txt", BASE_CMAKE["src/CMakeLists.txt"]
                   + "target_link_libraries(mg_studio_cli PUBLIC mg_core mg_mcp mg_ws_cli)\n"
                   + "target_link_libraries(mg_ws_cli PUBLIC mg_core mg_workspace_qt)\n"
                   + "target_link_libraries(midigenesis_studio_core PRIVATE mg_studio_cli mg_core)\n")
        r = self.check()
        self.assertEqual(r.returncode, 1, r.stdout)
        self.assertIn("studio-cli-links-core-mcp-only target:mg_studio_cli mg_ws_cli", r.stdout)
        self.assertIn("studio-cli-links-core-mcp-only target:midigenesis_studio_core mg_workspace_qt", r.stdout)

    def test_studio_cli_core_and_mcp_links_pass(self):
        self.write("src/CMakeLists.txt", BASE_CMAKE["src/CMakeLists.txt"]
                   + "target_link_libraries(mg_studio_cli PUBLIC mg_core mg_mcp)\n"
                   + "target_link_libraries(midigenesis_studio_core PRIVATE mg_studio_cli mg_core)\n")
        r = self.check()
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)

    def test_visualhost_links_studio(self):
        self.write("src/visualhost/CMakeLists.txt", "target_link_libraries(midigenesis_visualhost PRIVATE mg_qtsupport Qt6::Gui mg_gui)\n")
        self.assertViolation("visualhost-links-no-studio", "mg_gui")

    def test_visualhost_service_and_gui_links_pass(self):
        self.write("src/visualhost/CMakeLists.txt", "target_link_libraries(midigenesis_visualhost PRIVATE mg_qtsupport Qt6::Gui)\n")
        self.write("src/visualhost/main.cpp", '#include <QGuiApplication>\n#include "midigenesis/qt/projectm_library.h"\n')
        r = self.check()
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)

    def test_visualhost_includes_widgets(self):
        self.write("src/visualhost/main.cpp", "#include <QWidget>\n")
        self.assertViolation("visualhost-no-studio", "src/visualhost/main.cpp")

    def test_storage_includes_widgets(self):
        self.write("src/workspace_qt/s.cpp", "#include <QWidget>\n")
        self.assertViolation("storage-no-gui-network", "src/workspace_qt/s.cpp")

    def test_storage_includes_network(self):
        self.write("src/workspace_qt/n.cpp", "#include <QNetworkAccessManager>\n")
        self.assertViolation("storage-no-gui-network", "QNetworkAccessManager")

    def test_storage_links_network(self):
        self.write("src/workspace_qt/CMakeLists.txt", "target_link_libraries(mg_workspace_qt PUBLIC mg_core Qt6::Core Qt6::Sql Qt6::Network)\n")
        self.assertViolation("storage-links-core-sql-only", "Qt6::Network")

    def test_wscli_includes_provider_header(self):
        self.write("src/cli_ws/c.cpp", '#include "midigenesis/qt/llm.h"\n')
        self.assertViolation("wscli-no-gui-network", "src/cli_ws/c.cpp")

    def test_wscli_links_gui_transitively(self):
        self.write("src/cli_ws/CMakeLists.txt", "target_link_libraries(mg_ws_cli PUBLIC mg_core mg_workspace_qt)\n"
                   "target_link_libraries(midigenesis_ws PRIVATE mg_ws_cli mg_qtsupport)\n")
        self.assertViolation("wscli-links-no-gui-network", "midigenesis_ws")

    def test_store_write_outside_service(self):
        self.write("src/gui/edit.cpp", "void f(StoreTransaction& tx){ tx.insertRevision(r); tx->setBranchHead(b, h); }\n")
        self.assertViolation("workspace-writes-service-only", "src/gui/edit.cpp:1")

    def test_store_write_allowed_in_service(self):
        self.write("src/workspace/service.cpp", "void f(StoreTransaction& tx){ tx.insertRevision(r); }\n")
        self.write("src/workspace_qt/sqlite_store.cpp", "Status T::insertRevision(const RevisionRecord& r) { return x; }\n")
        r = self.check()
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)

    def test_workspace_open_outside_hosts(self):
        self.write("src/gui/mainwindow.cpp", "auto s = ws::SqliteWorkspaceStore::open(path);\n")
        self.write("src/qt/lib.cpp", "auto o = mg::ws::openWorkspaceDirectory(dir, v);\n")
        r = self.check()
        self.assertEqual(r.returncode, 1, r.stdout)
        self.assertIn("workspace-open-hosts-only", r.stdout)
        self.assertIn("src/gui/mainwindow.cpp:1", r.stdout)
        self.assertIn("src/qt/lib.cpp:1", r.stdout)

    def test_workspace_open_allowed_hosts(self):
        self.write("src/gui/document.cpp", "auto o = ws::openWorkspaceDirectory(dir, v);\n")
        self.write("src/cli_ws/ws_cli.cpp", "auto s = SqliteWorkspaceStore::open(db, o);\nauto l = ProjectLock::tryAcquire(d, v);\n")
        r = self.check()
        self.assertEqual(r.returncode, 0, r.stdout + r.stderr)


if __name__ == "__main__":
    unittest.main()
