"""Tests for the smart build planner, including conservative dependency closure."""
import importlib.util
import unittest
from pathlib import Path

MODULE = Path(__file__).resolve().parents[2] / "tools/automation/ci_plan.py"
spec = importlib.util.spec_from_file_location("postlain_ci_plan", MODULE)
ci = importlib.util.module_from_spec(spec)
spec.loader.exec_module(ci)


class CIPlanTests(unittest.TestCase):
    def test_component_dependency_closure(self):

        ee = ci.plan_files(["experience/src/experience.cpp"])["components"]
        self.assertEqual(ee[:3], ["experience", "technology_bridge", "composition"])
        self.assertIn("fw_ui", ee)
        self.assertIn("fw_developer", ee)
        self.assertNotIn("fw_information", ee)
        self.assertNotIn("fw_ecosystem", ee)
        platform = ci.plan_files(["platform/src/platform_runtime.cpp"])["components"]
        self.assertEqual(platform[:4], ["platform", "experience", "technology_bridge", "composition"])
        self.assertIn("fw_application", platform)
        self.assertNotIn("fw_ecosystem", platform)
        controllers = ci.plan_files(["controllers/master/src/controller.cpp"])["components"]
        self.assertEqual(controllers[:5], ["controllers", "platform", "experience", "technology_bridge", "composition"])
        self.assertIn("fw_reliability", controllers)
        self.assertEqual(ci.plan_files(["foundation/src/foundation.cpp"])["components"], list(ci.COMPONENTS))

    def test_ee_layered_selective_rebuild(self):

        composition = ci.plan_files(["experience/composition/src/renderer.cpp"])["components"]
        self.assertEqual(composition[0], "composition")
        self.assertIn("fw_ui", composition)
        self.assertIn("fw_developer", composition)
        self.assertNotIn("fw_information", composition)
        bridge = ci.plan_files(["experience/bridge/src/android_gpu.cpp"])["components"]
        self.assertEqual(bridge[:2], ["technology_bridge", "composition"])
        self.assertNotIn("fw_ecosystem", bridge)
        names, tests = ci.test_targets(Path(__file__).resolve().parents[2], ["composition"])
        self.assertEqual(names, ["postlain_composition_peak_contract_test"])
        self.assertEqual(tests, ["postlain_composition_peak_contract_test"])

    def test_docs_do_not_rebuild_native(self):
        self.assertFalse(ci.plan_files(["docs/PHD.md", "README.md"])["native"])
        self.assertEqual(ci.plan_files([".github/workflows/build_apk.yml"])["components"], list(ci.COMPONENTS))

    def test_unknown_or_shared_path_fails_closed(self):
        self.assertEqual(ci.plan_files(["contracts/modules/example.h"])["components"], list(ci.COMPONENTS))
        self.assertEqual(ci.plan_files(["unexpected/native.cpp"])["components"], list(ci.COMPONENTS))

    def test_force_full_and_registered_tests(self):
        self.assertEqual(ci.plan_files([], force_all=True)["components"], list(ci.COMPONENTS))
        binaries, tests = ci.test_targets(Path(__file__).resolve().parents[2], ["experience"])
        self.assertIn("postlain_experience_abi_test", tests)
        self.assertIn("postlain_experience_stress_test", binaries)
        regex = "^(" + "|".join(tests) + ")$"
        self.assertFalse(regex.startswith("^(?:"))

    def test_behavior_tests_selected_by_owner(self):
        root = Path(__file__).resolve().parents[2]
        names, tests = ci.test_targets(root, ["fw_resource"])
        self.assertIn("postlain_framework_criterion_behavior_test", names)
        self.assertIn("postlain_framework_criterion_03.1_behavior_test", tests)
        self.assertIn("postlain_framework_criterion_03.6_behavior_test", tests)
        self.assertNotIn("postlain_framework_criterion_08.2_behavior_test", tests)

    def test_product_selective_build_and_qualification(self):
        self.assertEqual(ci.plan_files(["product/application/experience_session.cpp"])["components"], ["product"])
        self.assertIn("product", ci.plan_files(["framework/application/src/application.cpp"])["components"])
        self.assertNotIn("product", ci.plan_files(["framework/information/src/information.cpp"])["components"])
        binaries, names = ci.test_targets(Path(__file__).resolve().parents[2], ["product"])
        self.assertIn("postlain_product_bootstrap_test", binaries)
        self.assertIn("postlain_product_bootstrap", names)

    def test_android_unit_tests_selected_only_for_android_jvm_contracts(self):
        self.assertTrue(ci.android_unit_required(["product/android/src/main/java/com/postlain/launcher/X.java"]))
        self.assertTrue(ci.android_unit_required(["framework/ecosystem/android/java/X.java"]))
        self.assertTrue(ci.android_unit_required(None))
        self.assertFalse(ci.android_unit_required(["product/application/module_runtime.cpp"]))
        self.assertFalse(ci.android_unit_required(["docs/PHD.md"]))

    def test_empty_changes(self):
        self.assertEqual(ci.plan_files([])["components"], [])


if __name__ == "__main__":
    unittest.main()
