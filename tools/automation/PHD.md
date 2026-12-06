# Automation directory map

- `ci_plan.py`: conservative six-target Git diff and native target/CTest planner including technology bridge and composition selectivity for the owner-approved selective build workflow.
- `dependency_guard.py`: offline conservative PAMA literal C/C++ include boundary and cycle check. Standard library only.
- `repository_intelligence.py`: offline architecture, focused AI context, source-derived Core and EE library/ABI/CTest documentation consistency, naming and managed PHD drift guard. Read-only by default.
- `AUTOMATION_RULES.md`: local component limits and validation.

Run: `python tools/automation/repository_intelligence.py --repo . --all --json`.
To focus a local change: `python tools/automation/repository_intelligence.py --repo . --base HEAD --json`.
To add/refresh a generated inventory: `python tools/automation/repository_intelligence.py --repo . --changed-file tools/automation/repository_intelligence.py --sync-docs`.
Generated project fact blocks in root PHD and Context Index are checked in read-only mode and refreshed with explicit `--sync-docs`. This does not implement a compiler dependency graph or start a build.

<!-- POSTLAIN-INVENTORY:START -->
<!-- Generated file/directory names only; descriptions above are human-authored. -->
- `AUTOMATION_RULES.md`
- `ci_plan.py`
- `dependency_guard.py`
- `product_tracker.py`
- `repository_intelligence.py`
<!-- POSTLAIN-INVENTORY:END -->

- `ci_plan.py`: source-level selective build/test plan now tracks every existing Framework target and its dependency consumers. During source-first gate this script is not executed by CI.
- `dependency_guard.py`: Framework root included in per-component C include dependency scans.
- `repository_intelligence.py`: Framework CMake targets and 17 public Framework ABI contracts added to machine facts; current source remains unbuilt/unverified.

- `ci_plan.py` now tracks Developer + Reference and all eight Ecosystem independent native targets, with conservative actual dependency closure and missing tests FAIL CLOSED during final verification.
- `repository_intelligence.py` includes all nine new public ABI declarations in derived facts, without implying test results.

- `ci_plan.py` treats offline Framework qualification Python/JSON documents as quality-only changes, avoiding unnecessary native builds; CI still runs the auditor and regression tests.
