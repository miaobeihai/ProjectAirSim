# ProjectAirSim MultiBuffer Refactor Implementation Plan

> **For Claude:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task.

**Goal:** Complete the MultiBuffer GBuffer refactor to a verifiable state with clean compile evidence and a filled validation checklist.

**Architecture:** Keep the single-capture + render-thread extraction callback design, harden callback lifecycle, and close parity gaps for depth-derived outputs. Execute in phases: build gate, code hardening, runtime validation.

**Tech Stack:** C++ (UE plugin), UE Render Graph/Renderer callbacks, HLSL (`.usf`), ProjectAirSim camera pipeline, Git.

---

### Task 1: Baseline and Build-Gate Reproduction

**Files:**
- Modify: `docs/plans/2026-03-04-projectairsim-multibuffer-validation-checklist.md`
- Create: `docs/plans/2026-03-04-projectairsim-multibuffer-build-notes.md`

**Step 1: Capture branch/commit context**
Run: `git -C E:/ProjectAirSim/.worktrees/multibuffer-gbuffer-refactor log --oneline -8`
Expected: head plus multibuffer history.

**Step 2: Re-run build gate**
Run: `build.cmd blocks_development`
Expected: pass or deterministic environment/toolchain failure.

**Step 3: Record build evidence**
Create `build-notes.md` with:
```text
Date:
Command:
Result: PASS|FAIL
Error summary:
Next action:
```

**Step 4: Update checklist build section with evidence notes**

**Step 5: Commit**
```bash
git add docs/plans/2026-03-04-projectairsim-multibuffer-build-notes.md docs/plans/2026-03-04-projectairsim-multibuffer-validation-checklist.md
git commit -m "docs: record multibuffer build gate status"
```

### Task 2: Dedupe MultiBuffer Target Extraction

**Files:**
- Modify: `unreal/Blocks/Plugins/ProjectAirSim/Source/ProjectAirSim/Private/Sensors/UnrealCamera.cpp`
- Test: `unreal/Blocks/Plugins/ProjectAirSim/Source/ProjectAirSim/Private/Sensors/Tests/MultiBufferTypesTest.cpp`

**Step 1: Add failing test for duplicate `EGBufferCaptureSource` emission contract**

**Step 2: Run test and verify failure**
Run: `build.cmd blocks_development_tests`
Expected: failure before fix.

**Step 3: Minimal fix in `BuildMultiBufferTargetsFromEnabledTypes()`**
```cpp
if (!SeenSources.Contains(Source)) {
  SeenSources.Add(Source);
  Targets.Add(TPair<EGBufferCaptureSource, FTextureRenderTargetResource*>(Source, Resource));
}
```

**Step 4: Re-run tests/build**
Run: `build.cmd blocks_development_tests`
Expected: new test passes.

**Step 5: Commit**
```bash
git add unreal/Blocks/Plugins/ProjectAirSim/Source/ProjectAirSim/Private/Sensors/UnrealCamera.cpp unreal/Blocks/Plugins/ProjectAirSim/Source/ProjectAirSim/Private/Sensors/Tests/MultiBufferTypesTest.cpp
git commit -m "fix: dedupe multibuffer targets by capture source"
```

### Task 3: Remove Placeholder Render Entry Point

**Files:**
- Modify: `unreal/Blocks/Plugins/ProjectAirSim/Source/ProjectAirSim/Private/Sensors/MultiBuffer/MultiBufferSceneCapture.cpp`
- Modify: `unreal/Blocks/Plugins/ProjectAirSim/Source/ProjectAirSim/Private/Sensors/MultiBuffer/MultiBufferSceneCapture.h`

**Step 1: Remove dead declaration and empty definition of `RenderSceneCaptureDeferred_RenderThread(...)`**

**Step 2: Build plugin target**
Run: `build.cmd blocks_development`
Expected: compile success.

**Step 3: Commit**
```bash
git add unreal/Blocks/Plugins/ProjectAirSim/Source/ProjectAirSim/Private/Sensors/MultiBuffer/MultiBufferSceneCapture.cpp unreal/Blocks/Plugins/ProjectAirSim/Source/ProjectAirSim/Private/Sensors/MultiBuffer/MultiBufferSceneCapture.h
git commit -m "refactor: remove placeholder multibuffer render entrypoint"
```

