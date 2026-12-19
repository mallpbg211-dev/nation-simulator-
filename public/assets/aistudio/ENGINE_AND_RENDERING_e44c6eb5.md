# Engine and Rendering (raylib, OpenGL ES 2.0)

## Baseline
raylib built with `GRAPHICS_API_OPENGL_ES2` for Android. The version is pinned in `ANDROID_BUILD_GUIDE.md` and must be verified by a real build. Do not use APIs that require ES 3.0 unless runtime-detected and optional.

## What Realistic Means on This Device
"Realistic" here means believable proportions, PBR-inspired baked textures, consistent lighting and atmosphere, not real-time PBR. Features unavailable or too costly on ES2 / GE8320 are listed as excluded.

| Feature | Decision |
|---|---|
| Lighting | One directional sun + ambient; vertex or simple per-pixel diffuse; baked AO in textures |
| Shadows | Blob/decal shadows for characters; baked shadows in static textures; real-time shadow maps excluded initially |
| Materials | Albedo texture (+ optional baked lightmap/AO channel); no normal maps in baseline |
| Instancing | Not available in the ES2 baseline: merge static meshes per chunk |
| Post-processing | Off by default (cost of render textures); optional vignette later |
| Fog | Linear fog in shader to hide the streaming edge |
| Sky | Gradient/cubemap-free sky dome with time-of-day color curve |
| Water | Flat plane, scrolling texture, vertex alpha |
| Skinning | CPU skinning provided by raylib on ES2; limit skinned meshes (see budgets) |
| Shaders | GLSL ES 1.00 (`#version 100`), `precision mediump float;` |
| Anti-aliasing | Off; rely on resolution and texture filtering |

## Render Pipeline (per frame)
1. Update camera and compute frustum.
2. Collect visible chunks; per chunk pick LOD by distance.
3. Draw sky (depth off), terrain, static merged meshes (opaque, front-to-back), characters, alpha-tested foliage, transparent (back-to-front), particles.
4. UI pass (2D, landscape-scaled).

## Culling and LOD
- Frustum culling on chunk and building bounding boxes (CPU, cheap AABB test).
- LOD0 (<= 40 m), LOD1 (40 to 100 m), LOD2/silhouette (100 m to ring edge). Distances tunable.
- Occlusion culling: not in baseline.

## Draw-Call and Memory Management
- Atlas textures per category (buildings, props, terrain); minimal texture switches.
- Shared materials; avoid per-object shader changes.
- GPU resources created on the main thread; resources released when chunks unload (pool, don't thrash).
- Handle Android lifecycle: on context loss/resume, reload GPU resources (raylib Android activity lifecycle must be tested; see `ANDROID_BUILD_GUIDE.md`).

## Model Formats (verify against pinned raylib version)

| Format | raylib support (expected) | Use |
|---|---|---|
| glTF/GLB | Yes (models, skeletal animation) | Preferred static and animated models; verify skinning limits |
| IQM | Yes (models + animation) | Fallback for characters |
| OBJ | Yes (static only) | Prototyping |
| M3D / VOX | Yes | Not planned |
The pipeline must run a loader test with every format in Phase 1 or 2 before bulk asset production.

## Textures
Max 1024x1024 for characters/buildings, 2048x2048 only for atlases that justify it. PNG source; runtime compression: ETC1 is the ES2-safe compressed format (no alpha; ETC2 needs ES3); alpha handled by separate mask or uncompressed small textures. Mipmaps on, trilinear where cheap. See `ASSET_PIPELINE.md`.

## UI Rendering
2D layer over the 3D scene; fonts via raylib font loading; scale by a single UI scale factor from DPI and a reference resolution of 1600x720 (landscape). Safe-area insets respected (notch/rounded corners).

## Debug Tools
FPS/frame-time graph, draw-call and triangle counters, memory counters, chunk visualization, toggled by a hidden 3-finger tap or debug build only.

## Unresolved
Render scale option via render texture (cost on GE8320, U-18); optional lightmaps (U-19); verify raylib batching limits on device.
