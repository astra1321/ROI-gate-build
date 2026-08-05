#!/usr/bin/env bash
set -euo pipefail

repo_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

components=(
  bgr2gray_hls
  resize_gray_hls
  frame_diff_hls
  ccl_roi_hls
)

for component in "${components[@]}"; do
  config="${repo_dir}/hls/${component}/hls_config.cfg"
  work_dir="${repo_dir}/hls/${component}/${component}"
  echo "[SYNTHESIS] ${component}"
  vitis-run --mode hls --compile \
    --config "${config}" \
    --work_dir "${work_dir}"
  echo "[PACKAGE] ${component}"
  vitis-run --mode hls --package \
    --config "${config}" \
    --work_dir "${work_dir}"
done
