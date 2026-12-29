# AGENTS.md — POSTLAIN Launcher

MANDATORY ENTRYPOINT FOR ALL AI/AGENT SESSIONS.

## Bootstrap: must read before any change
1. `docs/POSTLAIN_AGENT_ARCHITECTURE.md`
2. `docs/rules/AGENT_RULES.md`
3. `docs/rules/PROJECT_RULES.md`
4. `docs/CHATGPT_CONTEXT_INDEX.md`
5. Root `PHD.md` and the relevant component PHD/rules for the files being changed
6. `PLOG.md` recent entries relevant to the task
7. `VISION.md` and `docs/MASTER_BLUEPRINT.md` when product/UX/scope is involved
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