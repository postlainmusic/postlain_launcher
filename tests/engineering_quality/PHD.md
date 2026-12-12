# Engineering quality test map

- `test_startup_layout.py`: landscape geometry and input gates.
- `test_tooling.py`: five offline dependency guard cases, including EE -> Platform and forbidden reverse direction: allowed cross-layer dependency, rejected upward dependency, cycle detection and empty-tree truthfulness.
- `test_repository_intelligence.py`: offline governance tests, including source-derived documentation drift, recovery and fixture skips for scoped context, path safety, PHD inventory changes, dependency and ABI version behavior.
- `ENGINEERING_QUALITY_RULES.md`: local safeguards.

Run: `python3 -m unittest discover -s tests/engineering_quality -v`.

<!-- POSTLAIN-INVENTORY:START -->
<!-- Generated file/directory names only; descriptions above are human-authored. -->
- `ENGINEERING_QUALITY_RULES.md`
- `test_ci_plan.py`
- `test_distribution_release.py`
- `test_framework_qualification.py`
- `test_module_package.py`
- `test_product_tracker.py`
- `test_repository_intelligence.py`
- `test_startup_layout.py`
- `test_tooling.py`
<!-- POSTLAIN-INVENTORY:END -->

- `test_ci_plan.py`: change detection, dependency closure and test-target planner regression tests.

- `test_framework_qualification.py`: validates 186-item canonical drift guards, gate fail-closed semantics, JUnit parsing, evidence hashes, cross-commit dependency reuse and unauthenticated-device observation boundaries.
