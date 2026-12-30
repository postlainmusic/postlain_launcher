#!/usr/bin/env python3
"""POSTLAIN developer-only repository governance. Offline; standard library only.

Design constraints: deterministic source checks, fail-closed for confirmed errors,
explicit warnings for incomplete coverage, and no implicit writes or builds.
"""
from __future__ import annotations

import argparse
import importlib.util
import json
import re
import shutil
import subprocess
import sys
import time
from pathlib import Path, PurePosixPath

OWNED_ROOTS = ('foundation', 'contracts', 'sdk', 'controllers', 'services',
               'experience', 'modules', 'products', 'platforms', 'integrations',
               'tools', 'tests', 'platform', 'framework')
PUBLIC_ABIS = {
    'foundation/abi/postlain_foundation.h': ('PLF_ABI_MAJOR', 'PLF_ABI_MINOR'),
    'controllers/master/postlain_controller.h': ('PLC_ABI_MAJOR', 'PLC_ABI_MINOR'),
    'contracts/modules/postlain_module.h': ('PLM_CONTRACT_MAJOR', 'PLM_CONTRACT_MINOR'),
    'platform/abi/postlain_platform.h': ('PLP_ABI_MAJOR', 'PLP_ABI_MINOR'),
    'experience/abi/postlain_experience.h': ('PLE_ABI_MAJOR', 'PLE_ABI_MINOR'),
    'experience/bridge/abi/postlain_technology_bridge.h': ('PLT_ABI_MAJOR', 'PLT_ABI_MINOR'),
    'experience/composition/abi/postlain_composition.h': ('PXC_ABI_MAJOR', 'PXC_ABI_MINOR'),
    'framework/application/abi/postlain_application.h': ('PFA_ABI_MAJOR', 'PFA_ABI_MINOR'),
    'framework/information/abi/postlain_information.h': ('PFI_ABI_MAJOR', 'PFI_ABI_MINOR'),
    'framework/resource/abi/postlain_resource.h': ('PFR_ABI_MAJOR', 'PFR_ABI_MINOR'),
    'framework/settings/abi/postlain_settings.h': ('PFS_ABI_MAJOR', 'PFS_ABI_MINOR'),
    'framework/navigation/abi/postlain_navigation.h': ('PFN_ABI_MAJOR', 'PFN_ABI_MINOR'),
    'framework/ui/abi/postlain_ui.h': ('PFU_ABI_MAJOR', 'PFU_ABI_MINOR'),
    'framework/reliability/abi/postlain_reliability.h': ('PFX_ABI_MAJOR', 'PFX_ABI_MINOR'),
    'framework/activity/abi/postlain_activity.h': ('PFT_ABI_MAJOR', 'PFT_ABI_MINOR'),
    'framework/module/abi/postlain_module_framework.h': ('PFM_ABI_MAJOR', 'PFM_ABI_MINOR'),
    'framework/data/abi/postlain_data.h': ('PFD_ABI_MAJOR', 'PFD_ABI_MINOR'),
    'framework/localization/abi/postlain_localization.h': ('PFL_ABI_MAJOR', 'PFL_ABI_MINOR'),
    'framework/interaction/abi/postlain_interaction.h': ('PFI_INPUT_ABI_MAJOR', 'PFI_INPUT_ABI_MINOR'),
    'framework/sensory/abi/postlain_sensory.h': ('PFSN_ABI_MAJOR', 'PFSN_ABI_MINOR'),
    'framework/design/abi/postlain_design.h': ('PFDG_ABI_MAJOR', 'PFDG_ABI_MINOR'),
    'framework/adaptive/abi/postlain_adaptive.h': ('PFAW_ABI_MAJOR', 'PFAW_ABI_MINOR'),
    'framework/accessibility/abi/postlain_accessibility.h': ('PFA11Y_ABI_MAJOR', 'PFA11Y_ABI_MINOR'),
    'framework/integration/abi/postlain_integration.h': ('PFIX_ABI_MAJOR', 'PFIX_ABI_MINOR'),
    'framework/developer/abi/postlain_developer.h': ('PFDV_ABI_MAJOR', 'PFDV_ABI_MINOR'),
    'framework/ecosystem/abi/postlain_ecosystem.h': ('PFE_ABI_MAJOR', 'PFE_ABI_MINOR'),
    'framework/ecosystem/abi/postlain_ecosystem_local.h': ('PFLX_ABI_MAJOR', 'PFLX_ABI_MINOR'),
    'framework/ecosystem/abi/postlain_ecosystem_trust.h': ('PFET_ABI_MAJOR', 'PFET_ABI_MINOR'),
    'framework/ecosystem/abi/postlain_ecosystem_distribution.h': ('PFED_ABI_MAJOR', 'PFED_ABI_MINOR'),
    'framework/ecosystem/abi/postlain_ecosystem_social.h': ('PFES_ABI_MAJOR', 'PFES_ABI_MINOR'),
    'framework/ecosystem/abi/postlain_ecosystem_governance.h': ('PFEG_ABI_MAJOR', 'PFEG_ABI_MINOR'),
    'framework/ecosystem/abi/postlain_ecosystem_orchestration.h': ('PFEO_ABI_MAJOR', 'PFEO_ABI_MINOR'),
    'framework/ecosystem/abi/postlain_ecosystem_identity.h': ('PFEI_ABI_MAJOR', 'PFEI_ABI_MINOR'),
}
SOURCE_SUFFIX = {'.c', '.cc', '.cpp', '.cxx', '.h', '.hh', '.hpp', '.hxx', '.ixx', '.m', '.mm'}
START = '<!-- POSTLAIN-INVENTORY:START -->'
END = '<!-- POSTLAIN-INVENTORY:END -->'



