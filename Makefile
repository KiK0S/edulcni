# Edulcni C++ producer and Engine-backed viewer build
CXX ?= g++
CXXFLAGS ?= -std=c++17 -O2 -g
CMAKE_BIN := $(shell command -v cmake)
SHARED_TARGET = lib/libedulcni.so

# Directories
SRCDIR = src
INCDIR = include
BUILDDIR = build
EXAMPLEDIR = examples
LIBDIR = lib

# Find all source files
CORE_SOURCES = $(shell find $(SRCDIR)/core -name "*.cpp" 2>/dev/null || echo "")
WIDGET_SOURCES = $(shell find $(SRCDIR)/widgets -name "*.cpp" 2>/dev/null || echo "")
LIVE_SOURCES = $(shell find $(SRCDIR)/live -name "*.cpp" 2>/dev/null || echo "")
SOURCES = $(CORE_SOURCES) $(WIDGET_SOURCES) $(LIVE_SOURCES)

OBJECTS = $(SOURCES:$(SRCDIR)/%.cpp=$(BUILDDIR)/%.o)
STATIC_TARGET = $(LIBDIR)/libedulcni.a
ENGINE_ROOT ?= ../engine
MVP_VIEWER_BUILD_DIR ?= $(BUILDDIR)/mvp-viewer
MVP_VIEWER_WEB_BUILD_DIR ?= $(BUILDDIR)/mvp-viewer-web
PRODUCER_TEST_BUILD_DIR ?= $(BUILDDIR)/producer-tests

# Default target
all: $(STATIC_TARGET)

# Aliases for different build modes
static:
	@$(MAKE) $(STATIC_TARGET)

shared:
	@$(MAKE) $(SHARED_TARGET)

mvp: $(STATIC_TARGET) viewer

check-producer: $(STATIC_TARGET)
	@mkdir -p $(PRODUCER_TEST_BUILD_DIR)
	$(CXX) -std=c++17 -I$(INCDIR) tests/live_adapters_smoke.cpp \
		$(STATIC_TARGET) -o $(PRODUCER_TEST_BUILD_DIR)/live-adapters-smoke
	$(PRODUCER_TEST_BUILD_DIR)/live-adapters-smoke

check-bootstrap: $(STATIC_TARGET)
	@mkdir -p $(PRODUCER_TEST_BUILD_DIR)
	$(CXX) -std=c++17 tests/bootstrap_fixture.cpp \
		-o $(PRODUCER_TEST_BUILD_DIR)/bootstrap-disabled
	$(CXX) -std=c++17 -DEDULCNI_ENABLED=1 -I$(INCDIR) \
		-include edulcni/bootstrap.hpp tests/bootstrap_fixture.cpp \
		$(STATIC_TARGET) -o $(PRODUCER_TEST_BUILD_DIR)/bootstrap-active
	$(PRODUCER_TEST_BUILD_DIR)/bootstrap-disabled
	$(PRODUCER_TEST_BUILD_DIR)/bootstrap-active

check-layout: $(STATIC_TARGET)
	@mkdir -p $(PRODUCER_TEST_BUILD_DIR)
	$(CXX) -std=c++17 -I$(INCDIR) tests/layout_regression.cpp \
		$(STATIC_TARGET) -o $(PRODUCER_TEST_BUILD_DIR)/layout-regression
	$(PRODUCER_TEST_BUILD_DIR)/layout-regression

check-layout-sanitized: $(STATIC_TARGET)
	@mkdir -p $(PRODUCER_TEST_BUILD_DIR)
	$(CXX) -std=c++17 -fsanitize=address,undefined,bounds -I$(INCDIR) \
		tests/layout_regression.cpp $(STATIC_TARGET) \
		-o $(PRODUCER_TEST_BUILD_DIR)/layout-regression-sanitized
	$(PRODUCER_TEST_BUILD_DIR)/layout-regression-sanitized

check-viewer-layout:
	$(CMAKE_BIN) -S $(ENGINE_ROOT) -B $(MVP_VIEWER_BUILD_DIR) \
		-DCMAKE_PROJECT_INCLUDE=$(CURDIR)/cmake/edulcni-viewer.cmake \
		-DEDULCNI_ROOT=$(CURDIR)
	$(CMAKE_BIN) --build $(MVP_VIEWER_BUILD_DIR) --target edulcni-viewer-layout-test
	$(PRODUCER_TEST_BUILD_DIR)/edulcni-viewer-layout-test

check-recording:
	@mkdir -p $(PRODUCER_TEST_BUILD_DIR)
	$(CXX) -std=c++17 -I$(INCDIR) -Iapps/viewer \
		tests/recording_source_regression.cpp \
		apps/viewer/recording_source.cpp src/live/protocol.cpp \
		-o $(PRODUCER_TEST_BUILD_DIR)/recording-source-regression
	$(PRODUCER_TEST_BUILD_DIR)/recording-source-regression

check-mvp: check-producer check-bootstrap check-layout check-layout-sanitized check-recording check-viewer-layout mvp

