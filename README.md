# VisualScript

Visual Form designer and Python Scripting IDE environment built on [Ultimate++](https://www.ultimatepp.org/), [BazaarCore](https://github.com/OuluBSD/BazaarCore), and [SoftScript](https://github.com/OuluBSD/SoftScript).

## Overview

VisualScript provides a complete declarative UI design and scripting stack:
- **`uppsrc/Form`**: Non-GUI common form data structures (`Common/`), layout definition, container handling, XML/INI serialization, and sample form definitions (`Examples/`).
- **`uppsrc/FormEditor`**: Visual form designer application featuring dockable layout panels, property inspectors, interactive editing, and CLI layout preview dumping (`--dump-form-preview <file.form>`).
- **`uppsrc/ScriptIDE`**: Spyder-style Python IDE integrating the internal ByteVM interpreter, FormEditor, syntax highlighting code editor, dockable panes, plugin architecture, and game runtime targets.

## Packages & Directory Structure

```
VisualScript/
├── uppsrc/
│   ├── Form/                  # Form core & runtime layout manager
│   │   ├── Common/            # Headless XMLConfig, IniConfig, FormObject, FormLayout
│   │   ├── Examples/          # Sample .form and compressed .fz definitions
│   │   ├── Form.hpp/.cpp      # Form widget with zoom & anchor management
│   │   └── Container.hpp      # Form subcontainer hosting
│   ├── FormEditor/            # Visual Form designer application
│   │   ├── FormEdit.*         # Main editor widget & canvas
│   │   ├── FormView*          # View actions, bars, drawing, input, positioning
│   │   ├── FormProperties.*   # Property inspector panel
│   │   └── main.cpp           # Editor GUI entrypoint & headless preview dumper
│   └── ScriptIDE/             # Python IDE using ByteVM & FormEditor
│       ├── PythonIDE.*        # Main IDE window & layout
│       ├── PythonConsole.*    # ByteVM interactive console
│       ├── PluginManager.*    # Extensible plugin architecture
│       └── VideoRecord/       # Video recording plugin
└── tests/
    ├── FormCheck/             # Headless gate check for Form/Common & anchor resolution
    └── FormEditorCheck/       # Headless verification of sample forms & Lay1 zoom math
```

## Building with UppBuilder

VisualScript builds seamlessly across platforms using [UppBuilder](https://github.com/OuluBSD/UppBuilder) with BazaarCore and VFS assemblies:

```bash
# Build & run FormCheck gate
uppbuilder tests/FormCheck -m CLANG --bazaarcore /path/to/BazaarCore --vfs /path/to/VFS -v
./bin/FormCheck

# Build & run FormEditorCheck gate
uppbuilder tests/FormEditorCheck -m CLANG --bazaarcore /path/to/BazaarCore --vfs /path/to/VFS -v
./bin/FormEditorCheck

# Build FormEditor
uppbuilder uppsrc/FormEditor -m CLANG --bazaarcore /path/to/BazaarCore --vfs /path/to/VFS -v
./bin/FormEditor --dump-form-preview uppsrc/Form/Examples/HelloWorld.form
```

## Continuous Integration

The GitHub Actions CI matrix verifies:
- Ubuntu (Clang)
- Ubuntu (GCC)
- macOS (Clang)
- Windows (MSVC)

## License

MIT License. See [LICENSE](LICENSE) for details.
