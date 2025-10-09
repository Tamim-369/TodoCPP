#!/bin/bash

set -e

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

echo -e "${GREEN}━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━${NC}"
echo -e "${GREEN}   📝 Todo CLI Installer${NC}"
echo -e "${GREEN}━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━${NC}"
echo ""

# Check if running as root
if [ "$EUID" -eq 0 ]; then 
    echo -e "${RED}❌ Please don't run as root/sudo${NC}"
    echo "   The script will ask for sudo when needed."
    exit 1
fi

# Function to check if command exists
command_exists() {
    command -v "$1" >/dev/null 2>&1
}

# Check prerequisites
echo "🔍 Checking prerequisites..."

if ! command_exists cmake; then
    echo -e "${RED}❌ CMake not found${NC}"
    echo "   Install it with:"
    echo "   - Ubuntu/Debian: sudo apt install cmake"
    echo "   - Fedora: sudo dnf install cmake"
    echo "   - Arch: sudo pacman -S cmake"
    exit 1
fi

if ! command_exists g++; then
    echo -e "${RED}❌ g++ not found${NC}"
    echo "   Install it with:"
    echo "   - Ubuntu/Debian: sudo apt install build-essential"
    echo "   - Fedora: sudo dnf install gcc-c++"
    echo "   - Arch: sudo pacman -S base-devel"
    exit 1
fi

if ! command_exists git; then
    echo -e "${RED}❌ git not found${NC}"
    echo "   Install it with: sudo apt/dnf/pacman install git"
    exit 1
fi

echo -e "${GREEN}✅ All prerequisites found${NC}"
echo ""

# Install vcpkg if not present
VCPKG_DIR="$HOME/vcpkg"
if [ ! -d "$VCPKG_DIR" ]; then
    echo "📦 Installing vcpkg package manager..."
    git clone https://github.com/microsoft/vcpkg.git "$VCPKG_DIR"
    "$VCPKG_DIR/bootstrap-vcpkg.sh"
    echo -e "${GREEN}✅ vcpkg installed${NC}"
else
    echo -e "${YELLOW}⚠️  vcpkg already installed, skipping${NC}"
fi

# Install dependencies
echo ""
echo "📦 Installing dependencies (nlohmann-json)..."
"$VCPKG_DIR/vcpkg" install nlohmann-json
echo -e "${GREEN}✅ Dependencies installed${NC}"

# Clone repository
echo ""
echo "📥 Cloning TodoCLI from GitHub..."
TEMP_DIR=$(mktemp -d)
git clone https://github.com/Tamim-369/TodoCLI.git "$TEMP_DIR/TodoCLI"
REPO_DIR="$TEMP_DIR/TodoCLI"

# Build
echo ""
echo "🔨 Building Todo CLI..."
cd "$REPO_DIR"
mkdir -p build
cd build

cmake .. -DCMAKE_TOOLCHAIN_FILE="$VCPKG_DIR/scripts/buildsystems/vcpkg.cmake"
cmake --build . --config Release

echo -e "${GREEN}✅ Build successful${NC}"

# Install
echo ""
echo "📥 Installing to /usr/local/bin..."
sudo cmake --install .

# Verify installation
echo ""
if command_exists todo; then
    echo -e "${GREEN}━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━${NC}"
    echo -e "${GREEN}   ✅ Installation Complete!${NC}"
    echo -e "${GREEN}━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━${NC}"
    echo ""
    echo "🚀 Try it out:"
    echo -e "   ${BLUE}todo add \"My first task\"${NC}"
    echo -e "   ${BLUE}todo list${NC}"
    echo ""
    echo "📝 Your todos will be stored at: ~/.todocpp/todos.json"
    echo ""
    echo "📖 For help: todo help"
    echo "🗑️  To uninstall: curl -sSL https://raw.githubusercontent.com/Tamim-369/TodoCLI/main/uninstall.sh | bash"
else
    echo -e "${RED}❌ Installation failed${NC}"
    echo "   Binary not found in PATH"
    exit 1
fi

# Cleanup
rm -rf "$TEMP_DIR"

echo ""
echo "⭐ If you like it, star the repo: https://github.com/Tamim-369/TodoCLI"