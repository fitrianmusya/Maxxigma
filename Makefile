# Makefile for Collectibles ESP
# Automatically handles PATH setup for MinGW32

# Set PATH to include MinGW32 binaries
export PATH := /c/msys64/mingw32/bin:/c/msys64/usr/bin:$(PATH)

# Project directories
BUILD_DIR := build
OUTPUT_DIR := $(BUILD_DIR)/bin
OUTPUT_FILE := $(OUTPUT_DIR)/CollectiblesESP_Kiero.asi

# CMake configuration
CMAKE := cmake
CMAKE_GENERATOR := Ninja
CMAKE_TOOLCHAIN := mingw32-toolchain.cmake

# Colors for output
RED := \033[0;31m
GREEN := \033[0;32m
YELLOW := \033[1;33m
NC := \033[0m # No Color

.PHONY: all build configure clean rebuild install help

# Default target
all: build

# Configure the project
configure:
	@echo "$(GREEN)Configuring project...$(NC)"
	$(CMAKE) -S . -B $(BUILD_DIR) -G $(CMAKE_GENERATOR) -DCMAKE_TOOLCHAIN_FILE=$(CMAKE_TOOLCHAIN)

# Build the project
build:
	@if [ ! -d "$(BUILD_DIR)" ]; then \
		echo "$(YELLOW)Build directory not found. Running configure...$(NC)"; \
		$(MAKE) configure; \
	fi
	@echo "$(GREEN)Building project...$(NC)"
	$(CMAKE) --build $(BUILD_DIR)
	@if [ -f "$(OUTPUT_FILE)" ]; then \
		echo "$(GREEN)Build successful!$(NC)"; \
		echo "Output: $(YELLOW)$(OUTPUT_FILE)$(NC)"; \
	else \
		echo "$(RED)Build failed!$(NC)"; \
		exit 1; \
	fi

# Clean build files
clean:
	@echo "$(YELLOW)Cleaning build directory...$(NC)"
	@if [ -d "$(BUILD_DIR)" ]; then \
		rm -rf $(BUILD_DIR); \
		echo "$(GREEN)Clean complete$(NC)"; \
	else \
		echo "$(YELLOW)Build directory not found$(NC)"; \
	fi

# Rebuild (clean + build)
rebuild: clean configure build

# Install to GTA SA directory (requires GTA_SA_DIR environment variable)
install: build
	@if [ -z "$(GTA_SA_DIR)" ]; then \
		echo "$(RED)Error: GTA_SA_DIR environment variable not set$(NC)"; \
		echo "Usage: make install GTA_SA_DIR=/path/to/gta/sa"; \
		exit 1; \
	fi
	@if [ ! -f "$(OUTPUT_FILE)" ]; then \
		echo "$(RED)Error: Build output not found$(NC)"; \
		exit 1; \
	fi
	@echo "$(GREEN)Installing to GTA SA directory...$(NC)"
	cp "$(OUTPUT_FILE)" "$(GTA_SA_DIR)/"
	@echo "$(GREEN)Installation complete!$(NC)"

# Show help
help:
	@echo "Collectibles ESP - Build System"
	@echo ""
	@echo "Available targets:"
	@echo "  $(GREEN)make$(NC) or $(GREEN)make build$(NC)    - Build the project"
	@echo "  $(GREEN)make configure$(NC)       - Configure CMake"
	@echo "  $(GREEN)make clean$(NC)           - Remove build files"
	@echo "  $(GREEN)make rebuild$(NC)         - Clean and rebuild"
	@echo "  $(GREEN)make install$(NC)         - Install to GTA SA directory"
	@echo "                         (requires GTA_SA_DIR variable)"
	@echo "  $(GREEN)make help$(NC)            - Show this help message"
	@echo ""
	@echo "Examples:"
	@echo "  make"
	@echo "  make rebuild"
	@echo "  make install GTA_SA_DIR=\"/c/Program Files (x86)/GTA San Andreas\""
