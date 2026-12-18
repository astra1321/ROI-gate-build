# V2 · KR260 4채널 Motion ROI Gate

[V1 PYNQ-Z1 프로토타입](../../README.md)에서 발전시킨 KR260 구현입니다. FPGA가 움직임 영역의 ROI 좌표를 생성하고, 후단 객체 검출기는 그 좌표를 사용해 처리할 영상 영역을 좁힙니다.

## 시스템 아키텍처

[![KR260 V2 4채널 MOG2 모션 ROI 시스템 아키텍처](docs/images/kr260-v2-motion-roi-architecture.png)](docs/images/kr260-v2-motion-roi-architecture.png)

## 프레임 데이터 흐름

```mermaid
flowchart LR
    Y["DDR · 640×360 Y"] --> D["AXI DMA MM2S + AXIS Broadcasters"]
    D --> H["Main · Tile History Diff"]
    D --> S["Scout Resize 320×180 → Patch LIF"]
    S --> H
    H --> C["Closing 3×3 → CCL32"]
    D --> M["MOG2 · 고정소수점 K=2"]
    M <-->|"모델 읽기·쓰기"| B["채널별 DDR 배경 모델"]
    M --> F["Closing 5×5 → CCL48"]
    C --> R["ROI Merge Top32"]
    F --> R
    R --> O["AXI DMA S2MM → DDR ROI 패킷"]
```

C 런타임은 입력이 준비된 채널을 프레임 단위로 라운드로빈 선택합니다. 네 채널은 하나의 FPGA 체인을 공유하며, Patch LIF·History Diff·MOG2의 상태는 채널별로 유지합니다. MOG2 배경 모델은 채널당 3,686,400바이트를 DDR에 사용합니다.

## KR260 보드 검증

| 항목 | 결과 |
|---|---:|
| 입력 및 처리량 | 서로 다른 640×360 영상 4개, 채널당 2,500프레임 |
| 출력 | 총 10,000프레임, 모든 채널 1–2,500 연속 |
| ROI 패킷 형식·박스 오류 (`0x04` / `0x08`) | 0건 |
| 평균 보드 ROI 처리 루프 | 6.035 ms/프레임, 전체 165.7 fps |
| Vivado 구현 타이밍 | WNS +0.149 ns, TNS 0 |

처리 속도는 보드의 ROI 처리 루프를 기준으로 측정했습니다.

## 소스와 재현 자료

- [`hls_sources/`](hls_sources/)에는 MOG2, Patch LIF, History Diff, 두 Closing·CCL 경로와 ROI Merge를 포함한 HLS IP 9종의 소스가 있습니다.
- [`bd/`](bd/)와 [`ip_repo/`](ip_repo/)는 Vivado 상위 설계에서 ROI 체인을 단일 BDC로 통합하는 데 사용합니다.
- [`runtime/`](runtime/)에는 4채널 입력 스케줄링과 채널 태그가 붙은 JSONL 출력을 담당하는 C 런타임이 있습니다.
- [아키텍처](docs/ARCHITECTURE_KO.md) · [Vivado 통합](docs/INTEGRATION_KO.md) · [런타임 실행](docs/RUNTIME_AND_TEST_KO.md) · [검증 결과](docs/VALIDATION_KO.md)
