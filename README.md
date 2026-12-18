# SHared Memory

SHared Memory is a small project created to explore the shared memory mechanism in Linux. It launches two processes that compute and render the Mandelbrot set using orbit perturbation. The first computes the reference orbit, while the second receives it and renders the set.

## Features

- Uses **SHARED** 🤯 memory.
- Uses arbitrary-precision arithmetic in the CPU process, allowing zooming down to a scale of `10^-299` complex units per pixel.
- (Almost) infinite zooming and panning.
- SDL3, Vulkan, and SPIR-V under the hood of the renderer.
- Renders the **MANDELBROT SET** (God, what else could we possibly need?)

## Demo

![Mandelbrot set screenshot 1](./assets/1.png)

![Mandelbrot set screenshot 2](./assets/2.png)

![Mandelbrot set screenshot 3](./assets/3.png)

## Installation

### Dependencies

Linux with a Vulkan-capable GPU and the appropriate Vulkan driver installed.

On Arch Linux:

```bash
sudo pacman -S --needed base-devel git sdl3 vulkan-icd-loader glslang gmp mpfr libmpc
```

### Build and run

```bash
git clone https://github.com/nukeboy76/shm.git
cd shm
make
make run-all
```

Alternatively, run the two processes separately from the project directory in two terminals:

```bash
make run-processor
```

```bash
make run-visualizer
```

### Controls

- **Mouse wheel** — zoom in or out towards the cursor.
- **Left or middle mouse button + drag** — pan.
- **Escape** — exit.
