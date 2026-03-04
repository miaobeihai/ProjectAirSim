# ProjectAirSim Sensor Multi-Buffer GBuffer Capture Design

**Date:** 2026-03-04  
**Scope:** `E:/ProjectAirSim/unreal/Blocks/Plugins/ProjectAirSim`

## 1. Background and Problem

The current Unreal sensor camera path creates one `USceneCaptureComponent2D` per image type (`kScene`, `kDepthPlanar`, `kDepthPerspective`, `kSegmentation`, `kDepthVis`, `kDisparityNormalized`, `kSurfaceNormals`) and triggers capture per type. This repeats scene rendering work and increases GPU cost as enabled image types grow.

Goal: render the scene once per capture cycle and extract multiple outputs from deferred GBuffer with cheap fullscreen passes.

## 2. Confirmed Decision

Use approach 2 (aggressive replacement): replace the multi-capture architecture with a single-render multi-buffer extraction pipeline.

## 3. Target Architecture

### 3.1 Core idea

Override/extend SceneCapture render flow so that on render thread we register a callback through `IRendererModule::GetResolvedSceneColorCallbacks()`. After deferred pipeline has produced GBuffer, run multiple fullscreen shader permutations to copy requested channels into independent render targets.

### 3.2 New/modified modules

- Add `MultiBuffer` subsystem in plugin sensor runtime.
- Add shader extraction path (`GBufferExtract.usf` + global shader C++ wrapper).
- Refactor `UUnrealCamera` internals to a single render path while keeping external API behavior.
- Keep readback and packing pipeline shape intact (`UnrealCameraRenderRequest`, `ImagePackingAsyncTask`) but switch texture source mapping.

### 3.3 Data model

- `EGBufferCaptureSource` enum (scene color, scene depth, device depth, normal, base color, custom stencil, etc).
- `FMultiBufferOutputTargets` map of source -> `UTextureRenderTarget2D`.

## 4. ImageType Mapping

- `kScene` -> SceneColor
- `kDepthPerspective` -> linear scene depth
- `kDepthPlanar` -> derived from scene depth + camera model
- `kSegmentation` -> custom stencil
- `kSurfaceNormals` -> GBuffer world normal
- `kDepthVis` -> depth visualization pass
- `kDisparityNormalized` -> depth-derived disparity pass

Notes:
- Deferred shading is required for GBuffer-only channels.
- Forward shading must degrade unavailable channels safely.

## 5. Render Thread Flow

1. Game thread gathers requested outputs and RT resources.
2. Enqueue render command with prepared `FSceneRenderer` and RT map.
3. Render thread registers resolved-scene-color callback.
4. Execute `SceneRenderer->Render(GraphBuilder)` once.
5. Callback executes `CopyGBufferToTargets(...)` with shader permutations.
6. Remove callback immediately after render to avoid cross-capture contamination.
7. Execute graph and end render thread flow.

## 6. Build and Shader Requirements

- Ensure module depends on `Renderer`, `RenderCore`, `RHI`.
- Keep/extend private include access to renderer internals.
- Register shader virtual path at module startup (`AddShaderSourceDirectoryMapping`).

## 7. Risk and Compatibility

- Per-image-type post-process divergence becomes constrained by single shared render view.
- Must guarantee callback add/remove pairing even on failure paths.
- Must keep existing API image semantics and timestamp ordering.

## 8. Validation Strategy

- Functional parity checks for all image types.
- Performance comparison before/after with same map/resolution/request set.
- Stability tests under subscription toggling and multiple cameras.
- Verify behavior under forward shading fallback.

## 9. Acceptance Criteria

- Scene rendered once per capture cycle.
- All required image types produced from one render + extraction passes.
- No regression in client API message format/timing.
- Documented fallback behavior for unsupported channels.
