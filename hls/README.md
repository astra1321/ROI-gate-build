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

## 전체 데이터 흐름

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

## 파일 이름 구분

| 파일 형식 | 역할 |
|---|---|
| `*_ref.c` | 알고리즘을 독립적으로 확인하기 위한 C 기준 모델 또는 정답지 |
| `axis_*.cpp` | AXI4-Stream/AXI4-Lite 인터페이스가 포함된 실제 HLS 합성 Top |
| `tb_*_ref.c` | 순수 C 기준 모델 단위 테스트 |
| `tb_axis_*.cpp` | 실제 AXI HLS Top Function의 C Simulation 테스트 |
| `hls_config.cfg` | 합성 Top, 소스, 테스트벤치, FPGA Part, Clock 설정 |
| `vitis-comp.json` | Vitis Unified IDE 컴포넌트 정보 |

C 기준 모델은 알고리즘의 입력과 예상 출력 관계를 먼저 검증하기 위한 정답지 역할을 한다.
`axis_*.cpp`는 해당 알고리즘에 AXI 인터페이스와 스트림 제어를 추가한 실제 하드웨어 IP의 Top Function이다.

---

## 1. BGR → Gray

디렉터리:

```text
bgr2gray_hls/
```

기능:

```text
32-bit BGR Pixel → 8-bit Grayscale Pixel
```

Gray 계산식:

```text
Gray = (29 × B + 150 × G + 77 × R + 128) >> 8
```

부동소수점을 사용하지 않는 정수 근사식이다.

입력 데이터 배치:

```text
TDATA[7:0]   = Blue
TDATA[15:8]  = Green
TDATA[23:16] = Red
TDATA[31:24] = Reserved
```

출력 데이터 배치:

```text
TDATA[7:0]  = Gray
TDATA[31:8] = 0
```

### `bgr2gray_hls.c`

한 픽셀의 B, G, R 값을 Gray 값으로 변환하는 C 연산 코어다.

- Gray 변환 공식 구현
- AXI 인터페이스 없음
- `axis_bgr2gray.cpp`에서 호출
- `PIPELINE II=1` 적용

### `axis_bgr2gray.cpp`

DMA와 연결되는 실제 HLS 합성 Top이다.

- Top Function: `axis_bgr2gray`
- 입력: 32-bit AXI4-Stream
- 출력: 32-bit AXI4-Stream
- `bgr2gray_hls()` C 연산 코어 호출
- `TVALID`, `TREADY`, `TLAST`, `TKEEP`, `TSTRB` 처리
- AXI4-Lite 제어 인터페이스 생성
- 1 Clock당 1 Pixel 처리를 목표로 함

### `tb_bgr2gray.c`

순수 C Gray 연산 코어의 단위 테스트다.

- Black, White
- Red, Green, Blue
- 임의 BGR 값

### `tb_axis_bgr2gray.cpp`

AXI4-Stream이 포함된 실제 `axis_bgr2gray` Top Function 테스트다.

- BGR 입력 패킹
- Gray 출력값
- AXI Stream 데이터 전달
- 마지막 Pixel의 `TLAST`
- 출력 순서

### `hls_config.cfg`

```text
Top Function : axis_bgr2gray
Device       : xc7z020clg400-1
Clock        : 10 ns / 100 MHz
Design File  : bgr2gray_hls.c
Design File  : axis_bgr2gray.cpp
Test Bench   : tb_axis_bgr2gray.cpp
```

---

## 2. Bilinear Gray Resize

디렉터리:

```text
resize_gray_hls/
```

기능:

```text
입력 Gray Frame → Bilinear Resize → 축소 Gray Frame
```

현재 보드 검증 크기:

```text
768×576 → 384×216
```

설계상 최대 크기:

```text
최대 입력 : 1920×1080
최대 출력 : 384×216
```

좌표와 보간 계수는 부동소수점 대신 16-bit Fixed-Point 방식으로 계산한다.

### `resize_gray_ref.c`

Bilinear Resize 알고리즘의 순수 C 기준 모델이다.

- 소프트웨어 정답지 역할
- Fixed-Point 좌표 계산
- 주변 4개 Pixel을 사용한 Bilinear Interpolation
- OpenCV `INTER_LINEAR` 결과와 비교할 때 사용
- AXI 인터페이스 없음

### `axis_resize_gray.cpp`

Bilinear Resize를 스트림 하드웨어로 구현한 실제 HLS 합성 Top이다.

- Top Function: `axis_resize_gray`
- 입력: Gray AXI4-Stream
- 출력: Resize Gray AXI4-Stream
- 입력 및 출력 해상도를 AXI4-Lite로 설정
- 2-Line Buffer 사용
- Fixed-Point Bilinear Interpolation
- 출력 Frame의 마지막 Pixel에서 `TLAST` 생성

AXI4-Lite 설정값:

```text
src_width
src_height
dst_width
dst_height
```

### `tb_resize_gray_ref.c`

순수 C Bilinear Resize 기준 모델 테스트다.

```text
입력  : 8×4 Gray
출력  : 4×2 Gray
결과  : 5  7  9 11
       21 23 25 27
```

해당 출력은 OpenCV Bilinear Resize 결과와 비교해 일치함을 확인했다.

### `tb_axis_resize_gray.cpp`

실제 AXI4-Stream Resize Top Function 테스트다.

- Gray 입력 Stream
- Resize 결과값
- 입력/출력 크기
- Pixel 출력 개수
- 마지막 출력의 `TLAST`
- AXI Stream 데이터 순서

### `hls_config.cfg`

```text
Top Function : axis_resize_gray
Device       : xc7z020clg400-1
Clock        : 10 ns / 100 MHz
Design File  : resize_gray_ref.c
Design File  : axis_resize_gray.cpp
Test Bench   : tb_axis_resize_gray.cpp
```

`axis_resize_gray.cpp`가 실제 합성 Top이며, `resize_gray_ref.c`는 알고리즘 결과 비교용 C 기준 모델이다.

---

## 3. Frame Difference / Motion Mask

디렉터리:

```text
frame_diff_hls/
```

기능:

```text
Current Gray Frame
        ↓
abs(Current - Previous)
        ↓
Difference >= Threshold
        ↓
Motion Mask
```

출력 데이터 배치:

```text
TDATA[7:0]  = Difference
TDATA[8]    = Motion
TDATA[31:9] = 0
```

Motion 판정식:

```text
Difference >= Threshold → Motion = 1
Difference <  Threshold → Motion = 0
```

### `frame_diff_ref.c`

Frame Difference와 Threshold 동작을 검증하기 위한 순수 C 기준 모델이다.

- 현재 프레임과 이전 프레임 비교
- 절댓값 차이 계산
- Threshold 비교
- Previous Frame History 관리
- 첫 프레임 처리
- History Reset 처리
- AXI 인터페이스 없음

### `axis_frame_diff.cpp`

실제 AXI4-Stream Frame Difference HLS 합성 Top이다.

- Top Function: `axis_frame_diff`
- 입력: Resize Gray AXI4-Stream
- 출력: Difference + Motion AXI4-Stream
- 이전 Gray Frame을 내부 BRAM에 저장
- 현재 Pixel과 이전 Pixel 비교
- 현재 Pixel을 다음 프레임 History로 갱신
- Threshold와 Frame 크기를 AXI4-Lite로 설정

AXI4-Lite 설정값:

```text
width
height
threshold
reset_history
```

첫 번째 프레임 또는 `reset_history=1`인 경우:

```text
Difference = 0
Motion = 0
현재 프레임을 Previous Frame으로 저장
```

그 이후 프레임:

```text
Difference = abs(Current - Previous)
Motion = Difference >= Threshold
Previous = Current
```

### `tb_frame_diff_ref.c`

순수 C 기준 모델 테스트다.

- First Frame
- Frame Difference
- Threshold 경계값
- Same Frame
- History Reset

### `tb_axis_frame_diff.cpp`

실제 AXI4-Stream Frame Difference Top Function 테스트다.

- Difference 값
- Motion Bit
- Threshold 이상/미만 판정
- First Frame 출력
- Same Frame 출력
- History Reset
- `TLAST` 전달

### `hls_config.cfg`

```text
Top Function : axis_frame_diff
Device       : xc7z020clg400-1
Clock        : 10 ns / 100 MHz
Design File  : frame_diff_ref.c
Design File  : axis_frame_diff.cpp
Test Bench   : tb_axis_frame_diff.cpp
```

---

## 4. DDR 기반 CCL / Raw ROI 생성

디렉터리:

```text
ccl_roi_hls/
```

기능:

```text
Motion Mask
    ↓
8-Connected Component Labeling
    ↓
Component Area / Bounding Box 계산
    ↓
MinArea Filter
    ↓
Area Top-K
    ↓
Raw ROI Descriptor
```

지원 범위:

```text
최대 해상도 : 384×216
최대 Label  : 8192
최대 ROI    : 16
```

8-Connected CCL에서 현재 Pixel보다 먼저 처리된 다음 이웃을 확인한다.

```text
NW, N, NE, W
```

Label Image는 PL 내부 BRAM이 아니라 PS DDR에 저장한다.

### `ccl_roi_ref.h`

CCL 관련 공통 상수, 상태값, ROI 자료형을 정의한다.

주요 제한값:

```text
CCL_MAX_WIDTH
CCL_MAX_HEIGHT
CCL_MAX_PIXELS
CCL_MAX_LABELS
CCL_MAX_ROIS
```

ROI 자료형:

```c
typedef struct {
    uint16_t x;
    uint16_t y;
    uint16_t width;
    uint16_t height;
    uint32_t area;
    uint16_t label;
} roi_descriptor_t;
```

### `ccl_roi_ref.c`

내부 배열을 사용하는 순수 C CCL 기준 모델이다.

- 알고리즘 정답지 역할
- 8-Connected CCL
- Union-Find 기반 Label 병합
- Component Area 계산
- Bounding Box 계산
- MinArea Filter
- Area Top-K
- AXI 및 외부 DDR 인터페이스 없음

### `ccl_roi_ddr_core.c`

실제 HLS IP에서 사용하는 DDR 기반 CCL 연산 코어다.

- Label Image를 외부 DDR에 저장
- 8-Connected CCL
- Union-Find Label 병합
- Component별 Area와 Bounding Box 계산
- MinArea Filter
- Area 기준 Top-K 선택
- `axis_ccl_roi_ddr.cpp`에서 호출

### `axis_ccl_roi_ddr.cpp`

AXI DMA 및 PS DDR과 연결되는 실제 HLS 합성 Top이다.

- Top Function: `axis_ccl_roi_ddr`
- 입력: Motion Mask AXI4-Stream
- 출력: Raw ROI Descriptor AXI4-Stream
- Label Memory: AXI4 Memory-Mapped Master
- 제어: AXI4-Lite
- `ccl_roi_ddr_core()` 호출
- ROI Header와 Descriptor를 32-bit Word로 패킹
- 마지막 Descriptor Word에서 `TLAST` 생성

AXI4-Lite 설정값:

```text
label_image_ddr_address
width
height
min_area
max_roi_count
```

### `tb_ccl_roi_ref.c`

순수 C CCL 기준 모델 테스트다.

- 빈 Motion Mask
- Connected Component 분리
- Bounding Box 계산
- MinArea Filter
- Top-K
- 동일 면적 ROI 정렬 순서
- 잘못된 입력값
- Label Overflow 상태

### `tb_axis_ccl_roi_ddr.cpp`

실제 DDR/AXI Stream CCL Top Function 테스트다.

- Motion Mask Stream 입력
- DDR Label Image 접근
- Empty Mask
- 복수 ROI
- MinArea
- Top-K
- ROI Header
- ROI Descriptor Word Packing
- `TLAST`

### `hls_config.cfg`

```text
Top Function : axis_ccl_roi_ddr
Device       : xc7z020clg400-1
Clock        : 10 ns / 100 MHz
Design File  : ccl_roi_ddr_core.c
Design File  : axis_ccl_roi_ddr.cpp
Test Bench   : tb_axis_ccl_roi_ddr.cpp
```

---

## Raw ROI Descriptor 출력 형식

첫 번째 32-bit Word는 Header다.

```text
Header[7:0]   = ROI Count
Header[15:8]  = Status
Header[31:16] = Qualified Component Count
```

각 ROI는 4개의 32-bit Word로 출력된다.

```text
Word 0 = { y[15:0], x[15:0] }
Word 1 = { height[15:0], width[15:0] }
Word 2 = area[31:0]
Word 3 = { reserved[15:0], label[15:0] }
```

PS에서는 다음 구조로 복원한다.

```c
struct roi_descriptor {
    uint16_t x;
    uint16_t y;
    uint16_t width;
    uint16_t height;
    uint32_t area;
    uint16_t label;
};
```

---

## 실행 스크립트

### `scripts/run_hls_checks.sh`

4개 HLS 컴포넌트의 AXI Top C Simulation을 순서대로 실행한다.

저장소 루트에서 실행:

```bash
./scripts/run_hls_checks.sh
```

검증 대상:

```text
axis_bgr2gray
axis_resize_gray
axis_frame_diff
axis_ccl_roi_ddr
```

### `scripts/package_hls_ip.sh`

4개 HLS 컴포넌트를 합성하고 Vivado IP로 패키징한다.

저장소 루트에서 실행:

```bash
./scripts/package_hls_ip.sh
```

생성된 IP는 Vivado Block Design에서 다음 순서로 연결한다.

```text
AXI DMA MM2S
→ axis_bgr2gray
→ axis_resize_gray
→ axis_frame_diff
→ axis_ccl_roi_ddr
→ AXI DMA S2MM
```

## 핵심 구분

- C 기준 모델: 알고리즘 검증과 예상 결과 생성
- `axis_*.cpp`: AXI 인터페이스를 포함한 실제 합성 대상
- `tb_*.c`: C 기준 모델 테스트
- `tb_axis_*.cpp`: 실제 HLS Top Function 테스트
- `hls_config.cfg`: HLS 빌드 설정
- `vitis-comp.json`: Vitis IDE 컴포넌트 설정

