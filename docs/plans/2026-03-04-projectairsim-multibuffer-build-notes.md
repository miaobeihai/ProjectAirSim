# ProjectAirSim Multi-Buffer Build Notes

Date: 2026-03-04 19:15:11 +08:00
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
