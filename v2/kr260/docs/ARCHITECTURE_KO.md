# 하드웨어 구조와 채널 동작

## BDC 외부 계약

| 포트 | 방향 | 설명 |
|---|---|---|
| `S_AXI_CONTROL` | Slave | AXI-Lite 제어 주소 공간 |
| `M_AXI_DMA` | Master | DMA 입력/출력 DDR 접근, 128-bit |
| `M_AXI_MODEL` | Master | MOG2 모델 DDR 접근, 128-bit |
| `aclk` | Input | 공통 클록, 제작 설계 메타데이터 약 96.97 MHz |
| `aresetn` | Input | active-low reset |

## 채널 스케줄

```text
transaction 0: ch0 frame N
transaction 1: ch1 frame N
transaction 2: ch2 frame N
transaction 3: ch3 frame N
transaction 4: ch0 frame N+1
...
```

각 transaction은 한 프레임을 끝까지 처리한다. 채널 0이 다음 블록으로 이동한 순간 채널 1 프레임이 앞 블록에 동시에 들어가는 프레임 중첩 스케줄러는 현재 런타임에 없다. 내부 HLS IP의 pixel/단계 파이프라인은 별개로 동작한다.

## 상태 보존

런타임은 선택한 채널 번호와 채널별 MOG2 모델 물리주소를 `ap_start` 전에 기록한다. 동일 채널의 다음 프레임 전에 MOG2 DDR store 완료까지 기다린다. CCL/Closing/ROI Merge는 transaction 단위 스트림 처리이며 지속 채널 상태를 갖지 않는다.

## 출력

DMA S2MM 출력은 header 1 word + ROI당 4 word 패킷이다. 최종 JSONL은 `channel`, 1-based `frame`, `status`, `qualified_count`, `hls_ms`, `rois`를 포함한다. 좌표계는 640×360이다.

