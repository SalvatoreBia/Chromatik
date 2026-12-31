# Chromatik

Chromatik is a command-line tool for applying basic image filters with Kokkos.

## Features

- Reads PNG and JPG (i.e. both `.jpg` and `.jpeg`) images.
- Converts color images to grayscale.
- Adjusts brightness and contrast, clamping values to the range `-100` to `100`.
- Applies a negative filter, a 3x3 blur, or a sharpening filter.
- Can combine filters sequentially, in this order: grayscale, brightness, contrast, blur, sharpen, then negative.
- Saves images as PNG or JPG. Filters preserve the alpha channel when present.

## Requirements

- A C++23 compiler
- CMake 3.20 or later
- Kokkos
- CLI11

Kokkos and CLI11 must be available through their CMake package configurations.

## Build

From the project directory, run:

```sh
make cli
```

The `cli` executable is created in the project root.

## Usage

```sh
./cli --file image.png --gray-scale --blur
./cli --file photo.jpg --output results/ --sharpen
```

By default, the output is named `chromatik-output` with the input image's extension. `--output` accepts a file path or an existing directory or a path ending in `/`. The `--over-write` option overwrites the input image and ignores `--output`.

Run `./cli --help` to see all available options.