$(STATIC_TARGET): $(OBJECTS)
	@mkdir -p $(LIBDIR)
	ar rcs $@ $^

viewer:
	$(CMAKE_BIN) -S $(ENGINE_ROOT) -B $(MVP_VIEWER_BUILD_DIR) \
		-DCMAKE_PROJECT_INCLUDE=$(CURDIR)/cmake/edulcni-viewer.cmake \
		-DEDULCNI_ROOT=$(CURDIR)
	$(CMAKE_BIN) --build $(MVP_VIEWER_BUILD_DIR) --target edulcni-viewer

viewer-web:
	emcmake $(CMAKE_BIN) -S $(ENGINE_ROOT) -B $(MVP_VIEWER_WEB_BUILD_DIR) \
		-DCMAKE_PROJECT_INCLUDE=$(CURDIR)/cmake/edulcni-viewer.cmake \
		-DEDULCNI_ROOT=$(CURDIR) \
		-DCMAKE_BUILD_TYPE=Release
	$(CMAKE_BIN) --build $(MVP_VIEWER_WEB_BUILD_DIR) --target edulcni-viewer

recorded-gallery: $(STATIC_TARGET) viewer-web
	python3 scripts/build_recorded_gallery.py \
		--algo-root "$${ALGO_ROOT:-../algo}"

# Build shared library
$(SHARED_TARGET): $(SOURCES)
	@echo "Building shared library $(SHARED_TARGET)..."
	@mkdir -p $(LIBDIR)
	$(CXX) $(CXXFLAGS) -fPIC -shared -o $@ -I$(INCDIR) $^
	@echo "Shared library created: $(SHARED_TARGET)"
	@echo "Headers available in: $(INCDIR)/"
	@echo ""
	@echo "To use in your project:"
	@echo "  g++ -std=c++17 -I$(PWD)/$(INCDIR) your_code.cpp -L$(PWD)/$(LIBDIR) -ledulcni -o your_program"

# Compile source files
$(BUILDDIR)/%.o: $(SRCDIR)/%.cpp
	@mkdir -p $(dir $@)
	@echo "Compiling $<..."
	$(CXX) $(CXXFLAGS) -I$(INCDIR) -c $< -o $@

# Clean build files
clean:
	@echo "Cleaning build files..."
	rm -rf $(BUILDDIR)
	rm -rf out
	rm -rf $(LIBDIR)

# Install target for shared library
install: shared
	@echo "Installing edulcni shared library..."
	@echo "Note: This is a local install. For system-wide install, run with sudo and modify paths."
	@mkdir -p $(HOME)/.local/lib $(HOME)/.local/include
	cp $(SHARED_TARGET) $(HOME)/.local/lib/
	cp -r $(INCDIR)/* $(HOME)/.local/include/
	@echo "Installed to:"
	@echo "  Library: $(HOME)/.local/lib/libedulcni.so"
	@echo "  Headers: $(HOME)/.local/include/"
	@echo ""
	@echo "Add to your .bashrc or .zshrc:"
	@echo "  export LD_LIBRARY_PATH=\"$(HOME)/.local/lib:\$$LD_LIBRARY_PATH\""
	@echo ""
	@echo "Compile with:"
	@echo "  g++ -std=c++17 -I$(HOME)/.local/include your_code.cpp -L$(HOME)/.local/lib -ledulcni -o your_program"
	@export LD_LIBRARY_PATH="/home/kikos/.local/lib:$LD_LIBRARY_PATH"

# Help target
help:
	@echo "Edulcni Framework Build System"
	@echo ""
	@echo "Targets:"
	@echo "  all         - Build the static C++ producer library"
	@echo "  shared      - Build shared library"
	@echo "  mvp         - Build the producer library and native live viewer"
	@echo "  viewer      - Build the native live viewer against ENGINE_ROOT"
	@echo "  viewer-web  - Build the same viewer with Emscripten"
	@echo "  recorded-gallery - Build Algo recordings and the Pages site"
	@echo "  check-producer  - Compile and run the generic C++17 adapter fixture"
	@echo "  check-bootstrap - Compile the snippet bootstrap enabled and disabled"
	@echo "  check-layout    - Run content-driven layout regressions"
	@echo "  check-layout-sanitized - Run layout regressions with sanitizers"
	@echo "  check-recording - Verify offline recording playback"
	@echo "  check-viewer-layout - Verify uniform viewer scaling"
	@echo "  check-mvp       - Run producer checks and native viewer build"
	@echo "  install     - Build and install shared library locally"
	@echo "  debug       - Build with debug information"
	@echo "  clean       - Remove all build files"
	@echo "  help        - Show this help message"
	@echo ""
	@echo "Examples:"
	@echo "  make                          # Build static producer library"
	@echo "  make shared                   # Build shared library"
	@echo "  make install                  # Build and install shared library"

# Create necessary directories
$(shell mkdir -p $(BUILDDIR)/core $(BUILDDIR)/widgets examples $(LIBDIR))
