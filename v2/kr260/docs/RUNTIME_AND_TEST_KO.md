# 런타임과 보드 시험

## 컴파일

```bash
gcc -O2 -std=gnu11 -Wall -Wextra -pthread \
  -o kr260_motion_b_4ch_tagged \
  runtime/kr260_motion_b_4ch_tagged.c
```

## 입력과 버퍼

- 입력: 채널별 640×360 NV12
- 프레임 크기: 345,600 bytes
- 최대 채널 수: 4
- 검증 시 `udmabuf0`, `udmabuf1`, `udmabuf2` 모두 16 MiB
- MOG2 상태: 채널당 3,686,400 bytes, 4채널 총 14,745,600 bytes
- `-A 2`: MOG CCL min_area=2

## 실행 예

```bash
mkdir -p result/perf
sudo ./kr260_motion_b_4ch_tagged \
  -n 2500 -A 2 -o result/perf \
  640 360 \
  ch0.nv12 ch1.nv12 ch2.nv12 ch3.nv12 \
  > result/roi.jsonl \
  2> result/runtime.log
```

런타임은 하나의 체인을 READY 채널 순서로 라운드로빈 시분할한다. JSONL에는 각 줄의 `channel`이 포함돼 있어 PC에서 네 영상에 좌표를 분리 적용할 수 있다.

## status 비트

| 비트 | 의미 |
|---:|---|
| 0x01 | CCL label/용량 계열 상태 |
| 0x04 | 패킷 protocol error |
| 0x08 | invalid box |
| 0x10 | Top32 후보 절삭 |

최종 10,000프레임 시험에서는 0x04와 0x08이 한 번도 없었다. 0x10은 ROI 후보가 출력 한도보다 많다는 표시이며 처리 정지가 아니다.

