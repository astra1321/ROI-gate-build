# 최종 검증 결과

## HLS/RTL

- ROI Merge 기존 프로젝트 C simulation: 22 tests, errors 0, PASS
- scene008 실제 패킷 12프레임 + 최대 부하 8종 랜덤 AXIS stall RTL cosim: mismatch 0, PASS
- 결함 대조군인 공유 receiver(`INLINE off`): mismatch 16, FAIL
- 수정 후 Main/MOG READ_BODY가 별도 RTL module로 생성되고 두 루프 Final II=1

## Vivado

- Validate Design 통과
- Implementation 완료
- write_bitstream 완료
- timing: WNS 0.149 ns, TNS 0, WHS 0.010 ns
- `All user specified timing constraints are met.`
- final XSA는 이 routed run에서 bit 포함으로 추출

## KR260 실보드 4채널 장시간 시험

| 항목 | 결과 |
|---|---:|
| 채널 | 서로 다른 4개 영상 |
| 프레임 | 채널당 2,500, 총 10,000 |
| 종료 코드 | 0 |
| frame 번호 | 모든 채널 1..2500 연속 |
| 평균 starve | 0.354 ms |
| 평균 hw_wait | 5.613 ms |
| 평균 전체 | 6.035 ms/iteration |
| 처리율 | 총 165.7 fps, 채널당 41.4 fps |
| 4채널 30 fps 기준 | 8.3 ms/iteration 이하, 충족 |
| 0x04/0x08 오류 | 0 |

실보드 터미널 로그와 ROI JSONL 원자료는 별도 하드웨어 인계본에 보관했다.

## 범위

실보드 통과는 제공 KR260 Top, bit, 런타임 조합에 대한 결과다. 상대 팀 상위 설계에 BDC를 통합한 뒤에는 그 프로젝트에서 주소·클록·DDR 연결·타이밍·실보드를 다시 검증해야 한다.

