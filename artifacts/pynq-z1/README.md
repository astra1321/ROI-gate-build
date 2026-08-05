# PYNQ-Z1 Artifacts

| 파일 | 용도 |
|---|---|
| `pynq_motion_ccl_ddr.xsa` | Vitis 플랫폼 생성용 Hardware Specification |
| `pynq_motion_ccl_ddr.bit` | PYNQ-Z1 PL configuration |
| `pynq_motion_ccl_ddr.hwh` | PYNQ Overlay IP/레지스터 메타데이터 |

PYNQ에서 `.bit`와 `.hwh`는 같은 basename을 유지해야 한다.

```python
from pynq import Overlay
overlay = Overlay("pynq_motion_ccl_ddr.bit")
print(overlay.ip_dict.keys())
```

영상 데이터와 Notebook은 실행 환경에 따라 달라지므로 artifact 폴더에 포함하지 않는다.
