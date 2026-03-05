# ProjectAirSim Multi-Buffer Build Notes

Date: 2026-03-05
Branch: `feat/multibuffer-gbuffer-refactor`

## Attempt 1

- Command: `build.cmd blocks_development`
- Workdir: `E:/ProjectAirSim/.worktrees/multibuffer-gbuffer-refactor`
- Result: FAIL
- Error summary: Build script exited early with: `You need to run this command from x64 Native Tools Command Prompt for VS 2019 or VS 2022.`
- Next action: Re-run the same command from a VS x64 Native Tools shell, then continue runtime validation checklist.

## Baseline commit context (`git log --oneline -8`)

- `15bcd70` docs: add multibuffer refactor session handoff
- `f12aafd` docs: add multibuffer validation checklist
- `d64696c` refactor: wire camera tick to multibuffer callback capture path
- `9069e26` refactor: decouple image readback from capture components
- `c272620` feat: add gbuffer extraction shader and render-thread capture flow
- `1fe1b80` feat: add multibuffer source mapping types
- `3989dc3` chore: ignore local worktrees directory
- `77cf7b7` docs: add multibuffer gbuffer capture design

## Attempt 2

- Date: 2026-03-05
- Command: `build.cmd blocks_development` (from VS 2022 Professional x64 DevCmd)
- Workdir: `E:/ProjectAirSim/.worktrees/multibuffer-gbuffer-refactor`
- Result: FAIL (link stage)
- Error summary:
  - Compile phase reached `UnrealCamera.cpp` and multibuffer sources successfully.
  - Final link of `Blocks.exe` failed with unresolved CRT/STL symbols (`_Thrd_sleep_for`, `__std_*`, `_Cnd_timedwait_for_unchecked`, etc.).
- Next action:
  - Treat as toolchain/runtime mismatch between prebuilt/static libs and the current UE/MSVC toolset.
  - Continue checklist progression with explicit `BLOCKED` runtime items until linker/toolchain issue is resolved.

## Attempt 3

- Date: 2026-03-05
- Command: `build.cmd blocks_development` (re-run after multibuffer callback-isolation and depth-derived float-output fixes)
- Workdir: `E:/ProjectAirSim/.worktrees/multibuffer-gbuffer-refactor`
- Result: FAIL (same link-stage blocker)
- Error summary:
  - No new compile regressions from the latest multibuffer changes.
  - Failure remains the same unresolved CRT/STL symbol set at final link.
- Next action:
  - Keep current code checkpoint as validated-at-compile-level for touched files.
  - Defer runtime launch validation (Task 5/6) until link environment is repaired.