# Explicitly audited, machine-readable project facts. Keep this section human-free:
# sources are the CMake definitions and public header version declarations.
DOC_FACT_START = '<!-- POSTLAIN-FACTS:START -->'
DOC_FACT_END = '<!-- POSTLAIN-FACTS:END -->'
ACTIVE_TARGETS = {
    'foundation': 'postlain_foundation',
    'controllers': 'postlain_controller',
    'platform': 'postlain_platform_runtime',
    'experience': 'postlain_experience',
}
ABI_LABELS = {
    'foundation/abi/postlain_foundation.h': 'Foundation',
    'controllers/master/postlain_controller.h': 'Controller',
    'contracts/modules/postlain_module.h': 'Module contract',
    'platform/abi/postlain_platform.h': 'Platform',
    'experience/abi/postlain_experience.h': 'Experience',
    'experience/bridge/abi/postlain_technology_bridge.h': 'Technology Bridge',
    'experience/composition/abi/postlain_composition.h': 'Composition',
    'framework/application/abi/postlain_application.h': 'Application',
    'framework/information/abi/postlain_information.h': 'Information',
    'framework/resource/abi/postlain_resource.h': 'Resource',
    'framework/settings/abi/postlain_settings.h': 'Settings',
    'framework/navigation/abi/postlain_navigation.h': 'Navigation',
    'framework/ui/abi/postlain_ui.h': 'UI',
    'framework/reliability/abi/postlain_reliability.h': 'Reliability',
    'framework/activity/abi/postlain_activity.h': 'Activity',
    'framework/module/abi/postlain_module_framework.h': 'Module Framework',
    'framework/data/abi/postlain_data.h': 'Data',
    'framework/localization/abi/postlain_localization.h': 'Localization',
    'framework/interaction/abi/postlain_interaction.h': 'Interaction',
    'framework/sensory/abi/postlain_sensory.h': 'Sensory',
    'framework/design/abi/postlain_design.h': 'Design',
    'framework/adaptive/abi/postlain_adaptive.h': 'Adaptive',
    'framework/accessibility/abi/postlain_accessibility.h': 'Accessibility',
    'framework/integration/abi/postlain_integration.h': 'Integration',
    'framework/developer/abi/postlain_developer.h': 'Developer',
    'framework/ecosystem/abi/postlain_ecosystem.h': 'Ecosystem',
    'framework/ecosystem/abi/postlain_ecosystem_local.h': 'Ecosystem Local',
    'framework/ecosystem/abi/postlain_ecosystem_trust.h': 'Ecosystem Trust',
    'framework/ecosystem/abi/postlain_ecosystem_distribution.h': 'Ecosystem Distribution',
    'framework/ecosystem/abi/postlain_ecosystem_social.h': 'Ecosystem Social',
    'framework/ecosystem/abi/postlain_ecosystem_governance.h': 'Ecosystem Governance',
    'framework/ecosystem/abi/postlain_ecosystem_orchestration.h': 'Ecosystem Orchestration',
    'framework/ecosystem/abi/postlain_ecosystem_identity.h': 'Ecosystem Identity',
}


