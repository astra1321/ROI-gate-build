# Validation Results

## 검증 단계

| 검증 항목 | 결과 |
|---|---|
| AXI DMA Loopback | PASS |
| BGR2Gray C Simulation | PASS |
| BGR2Gray C/RTL Co-simulation | PASS |
| BGR2Gray PYNQ-Z1 Board Test | PASS |
| Bilinear Resize C/OpenCV 비교 | PASS |
| Bilinear Resize Board Test | PASS |
| Frame Difference/Threshold Test | PASS |
| Frame History/Reset Test | PASS |
| DDR CCL/ROI Board Test | PASS |
| 실제 `vtest.avi` ROI Generation | PASS |

## 통합 하드웨어 테스트

Bare-metal 애플리케이션은 다음 네 조건을 검증한다.

1. First Frame: History 초기화, ROI 0개
2. Motion ROI: Motion Mask에서 8-connected component 생성 및 ROI 좌표 확인
3. Same Frame: Difference 0, ROI 0개
4. History Reset: History 재초기화, ROI 0개

최종 출력:

```text
BGR2GRAY + RESIZE + FRAME DIFF + DDR CCL ROI HARDWARE TEST: PASS
```

## 실제 영상 검증

- Input: OpenCV `vtest.avi`
- Resolution: 768x576 BGR
- Frame rate: 10 FPS source
- Analysis resolution: 384x216 Gray
- Threshold: 20
- Max ROI: 16

예시 두 번째 프레임 결과:

```text
qualified components = 3
ROI count = 3
ROI[0] = x:127, y:82, width:24, height:34, area:344
ROI[1] = x:317, y:90, width:25, height:32, area:331
ROI[2] = x:249, y:59, width:16, height:30, area:146
```

## 구현 결과

| 자원 | 사용량 | 전체 | 사용률 |
|---|---:|---:|---:|
| LUT | 15,193 | 53,200 | 28.56% |
| Flip-Flop | 21,873 | 106,400 | 20.56% |
| BRAM Tile | 90 | 140 | 64.29% |
| DSP | 15 | 220 | 6.82% |

100 MHz에서 WNS `+0.300 ns`, TNS `0.000 ns`로 Timing Closure를 통과했다.

표시 FPS는 Python/Jupyter JPEG 시각화까지 포함한 End-to-End 값이며 PL 파이프라인 단독 처리율이 아니다.
