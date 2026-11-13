# SpinningDonut

<img width="500" height="500" alt="image" src="https://github.com/user-attachments/assets/46d0de08-6744-432e-9296-a87b73d6c653" />

this image is 2000 characters wide, and 1000 characters long (Dimensions of 1000x1000)

## Description

A spinning 3D donut rendered in your terminal, written in C++ from scratch. There are no graphics libraries. The donut is a triangle mesh that gets rotated, projected, shaded, sorted, rasterized into a pixel buffer, and printed as colored text.

## Features

- Donut (torus) mesh generated from two radii and a vertex count
- Perspective projection with a configurable camera and field of view
- Per-triangle shading from a light source that orbits the donut
- Triangles sorted back to front, so nearer ones draw over farther ones
- Truecolor RGB output straight to the terminal
- Timing script for benchmarking

## Requirements

- A C++17 compiler (`g++`)
- `make`
- A terminal with truecolor (24-bit) support
- Linux, macOS, or WSL (developed on WSL Ubuntu)

## Build and Run

```bash
make          # build main.exe
make run      # build and run
make time     # build and run the timing script
make clean    # remove build artifacts
```

When the program starts, it asks you to resize your terminal to fit the display. Resize the window, then continue. To skip the prompt, pass `-t`:

```bash
./main.exe -t
```

## Project Structure

| File | Purpose |
| --- | --- |
| `main.cpp` | Setup and the main render loop |
| `donut.cpp` / `donut.hpp` | Donut point, index, and color generation; translation, rotation, and projection |
| `triangle.cpp` / `triangle.hpp` | Triangle buffer, depth sorting, lighting, and pixel buffer rasterization |
| `rgb.cpp` / `rgb.hpp` | RGB color type and helpers |
| `vector.cpp` / `vector.hpp` | `Vec2` and `Vec3` math |
| `controls.cpp` / `controls.hpp` | Terminal setup and teardown, resize prompt, drawing the buffer to the screen |
| `TimeDonut.sh` | Benchmark script |
| `makefile` | Build rules |

## How It Works

Each frame does the following:

1. Clear the pixel buffer to black.
2. Move the light source in a circle around the donut.
3. Rotate the donut points and translate them to the donut's center.
4. Project the 3D points onto the 2D screen using the camera.
5. Build a sorted list of visible triangles, with colors based on the light.
6. Rasterize the triangles into the pixel buffer.
7. Print the buffer to the terminal as colored characters.

## Configuration

The donut and camera settings are constants at the top of `main()` in `main.cpp`:

| Setting | Default | Description |
| --- | --- | --- |
| `nVertBig` | `40` | Segments around the main ring |
| `nVertSmall` | `20` | Segments around the tube |
| `rbig` | `0.2` | Radius of the ring |
| `rsmall` | `0.1` | Radius of the tube |
| `FOV` | `12` | Camera field of view |
| `donutCenter` | `(0, 0, 0.62)` | Position of the donut in space |

The number of points and triangles is calculated from `nVertBig` and `nVertSmall`, so changing those two values resizes everything else. Higher values give a smoother donut but cost more per frame.

The rotation speed is set by the time step `t += 0.01f` in the main loop.

## Notes

- The program hides the cursor and changes terminal settings while running, and restores them on exit.
- Rendering performance depends on your terminal emulator, and printing is often the slowest part. Use a fast terminal for best results.

## License

This project is licensed under the [MIT License](LICENSE).
