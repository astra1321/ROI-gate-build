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
```
파일 이름 구분
각 컴포넌트의 파일은 다음 역할로 구분된다.

파일 형식	역할
*_ref.c	알고리즘의 C 기준 모델 또는 정답지

axis_*.cpp	AXI4-Stream/AXI4-Lite 인터페이스가 포함된 실제 HLS 합성 Top

tb_*_ref.c	순수 C 기준 모델 단위 테스트

tb_axis_*.cpp	실제 AXI HLS Top 함수의 C Simulation 테스트

hls_config.cfg	합성 Top, 소스, 테스트벤치, FPGA Part, Clock 설정

vitis-comp.json	Vitis Unified IDE 컴포넌트 정보


C 기준 모델은 알고리즘 결과를 먼저 검증하기 위한 정답지 역할을 한다.
C++ AXI Top은 해당 알고리즘을 DMA와 연결할 수 있도록 AXI 프로토콜과 함께 구현한 실제 하드웨어 IP이다.


