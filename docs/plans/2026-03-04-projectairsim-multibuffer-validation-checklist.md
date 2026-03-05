# ProjectAirSim Multi-Buffer Validation Checklist

Date: 2026-03-05  
Branch: `feat/multibuffer-gbuffer-refactor`

## 1. Build and launch

- [ ] Build plugin and Blocks target from the current branch. (2026-03-05: BLOCKED at final link. Compile reaches `UnrealCamera.cpp`/multibuffer sources, but `Blocks.exe` link fails with unresolved CRT/STL symbols.)
- [ ] Launch simulation with one robot and one camera with all image types enabled. (2026-03-05: BLOCKED by link failure of `Blocks.exe`)
- [ ] Confirm no startup shader compilation errors for `GBufferExtract.usf`. (2026-03-05: BLOCKED by launch gate)

## 2. Output coverage

- [ ] `kScene` returns valid non-empty frames. (2026-03-05: BLOCKED by launch gate)
- [ ] `kDepthPerspective` returns float depth output. (2026-03-05: BLOCKED by launch gate)
- [ ] `kDepthPlanar` returns valid output (document if currently same as perspective depth). (2026-03-05: BLOCKED by launch gate)
- [ ] `kSegmentation` returns non-empty output (document expected ID encoding). (2026-03-05: BLOCKED by launch gate)
- [ ] `kSurfaceNormals` returns non-empty output. (2026-03-05: BLOCKED by launch gate)
- [ ] `kDepthVis` returns non-empty output. (2026-03-05: PARTIAL - code path now derives grayscale from scene depth and aligns float output to normalized grayscale; runtime not yet observed)
- [ ] `kDisparityNormalized` returns non-empty output. (2026-03-05: PARTIAL - code path now derives normalized disparity from scene depth and aligns float output; runtime not yet observed)

## 3. Dimensional and format checks

- [ ] Width/height of each image matches configured capture settings. (2026-03-05: BLOCKED by launch gate)
- [ ] Float image requests return float payloads where expected. (2026-03-05: PARTIAL - `kDepthVis`/`kDisparityNormalized` float payload conversion updated; runtime check pending)
- [ ] Compressed image requests return non-empty compressed bytes. (2026-03-05: BLOCKED by launch gate)

## 4. Capture cadence and ordering

- [ ] Consecutive responses have monotonic timestamps. (2026-03-05: BLOCKED by launch gate)
- [ ] No queue starvation under high-frequency requests. (2026-03-05: BLOCKED by launch gate)
- [ ] No deadlock on shutdown while `bCapturePending` is true. (2026-03-05: BLOCKED by launch gate)

## 5. Multi-camera behavior

- [ ] Two cameras can capture concurrently without cross-contamination of outputs. (2026-03-05: PARTIAL - global callback window now serialized with `FCriticalSection` and callback removal fenced; runtime scenario pending)
- [ ] Scene capture callback add/remove does not leak into unrelated captures. (2026-03-05: PARTIAL - callback registration/removal made scoped + fenced in `CaptureSceneToMultiBuffer`; runtime scenario pending)

## 6. Rendering mode behavior

- [ ] Deferred path produces expected GBuffer-derived channels. (2026-03-05: BLOCKED by launch gate)
- [ ] Forward shading mode is tested and any unsupported channels are documented. (2026-03-05: PARTIAL - UE5.4 lidar extension path explicitly disabled; full forward-mode camera validation pending runtime)

## 7. Performance spot-check

- [ ] Compare GPU frame time against baseline in a fixed scene. (2026-03-05: BLOCKED by launch gate)
- [ ] Record improvement/regression with image types: scene+depth+seg+normal. (2026-03-05: BLOCKED by launch gate)

## 8. Known limitations (fill during testing)

- [ ] Depth planar conversion parity gap: pending runtime parity confirmation against legacy material path.
- [ ] Disparity normalization parity gap: code-level derivation added; runtime/ground-truth parity still pending.
- [ ] Segmentation encoding parity gap: pending runtime confirmation of stencil ID semantics.
- [ ] Other: build environment currently blocked at `Blocks.exe` link (CRT/STL unresolved symbols).
