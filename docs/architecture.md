# Hardware Architecture

## PS와 PL 역할 분담

### PYNQ-Z1 PS (ARM Cortex-A9 + Linux)

- OpenCV로 압축 영상을 디코딩하여 `768x576` BGR 프레임 생성
- BGR 픽셀을 32-bit word로 packing하여 PS DDR 입력 버퍼에 저장
- AXI4-Lite로 각 HLS IP의 크기, threshold, MinArea, MaxROI, reset 값을 설정
- AXI DMA MM2S/S2MM 실행
- Raw ROI Descriptor를 파싱하여 원본 영상 좌표에 Overlay

### PYNQ-Z1 PL (FPGA)

1. `axis_bgr2gray`
   - 입력: `TDATA[7:0]=B`, `[15:8]=G`, `[23:16]=R`
   - 출력: `TDATA[7:0]=Gray`
   - 픽셀당 한 번의 정수 연산으로 Gray 생성
2. `axis_resize_gray`
   - 16-bit fixed-point bilinear interpolation
   - 검증 경로는 `768x576 -> 384x216`
   - 최대 입력 1920x1080, 최대 출력 384x216
3. `axis_frame_diff`
   - 내부 BRAM에 이전 384x216 Gray 프레임 저장
   - `difference=abs(current-previous)`
   - `difference >= threshold`이면 `TDATA[8]=1`
   - 첫 프레임, 크기 변경, reset 시 Difference/Motion을 0으로 출력하고 History만 초기화
4. `axis_ccl_roi_ddr`
   - Motion bit를 프레임 단위로 수신
   - 8-connected two-pass CCL 수행
   - Label Image는 AXI4 master를 통해 PS DDR에 저장
   - MinArea를 통과한 Component를 면적 내림차순으로 정렬
   - 최대 16개 Raw ROI Descriptor 출력

## 인터페이스

### AXI4-Stream

- DMA MM2S부터 CCL까지 영상 데이터 직결
- CCL ROI Descriptor부터 DMA S2MM까지 결과 데이터 직결
- `TVALID/TREADY` backpressure 지원
- `TLAST`로 입력 프레임 또는 출력 ROI 패킷의 끝 표시

### AXI4-Lite

| IP | Base address | 주요 설정 |
|---|---:|---|
| BGR2Gray | `0x4000_0000` | start/status |
| Resize | `0x4001_0000` | src/dst width, height |
| FrameDiff | `0x4002_0000` | width, height, threshold, history reset |
| CCL ROI | `0x4003_0000` | label DDR address, width, height, MinArea, MaxROI |
| AXI DMA | `0x4040_0000` | MM2S/S2MM control |

### AXI4 Memory-Mapped

- DMA MM2S: PS DDR read
- DMA S2MM: PS DDR write
- CCL `M_AXI_GMEM`: Label Image DDR read/write
- 세 master 모두 PS `S_AXI_HP0`로 연결

## 하드웨어/소프트웨어 경계

```text
PL hardware
BGR2Gray -> Resize -> FrameDiff/Threshold -> CCL -> MinArea/Top-K

PS software
Raw ROI parse -> ROI Merge -> Margin -> Cost calculation
-> NONE/ROI/FULL/FALLBACK -> 초기 ROI Crop -> GPU 전송
```

픽셀마다 반복되는 연산과 Connected Component 추출은 PL에서 처리한다. 최대 16개의 Descriptor 이후 정책은 데이터량이 작고 변경 가능성이 높으므로 PS에서 처리하는 구조다.
