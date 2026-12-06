import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools" / "automation"))
import product_tracker as tracker  # noqa: E402

HEADER = "| ID | R | Status | Depends | Source | Evidence |\n|---|---|---|---|---|---|\n"


class ProductTrackerTests(unittest.TestCase):
    def test_only_verified_counts(self):
        rows = tracker.parse(HEADER + "| PF-01 | a | VERIFIED | - | s | ctest |\n| PF-02 | b | IMPLEMENTED | PF-01 | s | - |\n")
        result = tracker.report(rows)
        self.assertEqual((result["total"], result["verified"], result["percent_verified"]), (2, 1, 50.0))

    def test_rejects_unevidenced_verified_and_bad_dependency(self):
        with self.assertRaises(ValueError):
            tracker.parse(HEADER + "| PF-01 | a | VERIFIED | - | s | - |\n")
        with self.assertRaises(ValueError):
            tracker.parse(HEADER + "| PF-01 | a | PENDING | PF-09 | s | - |\n")

    def test_repository_tracker_is_valid(self):
        path = Path(__file__).resolve().parents[2] / "product" / "IMPLEMENTATION_TRACKER.md"
        self.assertGreater(tracker.report(tracker.parse(path.read_text(encoding="utf-8")))["total"], 0)


if __name__ == "__main__":
    unittest.main()
