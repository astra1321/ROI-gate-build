# Vitis Board Test

`dma_loopback_app`은 최종 통합 파이프라인을 Cortex-A9 bare-metal 환경에서 검증한 애플리케이션이다.

- AXI DMA Simple mode 사용
- AXI4-Lite로 네 HLS IP 설정 및 시작
- Downstream부터 IP를 시작한 뒤 MM2S 입력 전송
- CCL Header/ROI Descriptor 검사
- First Frame, Motion ROI, Same Frame, History Reset 검증

플랫폼을 새로 만들 때 `artifacts/pynq-z1/pynq_motion_ccl_ddr.xsa`를 Hardware Specification으로 지정한다.
저장소의 `vitis` 디렉터리를 Vitis workspace로 사용하고 플랫폼 이름을 `pynq_dma_platform`으로 생성하면,
애플리케이션의 상대경로 설정을 그대로 사용할 수 있다. 다른 이름이나 위치를 사용하면 Vitis의
`Switch Platform`에서 새 플랫폼을 선택한다.
