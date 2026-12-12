# Startup module

- `postlain.startup.json`: declarative Startup states, presentation elements, persistent background palette/wave parameters, host actions, capability requirements and minimum Foundation host release.
- `STARTUP_RULES.md`: compatibility, trust and content constraints for this module.
- Assets are packaged only after path, size and digest validation by `tools/release/build_module_package.py`.
- Published Startup v17 remains immutable; this source candidate is v18 and is held from rollout until the host release and explicit rollout gate are approved.
