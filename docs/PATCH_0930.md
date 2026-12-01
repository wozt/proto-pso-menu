# Patch 0930 — reusable editor and advanced widget toolkit

Base commit: `61241ec719bb398ab2073404502a808fb5dd2563`.

## Implementation

- `pso_extra.h` / `extra.c`: caller-owned table, preorder tree, icon/thumbnail grid, scrollable log, accordion headers, RGB/HSV/alpha picker and strict hex parser, graphs (line and bars), gauge, VU meter, message/progress helpers, toast queue, POSIX file/directory selection.
- `widgets.c`: single-line selection/caret/scroll and IME drawing; multiline editor with explicit newlines and scrolling; numeric/search wrappers; complete Latin QWERTY/AZERTY keyboard letter rows and symbols; legacy widgets register focus rectangles and reserve directional actions.
- The demo exposes the additions through Widget Gallery > Advanced widgets. Use Up/Down to navigate among controls and Left/Right to select rows or items inside composite widgets. Mouse/wheel are also supported. Text editing uses host-routed SDL events; Escape ends editing. The numeric wrapper requires `pso_text_validate_number` in the host event route. File listing is read-only and bounded to 256 entries; it is not a sandbox and follows directory symlinks.
- Existing confirmation, information, warning and error messages use a host-owned modal page that replaces interactive controls. General deferred modal capture is not included.
- No new effect, shader or factory preset edits. The color picker edits a separate demo value.

## Validation

`meson test -C build --print-errorlogs` includes `advanced-widgets`. Build both GLES-enabled and GLES-disabled configurations. Run the existing smoke paths and manually verify focus, text, file browsing and all gallery pages. The patch-generation environment lacks the SDL development SDK; no native build success is asserted here. The Python patch checks exact source hashes and is idempotent.

## Still outstanding

General modal overlays, remote binding editor, arbitrary logical-canvas reflow, automatic focus reveal, richer numeric/search validation, transactional text/color dialogs and context menus, editable hexadecimal field, named preset import/export UI and application configuration, GLES overlay isolation, performance work, packaging examples, ARMv7, golden-image tests, licensing and actual target TV testing. Existing ROADMAP.md checkboxes are deliberately not marked complete on the basis of an unexecuted build.