### Task 4: Depth-Derived Output Parity

**Files:**
- Modify: `unreal/Blocks/Plugins/ProjectAirSim/Source/ProjectAirSim/Private/Sensors/MultiBuffer/MultiBufferTypes.cpp`
- Modify: `unreal/Blocks/Plugins/ProjectAirSim/Source/ProjectAirSim/Private/Sensors/UnrealCamera.cpp`
- Modify: `unreal/Blocks/Plugins/ProjectAirSim/Source/ProjectAirSim/Private/Sensors/Tests/MultiBufferTypesTest.cpp`

**Step 1: Extend failing tests for `kDepthVis` and `kDisparityNormalized` semantics**

**Step 2: Implement minimal parity behavior and comments for current equivalence to scene depth where applicable**

**Step 3: Re-run tests/build**
Run:
- `build.cmd blocks_development_tests`
- `build.cmd blocks_development`

**Step 4: Commit**
```bash
git add unreal/Blocks/Plugins/ProjectAirSim/Source/ProjectAirSim/Private/Sensors/MultiBuffer/MultiBufferTypes.cpp unreal/Blocks/Plugins/ProjectAirSim/Source/ProjectAirSim/Private/Sensors/UnrealCamera.cpp unreal/Blocks/Plugins/ProjectAirSim/Source/ProjectAirSim/Private/Sensors/Tests/MultiBufferTypesTest.cpp
git commit -m "feat: align depth-derived multibuffer output parity"
```

### Task 5: Single-Camera Validation Sweep

**Files:**
- Modify: `docs/plans/2026-03-04-projectairsim-multibuffer-validation-checklist.md`
- Modify: `docs/plans/2026-03-04-projectairsim-multibuffer-build-notes.md`

**Step 1: Launch one-robot one-camera with all image types enabled**

**Step 2: Validate output coverage/dimensions/formats/cadence**

**Step 3: Mark checklist with PASS/FAIL/N/A and one-line evidence**

**Step 4: Commit**
```bash
git add docs/plans/2026-03-04-projectairsim-multibuffer-validation-checklist.md docs/plans/2026-03-04-projectairsim-multibuffer-build-notes.md
git commit -m "docs: record single-camera multibuffer validation"
```

### Task 6: Multi-Camera Isolation and Forward-Mode Validation

**Files:**
- Modify: `docs/plans/2026-03-04-projectairsim-multibuffer-validation-checklist.md`
- Modify: `docs/plans/2026-03-04-projectairsim-multibuffer-build-notes.md`
- Modify (if needed): `unreal/Blocks/Plugins/ProjectAirSim/Source/ProjectAirSim/Private/Sensors/MultiBuffer/MultiBufferSceneCapture.cpp`

**Step 1: Run two-camera concurrency scenario; verify no cross-contamination**

**Step 2: Run forward shading scenario; document degraded channels**

**Step 3: Patch callback isolation only if needed**

**Step 4: Commit**
```bash
git add docs/plans/2026-03-04-projectairsim-multibuffer-validation-checklist.md docs/plans/2026-03-04-projectairsim-multibuffer-build-notes.md unreal/Blocks/Plugins/ProjectAirSim/Source/ProjectAirSim/Private/Sensors/MultiBuffer/MultiBufferSceneCapture.cpp
git commit -m "fix: validate and harden multibuffer callback isolation"
```

### Task 7: Final Verification and Handoff Update

**Files:**
- Modify: `docs/plans/2026-03-04-projectairsim-multibuffer-session-handoff.md`

**Step 1: Run all final verification commands fresh**

**Step 2: Ensure checklist lines all have explicit status/evidence**

**Step 3: Update handoff with Done/Not Done/Risks**

**Step 4: Commit**
```bash
git add docs/plans/2026-03-04-projectairsim-multibuffer-session-handoff.md docs/plans/2026-03-04-projectairsim-multibuffer-validation-checklist.md docs/plans/2026-03-04-projectairsim-multibuffer-build-notes.md
git commit -m "docs: finalize multibuffer handoff with verification evidence"
```
