#!/usr/bin/env python3
"""Conservative change-aware CMake/CTest plan. Python standard library only."""
import argparse
import json
import re
import subprocess
from pathlib import Path

CORE_COMPONENTS = ("foundation", "controllers", "platform", "experience", "technology_bridge", "composition")
FRAMEWORK_NAMES = ("application", "information", "resource", "settings", "navigation", "ui", "reliability", "activity", "module", "data", "localization", "interaction", "sensory", "design", "adaptive", "accessibility", "integration", "developer", "reference", "ecosystem", "ecosystem_local", "ecosystem_trust", "ecosystem_distribution", "ecosystem_social", "ecosystem_governance", "ecosystem_orchestration", "ecosystem_identity")
FRAMEWORK_COMPONENTS = tuple("fw_" + x for x in FRAMEWORK_NAMES)
COMPONENTS = CORE_COMPONENTS + FRAMEWORK_COMPONENTS + ("product",)
TARGETS = {
    "foundation": "postlain_foundation",
    "controllers": "postlain_controller",
    "platform": "postlain_platform_runtime",
    "experience": "postlain_experience",
    "technology_bridge": "postlain_technology_bridge",
    "composition": "postlain_composition_runtime",
    **{"fw_" + x: "postlain_framework_" + x for x in FRAMEWORK_NAMES},
    "product": "postlain_product_application",
}
# Conservative reverse dependency closure. Source path changes may touch all
# downstream consumers. Framework components never force rebuilding Core.
DEPENDENTS = {
    "foundation": COMPONENTS,
    "controllers": ("controllers", "platform", "experience", "technology_bridge", "composition"),
    "platform": ("platform", "experience", "technology_bridge", "composition"),
    "experience": ("experience", "technology_bridge", "composition"),
    "technology_bridge": ("technology_bridge", "composition"),
    "composition": ("composition",),
}
FW_DEPENDS_ON = {
    "application": ("platform",),
    "information": (),
    "resource": (),
    "settings": ("information", "application"),
    "navigation": (),
    "ui": ("composition",),
    "reliability": ("controllers",),
    "activity": ("application",),
    "module": ("application",),
    "data": (),
    "localization": (),
    "interaction": ("composition",),
    "sensory": ("composition",),
    "design": ("composition",),
    "adaptive": ("application", "resource", "composition"),
    "accessibility": ("composition",),
    "integration": ("application",),
    "developer": ("ui", "accessibility"),
    "reference": ("developer", "information", "navigation", "resource"),
    "ecosystem": (),
    "ecosystem_local": ("ecosystem",),
    "ecosystem_trust": ("ecosystem",),
    "ecosystem_distribution": ("ecosystem",),
    "ecosystem_social": ("ecosystem",),
    "ecosystem_governance": ("ecosystem",),
    "ecosystem_orchestration": ("ecosystem",),
    "ecosystem_identity": ("ecosystem_trust",),
}
# Framework source contracts are independent; controller dependencies are
# explicitly modeled rather than causing a rebuild for all source edits.
SHARED = ("contracts/", "sdk/")
QUALITY = ("docs/", "tools/", "tests/engineering_quality/", ".github/", "PHD.md", "PLOG.md", "README.md", "VISION.md")
IGNORED = ("assets/", "feedback/", "driver_build_only/")


def plan_files(paths, force_all=False):
    changed = set()
    why = []
    if force_all:
        changed.update(COMPONENTS)
        why.append("manual full qualification")
    for path in sorted(set(paths)):
        path = path.replace("\\", "/")
        if path in (".github/workflows/build_apk.yml", "tools/automation/ci_plan.py") or path == "CMakeLists.txt" or path.startswith(SHARED):
            changed.update(COMPONENTS)
            why.append(path + " -> all")
        elif path == "framework/CMakeLists.txt":
            changed.update(FRAMEWORK_COMPONENTS)
            changed.add("product")
            why.append(path + " -> all framework targets")
        elif path.startswith("framework/ecosystem/qualification/") and path.endswith((".py", ".json", ".md")):
            # Offline evidence tools/data: always run Python qualification, never relink native code.
            continue
        elif path.startswith("framework/"):
            group = path.split("/", 2)[1]
            if group in FW_DEPENDS_ON:
                changed.add("fw_" + group)
                why.append(path + " -> framework " + group)
            else:
                changed.update(FRAMEWORK_COMPONENTS)
                why.append(path + " -> conservative framework qualification")
        elif path.startswith("product/"):
            changed.add("product")
            why.append(path + " -> native Product and its tests")
        elif path.startswith("foundation/"):
            changed.update(DEPENDENTS["foundation"])
            why.append(path + " -> foundation and consumers")
        elif path.startswith("controllers/"):
            changed.update(DEPENDENTS["controllers"])
            why.append(path + " -> controller and consumers")
        elif path.startswith("platform/"):
            changed.update(DEPENDENTS["platform"])
            why.append(path + " -> platform and experience")
        elif path == "experience/CMakeLists.txt":
            changed.update(DEPENDENTS["experience"])
            why.append(path + " -> EE and consumers")
        elif path.startswith("experience/composition/"):
            changed.update(DEPENDENTS["composition"])
            why.append(path + " -> composition only")
        elif path.startswith("experience/bridge/"):
            changed.update(DEPENDENTS["technology_bridge"])
            why.append(path + " -> technology bridge and composition")
        elif path.startswith("experience/"):
            changed.update(DEPENDENTS["experience"])
            why.append(path + " -> Experience Kernel and EE consumers")
        elif path.startswith(QUALITY) or path.startswith(IGNORED) or path in (".gitignore", ".editorconfig", ".clang-format"):
            continue
        else:
            # Unknown source paths fail closed, rather than skipping code by accident.
            changed.update(COMPONENTS)
            why.append(path + " -> conservative full qualification")
    # Every Product source change builds its own target and its CTest; never skip it.
    if any(x in changed for x in CORE_COMPONENTS + ("fw_application", "fw_activity", "fw_module")):
        changed.add("product")
    # Expand actual Framework dependency graph from leaf changes to users.
    previous = -1
    while previous != len(changed):
        previous = len(changed)
        for consumer, dependencies in FW_DEPENDS_ON.items():
            if any(dep in changed or "fw_" + dep in changed for dep in dependencies):
                changed.add("fw_" + consumer)
    if any(x in changed for x in ("fw_application", "fw_activity", "fw_module")):
        changed.add("product")
    components = [component for component in COMPONENTS if component in changed]
    return {"components": components, "native": bool(components), "reason": why}


