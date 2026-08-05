# Repository Layout

## 포함한 파일

- HLS 연산 기준 C 소스
- AXI4-Stream HLS wrapper
- 각 HLS 블록의 testbench와 `hls_config.cfg`
- Vivado `.xpr`, Block Design `.bd`, IP customization `.xci`
- 초기 `absdiff_threshold` RTL 단위 검증 소스와 testbench
- Vitis Cortex-A9 bare-metal 통합 테스트 소스
- 최종 PYNQ-Z1 `.xsa`, `.bit`, `.hwh`
- 시스템 구조 및 검증 문서

## 제외한 파일

- Vivado `.cache`, `.gen`, `.runs`, `.sim`, `.ip_user_files`
- HLS `csim`, `syn`, `sim`, `impl`, 로그와 컴파일 중간 결과
- Vitis BSP, platform export, ELF build 결과
- OpenCV `vtest.avi` 및 기타 데이터셋
- 임시 `.xclbin`, editor cache, lock 파일

제외 항목은 모두 도구가 다시 생성할 수 있거나 배포 대상이 아닌 데이터다. 최종 보드 실행에 필요한 BIT/HWH/XSA만 명시적으로 `artifacts/`에 보관한다.

## 초기 RTL 파일

`vivado/pynq_motion_roi.srcs/sources_1/new`의 `absdiff_threshold.v`와 `axis_absdiff_threshold.v`는 HLS FrameDiff 이전에 수행한 RTL 단위 검증 자산이다. 최종 Block Design의 활성 FrameDiff 경로는 `hls/frame_diff_hls/axis_frame_diff.cpp`에서 생성한 HLS IP를 사용한다.
