#!/bin/bash
# Build script for Air Quality Station Logger on Linux/macOS

set -e

BUILD_TYPE="Release"
CLEAN=false
RUN=false
EXPORT=false
EXPORT_FILE="air_quality_export.csv"

usage() {
    echo "Usage: $0 [options]"
    echo "Options:"
    echo "  --debug         Build in Debug mode"
    echo "  --clean         Clean build directory first"
    echo "  --run           Run after building"
    echo "  --export [file] Export data to CSV and exit"
    echo "  -h, --help      Show this help"
}

while [[ $# -gt 0 ]]; do
    case $1 in
        --debug)
            BUILD_TYPE="Debug"
            shift
            ;;
        --clean)
            CLEAN=true
            shift
            ;;
        --run)
            RUN=true
            shift
            ;;
        --export)
            EXPORT=true
            if [[ -n $2 && ! $2 =~ ^- ]]; then
                EXPORT_FILE=$2
                shift
            fi
            shift
            ;;
        -h|--help)
            usage
            exit 0
            ;;
        *)
            echo "Unknown option: $1"
            usage
            exit 1
            ;;
    esac
done

PROJECT_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="$PROJECT_ROOT/build"
EXE_PATH="$BUILD_DIR/air_quality_station"

echo "=== Air Quality Station Logger Build ==="
echo "Project: $PROJECT_ROOT"
echo "Build Type: $BUILD_TYPE"

if $CLEAN; then
    echo "Cleaning build directory..."
    rm -rf "$BUILD_DIR"
fi

mkdir -p "$BUILD_DIR"
cd "$BUILD_DIR"

echo "Configuring with CMake..."
cmake .. -DCMAKE_BUILD_TYPE=$BUILD_TYPE

echo "Building..."
cmake --build .

echo "Build successful!"
echo "Executable: $EXE_PATH"

if $RUN; then
    echo "Running..."
    "$EXE_PATH"
fi

if $EXPORT; then
    echo "Exporting data to CSV..."
    "$EXE_PATH" --export-csv "$EXPORT_FILE"
fi