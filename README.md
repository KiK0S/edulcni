# Edulcni - Competitive Programming Visualization Framework

A modern C++ visualization framework designed for competitive programming and algorithm education. Edulcni enables you to create beautiful, interactive visualizations of your algorithms with minimal code changes.

## Features

### 🎯 **Dual Build Modes**
- **Static Mode**: Generate standalone HTML files with step-by-step algorithm visualization
- **Interactive Mode**: Real-time browser-based visualization with user interaction capabilities  
- **Shared Library**: Build as a shared library for easy integration into existing C++ projects

### 🧩 **Rich Widget System**
- **Grid/Matrix**: Indexed 2D visualizations for DP problems, game boards, and matrices
- **Array**: Indexed linear visualization for sorting and searching algorithms
- **Tree**: Binary tree and general tree structure visualization
- **Graph**: Graph traversal algorithms (DFS, BFS) with visual highlighting
- **Geometry**: Adaptive coordinate fitting, scale-aware grid ticks, lines, point
  sets, polygons, and directed half-plane boundaries
- **Binary Mask**: Bit manipulation visualization
- **Mixed Types**: Compare different data structures side-by-side

### ⚡ **Real-time Interaction**
- Click handlers for grid cells and interactive elements  
- Keyboard event support
- Real-time state updates
- Custom event callbacks

### 🎨 **Advanced Visualization**
- Step-by-step algorithm execution
- Customizable colors and styling
- Delay/timing control
- Console logging and alerts
- Automatic frame capture

## Quick Start

### Installation Requirements

#### For Static Mode (Default)
- `g++` compiler with C++17 support
- Standard build tools (make)