def test_targets(repo, components):
    result = []
    tests = []
    for component in components:
        folder = "experience" if component in ("technology_bridge", "composition") else (
            "framework" if component.startswith("fw_") else component)
        cmake = (repo / folder / "CMakeLists.txt").read_text(encoding="utf-8")
        selected = []
        for match in re.finditer(r"add_test\s*\(\s*NAME\s+([\w.-]+)\s+COMMAND\s+([\w.-]+)", cmake):
            name, executable = match.group(1), match.group(2)
            if folder == "framework" and not name.startswith(
                    "postlain_framework_" + component[3:] + "_"):
                continue
            if folder == "experience":
                if component == "experience" and not name.startswith("postlain_experience_"):
                    continue
                if component == "technology_bridge" and not name.startswith("postlain_technology_bridge_"):
                    continue
                if component == "composition" and not name.startswith("postlain_composition_"):
                    continue
            selected.append((name, executable))
        if not selected:
            raise ValueError("No registered tests found for " + component +
                             "; qualification must FAIL CLOSED, not silently skip the new library.")
        for name, executable in selected:
            tests.append(name)
            result.append(executable)
    # Bounded criterion-level tests are independent CTest cases that share
    # one binary. Only schedule those whose owning Framework changed.
    criterion_owners = {"03.1": "resource", "03.6": "resource",
                        "05.6": "information", "08.2": "navigation",
                        "13.1": "localization", "32.5": "ecosystem_governance"}
    for criterion_id, owner in criterion_owners.items():
        if "fw_" + owner in components:
            tests.append("postlain_framework_criterion_" + criterion_id + "_behavior_test")
            result.append("postlain_framework_criterion_behavior_test")
    return list(dict.fromkeys(result)), list(dict.fromkeys(tests))


def android_unit_required(paths):
    if paths is None:return True
    roots=("product/android/","framework/ecosystem/android/","framework/integration/android/")
    return any(path.replace("\\","/").startswith(roots) for path in paths)

def changed_paths(repo, base, head):
    if not base or re.fullmatch("0{40}", base):
        return None
    try:
        output = subprocess.check_output(
            ["git", "-C", str(repo), "diff", "--name-only", "-z", base, head],
            stderr=subprocess.PIPE,
        )
        return [name.decode("utf-8") for name in output.split(b"\0") if name]
    except (subprocess.CalledProcessError, OSError):
        return None


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--repo", default=".")
    parser.add_argument("--base", default="")
    parser.add_argument("--head", default="HEAD")
    parser.add_argument("--full", action="store_true")
    parser.add_argument("--output", default="")
    args = parser.parse_args()
    repo = Path(args.repo).resolve()
    files = changed_paths(repo, args.base, args.head)
    # Unknown base means full verification, never a silent skip.
    result = plan_files(files or [], force_all=args.full or files is None)
    component_tests, names = test_targets(repo, result["components"])
    result["targets"] = [TARGETS[x] for x in result["components"]] + component_tests
    result["test_regex"] = "^(" + "|".join(re.escape(x) for x in names) + ")$" if names else ""
    result["files"] = files
    result["android_unit"] = android_unit_required(files)
    result["fallback_full"] = files is None
    print(json.dumps(result, indent=2))
    if args.output:
        with open(args.output, "a", encoding="utf-8") as out:
            out.write("native=" + ("true" if result["native"] else "false") + "\n")
            out.write("targets=" + " ".join(result["targets"]) + "\n")
            out.write("test_regex=" + result["test_regex"] + "\n")
            out.write("components=" + ",".join(result["components"]) + "\n")
            out.write("android_unit=" + ("true" if result["android_unit"] else "false") + "\n")


if __name__ == "__main__":
    main()
