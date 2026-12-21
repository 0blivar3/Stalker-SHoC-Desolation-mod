# Desolation R2 shader modernization

This branch contains the first integrated modernization pass for the Direct3D 9 / Shader Model 3.0 R2 shader set.

## Changes

- Replaced the old parallax-occlusion implementation in `r2/common.h` with a bounded Shader Model 3.0 implementation using `float2`, adaptive layer counts, and a bounded binary intersection refinement.
- Reworked SSAO sampling in `r2/common.h` to derive the screen-space texel footprint from `ddx/ddy`, avoiding the old hard-coded 1024x768 assumption. Added guards for near-zero sample distances and weight sums.
- Removed the restricted third-party Cook-Torrance implementation from the `USE_F32` branch of `r2/lmodel.h`. The Float32-compatible path now uses the engine's existing material lookup texture, preserving the established X-Ray material workflow. It is a compatibility fallback, not a Cook-Torrance replacement.
- Preserved the original non-`USE_F32` X-Ray lighting implementation.
- Removed an unused tangent reconstruction (`tan(normal)`) from `r2/accum_base.ps`; the compatibility function still receives the normal vector.
- Replaced the water reflection's view/reflection-vector dot product with a view-angle Schlick Fresnel approximation in `r2/water.ps`.
- Reorganized `r2/SkyGRAPHICS_options.cfg` and replaced the garbled comments with readable option documentation. Existing feature defaults were retained.

## Important compatibility notes

- The target remains the existing X-Ray R2 shader pipeline and Shader Model 3.0. No DX11/DX12-only features were introduced.
- `PARALLAX_OCCLUSION` and `SUN_SHAFTS` remain enabled by default. SSAO, DoF, improved motion blur, and `USE_F32` remain disabled by default.
- The new SSAO texel footprint assumes the input texture coordinates map to the full screen render target, as in the existing R2 post-process path.
- The `USE_F32` path no longer provides the former third-party Cook-Torrance appearance. It is now a license-safe material-LUT fallback and requires visual tuning if enabled.

## Required validation before merging

1. Compile the shader set with the engine's actual shader compiler for the normal R2 path.
2. Compile the `USE_F32` variants separately.
3. Test POM on flat, steep-angle, tiled, and alpha-height materials; check for UV swimming and edge artifacts.
4. Test SSAO at 1280x720, 1920x1080, and 2560x1440, including indoor and outdoor scenes.
5. Test water at head-on and grazing view angles and under multiple weather conditions.
6. Compare frame time and GPU load against the original shader set.

This document records source-level changes only. It does not claim that the shaders have been compiled or validated in-game.
