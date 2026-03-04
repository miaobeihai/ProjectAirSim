# ProjectAirSim Multi-Buffer Validation Checklist

Date: 2026-03-04  
Branch: `feat/multibuffer-gbuffer-refactor`

## 1. Build and launch

- [ ] Build plugin and Blocks target from the current branch. (2026-03-04: BLOCKED - `build.cmd blocks_development` run from regular shell failed; requires VS x64 Native Tools Command Prompt.)
- [ ] Launch simulation with one robot and one camera with all image types enabled. (Blocked by build gate)
- [ ] Confirm no startup shader compilation errors for `GBufferExtract.usf`. (Blocked by launch)

## 2. Output coverage

- [ ] `kScene` returns valid non-empty frames.
- [ ] `kDepthPerspective` returns float depth output.
- [ ] `kDepthPlanar` returns valid output (document if currently same as perspective depth).
- [ ] `kSegmentation` returns non-empty output (document expected ID encoding).
- [ ] `kSurfaceNormals` returns non-empty output.
- [ ] `kDepthVis` returns non-empty output.
- [ ] `kDisparityNormalized` returns non-empty output.

## 3. Dimensional and format checks

- [ ] Width/height of each image matches configured capture settings.
- [ ] Float image requests return float payloads where expected.
- [ ] Compressed image requests return non-empty compressed bytes.

## 4. Capture cadence and ordering

- [ ] Consecutive responses have monotonic timestamps.
- [ ] No queue starvation under high-frequency requests.
- [ ] No deadlock on shutdown while `bCapturePending` is true.

## 5. Multi-camera behavior

- [ ] Two cameras can capture concurrently without cross-contamination of outputs.
- [ ] Scene capture callback add/remove does not leak into unrelated captures.

## 6. Rendering mode behavior

- [ ] Deferred path produces expected GBuffer-derived channels.
- [ ] Forward shading mode is tested and any unsupported channels are documented.

## 7. Performance spot-check

- [ ] Compare GPU frame time against baseline in a fixed scene.
- [ ] Record improvement/regression with image types: scene+depth+seg+normal.

## 8. Known limitations (fill during testing)

- [ ] Depth planar conversion parity gap:
- [ ] Disparity normalization parity gap:
- [ ] Segmentation encoding parity gap:
- [ ] Other:
