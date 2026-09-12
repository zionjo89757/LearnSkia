#!/usr/bin/env bash

set -euo pipefail

script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
repo_root="$(cd "${script_dir}/.." && pwd)"

# shellcheck source=../config/skia-version.env
source "${repo_root}/config/skia-version.env"

skia_dir="${LEARNSKIA_SKIA_DIR:-${repo_root}/third_party/skia}"
skia_out_dir="${skia_dir}/out/LearnSkia"
build_dir="${LEARNSKIA_BUILD_DIR:-${repo_root}/build}"

if [[ "$(uname -s)" != "Darwin" ]]; then
  echo "error: this bootstrap currently supports macOS only" >&2
  exit 1
fi

if [[ "$(uname -m)" != "arm64" ]]; then
  echo "error: the first course build currently targets Apple Silicon (arm64)" >&2
  exit 1
fi

for command_name in git python3 ninja cmake clang++; do
  if ! command -v "${command_name}" >/dev/null 2>&1; then
    echo "error: required command not found: ${command_name}" >&2
    exit 1
  fi
done

if [[ ! -d "${skia_dir}/.git" ]]; then
  if [[ -e "${skia_dir}" ]]; then
    echo "error: ${skia_dir} exists but is not a Git checkout" >&2
    exit 1
  fi

  mkdir -p "$(dirname "${skia_dir}")"
  git clone --filter=blob:none --no-checkout \
    https://skia.googlesource.com/skia.git "${skia_dir}"
  git -C "${skia_dir}" fetch --depth=1 origin "${LEARNSKIA_SKIA_REVISION}"
  git -C "${skia_dir}" checkout --detach "${LEARNSKIA_SKIA_REVISION}"
fi

actual_revision="$(git -C "${skia_dir}" rev-parse HEAD)"
if [[ "${actual_revision}" != "${LEARNSKIA_SKIA_REVISION}" ]]; then
  echo "error: Skia checkout is at ${actual_revision}" >&2
  echo "expected: ${LEARNSKIA_SKIA_REVISION} (${LEARNSKIA_SKIA_BRANCH})" >&2
  echo "Use a clean checkout or set LEARNSKIA_SKIA_DIR to the pinned revision." >&2
  exit 1
fi

minimal_deps_file="${skia_dir}/.learnskia-DEPS"
cleanup() {
  rm -f "${minimal_deps_file}"
}
trap cleanup EXIT
cp "${repo_root}/config/skia-macos-DEPS" "${minimal_deps_file}"

echo "==> Syncing the minimal Skia dependencies"
GIT_SYNC_DEPS_PATH="${minimal_deps_file}" \
GIT_SYNC_DEPS_SKIP_EMSDK=1 \
  python3 "${skia_dir}/tools/git-sync-deps"

gn_args='is_debug=true target_cpu="arm64" skia_enable_ganesh=false skia_enable_graphite=false skia_enable_tools=false skia_enable_pdf=false skia_enable_skottie=false skia_enable_svg=false skia_enable_spirv_validation=false skia_use_expat=false skia_use_fonthost_mac=false skia_use_harfbuzz=false skia_use_icu=false skia_use_jpeg_gainmaps=false skia_use_libjpeg_turbo_decode=false skia_use_libjpeg_turbo_encode=false skia_use_libpng_decode=false skia_use_libpng_encode=true skia_use_libwebp_decode=false skia_use_libwebp_encode=false skia_use_piex=false skia_use_perfetto=false skia_use_partition_alloc=false skia_use_wuffs=false skia_use_zlib=true'

echo "==> Configuring Skia ${LEARNSKIA_SKIA_REVISION}"
(
  cd "${skia_dir}"
  bin/gn gen "${skia_out_dir}" --args="${gn_args}"
)

echo "==> Building the Raster Skia library"
ninja -C "${skia_out_dir}" skia

echo "==> Configuring LearnSkia"
cmake \
  -S "${repo_root}" \
  -B "${build_dir}" \
  -DLEARNSKIA_SKIA_DIR="${skia_dir}" \
  -DLEARNSKIA_SKIA_OUT_DIR="${skia_out_dir}"

echo "==> Building and testing LearnSkia"
cmake --build "${build_dir}" --parallel
ctest --test-dir "${build_dir}" --output-on-failure

echo "==> Output: ${build_dir}/artifacts/hello_skia.png"