def actual_repository_facts(root: Path) -> dict | None:
    """Derive observable facts, not claimed build/test success."""
    required = [root / 'CMakeLists.txt']
    required += [root / name / 'CMakeLists.txt' for name in ACTIVE_TARGETS]
    required += [root / name for name in PUBLIC_ABIS]
    if not any(p.is_file() for p in required):
        return None  # Small tooling fixtures need not represent the production repo.
    missing = [str(p.relative_to(root)) for p in required if not p.is_file()]
    if missing:
        # A partial production checkout is a failure, not a silent skip.
        if (root / 'CMakeLists.txt').is_file():
            raise ValueError('Required project fact sources missing: ' + ', '.join(missing))
        return None
    project = required[0].read_text(encoding='utf-8')
    targets, test_counts, abis = {}, {}, {}
    for name, target in ACTIVE_TARGETS.items():
        cmake = (root / name / 'CMakeLists.txt').read_text(encoding='utf-8')
        if not re.search(r'\badd_subdirectory\s*\(\s*' + re.escape(name) + r'\s*\)', project):
            raise ValueError('Root CMake does not include ' + name)
        if not re.search(r'\badd_library\s*\(\s*' + re.escape(target) + r'\s+STATIC\b', cmake):
            raise ValueError('Expected independently compiled static target missing: ' + target)
        targets[name] = target
        if name == 'experience':
            for subkey, target_name in (
                ('bridge', 'postlain_technology_bridge'),
                ('composition', 'postlain_composition_runtime'),
            ):
                if not re.search(r'\badd_library\s*\(\s*' + re.escape(target_name) + r'\s+STATIC\b', cmake):
                    raise ValueError('Expected independent EE target missing: ' + target_name)
                targets[subkey] = target_name
        test_counts[name] = len(re.findall(r'\badd_test\s*\(', cmake))
    # Framework source exists on main but is not considered qualified.
    # Include every actual native target in facts and ABI governance.
    framework_cmake = root / 'framework' / 'CMakeLists.txt'
    if framework_cmake.is_file():
        if not re.search(r'\badd_subdirectory\s*\(\s*framework\s*\)', project):
            raise ValueError('Root CMake does not include framework')
        source = framework_cmake.read_text(encoding='utf-8')
        named = re.findall(r'\badd_library\s*\(\s*(postlain_framework_[A-Za-z0-9_]+)\s+STATIC\b', source)
        if not named:
            raise ValueError('Framework directory exists without native target definitions')
        for name in named:
            targets[name] = name
        test_counts['framework'] = len(re.findall(r'\badd_test\s*\(', source))
    for path, names in PUBLIC_ABIS.items():
        version = abi_version((root / path).read_text(encoding='utf-8'), names)
        if version is None:
            raise ValueError('Unreadable ABI version: ' + path)
        abis[ABI_LABELS[path]] = '%d.%d' % version
    return {'targets': targets, 'test_counts': test_counts, 'abis': abis}


def render_repository_facts(facts: dict) -> str:
    lines = [DOC_FACT_START, '<!-- Generated from CMake and public ABI headers; not CI results. -->',
             '- Active native libraries: ' + ', '.join(chr(96) + x + chr(96) for x in facts['targets'].values())]
    for label, version in facts['abis'].items():
        lines.append('- ' + label + ' ABI: ' + version)
    for layer, count in facts['test_counts'].items():
        lines.append('- ' + layer.title() + ' CTest registrations: ' + str(count))
    lines.append('- Total CTest registrations: ' + str(sum(facts['test_counts'].values())))
    lines.append(DOC_FACT_END)
    return '\n'.join(lines)


