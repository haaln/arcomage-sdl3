# Building

## Dependencies

Linux is the currently supported platform. Windows is not supported yet.

All dependencies should automatically be downloaded if they are missing, but they are listed here for completeness.

 - SDL3
 - SDL3_image
 - SDL3_ttf
 - SDL3_mixer
 - libwebp

## Installation

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cd build && make -j4
```

Assets are resolved from the absolute source path configured at build time, so the binary does not have to be run from the build folder. `config.cfg` is still written to the current working directory.

## Development

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug && cd build && make -j4
```

Alternatively use the checked-in presets:

```
cmake --preset debug
cmake --build --preset debug
```

Run the core tests with:

```
cmake -S . -B build -DBUILD_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

### Language features

The game and platform layers are written in C11. C++ is only used for the
Dear ImGui debug UI and its SDL3 backend, because Dear ImGui is a C++ library.

- C11 (GNU extensions enabled for anonymous structs/unions)
- No templates
- No exceptions in first-party code
- No smart pointers
- No inheritance
- No virtual functions
- Judicious use of standard library

### Other

- This project follows the Python naming convention.
- Custom types are suffixes with `_t`.
- Types:
  - Suffixed with `_t`, e.g. `struct my_type_t`.
  - Macro functions are pascal case e.g. `MyMacroFunction`.
  - Macro constants use capitals and underscores e.g. `MY_MACRO_CONSTANT`.

### Tracy

If you enable the CMake option `USE_TRACY` you can connect a running game instance to a Tracy profiler, and inspect the performance of the game. Note that in doing so you disable the hot-reloading feature which is enabled by default.

### Configuration

See `config.cfg` file created when running the program.

There are some undocumented config options, but none of them hold much importance unless you are doing something specific.

- `height` - Last saved height
- `width` - Last saved width
- `coredump` - Whether to save coredumps in Debug mode.

### Console

Tilde/Grave key ` (~) ` by default.

- `help` - Print all registered commands.
- `quit` - Quit