#### For Interactive Mode  
- [Emscripten SDK](https://emscripten.org/docs/getting_started/downloads.html) installed and activated
- Web browser for running examples

#### For Shared Library
- `g++` compiler with C++17 support
- Standard build tools (make)

### Building the Framework

```bash
# Clone the repository
git clone https://github.com/KiK0S/edulcni.git
cd edulcni

# Build static library (default)
make static

# Build interactive library  
make interactive

# Build shared library
make shared

# Build the C++17 live producer library and engine-backed native viewer.
# ENGINE_ROOT defaults to ../engine.
make mvp

# Build all examples
make examples

# Clean build files
make clean
```

### Native live mode

Live mode keeps the existing widget API and streams a complete display frame on
each `step()`. The viewer stores the received frames in memory and remains open
after the producer exits.

Instrumented solutions are compiled with the bootstrap header:

```bash
g++ -std=c++17 -DEDULCNI_ENABLED=1 \
  -include edulcni/bootstrap.hpp \
  -I/path/to/edulcni/include solution.cpp \
  -L/path/to/edulcni/lib -ledulcni -pthread -o solution
```

The orchestration contract used by Xeppelin is:

```bash
edulcni-viewer --listen 127.0.0.1 --port 0 --token TOKEN
# First stdout line: EDULCNI_READY <selected-port>

EDULCNI_HOST=127.0.0.1 \
EDULCNI_PORT=<selected-port> \
EDULCNI_TOKEN=TOKEN \
./solution
```

`EDULCNI_VIS(expression)` updates existing widgets or the snapshot adapters in
`edulcni::live`; `EDULCNI_STEP(label)` sends the rendered frame. The active
bootstrap also captures source locations for each widget update and step. Source
files are sent once over the authenticated loopback connection so the viewer can
show the relevant code without reopening paths itself. Without the active
bootstrap, snippets provide no-op fallback macros and need no Edulcni headers or
library.

`EDULCNI_VAR(value)` and Xeppelin's lowercase `var(value)` use
`edulcni::live::visualize`. Standard scalars and containers are detected
automatically; custom objects may expose an observational
`edulcni_view() const` method returning a scalar, range, or nested range.

Live widgets retire after three distinct untouched step call sites. Use
`edulcni::live::pin(id)`, `unpin(id)`, or `remove(id)` to override that
approximation. Focus is frame-local and its role/description appears when the
focused element is hovered.

`EDULCNI_PTR(cursor, values, 0)` declares a named tracked cursor. In an active
build, construction and updates republish the bound object, move its arrow, and
capture a frame; ordinary builds receive a normal value. Addressable arrays,
matrices, graphs, trees, segment trees, masks, and point sets share the marker
anchor model.

Viewer controls are Left/Right for previous/next, Space for play/pause, and
Home/End for first/latest. Drag the visualization to pan, use the mouse wheel to
zoom at the pointer, and press `0` to restore the fitted view. Scroll over the
source code to browse the full file. Widget titles and the source-panel list are
selectable; the panel defaults to the current step. The native viewer opens
maximized and can be resized freely.
The MVP viewer builds against the public
[Engine repository](https://github.com/KiK0S/engine) and requires its native SDL
and OpenGL ES build dependencies.
Browser, recording, interactive-problem, and reconnect modes are intentionally
outside this path.

### Your First Visualization

```cpp
#include "edulcni.hpp"
#include "edulcni/widgets/array.hpp"

int main() {
    // Initialize the framework
    edulcni::initialize("output");
    
    // Create and visualize an array
    std::vector<int> arr = {64, 34, 25, 12, 22, 11, 90};
    edulcni::array_widget("sort_demo", arr);
    edulcni::step();
    
    // Bubble sort with visualization
    for (int i = 0; i < arr.size() - 1; i++) {
        for (int j = 0; j < arr.size() - i - 1; j++) {
            if (arr[j] > arr[j + 1]) {
                std::swap(arr[j], arr[j + 1]);
                
                // Update visualization
                edulcni::array_widget("sort_demo", arr);
                edulcni::delay(500); // 500ms delay
                edulcni::step();
            }
        }
    }
    
    return 0;
}
```

### Using as Shared Library

#### Recommended Pattern for Competitive Programming

The recommended approach uses conditional compilation to enable visualization only in debug mode:

```cpp
// your_solution.cpp
#include <iostream>
#include <vector>
#include <algorithm>

#ifdef DEBUG
#include <edulcni.hpp>
#endif

using namespace std;

// Conditional compilation macros
#ifdef DEBUG
    #define EDULCNI_CALL(x) edulcni::x
#else
    #define EDULCNI_CALL(x)
#endif

int main() {
    // Initialize framework (only in DEBUG mode)
    EDULCNI_CALL(initialize("my_solution"));
    
    int n;
    cin >> n;
    vector<int> arr(n);
    
    for (int i = 0; i < n; i++) {
        cin >> arr[i];
    }
    
    // Visualize array (only in DEBUG mode)
    EDULCNI_CALL(array_widget("arr", arr));
    EDULCNI_CALL(step());
    
    // Your algorithm with visualization
    for (int i = 0; i < n - 1; i++) {
        for (int j = 0; j < n - i - 1; j++) {
            if (arr[j] > arr[j + 1]) {
                swap(arr[j], arr[j + 1]);
                
                // Update visualization (only in DEBUG mode)
                EDULCNI_CALL(array_widget("arr", arr));
                EDULCNI_CALL(array_highlight("arr", j));
                EDULCNI_CALL(array_highlight("arr", j + 1));
                EDULCNI_CALL(step());
                EDULCNI_CALL(array_clear_highlights("arr"));
            }
        }
    }
    
    return 0;
}
```

#### Working with C-Style Arrays

Edulcni supports both `std::vector` and C-style arrays:

```cpp
#ifdef DEBUG
#include <edulcni.hpp>
#endif

// Conditional compilation macro
#ifdef DEBUG
    #define EDULCNI_CALL(x) edulcni::x
#else
    #define EDULCNI_CALL(x)
#endif

const int MAXN = 100;
int arr[MAXN];
int n;

int main() {
    EDULCNI_CALL(initialize("array_demo"));
    
    cin >> n;
    for (int i = 0; i < n; i++) {
        cin >> arr[i];
    }
    
    // Visualize C-style array using pointer arithmetic
    EDULCNI_CALL(array_widget("arr", arr, arr + n));
    EDULCNI_CALL(step());
    
    // Highlight specific elements
    EDULCNI_CALL(array_highlight("arr", 0));
    EDULCNI_CALL(array_highlight("arr", n-1));
    EDULCNI_CALL(step());
    
    // Clear highlights
    EDULCNI_CALL(array_clear_highlights("arr"));
    EDULCNI_CALL(step());
    
    return 0;
}
```

#### Compilation Commands

```bash
# Debug build with visualization
g++ -std=c++17 -DDEBUG -I/path/to/edulcni/include your_solution.cpp -L/path/to/edulcni -ledulcni -o debug_solution

# Release build without visualization (for submission)
g++ -std=c++17 your_solution.cpp -o release_solution

# Or using a Makefile approach
# Debug: make debug
# Release: make release
```

#### Advanced Usage Example

```cpp
#ifdef DEBUG
#include <edulcni.hpp>
#endif

#ifdef DEBUG
    #define EDULCNI_CALL(x) edulcni::x
#else
    #define EDULCNI_CALL(x)
#endif

int main() {
    EDULCNI_CALL(initialize("advanced_demo"));
    
    vector<int> data = {5, 2, 8, 1, 9};
    
    // Create widgets
    EDULCNI_CALL(array_widget("original", data));
    EDULCNI_CALL(label_widget("status", "Starting sort..."));
    EDULCNI_CALL(step());
    
    // Algorithm with detailed visualization
    for (int i = 0; i < data.size() - 1; i++) {
        EDULCNI_CALL(label_widget("pass", "Pass " + to_string(i + 1)));
        
        for (int j = 0; j < data.size() - i - 1; j++) {
            // Highlight comparison
            EDULCNI_CALL(array_highlight("original", j));
            EDULCNI_CALL(array_highlight("original", j + 1));
            EDULCNI_CALL(label_widget("comparing", 
                "Comparing " + to_string(data[j]) + " and " + to_string(data[j+1])));
            EDULCNI_CALL(step());
            
            if (data[j] > data[j + 1]) {
                swap(data[j], data[j + 1]);
                EDULCNI_CALL(array_widget("original", data));
                EDULCNI_CALL(label_widget("action", "Swapped!"));
                EDULCNI_CALL(step());
            }
            
            EDULCNI_CALL(array_clear_highlights("original"));
        }
    }
    
    EDULCNI_CALL(label_widget("status", "Sort complete!"));
    EDULCNI_CALL(step());
    
    return 0;
}
```

## Build Modes Explained

### Static Mode
Perfect for algorithm analysis and educational content:
- Generates complete HTML files with all visualization frames
- No server required - open HTML files directly in browser
- Ideal for sharing algorithm walkthroughs and tutorials

```bash
make static
make examples
# Open examples/static/*.html in your browser
```

### Interactive Mode  
Real-time interaction with your algorithms:
- Live updates as user interacts with visualization
- Event-driven programming model
- Perfect for games, interactive demos, and learning tools

```bash
make interactive  
make examples
# Serve examples/interactive/ directory with HTTP server
python3 -m http.server 8000
# Open http://localhost:8000/examples/interactive/
```

### Shared Library Mode
Integrate visualization into existing C++ projects:
- Build once, use anywhere
- Minimal overhead for existing codebases
- Standard C++ linking

```bash
make shared
# Library files created in lib/ directory
# Headers available in include/ directory
```

## Available Examples

### Static Examples
- `array_example` - Array sorting visualization
- `matrix_example` - 2D matrix operations  
- `graph_dfs_example` - Depth-first search visualization
- `tree_example` - Binary tree operations
- `std_sort_example` - STL sort algorithm visualization
- `binary_mask_example` - Bit manipulation visualization
- `mixed_types_example` - Multiple data structure comparison
- `compare_combined_example` - Algorithm comparison

### Interactive Examples  
- `tic_tac_toe` - Playable tic-tac-toe game with AI

### Building Examples

```bash
# Build all examples for current mode
make examples

# Build specific example
make array_example           # Static mode
make tic_tac_toe            # Current mode (static or interactive)

# Build examples for specific mode
make BUILD_MODE=static examples
make BUILD_MODE=interactive examples
```

### Running Examples

#### Static Examples
```bash
# After building static examples
cd examples/static
open array_example.html    # macOS
xdg-open array_example.html # Linux  
# Or drag and drop into browser
```

#### Interactive Examples
```bash
# After building interactive examples
cd examples/interactive
python3 -m http.server 8000
# Open browser to http://localhost:8000/tic_tac_toe.html
```

## API Reference

### Core Functions

```cpp
// Initialize framework
edulcni::initialize(const std::string& output_dir);

// Capture current frame  
edulcni::step();

// Add delays between steps
edulcni::delay(int milliseconds);

// Show alert dialog
edulcni::alert(const std::string& message);

// Log to console
edulcni::console(const std::string& message, const std::string& type);
```

### Widget Functions

```cpp
// Array visualization (std::vector)
edulcni::array_widget(const std::string& id, const std::vector<T>& data);

// Array visualization (C-style array with pointers)
edulcni::array_widget(const std::string& id, T* begin, T* end);

// Array highlighting
edulcni::array_highlight(const std::string& id, int index);
edulcni::array_clear_highlights(const std::string& id);

// Label/text widgets
edulcni::label_widget(const std::string& id, const std::string& text);
edulcni::label_widget(const std::string& id, int value);

// Matrix visualization  
edulcni::matrix_widget(const std::string& id, const std::vector<std::vector<T>>& matrix);

// Grid visualization
edulcni::grid_widget(const std::string& id, int rows, int cols);

// Tree visualization
edulcni::tree_widget(const std::string& id, /* tree parameters */);

// Graph visualization  
edulcni::graph_widget(const std::string& id, /* graph parameters */);
```

### Interactive Functions (Interactive Mode Only)

```cpp
// Enable interactive mode
edulcni::enable_interactive_mode();

// Register event handlers
edulcni::register_click_handler(const std::string& widget_id, ClickCallback callback);
edulcni::register_key_handler(KeyCallback callback);

// Control rendering
edulcni::set_auto_render(bool enabled);
edulcni::request_frame_update();

// Start interactive loop
edulcni::start_interactive_loop();
```

## Development

### Debug Builds

```bash
# Debug build for current mode
make debug

# Interactive debug build with enhanced debugging
make BUILD_MODE=interactive debug

# Debug specific example
make debug_tic_tac_toe
```

### Project Structure

```
edulcni/
├── include/           # Public headers
│   ├── edulcni.hpp   # Main API header
│   └── edulcni/      # Individual widget headers
├── src/              # Source code
│   ├── core/         # Core framework
│   └── widgets/      # Widget implementations  
├── examples/         # Example programs
├── static/           # Static HTML templates
├── build/            # Build artifacts
└── lib/              # Shared library output (when built)
```

## Publishing the Static Portfolio

The repository ships with an automated GitHub Pages pipeline (see [`static-portfolio.yml`](.github/workflows/static-portfolio.yml)) that
builds every static example, runs each binary to export the visualizations, and publishes the resulting gallery under a single portfolio
site. Pushes to the `main` or `work` branches automatically refresh the published pages, and the workflow can also be triggered on-demand
from the Actions tab.

To reproduce the GitHub Pages artifact locally, run:

```bash
make examples-static
python3 scripts/generate_static_portfolio.py
```

The command above creates a `portfolio/` directory containing per-example exports, lightweight redirect helpers, a searchable `portfolio.json`
manifest, and an `index.html` landing page that links to every visualization. Open `portfolio/index.html` in your browser to explore the gallery
without waiting for the action to finish.

## Contributing

1. Fork the repository
2. Create your feature branch (`git checkout -b feature/amazing-feature`)
3. Commit your changes (`git commit -m 'Add amazing feature'`)
4. Push to the branch (`git push origin feature/amazing-feature`)  
5. Open a Pull Request

## License

This project is licensed under the GNU General Public License v3.0 - see the [LICENSE](LICENSE) file for details.

## Acknowledgments

- Built with modern C++17
- Interactive mode powered by [Emscripten](https://emscripten.org/)
- Designed for competitive programming and algorithm education
- Inspired by the need for better algorithm visualization tools 