def check_repository_facts(root: Path, *, sync: bool) -> tuple[list[dict], list[str], list[str]]:
    issues, notes, written = [], [], []
    try:
        facts = actual_repository_facts(root)
    except (ValueError, OSError) as exc:
        return ([{'kind': 'repository_facts_source_error', 'path': 'CMakeLists.txt',
                  'detail': str(exc)}], notes, written)
    if facts is None:
        notes.append('Project fact gate skipped: incomplete standalone fixture or source set.')
        return issues, notes, written
    desired = render_repository_facts(facts)
    for relative in ('docs/CHATGPT_CONTEXT_INDEX.md', 'PHD.md'):
        path = root / relative
        if not path.is_file():
            issues.append({'kind': 'repository_facts_doc_missing', 'path': relative,
                           'detail': 'Required project map is missing.'})
            continue
        body = path.read_text(encoding='utf-8')
        if body.count(DOC_FACT_START) != body.count(DOC_FACT_END) or body.count(DOC_FACT_START) > 1:
            issues.append({'kind': 'repository_facts_marker_error', 'path': relative,
                           'detail': 'Malformed managed facts markers.'})
            continue
        if DOC_FACT_START not in body:
            if sync:
                path.write_text(body.rstrip() + '\n\n' + desired + '\n', encoding='utf-8')
                written.append(relative)
            else:
                issues.append({'kind': 'repository_facts_missing', 'path': relative,
                               'detail': 'Run --sync-docs to install machine-derived project facts.'})
            continue
        before, rest = body.split(DOC_FACT_START, 1)
        _, after = rest.split(DOC_FACT_END, 1)
        if DOC_FACT_START + rest.split(DOC_FACT_END, 1)[0] + DOC_FACT_END != desired:
            if sync:
                path.write_text(before + desired + after, encoding='utf-8')
                written.append(relative)
            else:
                issues.append({'kind': 'repository_facts_stale', 'path': relative,
                               'detail': 'Active targets, ABI versions or CTest registration counts changed.'})
    return issues, notes, written


def valid_path(name: str) -> str:
    if not name or '\\' in name or name.startswith('/') or '\0' in name:
        raise ValueError(f'Invalid repository-relative path: {name!r}')
    parts = PurePosixPath(name).parts
    if any(part in ('..', '.') for part in parts):
        raise ValueError(f'Unsafe path: {name!r}')
    return str(PurePosixPath(*parts))


def changed_from_git(root: Path, base: str) -> list[str]:
    # Git options are not accepted as a base ref. Arguments are never shell expanded.
    if not re.fullmatch(r'[A-Za-z0-9_./~-]{1,150}', base) or base.startswith('-'):
        raise ValueError('Invalid git base ref')
    run = subprocess.run(['git', '-C', str(root), 'diff', '--name-only', '-z', base, '--'],
                         capture_output=True, check=False)
    if run.returncode:
        raise ValueError('Git diff failed: ' + run.stderr.decode('utf-8', 'replace').strip()[:200])
    return [valid_path(p.decode('utf-8', 'replace')) for p in run.stdout.split(b'\0') if p]


def make_context(root: Path, changes: list[str]) -> dict:
    essential = ['docs/CHATGPT_CONTEXT_INDEX.md',
                 'docs/rules/AGENT_RULES.md', 'docs/rules/PROJECT_RULES.md']
    context = set(essential)
    impact = set()
    for path in changes:
        p = PurePosixPath(path)
        if p.parts:
            impact.add(p.parts[0])
        current = p.parent
        while str(current) not in ('', '.'):
            map_file = current / 'PHD.md'
            if (root / map_file).is_file():
                context.add(map_file.as_posix())
            # Local rules may be named SDK_CPP_RULES, not only CPP_RULES.
            if (root / current).is_dir():
                for rule in (root / current).glob('*_RULES.md'):
                    if rule.is_file():
                        context.add(rule.relative_to(root).as_posix())
            current = current.parent
        if path.endswith('.h') or path.endswith('.hpp'):
            context.add('docs/REPOSITORY_ARCHITECTURE.md')
        if path.startswith('docs/'):
            context.add('docs/framework/MASTER_PROGRESS.md')
    if changes:
        context.add('PHD.md')
    return {'read_first': sorted(x for x in context if (root / x).is_file()),
            'changed_roots': sorted(impact),
            'note': 'Advisory navigation only; inspect actual dependent contracts before editing.'}


def abi_version(text: str, names: tuple[str, str]) -> tuple[int, int] | None:
    values = []
    for name in names:
        match = re.search(r'\b' + re.escape(name) + r'\s*=\s*(\d+)\b', text)
        if not match:
            return None
        values.append(int(match.group(1)))
    return tuple(values)  # type: ignore[return-value]


def strip_c_comments(text: str) -> str:
    # Conservative: literal content changes trigger review. Normalizes comments and whitespace.
    text = re.sub(r'/\*.*?\*/', '', text, flags=re.S)
    text = re.sub(r'//[^\n]*', '', text)
    return re.sub(r'\s+', '', text)


