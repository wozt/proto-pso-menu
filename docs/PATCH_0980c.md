# 0980c — Interface refinement
- 6 × 3 grid, up to 16 pages. Legacy explicit four-column positions migrate by page/row/column. New registry writes `# columns=6` to prevent repeated migration. Legacy sequential factory entries remain sequential.
- `pso_theme_depth` reduces remaining transparency by 20% each level for fill/track/inner. Launcher applies it to subpages and popup depth. Base opacity is unchanged.
- `pso_keyboard_place` searches disjoint below/above/right/left regions, selects largest fitting keyboard and anchors it next to the field. `pso_keyboard_should_open` supports automatic, always virtual, and physical input with manual virtual activation. The editor displays its transactional draft while the keyboard modal is open. Settings V3 stores input mode; V1/V2 default to automatic.
- Existing CRT/shaders unchanged. Visual verification of keyboard focus and layout remains necessary.
