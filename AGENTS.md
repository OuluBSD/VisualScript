# AGENTS - VisualScript Repository Guide

## Scope
This guide applies to the `VisualScript` repository (`OuluBSD/VisualScript`).

## Architecture & Mission
VisualScript decouples the visual form editing and script IDE layers from monolithic U++ into an independent, modular repository.

### Key Packages
- `uppsrc/Form`:
  - `Common/`: Non-GUI common form data structures (`FormCommon`, `XMLConfig`, `IniConfig`, `FormObject`, `FormLayout`, `Macro`).
  - `Form.hpp/.cpp`: Top-level form widget, zoom management, and child control instantiation.
  - `Examples/`: Reference `.form` layouts.
- `uppsrc/FormEditor`:
  - GUI visual editor for `.form` files.
  - Supports `--dump-form-preview <file.form>` for automated verification.
- `uppsrc/ScriptIDE`:
  - Python IDE powered by ByteVM (from `SoftScript`), FormEditor, CodeEditor, Docking, Painter, and Terminal.
- `tests/FormCheck`:
  - Headless gate check verifying `Form/Common` data structures and `ResolveAnchorLayout` resolution.
- `tests/FormEditorCheck`:
  - Verification loading sample `.form` files from `Form/Examples` and verifying Lay1 anchor & zoom calculations.

## Build Policy
- Standard builds use `uppbuilder` with `--bazaarcore` and `--vfs`.
- All tests must pass with 100% success rate and zero memory leaks (`NoMemoryLeaksCheck = true;`).
