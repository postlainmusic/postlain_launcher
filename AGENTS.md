# AGENTS.md — POSTLAIN Launcher

MANDATORY ENTRYPOINT FOR ALL AI/AGENT SESSIONS.

## Single source of truth — read this before anything else
This repository is worked on by multiple different AI tools/sessions over time (Claude, ChatGPT, etc). History has shown that when each session is allowed to create its own project-wide summary/blueprint file, references drift and break. The rule from now on:

- There is exactly **one** project-wide progress/blueprint file: `docs/framework/MASTER_PROGRESS.md`. No AI session may create another file that claims to be "the" master blueprint, master progress, master plan, or project-wide summary — under any name. If a project-wide fact needs recording, it goes into `docs/framework/MASTER_PROGRESS.md`, not a new file.
- Per-directory `PHD.md` files (root and one per major subfolder) are allowed and intentional: each one is scoped ONLY to describing the contents of its own directory, nothing project-wide. An AI session may update the `PHD.md` of a directory it changed, but must never turn a directory `PHD.md` into a second project-wide blueprint.
- Before writing any new top-level doc, an AI session must first check whether an existing file already owns that information (`VISION.md`, `docs/framework/MASTER_PROGRESS.md`, `docs/rules/AGENT_RULES.md`, `docs/rules/PROJECT_RULES.md`, the relevant `PHD.md`). If yes, edit that file. Creating a new doc is a last resort, not a default.
- Any cross-reference added to a doc (a path in brackets, a `See X.md`) must be verified to actually resolve before committing. A broken internal link is treated the same as a broken build: fix it in the same commit that introduced it, or revert.

## CI failure discipline — no single-variable patching
When a CI job fails, pulling the full job log and identifying the complete root cause is mandatory BEFORE pushing any fix. Do not push a fix for only the first error line, wait for CI to fail again, then push the next isolated fix (e.g. missing keystore -> fixed, then missing permission -> fixed, then network interference -> fixed, as 3 separate commits against the same job). That pattern wastes CI minutes and wall-clock time across sessions and is explicitly disallowed. Required instead:
1. Open the failed job's full log (not just the summary/conclusion), not a guess from the step name.
2. Identify every distinct failure cause visible in that log, not just the first one encountered.
3. Fix all identified causes in one commit before re-running, unless a cause can only be discovered after an earlier one is resolved (rare, and must be stated in the commit message why).
4. If the same job fails twice in a row after a fix, stop iterating blindly: re-read the full log end-to-end as if seeing it for the first time, rather than patching the new top error line.

## Bootstrap: must read before any change
1. `docs/POSTLAIN_AGENT_ARCHITECTURE.md`
2. `docs/rules/AGENT_RULES.md`
3. `docs/rules/PROJECT_RULES.md`
4. `docs/CHATGPT_CONTEXT_INDEX.md`
5. Root `PHD.md` and the relevant component PHD/rules for the files being changed
6. `PLOG.md` recent entries relevant to the task
7. `VISION.md` and `docs/framework/MASTER_PROGRESS.md` when product/UX/scope is involved
8. Actual current source, build files and tests for the affected component

Do not implement from historical chat memory. Do not touch `backup_launcher`. Work on `main` under existing repository rules.

## Skill routing
Always load `.agents/skills/postlain-governance/SKILL.md` first when the agent platform supports local skills. Then load only the specialized skills required by the task.

## Launcher architecture truth
Repository architecture/rules remain authoritative. Preserve public ABI direction, ownership/lifecycle boundaries, Android-first priorities, truthful qualification states and existing workflow authorization rules. Never restore retired/duplicate shells or services merely because an old blueprint mentions them.

## Execution quality
Prefer complete root-cause solutions, reuse existing owners, remove obsolete paths when safe, and avoid patchwork or temporary shims. Verification must be proportional to risk and must follow repository gates.

## V1 lock (2026-12-30)
- Freeze horizontal expansion (advanced Social/Friends, Commerce/POSTCOIN, Creator video, new rules/governance).
- Layers 1–4 (`foundation/`, `controllers/`, `platform/`, `experience/`, `framework/`) are **read-only** unless a bug reproduces on physical hardware.
- `PX`/`PT` items count as done only when `VERIFIED` on **TECNO KL7**.
- Phase 2 order: `Entry` (`c5dbfb8`) → `Console Home` → `Personal Home` → `Game Hub & Quick Play` → `Settings & Overlay`.