# 상대 상위 Vivado 설계에 통합

## 1. IP 저장소 등록

Vivado 2023.2에서 상대 프로젝트를 열고 Settings → IP → Repository에 `ip_repo/` 아래 9개 폴더를 등록한다.

## 2. BDC 추가

`bd/motion_option_b_subsystem/motion_option_b_subsystem.bd`를 Design Sources에 추가하고 기존 상위 BD에 BDC instance로 배치한다. 기존 Top은 바꾸지 않는다.

```tcl
source /압축해제경로/scripts/01_add_subsystem.tcl
motion_option_b::register_sources
motion_option_b::insert motion_option_b_subs_0
```

## 3. 외부 연결

| BDC 포트 | 연결 대상 |
|---|---|
| `S_AXI_CONTROL` | PS AXI master 또는 control interconnect |
| `M_AXI_DMA` | DDR 접근 가능한 PS HP/HPC 경로 |
| `M_AXI_MODEL` | MOG2 모델용 DDR 경로 |
| `aclk` | AXI와 일치하는 PL clock |
| `aresetn` | 같은 clock domain의 peripheral resetn |

## 4. 저장된 내부 주소

| 내부 블록 | BDC 주소 |
|---|---:|
| DMA | `0xA0000000` |
| Main Closing | `0xA0010000` |
| Main CCL32 | `0xA0020000` |
| Scout Resize | `0xA0040000` |
| MOG2 | `0xA0050000` |
| History Diff | `0xA0060000` |
| Patch LIF | `0xA0070000` |
| MOG Closing 5×5 | `0xA0090000` |
| MOG CCL48 | `0xA00A0000` |
| ROI Merge Top32 | `0xA00B0000` |

주소는 상대 설계에서 바꿔도 된다. 제공 런타임은 실보드 Top의 ROI Merge 주소 `0xA0030000`을 사용하므로 BDC 주소를 유지하면 런타임 define을 `0xA00B0000`으로 바꾼다.

## 5. 빌드 순서

1. Report IP Status에서 패키지 저장소가 선택됐는지 확인
2. Validate Design
3. Generate Output Products
4. Synthesis
5. Implementation 및 timing 확인
6. Generate Bitstream
7. 상대 설계에서 XSA export
8. device tree와 런타임 주소 반영

## 6. 구조 확인 기준

- Y Unpack 없음
- Main Resize 없음
- Scout Resize 1개만 존재
- DMA MM2S가 Broadcaster 0에 직접 연결
- Broadcaster 0 M00이 Broadcaster 1로 직접 연결
- Broadcaster 0 M01이 Scout Resize와 Patch LIF로 연결
- Broadcaster 1이 History Y와 MOG2에 원본 640×360 Y를 공급
