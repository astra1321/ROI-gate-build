# Validation Dataset

Git 저장소에는 영상 데이터를 포함하지 않는다.

초기 실제 영상 검증에는 OpenCV의 `vtest.avi`를 사용했다. 실행 시 PYNQ Notebook 또는 테스트 스크립트와 같은 디렉터리에 사용자가 직접 배치한다.

```text
pynq_motion/
  pynq_motion_ccl_ddr.bit
  pynq_motion_ccl_ddr.hwh
  vtest.avi
```

사내 CCTV, Oxford Town Centre 등 추가 데이터는 각각의 이용 조건과 보안 정책을 확인한 후 별도로 준비한다.