def inspect_abi(root: Path, changes: list[str], base: str | None) -> tuple[list[dict], list[str]]:
    issues = []
    notes = []
    relevant = sorted(set(changes) & set(PUBLIC_ABIS))
    if relevant and not base:
        notes.append('ABI comparison needs --base and local Git history; only version readability checked.')
    for path in relevant:
        current = root / path
        if not current.is_file():
            issues.append({'kind': 'abi_missing', 'path': path, 'detail': 'Public contract removed; explicit migration required.'})
            continue
        body = current.read_text(encoding='utf-8')
        version = abi_version(body, PUBLIC_ABIS[path])
        if version is None:
            issues.append({'kind': 'abi_version_missing', 'path': path, 'detail': 'Cannot read explicit major/minor constants.'})
            continue
        if not base:
            continue
        prior = subprocess.run(['git', '-C', str(root), 'show', f'{base}:{path}'],
                               capture_output=True, check=False)
        if prior.returncode:
            notes.append(f'ABI baseline unavailable for new contract {path}; review manually.')
            continue
        before = prior.stdout.decode('utf-8', 'replace')
        previous = abi_version(before, PUBLIC_ABIS[path])
        if previous is None:
            issues.append({'kind': 'abi_old_version_missing', 'path': path, 'detail': 'Baseline version could not be parsed.'})
        elif strip_c_comments(body) != strip_c_comments(before):
            if version <= previous:
                issues.append({'kind': 'abi_unversioned_change', 'path': path,
                               'detail': f'Contract changed without version increase: {previous} -> {version}. Review ABI/API, bump compatible minor or breaking major.'})
            else:
                notes.append(f'{path}: version bump {previous} -> {version} detected; ABI compatibility still needs compiler/consumer tests.')
        elif version < previous:
            issues.append({'kind': 'abi_version_regression', 'path': path, 'detail': f'{previous} -> {version}'})
    return issues, notes


def tracked_dirs(root: Path, changes: list[str], full: bool) -> list[Path]:
    selected = set()
    if full:
        for top in OWNED_ROOTS:
            base = root / top
            if base.is_dir():
                selected.update(p.parent for p in base.rglob('PHD.md'))
    else:
        for name in changes:
            p = (root / name).parent
            while p != root and root in p.parents:
                if (p / 'PHD.md').is_file():
                    selected.add(p)
                p = p.parent
    return sorted(selected)


def inventory_for(folder: Path) -> str:
    files = sorted(p.name for p in folder.iterdir() if p.is_file() and p.name != 'PHD.md'
                   and not p.name.startswith('.') and p.suffix not in {'.pyc', '.o', '.obj'})
    dirs = sorted(p.name + '/' for p in folder.iterdir() if p.is_dir() and
                  p.name not in {'__pycache__', 'build', 'out', 'generated', '.git'})
    out = [START, '<!-- Generated file/directory names only; descriptions above are human-authored. -->']
    out.extend(f'- `{name}`' for name in files + dirs)
    out.append(END)
    return '\n'.join(out)


def check_or_sync_maps(root: Path, changes: list[str], *, full: bool, sync: bool) -> tuple[list[dict], list[str], list[str]]:
    issues, notes, written = [], [], []
    for folder in tracked_dirs(root, changes, full):
        p = folder / 'PHD.md'
        body = p.read_text(encoding='utf-8')
        block = inventory_for(folder)
        path = p.relative_to(root).as_posix()
        has_start, has_end = START in body, END in body
        if has_start != has_end:
            issues.append({'kind': 'inventory_marker_error', 'path': path, 'detail': 'Unbalanced generated inventory markers.'})
            continue
        if not has_start:
            if sync:
                p.write_text(body.rstrip() + '\n\n' + block + '\n', encoding='utf-8')
                written.append(path)
            else:
                notes.append(f'{path}: no managed inventory; opt-in --sync-docs to enable drift checks.')
            continue
        actual = body.split(START, 1)[1].split(END, 1)[0]
        desired = block.split(START, 1)[1].split(END, 1)[0]
        if actual != desired:
            if sync:
                first, rest = body.split(START, 1)
                _, last = rest.split(END, 1)
                p.write_text(first + block + last, encoding='utf-8')
                written.append(path)
            else:
                issues.append({'kind': 'inventory_stale', 'path': path, 'detail': 'Files/child directories differ from managed PHD inventory.'})
    return issues, notes, written


