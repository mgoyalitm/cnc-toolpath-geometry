# CNC Toolpath Geometry

A small C++ project exploring 2D cutter compensation and geometric offsets using OpenCascade.

The idea is simple: define a part profile using JSON, construct the geometry, generate tool-centre offset profiles for different cutter radii, and visualize the results.

## Preview

![CNC Toolpath Geometry Preview](output/test.svg)

The preview compares three geometry variants:

- **Gray dashed:** Original geometry
- **Cyan:** R5 offset
- **Green:** R8 offset

[Open SVG preview](output/test.svg)

## Project Structure

```text
├── include/          # Header files
│   └── nlohmann/     # JSON library
├── src/              # C++ implementation
├── input/            # Input geometry definitions
├── output/           # Generated JSON and SVG files
├── CMakeLists.txt
├── CMakePresets.json
├── vcpkg.json
└── README.md
```

## Input

The geometry definition is located at:

`input/task_spec.json`

It describes the outer profile and pocket, including features such as:

- Base circle
- Flat section
- Bottom notch
- Corner fillets
- Pocket and slot

You can modify the JSON file to experiment with different geometry definitions.

## Output

All generated files are placed in the `output/` directory.

| File | Description |
|---|---|
| `outer_R5.json` | Outer profile offset by 5 |
| `outer_R8.json` | Outer profile offset by 8 |
| `pocket_R5.json` | Pocket profile offset by 5 |
| `pocket_R8.json` | Pocket profile offset by 8 |
| `test.svg` | Visual comparison of the generated profiles |

The JSON files contain the generated geometry as line and circular arc sections.

## Dependencies

- **C++20** – Programming language standard.
- **OpenCascade** – Geometric modelling, Boolean operations, fillets and offsets.
- **nlohmann/json** – JSON parsing (header files included under `include/`).
- **CMake** – Build system.
- **vcpkg** – Dependency management.

## Build and Run

Make sure CMake, a C++20-compatible compiler, vcpkg and OpenCascade are available.

Configure and build:

```bash
cmake -S . -B build
cmake --build build --config Release
```

Run the executable from the project root directory so that the relative `input/` and `output/` paths resolve correctly.

Generated files will appear in `output/`.

## Notes

This is an experimental implementation built as a practical exercise in computational geometry.

The focus is on exploring geometric operations, understanding offset behaviour, and maintaining control over the underlying geometry rather than building a general-purpose CAM application.