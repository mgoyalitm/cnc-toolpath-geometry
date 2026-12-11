# CNC Toolpath Geometry

A small C++ project exploring 2D cutter compensation and geometric offsets using OpenCascade.

The idea is to construct a part profile from JSON, generate tool-centre offset profiles for different cutter radii, and export the resulting geometry.

## Project Structure

```text
├── include/       # Header files
├── src/           # C++ implementation
├── input/         # Input geometry definition
├── output/        # Generated JSON and SVG files
├── vcpkg.json     # Dependency configuration
├── CMakeLists.txt
└── README.md
```

## Input

The geometry is defined in:

`input/task_spec.json`

It describes the outer profile and pocket, including the base circle, flat, notch, corner fillets and slot.

You can modify this file to experiment with different geometry definitions.

## Output

Generated files are placed in the `output/` directory:

- `outer_R5.json`
- `outer_R8.json`
- `pocket_R5.json`
- `pocket_R8.json`
- `test.svg`

The JSON files contain the generated tool-centre paths, represented using straight lines and circular arcs.

The SVG provides a visual comparison of the original geometry and the R5 and R8 offset profiles.

## Dependencies

- **C++20** – language standard.
- **OpenCascade** – geometric modelling, Boolean operations, fillets and offsets.
- **nlohmann/json** – parsing the input JSON (included under `include/`).
- **CMake** – build configuration.
- **vcpkg** – dependency management.

## Build and Run

Make sure OpenCascade is available through your vcpkg installation.

Configure and build using CMake:

```bash
cmake -S . -B build
cmake --build build --config Release
```

Run the generated executable from the project root so that the relative `input/` and `output/` paths resolve correctly.

## Notes

This is an experimental implementation built as a practical exercise in computational geometry. The focus is on understanding and controlling the geometry operations rather than building a general-purpose CAM application.
