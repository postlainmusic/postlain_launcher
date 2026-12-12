# Declarative modules

- `startup/`: signed Startup presentation manifest and its release/compatibility contract.
- Module packaging and deterministic archive construction live in `tools/release/build_module_package.py`.
- Production publication is governed by `.github/workflows/module_publish.yml`; Startup release requires an explicit rollout approval and compatible minimum host release.
