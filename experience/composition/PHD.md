# Composition Runtime, EE stages 04–12

- `COMPOSITION_RULES.md`: local API ownership, resource, hardware and evidence boundaries.
- `abi/`: public C99 Composition 1.3 function table, scene/material/motion/input/sonic/adaptive/qualification records.
- `src/`: bounded C++20 implementation of scene, retained software raster and real Vulkan 1.0 instanced scene rendering, interaction, timeline animation, visual profiles, audio/haptics, adaptation, SDK components and evidence gates.
- `tests/`: C99 host capability/fallback/render/evidence contract qualification.
- `sdk/`: header-only C++20 move-only Session and component helpers.
- Built by `experience/CMakeLists.txt` as independent static target `postlain_composition_runtime` with no new product shell; owner-authorized v12 diagnostic APK is built separately under `platform/tests/kl7/`.

Opaque fullscreen textures with a neutral visual profile use bounded bilinear rasterization; transparent or styled textures retain the generic compositing path. Startup text uses proportional ink bounds and pill focus outlines without changing the public ABI.

<!-- POSTLAIN-INVENTORY:START -->
<!-- Generated file/directory names only; descriptions above are human-authored. -->
- `COMPOSITION_RULES.md`
- `abi/`
- `sdk/`
- `src/`
- `tests/`
<!-- POSTLAIN-INVENTORY:END -->