def inspect_naming(root: Path, changes: list[str]) -> list[dict]:
    issues = []
    for name in changes:
        p = PurePosixPath(name)
        if not p.parts or p.parts[0] not in OWNED_ROOTS:
            continue
        path = root / name
        if not path.exists() or path.is_dir():
            continue
        if any(part.startswith(' ') or part.endswith(' ') for part in p.parts):
            issues.append({'kind': 'invalid_filename', 'path': name, 'detail': 'Leading/trailing spaces in path segment.'})
        if p.name.endswith('_RULES.md') and p.name not in {'AGENT_RULES.md', 'PROJECT_RULES.md'}:
            if len(p.parts) < 2:
                issues.append({'kind': 'misplaced_component_rules', 'path': name, 'detail': 'Component rules must live inside owning component.'})
        if p.suffix.lower() in SOURCE_SUFFIX and p.suffix != p.suffix.lower():
            issues.append({'kind': 'source_extension_case', 'path': name, 'detail': 'Use lower-case source extension.'})
    return issues


def check(root: Path, changes: list[str], *, base: str | None, full: bool, sync: bool) -> dict:
    started = time.perf_counter()
    issues, warnings = [], []
    try:
        spec = importlib.util.spec_from_file_location('postlain_dependency_guard',
                                                      Path(__file__).with_name('dependency_guard.py'))
        if spec is None or spec.loader is None:
            raise ImportError('Unable to import dependency_guard.py')
        module = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(module)
        dep = module.scan(root)
        issues.extend({**item, 'path': item.get('file', '')} for item in dep['issues'])
        warnings.extend(dep['limitations'])
    except Exception as exc:
        dep = {'source_files_scanned': 0, 'edges': []}
        issues.append({'kind': 'dependency_guard_error', 'path': '', 'detail': str(exc)})
    abi_issues, abi_notes = inspect_abi(root, changes, base)
    issues += abi_issues
    warnings += abi_notes
    issues += inspect_naming(root, changes)
    doc_issues, doc_notes, written = check_or_sync_maps(root, changes, full=full, sync=sync)
    issues += doc_issues
    warnings += doc_notes
    fact_issues, fact_notes, fact_written = check_repository_facts(root, sync=sync)
    issues += fact_issues
    warnings += fact_notes
    written += fact_written
    if shutil.which('clang-format') is None:
        warnings.append('clang-format unavailable: formatter policy is configured but not executed.')
    warnings.append('ABI source facts do not prove binary compatibility or completed CTest execution; compile/link qualification remains separate.')
    warnings.append('No CI or APK build is started by this tool.')
    return {'schema_version': 1, 'status': 'fail' if issues else 'pass',
            'changed_files': changes, 'scope': 'all_maps' if full else 'changed_maps',
            'context': make_context(root, changes),
            'dependency': {'source_files_scanned': dep['source_files_scanned'],
                           'literal_edges': len(dep['edges'])},
            'issues': issues, 'warnings': warnings, 'documents_written': written,
            'duration_ms': round((time.perf_counter()-started)*1000, 2)}


def main(argv: list[str] | None = None) -> int:
    p = argparse.ArgumentParser(description='Offline POSTLAIN engineering governance guard')
    p.add_argument('--repo', type=Path, default=Path(__file__).resolve().parents[2])
    p.add_argument('--changed-file', action='append', default=[], metavar='PATH')
    p.add_argument('--base', help='Local git comparison ref; does not fetch network')
    p.add_argument('--all', action='store_true', help='Check every existing managed PHD map')
    p.add_argument('--sync-docs', action='store_true', help='Opt-in write of generated PHD inventory only')
    p.add_argument('--json', action='store_true')
    args = p.parse_args(argv)
    root = args.repo.resolve()
    if not root.is_dir():
        p.error('repository directory does not exist')
    try:
        changes = sorted(set(valid_path(x) for x in args.changed_file) |
                         set(changed_from_git(root, args.base) if args.base else []))
    except ValueError as exc:
        p.error(str(exc))
    result = check(root, changes, base=args.base, full=args.all, sync=args.sync_docs)
    if args.json:
        print(json.dumps(result, ensure_ascii=False, indent=2))
    else:
        print(f"POSTLAIN governance: {result['status'].upper()}, {len(result['issues'])} issue(s), "
              f"{len(result['changed_files'])} changed file(s), {result['duration_ms']} ms")
        for issue in result['issues']:
            print(f"  ERROR {issue['kind']} {issue.get('path','')}: {issue['detail']}")
        for note in result['warnings']:
            print(f'  NOTE {note}')
        if result['documents_written']:
            print('Updated PHD maps: ' + ', '.join(result['documents_written']))
        print('AI context: ' + ', '.join(result['context']['read_first']))
    return 1 if result['issues'] else 0


if __name__ == '__main__':
    sys.exit(main())
