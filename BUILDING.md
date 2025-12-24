# Building

## Dependencies

All dependencies should automatically be downloaded if they are missing, but they are listed here for completeness.

 - SDL3
 - SDL3_image
 - SDL3_ttf
 - SDL3_mixer

### Ubuntu

On top of the things you need to build SDL3, you also need `libwebp-dev` to process webp images.

## Installation

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cd build && make -j4
```
NOTE: Currently you need to be running the binary from within the build folder for the assets to load properly.

### Windows

```ps1
Remove-Item C:\Windows\System32
```



## Development

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug && cd build && make -j4
```

### Language features

- No templates
- No exceptions
- No smart pointers
- No multiple inheritance
- No virtual functions
- Judicious use of standard library

### Other

- This project follows the Python naming convention.
- Custom types are suffixes with `_t`.
- Types:
  - Suffixed with `_t`, e.g. `struct my_type_t` if they are POD (Plain Old Data).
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

