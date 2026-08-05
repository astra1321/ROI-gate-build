# Vitis HLS Components

각 폴더는 연산 기준 C 코드, AXI4-Stream wrapper, testbench, HLS 설정 파일만 포함한다. `*_ref.c` 파일은 독립적인 연산 기준이며, `axis_*.cpp`가 실제 AXI 인터페이스를 포함한 합성 Top Function이다.

| 폴더 | Top Function |
|---|---|
| `bgr2gray_hls` | `axis_bgr2gray` |
| `resize_gray_hls` | `axis_resize_gray` |
| `frame_diff_hls` | `axis_frame_diff` |
| `ccl_roi_hls` | `axis_ccl_roi_ddr` |

생성 디렉터리는 Git에 포함하지 않는다. 저장소 루트의 스크립트로 C Simulation과 IP Packaging을 다시 실행할 수 있다.

# Vitis HLS IP 소스 설명

이 디렉터리는 PYNQ-Z1 Motion ROI Gate를 구성하는 4개의 Vitis HLS 컴포넌트를 포함한다.

전체 데이터 흐름:

```text
32-bit BGR AXI4-Stream
    ↓
axis_bgr2gray
    ↓ 8-bit Gray
axis_resize_gray
    ↓ 384×216 Gray
axis_frame_diff
    ↓ Difference + Motion Mask
axis_ccl_roi_ddr
    ↓ Raw ROI Descriptor
AXI DMA S2MM → PS DDR
