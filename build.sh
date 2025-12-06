#!/bin/bash
# Simple build script for BrainGame.
# Usage: ./build.sh

set -e  # Exit on error

echo "Building BrainGame..."

# Create build directory if it doesn't exist.
if [ ! -d build ]; then
    echo "Creating build directory..."
    mkdir build
fi

# Navigate to build directory.
cd build

# Run CMake to generate build files.
echo "Running CMake..."
cmake ..

# Compile the project.
echo "Compiling..."
make

# Return to project root.
cd ..

echo "Build complete! Run with: ./build/BrainGame"
