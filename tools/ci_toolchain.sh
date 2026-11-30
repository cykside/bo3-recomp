#!/usr/bin/env bash
# What the asset-free CI jobs (tests.yml, mw3-validation.yml) need that a bare
# self-hosted runner does not have: CMake, Ninja and the Vulkan headers. The
# homelab runner (docs/ci.md) has no sudo, so nothing is installed with apt;
# GitHub's own runners get the same versions, so a job builds the same on both.
#
# Everything goes under $RUNNER_TEMP, which a runner empties between jobs (and
# this script empties again first): a runner that keeps its files from one job
# to the next never keeps a tool, a cache or a half-finished download of this.
# No credential is read or written here.
#
# Used by a workflow step:  run: bash tools/ci_toolchain.sh
set -euo pipefail

: "${RUNNER_TEMP:?run by a GitHub Actions step}"
: "${GITHUB_PATH:?run by a GitHub Actions step}"
: "${GITHUB_ENV:?run by a GitHub Actions step}"

CMAKE_VERSION=3.31.6
NINJA_VERSION=1.11.1.4
# Ubuntu 24.04's libvulkan-dev, the headers the checks were written against.
VULKAN_HEADERS_TAG=v1.3.275
VULKAN_HEADERS_COMMIT=217e93c664ec6704ec2d8c36fa116c1a4a1e2d40

dir="${RUNNER_TEMP}/ci-toolchain"
rm -rf "${dir}"
mkdir -p "${dir}"

python3 -m venv "${dir}/venv"
"${dir}/venv/bin/python" -m pip install --quiet --disable-pip-version-check --no-cache-dir \
  "cmake==${CMAKE_VERSION}" "ninja==${NINJA_VERSION}"

git -c advice.detachedHead=false clone --quiet --depth 1 --branch "${VULKAN_HEADERS_TAG}" \
  https://github.com/KhronosGroup/Vulkan-Headers.git "${dir}/vulkan-headers"
found=$(git -C "${dir}/vulkan-headers" rev-parse HEAD)
if [ "${found}" != "${VULKAN_HEADERS_COMMIT}" ]; then
  echo "Vulkan-Headers ${VULKAN_HEADERS_TAG} is ${found}, not ${VULKAN_HEADERS_COMMIT}" >&2
  exit 1
fi

echo "${dir}/venv/bin" >> "${GITHUB_PATH}"
# FindVulkan looks for include/vulkan/vulkan.h under VULKAN_SDK.
echo "VULKAN_SDK=${dir}/vulkan-headers" >> "${GITHUB_ENV}"
