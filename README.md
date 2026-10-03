# Edulcni

Edulcni instruments C++17 algorithm code and turns its state into navigable
visualization frames. The same C++ viewer runs natively through
[Engine](https://github.com/KiK0S/engine) and in the browser through
WebAssembly.

The public example gallery is generated from the canonical runnable examples in
[Algo](https://github.com/KiK0S/algo):

**[Open the Edulcni examples](https://kik0s.github.io/edulcni/)**

## Install for Xeppelin

Download the archive for your operating system and architecture from the
[latest GitHub Release](https://github.com/KiK0S/edulcni/releases/latest) and
extract it. The archive is already arranged as an Edulcni root:

```text
edulcni-vX.Y.Z-<platform>-<architecture>/
├── include/edulcni/
├── lib/libedulcni.a
└── out/edulcni-viewer
```

Pass that directory to Xeppelin:

```sh
xeppelin edulcni A --edulcni-root /path/to/edulcni-vX.Y.Z-platform-architecture
```

The native viewer requires SDL2. Install it with `apt install libsdl2-2.0-0`
on Debian-based Linux distributions or `brew install sdl2` on macOS.

## Capabilities

- Indexed arrays, grids, and matrices
- Graphs, trees, queues, sets, masks, segment trees, and scalar values
- Adaptive geometry with scale-aware axes, lines, points, polygons, and
  directed half-plane boundaries
- Automatic widget layout, focus states, anchors, tooltips, and tracked
  pointers
- Frame navigation, playback, pan, zoom, responsive layout, and source browsing
- Exact source file, line, and expression metadata for steps and widgets
- Authenticated native live streaming and portable offline recordings
- No-op instrumentation in ordinary competitive-programming builds

## Build

Clone Edulcni and the public Engine repository next to one another:

```bash
git clone https://github.com/KiK0S/engine.git
git clone https://github.com/KiK0S/edulcni.git
cd edulcni
```

Build the C++ producer library and native viewer:

```bash
make mvp
```

`ENGINE_ROOT` defaults to `../engine` and may be overridden:

```bash
make viewer ENGINE_ROOT=/path/to/engine
```

Native Engine builds require CMake, SDL2, OpenGL/OpenGL ES development files,
and a C++20 compiler. Instrumented solutions themselves require C++17.

## Instrument a solution

The bootstrap header makes `EDULCNI_VIS` and `EDULCNI_STEP` active:

```bash
g++ -std=c++17 -DEDULCNI_ENABLED=1 \
  -include edulcni/bootstrap.hpp \
  -I/path/to/edulcni/include solution.cpp \
  -L/path/to/edulcni/lib -ledulcni -pthread \
  -o solution
```

Templates use the live adapters:

```cpp
EDULCNI_VIS(edulcni::live::array("bfs.distance", distance));
EDULCNI_VIS(edulcni::live::graph("bfs.graph", graph));
EDULCNI_STEP("BFS discovers a vertex");
```

Without `EDULCNI_ENABLED`, generated Algo snippets provide no-op fallbacks and
need neither Edulcni headers nor its library.

## Native live mode

Xeppelin handles this orchestration through `xeppelin edulcni`. The underlying
contract is:

```bash
edulcni-viewer --listen 127.0.0.1 --port 0 --token TOKEN
# EDULCNI_READY <selected-port>

EDULCNI_HOST=127.0.0.1 \
EDULCNI_PORT=<selected-port> \
EDULCNI_TOKEN=TOKEN \
./solution
```

The viewer remains open after the producer exits. Use Left/Right to navigate,
Space to play or pause, Home/End to jump, drag to pan, the wheel to zoom or
scroll source, and `0` to restore the fitted view.

## Offline recordings

The producer can write the same framed protocol to a portable recording:

```bash
EDULCNI_RECORDING=bfs.edulcni ./solution
edulcni-viewer --recording bfs.edulcni
```

A recording contains display frames, widget metadata, interaction regions, and
the referenced source documents. The browser gallery loads these recordings
into the Engine-backed Wasm viewer, so native and Pages rendering do not have
separate visualization implementations.

### Export frames and animations

The native viewer can render a recording without opening its interactive
window. Export a PNG sequence directly:

```bash
edulcni-viewer --recording bfs.edulcni \
  --frames-dir bfs-frames \
  --canvas-only \
  --padding 24 \
  --range 1:8
```

GIF and MP4 export use `ffmpeg` when it is available on `PATH`:

```bash
edulcni-viewer --recording bfs.edulcni \
  --export bfs.gif \
  --canvas-only \
  --no-labels \
  --frame-duration 800 \
  --hold-last 1200
```

With `--canvas-only --padding PX`, the output dimensions are cropped to the
union of the selected frames' content bounds plus the requested padding. This
keeps animation dimensions and object placement stable. Without `--padding`,
`--width` and `--height` control the fixed output size. `--range` is one-based
and inclusive. `--no-labels` removes all text primitives from the visualization;
cropped bounds ignore them as well. Existing frames and animation outputs are
not overwritten.

## Build the Pages gallery

With Emscripten active:

```bash
ALGO_ROOT=../algo make recorded-gallery
```

This builds one generic Wasm viewer, compiles and runs every supported Algo
example natively, records its frames and source, and assembles `portfolio/`.

## Checks

```bash
make check-producer
make check-bootstrap
make check-layout
make check-layout-sanitized
make check-recording
make check-viewer-layout
```

## License

Edulcni is released under the MIT License.

### Histograms and candidate indices

`live::histogram(id, heights)` draws contiguous, unit-width bars with height labels
and zero-based indices. Heights must be finite and nonnegative. Bars use a shared
vertical scale and existing rendering primitives for native/web viewers and recordings.

Apply decorations after updating the data, before calling `EDULCNI_STEP`:

```cpp
EDULCNI_VIS(edulcni::live::histogram("height", height));
EDULCNI_VIS(edulcni::live::array_underline("height", candidates));
EDULCNI_VIS(edulcni::live::histogram_rectangle("height", left + 1, right - 1, h));
EDULCNI_STEP("candidate rectangle");
```

`histogram_rectangle` draws a green outline and translucent fill from the baseline
up to `h`, over the inclusive index range. Invalid ranges, negative/nonfinite
heights, or rectangles taller than any covered bar throw `std::invalid_argument`.
Each histogram update clears the previous rectangle.

`array_underline(id, indices)` accepts an iterable range, STL stack, or STL queue of indices.
It replaces the blue underlines without changing element focus/highlights; indices
outside the data are ignored. It works on arrays and histograms. Data updates clear
underlines, so apply them after `array()` or `histogram()` on each relevant frame.
