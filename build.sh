#!/usr/bin/env bash

set -euo pipefail

if [ "${#}" -lt 1 ]; then
  echo "Usage: ./build.sh /absolute/path/to/libtorch [Release|Debug] [arm64|x86_64]"
  echo "   or: ./build.sh download-x86_64 [Release|Debug]"
  echo "   or: ./build.sh download-arm64 [Release|Debug]"
  echo
  echo "Examples:"
  echo "  ./build.sh /Users/you/libtorch Release arm64"
  echo "  ./build.sh /Users/you/libtorch Release x86_64"
  echo "  ./build.sh download-x86_64 Release"
  echo
  echo "If Max runs in Rosetta (x86_64), use x86_64 arch and an x86_64 libtorch build."
  exit 1
fi

LIBTORCH_DIR="${1}"
BUILD_TYPE="${2:-Release}"
TARGET_ARCH="${3:-arm64}"

if [ "${LIBTORCH_DIR}" = "download-x86_64" ]; then
  TARGET_ARCH="x86_64"
  DEPS_DIR="${PWD}/.deps"
  DOWNLOAD_DIR="${DEPS_DIR}/libtorch-x86_64"
  ZIP_PATH="${DEPS_DIR}/libtorch-x86_64.zip"
  LIBTORCH_X86_64_URL="${LIBTORCH_X86_64_URL:-https://download.pytorch.org/libtorch/cpu/libtorch-macos-1.10.1.zip}"

  mkdir -p "${DEPS_DIR}"
  if [ ! -f "${DOWNLOAD_DIR}/share/cmake/Torch/TorchConfig.cmake" ]; then
    echo "Downloading x86_64 libtorch..."
    curl -L "${LIBTORCH_X86_64_URL}" -o "${ZIP_PATH}"
    rm -rf "${DOWNLOAD_DIR}"
    unzip -q "${ZIP_PATH}" -d "${DEPS_DIR}"
    mv "${DEPS_DIR}/libtorch" "${DOWNLOAD_DIR}"
  fi
  LIBTORCH_DIR="${DOWNLOAD_DIR}"
fi

if [ "${LIBTORCH_DIR}" = "download-arm64" ]; then
  TARGET_ARCH="arm64"
  DEPS_DIR="${PWD}/.deps"
  DOWNLOAD_DIR="${DEPS_DIR}/libtorch-arm64"
  ZIP_PATH="${DEPS_DIR}/libtorch-arm64.zip"
  LIBTORCH_ARM64_URL="${LIBTORCH_ARM64_URL:-https://download.pytorch.org/libtorch/cpu/libtorch-macos-arm64-1.10.1.zip}"

  mkdir -p "${DEPS_DIR}"
  if [ ! -f "${DOWNLOAD_DIR}/share/cmake/Torch/TorchConfig.cmake" ]; then
    echo "Downloading arm64 libtorch..."
    curl -L "${LIBTORCH_ARM64_URL}" -o "${ZIP_PATH}"
    rm -rf "${DOWNLOAD_DIR}"
    unzip -q "${ZIP_PATH}" -d "${DEPS_DIR}"
    mv "${DEPS_DIR}/libtorch" "${DOWNLOAD_DIR}"
  fi
  LIBTORCH_DIR="${DOWNLOAD_DIR}"
fi

case "${LIBTORCH_DIR}" in
  /*) ;;
  *)
    echo "Error: please pass an absolute path for LIBTORCH_DIR."
    echo "Example: ./build.sh /Users/you/libtorch Release arm64"
    echo "Or use:  ./build.sh download-x86_64 Release"
    exit 1
    ;;
esac

case "${TARGET_ARCH}" in
  arm64|x86_64) ;;
  *)
    echo "Error: architecture must be arm64 or x86_64."
    exit 1
    ;;
esac

cmake -S . -B "build_${TARGET_ARCH}" \
  -DLIBTORCH_DIR="${LIBTORCH_DIR}" \
  -DCMAKE_PREFIX_PATH="${LIBTORCH_DIR}" \
  -DCMAKE_BUILD_TYPE="${BUILD_TYPE}" \
  -DCMAKE_OSX_ARCHITECTURES="${TARGET_ARCH}"
cmake --build "build_${TARGET_ARCH}" --config "${BUILD_TYPE}"

SRC_MXO="./chord_extrc_src/externals/chord_extrc.mxo"

if [ ! -d "${SRC_MXO}" ]; then
  echo "Error: built external not found at ${SRC_MXO}"
  exit 1
fi

if [ -n "${MAX_EXTERNAL_DIR:-}" ]; then
  DST_MXO="${MAX_EXTERNAL_DIR}/chord_extrc.mxo"
  rm -rf "${DST_MXO}"
  cp -R "${SRC_MXO}" "${DST_MXO}"
fi

echo
echo "Build complete."
echo "Architecture: ${TARGET_ARCH}"
echo "Generated external location:"
echo "  ${SRC_MXO}"
if [ -n "${MAX_EXTERNAL_DIR:-}" ]; then
  echo "Copied to Max external path:"
  echo "  ${DST_MXO}"
else
  echo "Set MAX_EXTERNAL_DIR to auto-copy into Max, e.g.:"
  echo "  MAX_EXTERNAL_DIR=~/Documents/Max\\ 8/Library ./build.sh download-arm64 Release arm64"
fi
