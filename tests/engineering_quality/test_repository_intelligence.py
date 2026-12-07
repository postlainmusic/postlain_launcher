"""Offline behavior/negative tests for POSTLAIN repository governance."""
import json
import importlib.util
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SCRIPT = ROOT / 'tools' / 'automation' / 'repository_intelligence.py'
SPEC = importlib.util.spec_from_file_location('postlain_repository_facts', SCRIPT)
FACTS = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(FACTS)


class RepositoryIntelligenceTests(unittest.TestCase):
    def run_check(self, repo, *args):
        return subprocess.run([sys.executable, str(SCRIPT), '--repo', str(repo),
                               '--json', *args], capture_output=True, text=True)


    def fixture(self, base, files):
        if ('CMakeLists.txt' in files and
                'foundation/CMakeLists.txt' in files and
                'experience/CMakeLists.txt' in files):
            files = dict(files)
            files['CMakeLists.txt'] += 'add_subdirectory(framework)\n'
            files['framework/CMakeLists.txt'] = (
                'add_library(postlain_framework_application STATIC example.cpp)\n')
            for path, names in FACTS.PUBLIC_ABIS.items():
                files.setdefault(path, (
                    'enum { ' + names[0] + ' = 1, ' +
                    names[1] + ' = 0 };\n'))
        for name, contents in files.items():
            p = base / name
            p.parent.mkdir(parents=True, exist_ok=True)
            p.write_text(contents, encoding='utf-8')

    def test_context_minimal_selected_and_no_network(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            self.fixture(root, {
                'docs/CHATGPT_CONTEXT_INDEX.md': 'index',
                'docs/rules/AGENT_RULES.md': 'agent',
                'docs/rules/PROJECT_RULES.md': 'project',
                'foundation/PHD.md': 'map',
                'foundation/FOUNDATION_RULES.md': 'rules',
                'foundation/src/PHD.md': 'source map',
                'foundation/src/code.cpp': 'int f(){return 1;}',
            })
            p = self.run_check(root, '--changed-file', 'foundation/src/code.cpp')
            self.assertEqual(p.returncode, 0, p.stderr + p.stdout)
            out = json.loads(p.stdout)
            self.assertIn('foundation/FOUNDATION_RULES.md', out['context']['read_first'])
            self.assertIn('foundation/src/PHD.md', out['context']['read_first'])
            self.assertNotIn('docs/MASTER_BLUEPRINT.md', out['context']['read_first'])
            self.assertEqual(out['documents_written'], [])

    def test_path_traversal_rejected(self):
        with tempfile.TemporaryDirectory() as td:
            p = self.run_check(Path(td), '--changed-file', '../outside.cpp')
            self.assertNotEqual(p.returncode, 0)
            self.assertIn('Unsafe path', p.stderr)

    def test_sync_only_managed_section_and_detect_drift(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            self.fixture(root, {'tools/automation/PHD.md': '# Keep my authored description\n',
                                'tools/automation/task.py': 'print(123)\n'})
            cmd = ('--changed-file', 'tools/automation/task.py')
            before = self.run_check(root, *cmd)
            self.assertEqual(before.returncode, 0)
            self.assertNotIn('POSTLAIN-INVENTORY:START', (root/'tools/automation/PHD.md').read_text())
            update = self.run_check(root, *cmd, '--sync-docs')
            self.assertEqual(update.returncode, 0, update.stdout)
            content = (root/'tools/automation/PHD.md').read_text()
            self.assertIn('# Keep my authored description', content)
            self.assertIn('`task.py`', content)
            self.assertEqual(self.run_check(root, *cmd).returncode, 0)
            self.fixture(root, {'tools/automation/extra.py': 'print(999)\n'})
            stale = self.run_check(root, *cmd)
            self.assertEqual(stale.returncode, 1)
            self.assertIn('inventory_stale', [x['kind'] for x in json.loads(stale.stdout)['issues']])
            repaired = self.run_check(root, *cmd, '--sync-docs')
            self.assertEqual(repaired.returncode, 0)
            self.assertIn('`extra.py`', (root/'tools/automation/PHD.md').read_text())

    def test_aborted_invalid_inventory_preserves_user_text(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            self.fixture(root, {'foundation/PHD.md': '# Human\n<!-- POSTLAIN-INVENTORY:START -->\n',
                                'foundation/entry.cpp': 'int main(){}'})
            p = self.run_check(root, '--changed-file', 'foundation/entry.cpp', '--sync-docs')
            self.assertEqual(p.returncode, 1)
            self.assertIn('inventory_marker_error', [x['kind'] for x in json.loads(p.stdout)['issues']])
            self.assertNotIn('POSTLAIN-INVENTORY:END', (root/'foundation/PHD.md').read_text())

    def test_literal_upward_dependency_is_rejected(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            self.fixture(root, {'foundation/src/f.cpp': '#include "controllers/master/postlain_controller.h"\n'})
            p = self.run_check(root, '--changed-file', 'foundation/src/f.cpp')
            self.assertEqual(p.returncode, 1)
            self.assertTrue(any(x['kind']=='layer_violation' for x in json.loads(p.stdout)['issues']), p.stdout)

    def test_abi_contract_change_without_bump_is_rejected(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            path = 'foundation/abi/postlain_foundation.h'
            self.fixture(root, {path: 'enum { PLF_ABI_MAJOR = 1, PLF_ABI_MINOR = 0 };\n'})
            subprocess.run(['git', '-C', td, 'init', '-q'], check=True)
            subprocess.run(['git', '-C', td, 'add', '.'], check=True)
            subprocess.run(['git', '-C', td, '-c', 'commit.gpgsign=false', '-c', 'user.name=Test', '-c', 'user.email=test@example.com',
                            'commit', '-qm', 'baseline'], check=True)
            self.fixture(root, {path: 'enum { PLF_ABI_MAJOR = 1, PLF_ABI_MINOR = 0 };\nint new_function(void);\n'})
            p = self.run_check(root, '--base', 'HEAD')
            self.assertEqual(p.returncode, 1, p.stdout)
            self.assertIn('abi_unversioned_change', [x['kind'] for x in json.loads(p.stdout)['issues']])
            self.fixture(root, {path: 'enum { PLF_ABI_MAJOR = 1, PLF_ABI_MINOR = 1 };\nint new_function(void);\n'})
            p = self.run_check(root, '--base', 'HEAD')
            self.assertEqual(p.returncode, 0, p.stdout)
            self.assertTrue(any('still needs compiler' in w for w in json.loads(p.stdout)['warnings']))

    def test_full_scan_does_not_modify_docs(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            self.fixture(root, {'tests/engineering_quality/PHD.md': 'Manual map\n',
                                'tests/engineering_quality/sample.py': 'pass\n'})
            p = self.run_check(root, '--all')
            self.assertEqual(p.returncode, 0, p.stdout)
            self.assertEqual((root/'tests/engineering_quality/PHD.md').read_text(), 'Manual map\n')

    def test_source_facts_detect_and_sync_without_editing_manual_text(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            self.fixture(root, {
                'CMakeLists.txt': 'add_subdirectory(foundation)\nadd_subdirectory(controllers)\nadd_subdirectory(platform)\nadd_subdirectory(experience)\n',
                'foundation/CMakeLists.txt': 'add_library(postlain_foundation STATIC source.cpp)\nadd_test(NAME a COMMAND a)\n',
                'controllers/CMakeLists.txt': 'add_library(postlain_controller STATIC source.cpp)\nadd_test(NAME b COMMAND b)\n',
                'platform/CMakeLists.txt': 'add_library(postlain_platform_runtime STATIC source.cpp)\n',
                'experience/CMakeLists.txt': 'add_library(postlain_experience STATIC source.cpp)\nadd_library(postlain_technology_bridge STATIC source.cpp)\nadd_library(postlain_composition_runtime STATIC source.cpp)\n',
                'foundation/abi/postlain_foundation.h': 'enum { PLF_ABI_MAJOR = 1, PLF_ABI_MINOR = 6 };',
                'controllers/master/postlain_controller.h': 'enum { PLC_ABI_MAJOR = 1, PLC_ABI_MINOR = 6 };',
                'contracts/modules/postlain_module.h': 'enum { PLM_CONTRACT_MAJOR = 1, PLM_CONTRACT_MINOR = 1 };',
                'platform/abi/postlain_platform.h': 'enum { PLP_ABI_MAJOR = 1, PLP_ABI_MINOR = 0 };',
                'experience/abi/postlain_experience.h': 'enum { PLE_ABI_MAJOR = 1, PLE_ABI_MINOR = 0 };',
                'experience/bridge/abi/postlain_technology_bridge.h': 'enum { PLT_ABI_MAJOR = 1, PLT_ABI_MINOR = 0 };',
                'experience/composition/abi/postlain_composition.h': 'enum { PXC_ABI_MAJOR = 1, PXC_ABI_MINOR = 0 };',
                'PHD.md': '# My manually written map\n',
                'docs/CHATGPT_CONTEXT_INDEX.md': '# Human context\n',
            })
            first = self.run_check(root)
            self.assertEqual(first.returncode, 1, first.stdout)
            self.assertIn('repository_facts_missing', [x['kind'] for x in json.loads(first.stdout)['issues']])
            self.assertEqual((root / 'PHD.md').read_text(), '# My manually written map\n')
            updated = self.run_check(root, '--sync-docs')
            self.assertEqual(updated.returncode, 0, updated.stdout)
            text = (root / 'PHD.md').read_text()
            self.assertIn('# My manually written map', text)
            self.assertIn('Foundation ABI: 1.6', text)
            self.assertIn('Ecosystem Distribution ABI: 1.0', text)
            self.assertIn('Total CTest registrations: 2', text)
            self.assertEqual(self.run_check(root).returncode, 0)
            # Public ecosystem ABI changes must stale the generated facts until synced.
            dist = root / 'framework/ecosystem/abi/postlain_ecosystem_distribution.h'
            dist.write_text('enum { PFED_ABI_MAJOR = 2, PFED_ABI_MINOR = 0 };', encoding='utf-8')
            stale_dist = self.run_check(root)
            self.assertEqual(stale_dist.returncode, 1, stale_dist.stdout)
            self.assertIn('repository_facts_stale', [x['kind'] for x in json.loads(stale_dist.stdout)['issues']])
            self.assertEqual(self.run_check(root, '--sync-docs').returncode, 0)
            self.assertIn('Ecosystem Distribution ABI: 2.0', (root / 'PHD.md').read_text())
            file = root / 'controllers/master/postlain_controller.h'
            file.write_text('enum { PLC_ABI_MAJOR = 1, PLC_ABI_MINOR = 7 };', encoding='utf-8')
            stale = self.run_check(root)
            self.assertEqual(stale.returncode, 1)
            self.assertIn('repository_facts_stale', [x['kind'] for x in json.loads(stale.stdout)['issues']])
            self.assertEqual(self.run_check(root, '--sync-docs').returncode, 0)
            self.assertIn('Controller ABI: 1.7', (root / 'PHD.md').read_text())

    def test_source_facts_reject_incorrect_target_and_unreadable_abi(self):
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            files = {
                'CMakeLists.txt': 'add_subdirectory(foundation)\nadd_subdirectory(controllers)\nadd_subdirectory(platform)\nadd_subdirectory(experience)\n',
                'foundation/CMakeLists.txt': 'add_library(postlain_foundation STATIC src.cpp)\n',
                'controllers/CMakeLists.txt': 'add_library(postlain_controller STATIC src.cpp)\n',
                'platform/CMakeLists.txt': 'add_library(postlain_platform_runtime STATIC src.cpp)\n',
                'experience/CMakeLists.txt': 'add_library(postlain_experience STATIC src.cpp)\nadd_library(postlain_technology_bridge STATIC src.cpp)\nadd_library(postlain_composition_runtime STATIC src.cpp)\n',
                'foundation/abi/postlain_foundation.h': 'enum { PLF_ABI_MAJOR = 1, PLF_ABI_MINOR = 6 };',
                'controllers/master/postlain_controller.h': 'enum { PLC_ABI_MAJOR = 1, PLC_ABI_MINOR = 6 };',
                'contracts/modules/postlain_module.h': 'enum { PLM_CONTRACT_MAJOR = 1, PLM_CONTRACT_MINOR = 1 };',
                'platform/abi/postlain_platform.h': 'enum { PLP_ABI_MAJOR = 1, PLP_ABI_MINOR = 0 };',
                'experience/abi/postlain_experience.h': 'enum { PLE_ABI_MAJOR = 1, PLE_ABI_MINOR = 0 };',
                'experience/bridge/abi/postlain_technology_bridge.h': 'enum { PLT_ABI_MAJOR = 1, PLT_ABI_MINOR = 0 };',
                'experience/composition/abi/postlain_composition.h': 'enum { PXC_ABI_MAJOR = 1, PXC_ABI_MINOR = 0 };',
                'PHD.md': '# Map\n', 'docs/CHATGPT_CONTEXT_INDEX.md': '# Context\n',
            }
            self.fixture(root, files)
            self.assertEqual(self.run_check(root, '--sync-docs').returncode, 0)
            (root/'platform/CMakeLists.txt').write_text('add_library(other STATIC src.cpp)\n')
            bad = self.run_check(root)
            self.assertEqual(bad.returncode, 1)
            self.assertIn('repository_facts_source_error', [x['kind'] for x in json.loads(bad.stdout)['issues']])


if __name__ == '__main__':
    unittest.main()
