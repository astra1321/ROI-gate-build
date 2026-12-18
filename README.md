# Motion ROI Gate

FPGA에서 움직임 ROI 좌표를 생성해 후단 객체 검출의 입력 영역을 좁히는 하드웨어 구현입니다.

- **V2 · KR260** — Main과 MOG2를 병렬 처리하고 FPGA에서 ROI를 병합합니다. 4채널에서 각각 2,500프레임을 보드로 검증했습니다. [V2 구현 및 검증](v2/kr260/README.md)
- **V1 · PYNQ-Z1** — 프레임 차분과 CCL을 이용한 단일 입력 ROI 프로토타입입니다. 구현과 검증 내용은 아래에서 시작합니다.

## V1 · PYNQ-Z1 Motion ROI Gate Hardware Prototype
## 시스템 아키텍처

![PYNQ-Z1 Motion ROI Gate 하드웨어 아키텍처](docs/images/pynq-z1-motion-roi-gate-architecture.png)


PYNQ-Z1의 ARM PS와 FPGA PL을 이용하여 영상에서 움직임 영역의 Raw ROI Descriptor를 생성하는 하드웨어 프로토타입이다. Vitis HLS로 작성한 네 개의 영상 처리 IP를 AXI4-Stream으로 직결했고, 실제 OpenCV `vtest.avi` 프레임을 입력하여 FPGA가 ROI 좌표를 생성하는 것까지 보드에서 검증했다.

코드들은 hls 폴더에 있음..

## 구현 범위

```text
PS: OpenCV video decode
    -> BGR frame을 PS DDR에 저장
    -> AXI DMA MM2S

PL: BGR to Gray
    -> Bilinear Resize
    -> Frame Difference
    -> Threshold / Motion Mask
    -> DDR-backed 8-connected CCL
    -> MinArea filter / Area Top-K
    -> Raw ROI Descriptor

PS: AXI DMA S2MM
    -> ROI Header/Descriptor 읽기
    -> 원본 프레임에 ROI Overlay 표시
```

현재 PL 출력은 최종 Detection이 아니라 움직임 기반의 Raw ROI 후보이다. ROI Merge, Margin, NONE/ROI/FULL/FALLBACK 정책과 원본 ROI Crop은 PS 소프트웨어에서 처리하는 것을 기준으로 한다.

## 시스템 데이터 흐름

```mermaid
flowchart LR
    A[vtest.avi / OpenCV Decode] --> B[PS DDR BGR Frame]
    B --> C[AXI DMA MM2S]
    C --> D[axis_bgr2gray]
    D --> E[axis_resize_gray]
    E --> F[axis_frame_diff]
    F --> G[axis_ccl_roi_ddr]
    G --> H[AXI DMA S2MM]
    H --> I[PS DDR ROI Descriptor]
    I --> J[PS ROI Parse / Overlay]
    G -. AXI4 MM .-> K[PS DDR Label Map]
```

- 영상 및 ROI 데이터: 32-bit AXI4-Stream
- 파라미터 및 시작/상태: AXI4-Lite
- DMA 및 CCL Label Map: AXI4 Memory-Mapped, PS `S_AXI_HP0`
- 클록: 100 MHz

## 주요 블록

| 블록 | 역할 | 핵심 사양 |
|---|---|---|
| `axi_dma_0` | PS DDR과 PL Stream 변환 | Simple DMA, MM2S/S2MM |
| `axis_bgr2gray_0` | BGR을 8-bit Gray로 변환 | `Gray=(29B+150G+77R+128)>>8` |
| `axis_resize_gray_0` | Gray 프레임 축소 | 16-bit fixed-point bilinear, 최대 입력 1920x1080, 최대 출력 384x216 |
| `axis_frame_diff_0` | 이전 프레임과 절댓값 차이 및 Motion 생성 | `motion = abs(curr-prev) >= threshold` |
| `axis_ccl_roi_ddr_0` | Motion Mask의 연결요소 및 ROI 생성 | 8-connected, DDR Label Map, MinArea, Area Top-K 16 |

검증 설정은 `768x576 BGR -> 384x216 Gray`, threshold 20, 최대 ROI 16개이다.

## Raw ROI Descriptor

출력 패킷은 Header 1 word와 ROI당 4 word로 구성된다.

```text
Header[7:0]   = ROI count
Header[15:8]  = status (bit0 label overflow, bit1 CCL error)
Header[31:16] = MinArea를 통과한 전체 component 수

ROI Word0 = { y[15:0], x[15:0] }
ROI Word1 = { height[15:0], width[15:0] }
ROI Word2 = area[31:0]
ROI Word3 = { reserved[15:0], label[15:0] }
```

## 저장소 구성

```text
hls/                       Vitis HLS 원본, AXI4-Stream wrapper, testbench
vivado/                    Vivado 2023.2 프로젝트와 Block Design source
vitis/dma_loopback_app/    Cortex-A9 bare-metal 통합 보드 테스트
artifacts/pynq-z1/         최종 XSA, BIT, HWH
docs/                      아키텍처와 검증 기록
scripts/                   HLS 검증/패키징 보조 스크립트
```

자세한 설명은 [아키텍처](docs/architecture.md), [검증 결과](docs/validation.md), [폴더 구성](docs/repository-layout.md)을 참고한다.

## 사용 도구

- Board: Digilent PYNQ-Z1 (`xc7z020clg400-1`)
- Vivado 2023.2
- Vitis Unified IDE / Vitis HLS 2023.2
- PYNQ 3.1.1
- PL Clock: 100 MHz

## 빌드 순서

1. Xilinx 2023.2 환경을 활성화한다.
2. `./scripts/run_hls_checks.sh`로 C Simulation을 실행한다.
3. `./scripts/package_hls_ip.sh`로 네 개의 HLS IP를 생성한다.
4. `vivado/pynq_motion_roi.xpr`를 연다.
5. Block Design을 검증하고 Bitstream/XSA를 생성한다.
6. Vitis에서 `vitis/dma_loopback_app`을 플랫폼에 연결해 보드 테스트한다.

이미 생성된 PYNQ Overlay를 사용할 경우 [artifacts/pynq-z1](artifacts/pynq-z1)의 같은 basename을 가진 `.bit`와 `.hwh`를 함께 사용한다.

## 미구현 범위

- RTSP/IP Camera 입력 및 H.264/H.265 하드웨어 Decode
- Morphology
- ROI Merge/Margin 및 NONE/ROI/FULL/FALLBACK 정책
- 원본 ROI Crop DMA
- 외부 GPU/YOLOv8 연동
- IRQ 기반 완료 처리

이 항목들은 현재 구현 완료 범위와 구분하여 후속 단계에서 개발한다.

## 데이터셋

영상 파일은 저장소에 포함하지 않는다. 검증에는 OpenCV `vtest.avi`를 사용했으며, 준비 방법은 [datasets/README.md](datasets/README.md)를 참고한다.

