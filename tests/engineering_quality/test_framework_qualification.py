"""Fail-closed regression tests for the 186-item Framework Qualification Engine."""
import hashlib
import importlib.util
import json
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
SCRIPT = ROOT / "framework/ecosystem/qualification/qualification_engine.py"
SPEC = importlib.util.spec_from_file_location("postlain_framework_qualifier", SCRIPT)
q = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(q)


class QualificationEngineTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.manifest = json.loads((ROOT / q.MATRIX).read_text(encoding="utf-8"))

    def test_canonical_exact_186_and_33(self):
        self.assertEqual(q.check_manifest(ROOT, self.manifest), [])
        self.assertEqual(len(self.manifest["items"]), 186)
        self.assertEqual(len({i["domain"] for i in self.manifest["items"]}), 33)
        self.assertEqual(sum(i["domain"] <= 18 for i in self.manifest["items"]), 111)
        self.assertEqual(sum(i["domain"] > 18 for i in self.manifest["items"]), 75)
        self.assertTrue(all("behavior" in i["gates"] for i in self.manifest["items"]))

    def test_tracker_drift_and_duplicate_rejected(self):
        broken = json.loads(json.dumps(self.manifest))
        broken["items"][0]["title"] += " altered"
        self.assertIn("criterion_tracker_drift:01.1", q.check_manifest(ROOT, broken))
        broken = json.loads(json.dumps(self.manifest))
        broken["items"][1]["id"] = broken["items"][0]["id"]
        self.assertTrue(q.check_manifest(ROOT, broken))

    def test_missing_evidence_does_not_mean_acceptance(self):
        result = q.evaluate(ROOT, self.manifest, [], {}, {"status": "NOT_MEASURED"})
        self.assertEqual(result["engine_status"], "PASS")
        self.assertFalse(result["release_accepted"])
        self.assertEqual(result["summary"]["accepted"], 0)
        self.assertEqual(result["summary"]["status_counts"], {"NOT_MEASURED": 186})
        self.assertTrue(all(x["gates"]["source"] == "SOURCE_PRESENT" for x in result["items"]))

    def test_host_ctest_only_proves_scoped_abi(self):
        case = self.manifest["items"][0]
        result = q.evaluate(ROOT, {"items": [case]}, [], {case["abi_test"]: "PASS"},
                            {"status": "NOT_MEASURED"})
        self.assertEqual(result["items"][0]["gates"]["abi"], "HOST_CONTRACT_PASS")
        self.assertEqual(result["items"][0]["status"], "NOT_MEASURED")
        self.assertEqual(result["summary"]["accepted"], 0)

    def test_duplicate_or_unknown_evidence_is_rejected(self):
        item = self.manifest["items"][0]
        fake = {"criterion_id": item["id"], "gate": "behavior", "status": "PASS",
                "test_id": "forged"}
        result = q.evaluate(ROOT, {"items": [item]}, [fake, fake], {}, {"status": "NOT_MEASURED"})
        self.assertEqual(result["engine_status"], "FAIL")
        self.assertTrue(any("duplicate" in x for x in result["errors"]))

    def test_criterion_functional_test_registry(self):
        expected = {"03.1", "03.6", "05.6", "08.2", "13.1", "32.5"}
        mapped = {item["id"] for item in self.manifest["items"]
                  if item["gate_tests"]["behavior"]}
        self.assertEqual(mapped, expected)
        for item in self.manifest["items"]:
            if item["id"] in expected:
                self.assertEqual(item["gate_tests"]["behavior"],
                    ["postlain_framework_criterion_" + item["id"] + "_behavior_test"])
        self.assertEqual(q.check_manifest(ROOT, self.manifest), [])

    def test_host_behavior_pass_only_qualifies_behavior_gate(self):
        case = next(x for x in self.manifest["items"] if x["id"] == "08.2")
        test_name = case["gate_tests"]["behavior"][0]
        result = q.evaluate(ROOT, {"items": [case]}, [],
                            {case["abi_test"]: "PASS", test_name: "PASS"},
                            {"status": "NOT_MEASURED"})
        entry = result["items"][0]
        self.assertEqual(entry["gates"]["behavior"], "HOST_BEHAVIOR_PASS")
        self.assertEqual(entry["status"], "NOT_MEASURED")
        self.assertFalse(entry["accepted"])
        result = q.evaluate(ROOT, {"items": [case]}, [],
                            {test_name: "FAIL"}, {"status": "NOT_MEASURED"})
        self.assertEqual(result["items"][0]["status"], "FAIL")

    def test_junit_pass_fail_skip_and_duplicate(self):
        with tempfile.TemporaryDirectory() as directory:
            file = Path(directory) / "ctest.xml"
            file.write_text('<testsuite><testcase name="first"/><testcase name="second">'
                            '<failure/></testcase><testcase name="third"><skipped/>'
                            '</testcase></testsuite>', encoding="utf-8")
            self.assertEqual(q.ctest_results(file),
                             {"first": "PASS", "second": "FAIL", "third": "NOT_MEASURED"})
            file.write_text('<testsuite><testcase name="dup"/><testcase name="dup"/>'
                            '</testsuite>', encoding="utf-8")
            with self.assertRaises(ValueError):
                q.ctest_results(file)

    def fixture(self, root):
        paths = ["src/owner.cpp", "include/abi.h", *q.TEST_PATHS]
        for name in paths:
            file = root / name
            file.parent.mkdir(parents=True, exist_ok=True)
            file.write_text("verified source for " + name, encoding="utf-8")
        planner = root / "tools/automation/ci_plan.py"
        planner.parent.mkdir(parents=True)
        planner.write_text((ROOT / "tools/automation/ci_plan.py").read_text(encoding="utf-8"),
                           encoding="utf-8")
        subprocess.run(["git", "init", "-q", str(root)], check=True)
        subprocess.run(["git", "-C", str(root), "add", "."], check=True)
        self.commit(root, "initial")
        item = {"id": "01.1", "owner_api": "application",
                "source_paths": ["src/owner.cpp", "include/abi.h"],
                "gate_tests": {"behavior": ["real_behavior"], "abi": ["abi_probe"]}}
        artifact = root / "proof/output.json"
        artifact.parent.mkdir(parents=True)
        artifact.write_text('{"executed":true}\n', encoding="utf-8")
        evidence = {"status": "PASS", "test_id": "real_behavior",
                    "artifact": {"path": "proof/output.json",
                                 "sha256": q.sha_file(artifact)},
                    "fingerprint": q.fingerprint(root, item, "behavior"),
                    "source_sha": q.current_head(root), "run_id": "test-run-1"}
        return item, evidence

    def commit(self, root, message):
        subprocess.run(["git", "-C", str(root), "-c", "commit.gpgsign=false", "-c", "user.name=POSTLAIN-Test",
                        "-c", "user.email=test@invalid.example", "commit", "-qm", message],
                       check=True)

    def test_evidence_hash_and_dependency_cache(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            item, evidence = self.fixture(root)
            self.assertEqual(q.verify_record(root, item, "behavior", evidence)[0],
                             "PASS_RECORDED")
            (root / "README.md").write_text("not a source change", encoding="utf-8")
            subprocess.run(["git", "-C", str(root), "add", "README.md"], check=True)
            self.commit(root, "unrelated")
            self.assertEqual(q.verify_record(root, item, "behavior", evidence)[0],
                             "PASS_RECORDED")
            (root / "src/owner.cpp").write_text("mutated implementation", encoding="utf-8")
            self.assertEqual(q.verify_record(root, item, "behavior", evidence)[0], "STALE")

    def test_forged_test_and_path_traversal_rejected(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            item, evidence = self.fixture(root)
            forged = dict(evidence, test_id="some_other_test")
            self.assertEqual(q.verify_record(root, item, "behavior", forged)[0], "FAIL")
            forged = dict(evidence, artifact=dict(evidence["artifact"], path="../etc/passwd"))
            self.assertEqual(q.verify_record(root, item, "behavior", forged)[0], "FAIL")
            forged = dict(evidence, artifact=dict(evidence["artifact"], sha256="0" * 64))
            self.assertEqual(q.verify_record(root, item, "behavior", forged)[0], "FAIL")

    def test_device_observation_not_crypto_attestation(self):
        with tempfile.TemporaryDirectory() as directory:
            file = Path(directory) / "kl7.json"
            file.write_text(json.dumps({
                "source_sha": q.current_head(ROOT),
                "cases": [{"name": "Information: revision and stale write",
                           "status": "PASS"}],
                "extended": {"api_probes": [], "policy_tests": {"cases": []},
                             "behaviour": []}
            }), encoding="utf-8")
            observation = q.device_results(ROOT, file, self.manifest["items"])
            self.assertEqual(observation["status"], "OBSERVED_UNATTESTED")
            self.assertEqual(observation["scoped_diagnostic_probes"]["05.6"],
                             "PARTIAL_PASS")
            result = q.evaluate(ROOT, self.manifest, [], {}, observation)
            self.assertEqual(result["summary"]["accepted"], 0)


if __name__ == "__main__":
    unittest.main()
