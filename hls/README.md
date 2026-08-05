# Vitis HLS Components

각 폴더는 연산 기준 C 코드, AXI4-Stream wrapper, testbench, HLS 설정 파일만 포함한다. `*_ref.c` 파일은 독립적인 연산 기준이며, `axis_*.cpp`가 실제 AXI 인터페이스를 포함한 합성 Top Function이다.

| 폴더 | Top Function |
|---|---|
| `bgr2gray_hls` | `axis_bgr2gray` |
| `resize_gray_hls` | `axis_resize_gray` |
| `frame_diff_hls` | `axis_frame_diff` |
| `ccl_roi_hls` | `axis_ccl_roi_ddr` |

생성 디렉터리는 Git에 포함하지 않는다. 저장소 루트의 스크립트로 C Simulation과 IP Packaging을 다시 실행할 수 있다.
