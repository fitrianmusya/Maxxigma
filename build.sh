#!/bin/bash
# Build script for Collectibles ESP
# Automatically sets up environment and builds the project

# Set PATH to include MinGW32 binaries
export PATH="/c/msys64/mingw32/bin:/c/msys64/usr/bin:$PATH"

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

echo -e "${GREEN}=== Collectibles ESP Build Script ===${NC}"
echo ""

# Check if MinGW32 is available
if ! command -v i686-w64-mingw32-g++ &> /dev/null; then
    echo -e "${RED}Error: MinGW32 compiler not found in PATH${NC}"
    echo "Please ensure MSYS2/MinGW32 is installed at C:/msys64"
    exit 1
fi

# Check if build directory exists
if [ ! -d "build" ]; then
    echo -e "${YELLOW}Build directory not found. Running CMake configure...${NC}"
    cmake -S . -B build -G Ninja -DCMAKE_TOOLCHAIN_FILE=mingw32-toolchain.cmake
    
    if [ $? -ne 0 ]; then
        echo -e "${RED}CMake configuration failed!${NC}"
        exit 1
    fi
    echo ""
fi

# Build the project
echo -e "${GREEN}Building project...${NC}"
cmake --build build 2>&1

# Check build status
if [ $? -eq 0 ]; then
    echo ""
    echo -e "${GREEN}=== Build Successful! ===${NC}"
    echo -e "Output: ${YELLOW}build/bin/CollectiblesESP_Kiero.asi${NC}"
    
    # Check if output file exists
    if [ -f "build/bin/CollectiblesESP_Kiero.asi" ]; then
        SIZE=$(stat -c%s "build/bin/CollectiblesESP_Kiero.asi" 2>/dev/null || stat -f%z "build/bin/CollectiblesESP_Kiero.asi" 2>/dev/null)
        echo -e "File size: ${GREEN}${SIZE} bytes${NC}"
    fi
else
    echo ""
    echo -e "${RED}=== Build Failed! ===${NC}"
    echo "Check the error messages above"
    exit 1
fi
