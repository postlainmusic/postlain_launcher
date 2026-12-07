# Release tooling map

- `build_distribution_catalog.py`: hashes an immutable release artifact, constructs the exact POSTLAIN-CATALOG-ENTRY-V1 canonical payload, signs it with Ed25519 and self-verifies before emitting catalog JSON. Private keys are supplied only at runtime and are never persisted in repository source.

Used by the manual production CD workflow. Publication ordering is artifact first, immutable catalog history second, live catalog pointer last.
