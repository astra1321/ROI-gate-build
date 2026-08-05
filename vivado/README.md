# Vivado Project

`pynq_motion_roi.xpr`은 Vivado 2023.2와 PYNQ-Z1 board file을 기준으로 한다.

프로젝트를 열기 전에 저장소 루트에서 다음 명령으로 HLS IP를 생성한다.

```bash
./scripts/package_hls_ip.sh
```

XPR의 IP Repository 경로는 저장소의 `../hls/*/*/hls/impl/ip` 상대경로를 사용하도록 정리했다. Vivado에서 IP Catalog를 Refresh한 후 Block Design을 열고 Validate Design을 실행한다.
