// =============================================================================
// KR260 4-channel (공유 HW 체인 + channel_select 시분할) VCU + Motion ROI
// Option B runtime
// -----------------------------------------------------------------------------
// Data path (채널마다 독립적으로 실행, 파이프라인 스레드가 라운드로빈으로
// 채널을 골라 같은 HW 체인을 시분할한다):
//   omx_decoder -> tightly packed 640x360 NV12 FIFO (원본이 이미 640으로
//   리사이즈되어 들어온다고 가정 — 하드웨어에 더 이상 Main용 리사이즈가 없음)
//   -> cached u-dma-buf ring (채널별 슬롯, Y plane only is sent to AXI DMA)
//   -> broadcaster: Patch LIF/Main history branch (640 그대로) + parallel
//      MOG2 branch (640 그대로, 채널별 DDR 배경모델) + Scout resize branch
//      (640->320x180)
//   -> two CCL packets -> ROI merge Top32(margin PS 레지스터) -> ROI JSONL.
//
// History Diff/Patch LIF Scout는 내부 상태(history/membrane 등)를 채널별로
// 갖고 있고, 프레임마다 channel_select 레지스터를 ap_start보다 먼저 써서
// 어느 채널의 상태 슬라이스를 쓸지 하드웨어에 알려준다. MOG2는 내부 상태가
// 없는 대신 채널마다 별도의 DDR 배경모델 버퍼를 쓴다. CCL/ROI merge/Closing은
// 상태가 없어서 채널 구분이 필요 없다.
//
// The AXI DMA is reset exactly once during program initialization.  Every
// iteration only updates buffer addresses/lengths/channel_select, starts the
// eight HLS instances, and polls MM2S/S2MM idle.  No DMA interrupt or Linux
// DMA driver is used.
//
// Build on KR260:
//   gcc -O2 -Wall -Wextra -pthread -o kr260_motion_option_b kr260_motion_option_b.c
//
// Run (stdout is JSONL; diagnostics are stderr):
//   sudo ./kr260_motion_option_b -n 150 640 360 /tmp/ch0.fifo /tmp/ch1.fifo /tmp/ch2.fifo /tmp/ch3.fifo
//   Redirect stdout to row709_roi_150.jsonl.
//   입력 영상은 반드시 미리 640x360으로 리사이즈되어 있어야 한다
//   (하드웨어에 더 이상 Main용 1920->640 리사이즈가 없음).
//   경로 인자 개수가 곧 채널 수다 (1~4개).
// =============================================================================

#define _GNU_SOURCE

#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netdb.h>
#include <pthread.h>
#include <sched.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

// KR260 Motion Option B 실제 Vivado 주소맵
// (y_unpack/Main용 resize_gray 삭제 + 포트 정리로 주소가 밀려서 갱신함,
//  2026-09-22 kr260_motion_bd.hwh 기준)
#define DMA_BASE          0xA0000000UL
#define CLOSING_BASE      0xA0010000UL
#define CCL_BASE          0xA0020000UL
#define ROI_MERGE_BASE    0xA0030000UL
#define RESIZE_SCOUT_BASE 0xA0040000UL
#define MOG2_BASE         0xA0050000UL
#define HISTORY_BASE      0xA0060000UL
#define PATCH_LIF_BASE    0xA0070000UL
#define MOG_CLOSING_BASE  0xA0090000UL
#define MOG_CCL_BASE      0xA00A0000UL
#define REG_MAP_SIZE      0x1000UL

// AXI DMA 7.1
#define MM2S_DMACR   (0x00 / 4)
#define MM2S_DMASR   (0x04 / 4)
#define MM2S_SA      (0x18 / 4)
#define MM2S_LENGTH  (0x28 / 4)

#define S2MM_DMACR   (0x30 / 4)
#define S2MM_DMASR   (0x34 / 4)
#define S2MM_DA      (0x48 / 4)
#define S2MM_LENGTH  (0x58 / 4)

#define DMACR_RS          0x00000001U
#define DMACR_RESET       0x00000004U
#define DMASR_IDLE        0x00000002U
#define DMASR_ERROR_MASK  0x00000770U
#define DMASR_IRQ_MASK    0x00007000U

// 공통 HLS 제어
#define CTRL          (0x00 / 4)
#define CTRL_AP_START 0x00000001U

// ROI Merge Top32 (margin_y PS 레지스터화)
#define ROI_MERGE_MARGIN_X_MIN (0x10 / 4)
#define ROI_MERGE_MARGIN_Y_MIN (0x18 / 4)

// Scout Resize (Main은 리사이즈 없이 640 원본을 그대로 사용)
#define RESIZE_SRC_WIDTH  (0x10 / 4)
#define RESIZE_SRC_HEIGHT (0x18 / 4)
#define RESIZE_DST_WIDTH  (0x20 / 4)
#define RESIZE_DST_HEIGHT (0x28 / 4)

#define MAIN_WIDTH    640
#define MAIN_HEIGHT   360
#define SCOUT_WIDTH   320
#define SCOUT_HEIGHT  180

// Patch LIF Scout 12x12
#define PATCH_LIF_THRESHOLD_Q13   (0x10 / 4)
#define PATCH_LIF_RESET_STATE     (0x18 / 4)
#define PATCH_LIF_CHANNEL_SELECT  (0x20 / 4)

// MOG2 640x360
#define MOG2_MODEL_STATE_LO          (0x10 / 4)
#define MOG2_MODEL_STATE_HI          (0x14 / 4)
#define MOG2_VAR_THRESHOLD           (0x1C / 4)
#define MOG2_LEARNING_RATE_Q16       (0x24 / 4)
#define MOG2_BACKGROUND_RATIO_Q16    (0x2C / 4)
#define MOG2_WARMUP_FRAMES           (0x34 / 4)
#define MOG2_RESET_MODEL             (0x3C / 4)
#define MOG2_CHANNEL_SELECT          (0x64 / 4)

// Tile History Diff
#define HISTORY_THRESHOLD       (0x10 / 4)
#define HISTORY_RESET_HISTORY   (0x18 / 4)
#define HISTORY_CHANNEL_SELECT  (0x20 / 4)

// 블록별 상태 레지스터 (--diag 로 프레임마다 읽어 출력한다; 드라이버 헤더 기준)
#define HISTORY_ACTIVE_TILES    (0x28 / 4)
#define HISTORY_COLD_TILES      (0x38 / 4)
#define HISTORY_CACHE_OVERFLOW  (0x48 / 4)
#define PATCH_LIF_ACTIVE_TILES  (0x28 / 4)
#define PATCH_LIF_SPIKE_PATCHES (0x38 / 4)
#define PATCH_LIF_FLICKER       (0x48 / 4)
#define MOG2_FG_PIXELS          (0x44 / 4)
#define MOG2_MODEL_AGE          (0x54 / 4)

// Binary Closing
#define CLOSING_WIDTH  (0x10 / 4)
#define CLOSING_HEIGHT (0x18 / 4)

// CCL ROI
#define CCL_WIDTH         (0x10 / 4)
#define CCL_HEIGHT        (0x18 / 4)
#define CCL_MIN_AREA      (0x20 / 4)
#define CCL_MAX_ROI_COUNT (0x28 / 4)

#define CCL_MAX_ROIS 32
#define MOG_CCL_MAX_ROIS 48
#define OUTPUT_WORDS (1U + CCL_MAX_ROIS * 4U)
#define OUTPUT_BYTES (OUTPUT_WORDS * 4U)

#define MOG2_MODEL_BYTES (640ULL * 360ULL * 16ULL)

// 자동 min_area 조정 (직전 프레임들의 실제 ROI 개수 기반, 인과적)
#define MOG_ADAPTIVE_WINDOW   30
#define MOG_ADAPTIVE_HIGH     7.0
#define MOG_ADAPTIVE_LOW      4.0
#define MOG_ADAPTIVE_BUSY     6
#define MOG_ADAPTIVE_SPARSE   2

// 공유 HW 체인 + channel_select 시분할로 카메라 4채널을 순회한다.
#define MAX_CH    4
#define HW_MAX_CH 4

#define SLOT_ALIGN      4096UL
#define DMA_ADDR_LIMIT  0x100000000ULL   // xlnx,addrwidth=<0x20> -> 32비트 주소만 가능

// -----------------------------------------------------------------------------
// 유틸
// -----------------------------------------------------------------------------
static double elapsed_ms(const struct timespec *a, const struct timespec *b) {
    return (double)(b->tv_sec - a->tv_sec) * 1000.0
         + (double)(b->tv_nsec - a->tv_nsec) / 1e6;
}

static uint64_t now_us(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000ULL + (uint64_t)t.tv_nsec / 1000ULL;
}

typedef struct { double sum, min, max; long n; } stat_t;
static void stat_init(stat_t *s) { s->sum = 0; s->min = 1e18; s->max = -1e18; s->n = 0; }
static void stat_add(stat_t *s, double v) {
    s->sum += v;
    if (v < s->min) s->min = v;
    if (v > s->max) s->max = v;
    s->n++;
}
static double stat_mean(const stat_t *s) { return s->n ? s->sum / s->n : 0.0; }
static double stat_lo(const stat_t *s)   { return s->n ? s->min : 0.0; }
static double stat_hi(const stat_t *s)   { return s->n ? s->max : 0.0; }

static void die(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    fputc('\n', stderr);
    exit(1);
}

// -----------------------------------------------------------------------------
// u-dma-buf sysfs
// -----------------------------------------------------------------------------
static int udmabuf_read_attr(const char *name, const char *attr, char *out, size_t n) {
    char path[256];
    snprintf(path, sizeof(path), "/sys/class/u-dma-buf/%s/%s", name, attr);
    FILE *f = fopen(path, "r");
    if (!f) return -1;
    int ok = fgets(out, (int)n, f) != NULL;
    fclose(f);
    return ok ? 0 : -1;
}

static uint64_t udmabuf_phys(const char *name) {
    char buf[64];
    if (udmabuf_read_attr(name, "phys_addr", buf, sizeof(buf)) < 0)
        die("%s의 phys_addr를 못 읽음 - u-dma-buf가 로드됐는지 확인", name);
    return strtoull(buf, NULL, 16);   // phys_addr만 16진수
}

static uint64_t udmabuf_size(const char *name) {
    char buf[64];
    if (udmabuf_read_attr(name, "size", buf, sizeof(buf)) < 0)
        die("%s의 size를 못 읽음", name);
    return strtoull(buf, NULL, 10);
}

// 캐시드 u-dma-buf의 명시적 캐시 관리 핸들.
// sysfs 속성이 프로세스 전체에 하나뿐(디바이스당 하나)이라, 슬롯마다 다른
// offset/size를 쓰려면 이 4번의 write를 원자적으로 묶어야 한다 -> mutex.
typedef struct {
    int  fd_offset, fd_size, fd_dir, fd_for_device;
    int  available;
    pthread_mutex_t lock;
} cache_sync_t;

static int open_attr_wr(const char *name, const char *attr) {
    char path[256];
    snprintf(path, sizeof(path), "/sys/class/u-dma-buf/%s/%s", name, attr);
    return open(path, O_WRONLY);
}

static void cache_sync_init(cache_sync_t *cs, const char *name) {
    memset(cs, 0, sizeof(*cs));
    pthread_mutex_init(&cs->lock, NULL);
    cs->fd_offset     = open_attr_wr(name, "sync_offset");
    cs->fd_size       = open_attr_wr(name, "sync_size");
    cs->fd_dir        = open_attr_wr(name, "sync_direction");
    cs->fd_for_device = open_attr_wr(name, "sync_for_device");
    cs->available = (cs->fd_offset >= 0 && cs->fd_size >= 0 &&
                     cs->fd_dir >= 0 && cs->fd_for_device >= 0);
}

static void cache_sync_close(cache_sync_t *cs) {
    if (cs->fd_offset >= 0) close(cs->fd_offset);
    if (cs->fd_size >= 0) close(cs->fd_size);
    if (cs->fd_dir >= 0) close(cs->fd_dir);
    if (cs->fd_for_device >= 0) close(cs->fd_for_device);
    pthread_mutex_destroy(&cs->lock);
}

static int write_dec(int fd, unsigned long long v) {
    char buf[32];
    int  n = snprintf(buf, sizeof(buf), "%llu\n", v);
    return (pwrite(fd, buf, (size_t)n, 0) == n) ? 0 : -1;
}

// CPU가 쓴 내용을 DMA가 읽어갈 수 있도록 캐시를 밀어낸다(clean).
// sync_direction=1 = DMA_TO_DEVICE.
// 이걸 빠뜨리면 DMA가 덜 쓰인 데이터를 읽어가서 화면이 깨지거나 Bus error가 난다
// (예전에 겪은 그 증상 - 비캐시일 때의 __sync_synchronize()에 해당하는 역할).
static void cache_flush_for_device(cache_sync_t *cs, uint64_t offset, uint64_t size) {
    if (!cs->available) return;
    pthread_mutex_lock(&cs->lock);
    write_dec(cs->fd_dir, 1);
    write_dec(cs->fd_offset, offset);
    write_dec(cs->fd_size, size);
    write_dec(cs->fd_for_device, 1);
    pthread_mutex_unlock(&cs->lock);
}

// -----------------------------------------------------------------------------
// 슬롯 / 채널
// -----------------------------------------------------------------------------
enum { SLOT_FREE = 0, SLOT_READY, SLOT_BUSY };

typedef struct {
    int       state;
    long      frame_idx;
    uint64_t  offset;      // 입력 u-dma-buf 안에서의 오프셋
    uint64_t  phys;        // base_phys + offset (DMA에 그대로 넣는 값)
    uint8_t  *virt;        // base_virt + offset
    uint8_t  *bounce;      // --legacy 전용 malloc 바운스 버퍼
} slot_t;

typedef struct {
    int        ch;
    const char *path;
    int        fd;

    slot_t    *slots;
    int        n_slots;
    int        head;        // 리더가 다음에 채울 슬롯
    int        tail;        // 파이프라인이 다음에 소비할 슬롯
    int        n_used;      // FREE가 아닌 슬롯 수 (리더가 예약한 것 포함)
    int        n_ready;     // READY 슬롯 수

    long       next_frame;  // 다음에 읽을 프레임 번호
    int        eof;
    int        first_done;  // reset_history/MOG2를 채널별 첫 프레임에만 1로 주기 위한 것
    int        reset_mog_pending; // 이 채널에서 ROI overflow 발생 시 다음 프레임 MOG2 리셋 예약

    long       frames_done;
    long       motion_frames;

    stat_t     st_read, st_flush, st_wait_free;
    pthread_t  tid;
} channel_t;

// -----------------------------------------------------------------------------
// 전역 상태
// -----------------------------------------------------------------------------
static struct {
    int      num_ch;
    int      width, height;
    long     y_bytes, frame_bytes;
    long     max_frames;
    int      legacy;
    int      diag;                   // --diag: 프레임마다 블록 상태 레지스터를 읽어 stderr에 출력
    int      patch_lif_threshold_q13;
    int      history_threshold;
    int      min_area;
    int      main_max_roi;           // -R: Main CCL이 내보낼 최대 ROI 수 (패킷 길이 = 1 + 4*N)
    int      mog_max_roi;            // -S: MOG CCL 최대 ROI 수
    int      mog_min_area;
    int      mog_var_threshold;
    int      mog_warmup_frames;
    int      adaptive_min_area;      // --adaptive 플래그
    int      mog_min_area_current;   // 지금 실제 적용 중인 값
    int      mog_roi_window[MOG_ADAPTIVE_WINDOW];
    int      mog_roi_window_len;
    int      mog_roi_window_pos;
    long     mog_roi_window_sum;

    channel_t ch[MAX_CH];

    uint8_t  *in_virt;
    uint64_t  in_phys;
    cache_sync_t sync;

    volatile uint32_t *dma_reg;
    volatile uint32_t *closing_ctrl;
    volatile uint32_t *ccl_ctrl;
    volatile uint32_t *resize_scout_ctrl;
    volatile uint32_t *mog2_ctrl;
    volatile uint32_t *history_ctrl;
    volatile uint32_t *patch_lif_ctrl;
    volatile uint32_t *mog_closing_ctrl;
    volatile uint32_t *mog_ccl_ctrl;
    volatile uint32_t *roi_merge_ctrl;
    volatile uint32_t *out_words;
    uint64_t  out_phys;
    uint64_t  model_phys[MAX_CH];  // 채널별 MOG2 배경모델 DDR 버퍼 (공유하면 안 됨)

    pthread_mutex_t lock;
    pthread_cond_t  cv_ready;   // 리더 -> 파이프라인
    pthread_cond_t  cv_free;    // 파이프라인 -> 리더
    int      stop;

    FILE    *csv;
    int      udp_fd;
    struct sockaddr_in udp_dst;

    stat_t   st_trigger, st_hw, st_harvest, st_emit, st_starve;
} G;

// -----------------------------------------------------------------------------
// MMIO / HW initialization
// -----------------------------------------------------------------------------
static void mmio_barrier(void) {
    __sync_synchronize();
}

static void wait_dma_reset_clear(void) {
    struct timespec t0;
    clock_gettime(CLOCK_MONOTONIC, &t0);
    while (G.dma_reg[MM2S_DMACR] & DMACR_RESET) {
        struct timespec t1;
        clock_gettime(CLOCK_MONOTONIC, &t1);
        if (elapsed_ms(&t0, &t1) > 1000.0)
            die("TIMEOUT waiting AXI DMA reset clear");
        sched_yield();
    }
}

static void initialize_dma_once(void) {
    // MM2S reset also resets the complete AXI DMA core.
    G.dma_reg[MM2S_DMACR] = DMACR_RESET;
    mmio_barrier();
    wait_dma_reset_clear();

    // Status interrupt bits are write-one-to-clear.  Interrupt outputs are not
    // connected, but clearing stale completion/error state makes diagnostics sane.
    G.dma_reg[MM2S_DMASR] = DMASR_IRQ_MASK;
    G.dma_reg[S2MM_DMASR] = DMASR_IRQ_MASK;
    G.dma_reg[S2MM_DMACR] = DMACR_RS;
    G.dma_reg[MM2S_DMACR] = DMACR_RS;
    mmio_barrier();
}

static void configure_hls_once(void) {
    G.resize_scout_ctrl[RESIZE_SRC_WIDTH]  = (uint32_t)G.width;
    G.resize_scout_ctrl[RESIZE_SRC_HEIGHT] = (uint32_t)G.height;
    G.resize_scout_ctrl[RESIZE_DST_WIDTH]  = SCOUT_WIDTH;
    G.resize_scout_ctrl[RESIZE_DST_HEIGHT] = SCOUT_HEIGHT;

    G.patch_lif_ctrl[PATCH_LIF_THRESHOLD_Q13] =
        (uint32_t)G.patch_lif_threshold_q13;

    // MOG2_MODEL_STATE_LO/HI는 채널마다 다른 DDR 버퍼를 가리켜야 해서
    // trigger_pipeline()에서 프레임마다(현재 채널 기준으로) 다시 쓴다.
    G.mog2_ctrl[MOG2_VAR_THRESHOLD] = (uint32_t)G.mog_var_threshold;
    G.mog2_ctrl[MOG2_LEARNING_RATE_Q16] = 66U;
    G.mog2_ctrl[MOG2_BACKGROUND_RATIO_Q16] = 45875U;
    G.mog2_ctrl[MOG2_WARMUP_FRAMES] = (uint32_t)G.mog_warmup_frames;

    // 12x12/LIF IP에서 이 레지스터는 일반 pixel threshold가 아니라
    // two-layer LIF를 우회할 strong-difference threshold이다.
    G.history_ctrl[HISTORY_THRESHOLD] = (uint32_t)G.history_threshold;

    G.closing_ctrl[CLOSING_WIDTH]  = MAIN_WIDTH;
    G.closing_ctrl[CLOSING_HEIGHT] = MAIN_HEIGHT;

    G.mog_closing_ctrl[CLOSING_WIDTH]  = MAIN_WIDTH;
    G.mog_closing_ctrl[CLOSING_HEIGHT] = MAIN_HEIGHT;

    G.ccl_ctrl[CCL_WIDTH]         = MAIN_WIDTH;
    G.ccl_ctrl[CCL_HEIGHT]        = MAIN_HEIGHT;
    G.ccl_ctrl[CCL_MIN_AREA]      = (uint32_t)G.min_area;
    G.ccl_ctrl[CCL_MAX_ROI_COUNT] = (uint32_t)G.main_max_roi;

    G.mog_ccl_ctrl[CCL_WIDTH]         = MAIN_WIDTH;
    G.mog_ccl_ctrl[CCL_HEIGHT]        = MAIN_HEIGHT;
    G.mog_ccl_ctrl[CCL_MIN_AREA]      = (uint32_t)G.mog_min_area_current;
    G.mog_ccl_ctrl[CCL_MAX_ROI_COUNT] = (uint32_t)G.mog_max_roi;

    // margin_y는 자동조정 없이 고정값으로 한 번만 설정한다 (실제 배포 환경은
    // 카메라가 몇 주씩 끊김없이 도는 구조라, 영상 시작 시점의 초반부스트는
    // 전체 운영시간 대비 이득이 미미하다고 판단해 보류함).
    G.roi_merge_ctrl[ROI_MERGE_MARGIN_X_MIN] = 4U;
    G.roi_merge_ctrl[ROI_MERGE_MARGIN_Y_MIN] = 10U;
    mmio_barrier();
}

// 이전 프레임이 끝났는데도 ap_idle이 안 올라온 블록을 트리거 전에 찾아낸다.
// channel_select/reset 레지스터는 실행 중인 블록에 바로 반영되므로, 블록이 아직
// 이전 프레임을 처리 중일 때 값을 바꾸면 안 된다. 여기서 안 풀리면 그 블록이
// 이전 프레임 스트림을 다 소비하지 못한 것이다.
static void wait_all_blocks_idle(int ch) {
    volatile uint32_t *const blocks[] = {
        G.roi_merge_ctrl, G.ccl_ctrl, G.mog_ccl_ctrl, G.closing_ctrl,
        G.mog_closing_ctrl, G.history_ctrl, G.mog2_ctrl, G.patch_lif_ctrl,
        G.resize_scout_ctrl
    };
    static const char *const names[] = {
        "merge", "main_ccl", "mog_ccl", "main_close",
        "mog_close", "history", "mog2", "patch", "resize_scout"
    };
    const int n = (int)(sizeof(blocks) / sizeof(blocks[0]));

    struct timespec t0;
    clock_gettime(CLOCK_MONOTONIC, &t0);
    for (;;) {
        uint32_t ctrl[sizeof(blocks) / sizeof(blocks[0])];
        int busy = 0;
        for (int i = 0; i < n; i++) {
            ctrl[i] = blocks[i][CTRL] & 0xFFU;
            if (!(ctrl[i] & 0x04U)) busy = 1;
        }
        if (!busy) return;

        struct timespec t1;
        clock_gettime(CLOCK_MONOTONIC, &t1);
        if (elapsed_ms(&t0, &t1) > 200.0) {
            fprintf(stderr, "[ch%d] 트리거 전에 idle이 아닌 블록:", ch);
            for (int i = 0; i < n; i++)
                if (!(ctrl[i] & 0x04U))
                    fprintf(stderr, " %s=%02X", names[i], ctrl[i]);
            fprintf(stderr, "  (DMA MM2S/S2MM=0x%08X/0x%08X)\n",
                    G.dma_reg[MM2S_DMASR], G.dma_reg[S2MM_DMASR]);
            die("이전 프레임이 끝나지 않은 블록이 있어 트리거를 중단함");
        }
        sched_yield();
    }
}

// Arm output first, start every consumer before its producer, and finally start
// MM2S by writing its length.  The two resize branches then run concurrently.
//
// channel_select는 반드시 ap_start보다 먼저 History Diff/Patch LIF Scout에
// 기록해야 한다 - 순서가 바뀌면 이번 프레임이 엉뚱한 채널의 히스토리 상태를
// 오염시킨다 (선행 KV260 프로젝트에서 확인된 규칙).
static void trigger_pipeline(int ch, int reset_history, int reset_mog,
                             uint64_t in_phys) {
    uint32_t reset_value = reset_history ? 1U : 0U;

    wait_all_blocks_idle(ch);

    G.history_ctrl[HISTORY_CHANNEL_SELECT]     = (uint32_t)ch;
    G.patch_lif_ctrl[PATCH_LIF_CHANNEL_SELECT] = (uint32_t)ch;
    G.mog2_ctrl[MOG2_CHANNEL_SELECT]           = (uint32_t)ch;

    G.patch_lif_ctrl[PATCH_LIF_RESET_STATE] = reset_value;
    G.history_ctrl[HISTORY_RESET_HISTORY] = reset_value;
    G.mog2_ctrl[MOG2_RESET_MODEL] = reset_mog ? 1U : 0U;

    // MOG2는 채널마다 독립된 배경모델 DDR 버퍼를 쓴다.
    G.mog2_ctrl[MOG2_MODEL_STATE_LO] = (uint32_t)G.model_phys[ch];
    G.mog2_ctrl[MOG2_MODEL_STATE_HI] = (uint32_t)(G.model_phys[ch] >> 32);

    // Read ap_done/ap_ready from the previous transaction (read-on-clear).
    (void)G.roi_merge_ctrl[CTRL];
    (void)G.ccl_ctrl[CTRL];
    (void)G.mog_ccl_ctrl[CTRL];
    (void)G.closing_ctrl[CTRL];
    (void)G.mog_closing_ctrl[CTRL];
    (void)G.history_ctrl[CTRL];
    (void)G.mog2_ctrl[CTRL];
    (void)G.patch_lif_ctrl[CTRL];
    (void)G.resize_scout_ctrl[CTRL];

    G.dma_reg[MM2S_DMASR] = DMASR_IRQ_MASK;
    G.dma_reg[S2MM_DMASR] = DMASR_IRQ_MASK;

    G.dma_reg[S2MM_DA]     = (uint32_t)G.out_phys;
    G.dma_reg[S2MM_LENGTH] = OUTPUT_BYTES;

    G.roi_merge_ctrl[CTRL]    = CTRL_AP_START;
    G.ccl_ctrl[CTRL]          = CTRL_AP_START;
    G.mog_ccl_ctrl[CTRL]      = CTRL_AP_START;
    G.closing_ctrl[CTRL]      = CTRL_AP_START;
    G.mog_closing_ctrl[CTRL]  = CTRL_AP_START;
    G.history_ctrl[CTRL]      = CTRL_AP_START;
    G.mog2_ctrl[CTRL]         = CTRL_AP_START;
    G.patch_lif_ctrl[CTRL]    = CTRL_AP_START;
    G.resize_scout_ctrl[CTRL] = CTRL_AP_START;

    G.dma_reg[MM2S_SA] = (uint32_t)in_phys;
    mmio_barrier();
    G.dma_reg[MM2S_LENGTH] = (uint32_t)G.y_bytes;
    mmio_barrier();
}

// MMIO 타이트 폴링은 코어 하나를 통째로 태운다. 리더 스레드들과 코어를 나눠 써야
// 하므로 잠깐 돌다가 양보한다. 타임아웃은 스핀 횟수가 아니라 벽시계로 잰다.
static void wait_dma_idle(int dmasr_index, const char *label) {
    struct timespec t0;
    clock_gettime(CLOCK_MONOTONIC, &t0);
    long spin = 0;
    for (;;) {
        uint32_t status = G.dma_reg[dmasr_index];
        if (status & DMASR_ERROR_MASK)
            die("%s DMA error (DMASR=0x%08X)", label, status);
        if (status & DMASR_IDLE)
            return;
        if (++spin % 4096 == 0) {
            struct timespec t1;
            clock_gettime(CLOCK_MONOTONIC, &t1);
            if (elapsed_ms(&t0, &t1) > 30000.0) {
                fprintf(stderr,
                    "TIMEOUT %s: DMA MM2S/S2MM=0x%08X/0x%08X | "
                    "merge=%02X main_ccl=%02X mog_ccl=%02X "
                    "main_close=%02X mog_close=%02X history=%02X "
                    "mog2=%02X patch=%02X resize_scout=%02X\n",
                    label,
                    G.dma_reg[MM2S_DMASR], G.dma_reg[S2MM_DMASR],
                    G.roi_merge_ctrl[CTRL] & 0xFFU,
                    G.ccl_ctrl[CTRL] & 0xFFU,
                    G.mog_ccl_ctrl[CTRL] & 0xFFU,
                    G.closing_ctrl[CTRL] & 0xFFU,
                    G.mog_closing_ctrl[CTRL] & 0xFFU,
                    G.history_ctrl[CTRL] & 0xFFU,
                    G.mog2_ctrl[CTRL] & 0xFFU,
                    G.patch_lif_ctrl[CTRL] & 0xFFU,
                    G.resize_scout_ctrl[CTRL] & 0xFFU);
                die("TIMEOUT waiting %s idle (DMASR=0x%08X)", label, status);
            }
            sched_yield();
        }
    }
}

static void wait_hls_idle(volatile uint32_t *ctrl, const char *label) {
    struct timespec t0;
    clock_gettime(CLOCK_MONOTONIC, &t0);
    long spin = 0;
    for (;;) {
        uint32_t status = ctrl[CTRL];
        if (status & 0x04U) return;
        if (++spin % 4096 == 0) {
            struct timespec t1;
            clock_gettime(CLOCK_MONOTONIC, &t1);
            if (elapsed_ms(&t0, &t1) > 30000.0)
                die("TIMEOUT waiting %s HLS idle (AP_CTRL=0x%08X)", label, status);
            sched_yield();
        }
    }
}

// -----------------------------------------------------------------------------
// 리더 스레드 - 채널 하나를 담당해서 자기 슬롯 링을 채운다
// -----------------------------------------------------------------------------

// 파이프/파일에서 정확히 n바이트를 채운다. read()는 파이프에서 짧게 끊길 수 있다.
static int read_full(int fd, uint8_t *dst, size_t n) {
    size_t got = 0;
    while (got < n) {
        ssize_t r = read(fd, dst + got, n - got);
        if (r > 0)      got += (size_t)r;
        else if (r == 0) return 0;                       // EOF
        else if (errno == EINTR) continue;
        else            return 0;
    }
    return 1;
}

static void *reader_thread(void *arg) {
    channel_t *c = (channel_t *)arg;

    for (;;) {
        struct timespec t0, t1, t2, t3;

        // ---- 빈 슬롯 확보 ----
        clock_gettime(CLOCK_MONOTONIC, &t0);
        pthread_mutex_lock(&G.lock);
        while (c->n_used == c->n_slots && !G.stop)
            pthread_cond_wait(&G.cv_free, &G.lock);
        if (G.stop || c->next_frame >= G.max_frames) {
            c->eof = 1;
            pthread_cond_broadcast(&G.cv_ready);
            pthread_mutex_unlock(&G.lock);
            return NULL;
        }
        slot_t *s   = &c->slots[c->head];
        long frame  = c->next_frame++;
        c->n_used++;                      // 미리 예약해서 다른 데서 못 쓰게 한다
        pthread_mutex_unlock(&G.lock);
        clock_gettime(CLOCK_MONOTONIC, &t1);

        // ---- 프레임 읽기 ----
        // 최적화 경로: 파이프에서 DMA 슬롯으로 곧장. Y가 offset 0에 떨어지고
        // UV는 뒤쪽 don't-care 영역으로 들어간다(DMA는 y_bytes만 읽음).
        // -> read 1회, 복사 0패스.
        int ok;
        if (!G.legacy) {
            ok = read_full(c->fd, s->virt, (size_t)G.frame_bytes);
        } else {
            // 예전 경로 재현: malloc 바운스로 읽고 -> 비캐시 매핑에 8바이트씩 복사
            ok = read_full(c->fd, s->bounce, (size_t)G.frame_bytes);
            if (ok) {
                volatile uint64_t *dst64 = (volatile uint64_t *)s->virt;
                const uint64_t    *src64 = (const uint64_t *)s->bounce;
                long n8 = G.y_bytes / 8;
                for (long i = 0; i < n8; i++) dst64[i] = src64[i];
                for (long i = n8 * 8; i < G.y_bytes; i++) s->virt[i] = s->bounce[i];
                __sync_synchronize();
            }
        }
        clock_gettime(CLOCK_MONOTONIC, &t2);

        // ---- 캐시 플러시 (캐시드 매핑일 때만) ----
        if (!G.legacy)
            cache_flush_for_device(&G.sync, s->offset, (uint64_t)G.y_bytes);
        clock_gettime(CLOCK_MONOTONIC, &t3);

        pthread_mutex_lock(&G.lock);
        if (!ok) {
            c->n_used--;                  // 예약했던 슬롯 반납
            c->eof = 1;
            fprintf(stderr, "[ch%d] 입력 끝 (프레임 %ld에서 EOF)\n", c->ch, frame);
            pthread_cond_broadcast(&G.cv_ready);
            pthread_mutex_unlock(&G.lock);
            return NULL;
        }
        s->frame_idx = frame;
        s->state     = SLOT_READY;
        c->head      = (c->head + 1) % c->n_slots;
        c->n_ready++;
        stat_add(&c->st_wait_free, elapsed_ms(&t0, &t1));
        stat_add(&c->st_read,      elapsed_ms(&t1, &t2));
        stat_add(&c->st_flush,     elapsed_ms(&t2, &t3));
        pthread_cond_signal(&G.cv_ready);
        pthread_mutex_unlock(&G.lock);
    }
    return NULL;
}

// -----------------------------------------------------------------------------
// ROI 출력
// -----------------------------------------------------------------------------
#define ROI_MAGIC   0x494F524BU   // "KROI"
#define ROI_VERSION 1

// GPU 호스트로 보내는 프레임당 1패킷. 32 ROI도 일반 Ethernet MTU 안에 들어간다.
// 좌표계는 CCL이 내보내는 640x360 기준 그대로 두고, 헤더에 기준/원본 해상도를 같이
// 실어서 받는 쪽이 원하는 대로 스케일하게 한다.
typedef struct __attribute__((packed)) {
    uint32_t magic;
    uint8_t  version;
    uint8_t  channel;
    uint8_t  roi_count;
    uint8_t  flags;
    uint32_t frame_idx;
    uint64_t timestamp_us;
    uint16_t coord_width, coord_height;
    uint16_t src_width, src_height;
} roi_hdr_t;

static void emit_result(int ch, long frame_idx, int roi_count,
                        uint8_t status, uint16_t qualified_count,
                        double hardware_ms,
                        const uint16_t *x, const uint16_t *y,
                        const uint16_t *w, const uint16_t *h,
                        const uint32_t *area, const uint32_t *label) {
    // Compatible with runtime/render_roi_video_pc.py.  Frame numbers are
    // one-based because OpenCV's renderer consumes frames that way.
    printf("{\"channel\":%d,\"frame\":%ld,\"timestamp_ms\":%.3f,"
           "\"source_width\":%d,\"source_height\":%d,"
           "\"main_width\":%d,\"main_height\":%d,"
           "\"fps\":30.0,\"status\":%u,\"qualified_count\":%u,"
           "\"hls_ms\":%.3f,\"rois\":[",
           ch, frame_idx + 1, (double)frame_idx * (1000.0 / 30.0),
           G.width, G.height, MAIN_WIDTH, MAIN_HEIGHT,
           status, qualified_count, hardware_ms);
    for (int r = 0; r < roi_count; r++) {
        if (r != 0) putchar(',');
        printf("{\"x\":%u,\"y\":%u,\"width\":%u,\"height\":%u,"
               "\"area\":%u,\"label\":%u}",
               x[r], y[r], w[r], h[r], area[r], label[r]);
    }
    puts("]}");

    if (G.udp_fd >= 0) {
        uint8_t pkt[sizeof(roi_hdr_t) + CCL_MAX_ROIS * 8];
        roi_hdr_t *hdr = (roi_hdr_t *)pkt;
        hdr->magic        = ROI_MAGIC;
        hdr->version      = ROI_VERSION;
        hdr->channel      = (uint8_t)ch;
        hdr->roi_count    = (uint8_t)roi_count;
        hdr->flags        = 0;
        hdr->frame_idx    = (uint32_t)frame_idx;
        hdr->timestamp_us = now_us();
        hdr->coord_width  = MAIN_WIDTH;
        hdr->coord_height = MAIN_HEIGHT;
        hdr->src_width    = (uint16_t)G.width;
        hdr->src_height   = (uint16_t)G.height;
        uint16_t *body = (uint16_t *)(pkt + sizeof(roi_hdr_t));
        for (int r = 0; r < roi_count; r++) {
            body[r*4+0] = x[r]; body[r*4+1] = y[r];
            body[r*4+2] = w[r]; body[r*4+3] = h[r];
        }
        size_t len = sizeof(roi_hdr_t) + (size_t)roi_count * 8;
        if (sendto(G.udp_fd, pkt, len, 0,
                   (struct sockaddr *)&G.udp_dst, sizeof(G.udp_dst)) < 0 && errno != EAGAIN)
            fprintf(stderr, "UDP 전송 실패: %s\n", strerror(errno));
    }
}

// -----------------------------------------------------------------------------
// 파이프라인 스레드(= main) - 유일한 HW 체인을 채널 라운드로빈으로 시분할
// -----------------------------------------------------------------------------
static int all_channels_drained(void) {
    for (int i = 0; i < G.num_ch; i++)
        if (!G.ch[i].eof || G.ch[i].n_used > 0) return 0;
    return 1;
}

static void run_pipeline(void) {
    long iter = 0;
    int  last_ch = G.num_ch - 1;
    struct timespec t_start;
    clock_gettime(CLOCK_MONOTONIC, &t_start);

    for (;;) {
        struct timespec t0, t1, t2, t3, t4, t5;
        clock_gettime(CLOCK_MONOTONIC, &t0);

        // ---- READY 슬롯이 있는 채널을 라운드로빈으로 고른다 ----
        pthread_mutex_lock(&G.lock);
        channel_t *c = NULL;
        for (;;) {
            for (int k = 1; k <= G.num_ch; k++) {
                channel_t *cand = &G.ch[(last_ch + k) % G.num_ch];
                if (cand->n_ready > 0) { c = cand; break; }
            }
            if (c || all_channels_drained()) break;
            pthread_cond_wait(&G.cv_ready, &G.lock);
        }
        if (!c) { pthread_mutex_unlock(&G.lock); break; }

        slot_t *s = &c->slots[c->tail];
        s->state  = SLOT_BUSY;
        last_ch   = c->ch;
        int  reset_hist = !c->first_done;
        // 채널별 첫 프레임이거나, 이 채널에서 직전에 ROI overflow가 나서
        // 리셋을 예약해뒀으면 이번 프레임에 MOG2 모델을 리셋한다.
        int  reset_mog  = !c->first_done || c->reset_mog_pending;
        c->reset_mog_pending = 0;
        long frame_idx  = s->frame_idx;
        c->first_done = 1;
        pthread_mutex_unlock(&G.lock);
        clock_gettime(CLOCK_MONOTONIC, &t1);

        // ---- HW 트리거 + 완료 대기 ----
        trigger_pipeline(c->ch, reset_hist, reset_mog, s->phys);
        clock_gettime(CLOCK_MONOTONIC, &t2);

        wait_dma_idle(MM2S_DMASR, "MM2S");
        wait_dma_idle(S2MM_DMASR, "S2MM");
        // MOG2는 mask TLAST를 내보낸 뒤 DDR model_state 전체를 기록한다.
        // 다음 프레임이 같은 상태 버퍼를 읽기 전에 그 기록까지 끝나야 한다.
        wait_hls_idle(G.mog2_ctrl, "MOG2");
        mmio_barrier();
        clock_gettime(CLOCK_MONOTONIC, &t3);

        // ---- 블록 상태 진단 (--diag) ----
        // 하드웨어가 만든 중간 결과(Patch/History/MOG2 카운터)를 모델 값과 비교하려고 읽는다.
        if (G.diag) {
            fprintf(stderr,
                "[diag ch%d f%ld] patch(act=%u spk=%u fl=%u) hist(act=%u cold=%u ovf=%u) "
                "mog(fg=%u age=%u) | hdr=0x%08X ctrl: merge=%02X main_ccl=%02X mog_ccl=%02X hist=%02X patch=%02X mog2=%02X\n",
                c->ch, frame_idx,
                G.patch_lif_ctrl[PATCH_LIF_ACTIVE_TILES] & 0xFFFFU,
                G.patch_lif_ctrl[PATCH_LIF_SPIKE_PATCHES] & 0xFFFFU,
                G.patch_lif_ctrl[PATCH_LIF_FLICKER] & 0xFFU,
                G.history_ctrl[HISTORY_ACTIVE_TILES] & 0xFFFFU,
                G.history_ctrl[HISTORY_COLD_TILES] & 0xFFFFU,
                G.history_ctrl[HISTORY_CACHE_OVERFLOW] & 0xFFU,
                G.mog2_ctrl[MOG2_FG_PIXELS],
                G.mog2_ctrl[MOG2_MODEL_AGE] & 0xFFFFU,
                G.out_words[0],
                G.roi_merge_ctrl[CTRL] & 0xFFU, G.ccl_ctrl[CTRL] & 0xFFU,
                G.mog_ccl_ctrl[CTRL] & 0xFFU, G.history_ctrl[CTRL] & 0xFFU,
                G.patch_lif_ctrl[CTRL] & 0xFFU, G.mog2_ctrl[CTRL] & 0xFFU);
        }

        // ---- ROI 수확 ----
        uint32_t header = G.out_words[0];
        int roi_count = (int)(header & 0xFF);
        uint8_t status = (uint8_t)((header >> 8) & 0xFF);
        uint16_t qualified_count = (uint16_t)((header >> 16) & 0xFFFF);
        if (roi_count > CCL_MAX_ROIS) roi_count = CCL_MAX_ROIS;

        // CCL label overflow/protocol/box 오류는 대규모 장면 변화로 MOG mask가
        // 포화됐을 때 나타난다. 다음 프레임에서 모델을 다시 잡아 CCL에 같은
        // 과밀 mask가 연속 입력되는 것을 막는다. reset 프레임의 MOG 출력은 0이다.
        if (status & (0x01U | 0x04U | 0x08U)) {
            c->reset_mog_pending = 1;
            fprintf(stderr,
                    "[ch%d frame %ld] ROI status=0x%02X -> 이 채널의 다음 프레임 MOG2 reset\n",
                    c->ch, frame_idx, status);
        }
        uint16_t rx[CCL_MAX_ROIS], ry[CCL_MAX_ROIS], rw[CCL_MAX_ROIS], rh[CCL_MAX_ROIS];
        uint32_t area[CCL_MAX_ROIS], label[CCL_MAX_ROIS];
        for (int r = 0; r < roi_count; r++) {
            uint32_t w0 = G.out_words[1 + r*4 + 0];
            uint32_t w1 = G.out_words[1 + r*4 + 1];
            rx[r] = (uint16_t)(w0 & 0xFFFF);
            ry[r] = (uint16_t)((w0 >> 16) & 0xFFFF);
            rw[r] = (uint16_t)(w1 & 0xFFFF);
            rh[r] = (uint16_t)((w1 >> 16) & 0xFFFF);
            area[r]  = G.out_words[1 + r*4 + 2];
            label[r] = G.out_words[1 + r*4 + 3];
        }
        clock_gettime(CLOCK_MONOTONIC, &t4);

        // ---- min_area 자동조정 (다음 프레임부터 적용) ----
        if (G.adaptive_min_area) {
            if (G.mog_roi_window_len < MOG_ADAPTIVE_WINDOW) {
                G.mog_roi_window_sum += roi_count;
                G.mog_roi_window[G.mog_roi_window_len] = roi_count;
                G.mog_roi_window_len++;
            } else {
                int oldest = G.mog_roi_window[G.mog_roi_window_pos];
                G.mog_roi_window_sum += roi_count - oldest;
                G.mog_roi_window[G.mog_roi_window_pos] = roi_count;
                G.mog_roi_window_pos = (G.mog_roi_window_pos + 1) % MOG_ADAPTIVE_WINDOW;
            }
            double avg = (double)G.mog_roi_window_sum / G.mog_roi_window_len;
            int new_min_area = G.mog_min_area_current;
            if (avg > MOG_ADAPTIVE_HIGH) {
                new_min_area = MOG_ADAPTIVE_BUSY;
            } else if (avg < MOG_ADAPTIVE_LOW) {
                new_min_area = MOG_ADAPTIVE_SPARSE;
            }
            if (new_min_area != G.mog_min_area_current) {
                G.mog_min_area_current = new_min_area;
                G.mog_ccl_ctrl[CCL_MIN_AREA] = (uint32_t)new_min_area;
                fprintf(stderr, "[frame %ld] 자동조정: min_area -> %d (avg=%.2f)\n",
                        frame_idx, new_min_area, avg);
            }
        }

        // 첫 프레임도 빈 ROI JSON 레코드로 출력해야 PC 원본 영상과 프레임이 맞는다.
        if (frame_idx > 0 && roi_count > 0) c->motion_frames++;
        emit_result(c->ch, frame_idx, roi_count, status, qualified_count,
                    elapsed_ms(&t2, &t3), rx, ry, rw, rh, area, label);
        if (frame_idx == 0 || (frame_idx + 1) % 30 == 0)
            fflush(stdout);
        c->frames_done++;
        clock_gettime(CLOCK_MONOTONIC, &t5);

        // ---- 슬롯 반납 ----
        pthread_mutex_lock(&G.lock);
        s->state = SLOT_FREE;
        c->tail  = (c->tail + 1) % c->n_slots;
        c->n_ready--;
        c->n_used--;
        pthread_cond_broadcast(&G.cv_free);
        pthread_mutex_unlock(&G.lock);

        double starve  = elapsed_ms(&t0, &t1);
        double trig    = elapsed_ms(&t1, &t2);
        double hw      = elapsed_ms(&t2, &t3);
        double harvest = elapsed_ms(&t3, &t4);
        double emit    = elapsed_ms(&t4, &t5);
        if (frame_idx > 0) {
            stat_add(&G.st_starve, starve);
            stat_add(&G.st_trigger, trig);
            stat_add(&G.st_hw, hw);
            stat_add(&G.st_harvest, harvest);
            stat_add(&G.st_emit, emit);
        }

        if (G.csv)
            fprintf(G.csv, "%ld,%d,%ld,%.3f,%.3f,%.3f,%.3f,%.3f,%d\n",
                    iter, c->ch, frame_idx, starve, trig, hw, harvest, emit, roi_count);

        if (iter % 120 == 0) {
            struct timespec now;
            clock_gettime(CLOCK_MONOTONIC, &now);
            double sec = elapsed_ms(&t_start, &now) / 1000.0;
            double per_iter = stat_mean(&G.st_starve) + stat_mean(&G.st_trigger)
                            + stat_mean(&G.st_hw) + stat_mean(&G.st_harvest)
                            + stat_mean(&G.st_emit);
            fprintf(stderr,
                "[%7.1fs] iter %6ld ch%d f%-6ld roi=%-2d | starve=%.2f trig=%.2f hw=%.2f "
                "harv=%.2f emit=%.2f = %.2fms/iter (%.1f fps 총합)\n",
                sec, iter, c->ch, frame_idx, roi_count,
                stat_mean(&G.st_starve), stat_mean(&G.st_trigger), stat_mean(&G.st_hw),
                stat_mean(&G.st_harvest), stat_mean(&G.st_emit),
                per_iter, per_iter > 0 ? 1000.0 / per_iter : 0.0);
            fflush(stderr);
        }
        iter++;
    }

    struct timespec t_end;
    clock_gettime(CLOCK_MONOTONIC, &t_end);
    double wall = elapsed_ms(&t_start, &t_end) / 1000.0;

    // ---- 요약 ----
    double per_iter = stat_mean(&G.st_starve) + stat_mean(&G.st_trigger)
                    + stat_mean(&G.st_hw) + stat_mean(&G.st_harvest)
                    + stat_mean(&G.st_emit);

    fprintf(stderr, "\n===== 요약 (%s 경로, %.2f초, 반복 %ld회) =====\n",
            G.legacy ? "LEGACY 비캐시+복사" : "최적화 캐시드+직접read", wall, iter);
    for (int i = 0; i < G.num_ch; i++)
        fprintf(stderr, "  ch%d: 처리 %ld프레임, 모션 감지 %ld프레임\n",
                i, G.ch[i].frames_done, G.ch[i].motion_frames);

    fprintf(stderr, "\n-- 파이프라인 스레드 (반복당 평균 / min / max, ms) --\n");
    fprintf(stderr, "  starve  %7.3f  %7.3f  %7.3f   <- READY 슬롯 기다린 시간\n",
            stat_mean(&G.st_starve), stat_lo(&G.st_starve), stat_hi(&G.st_starve));
    fprintf(stderr, "  trigger %7.3f  %7.3f  %7.3f\n",
            stat_mean(&G.st_trigger), stat_lo(&G.st_trigger), stat_hi(&G.st_trigger));
    fprintf(stderr, "  hw_wait %7.3f  %7.3f  %7.3f   <- HW 체인 실측\n",
            stat_mean(&G.st_hw), stat_lo(&G.st_hw), stat_hi(&G.st_hw));
    fprintf(stderr, "  harvest %7.3f  %7.3f  %7.3f\n",
            stat_mean(&G.st_harvest), stat_lo(&G.st_harvest), stat_hi(&G.st_harvest));
    fprintf(stderr, "  emit    %7.3f  %7.3f  %7.3f\n",
            stat_mean(&G.st_emit), stat_lo(&G.st_emit), stat_hi(&G.st_emit));
    fprintf(stderr, "  합계    %7.3f ms/반복 -> %.1f fps 총합, 채널당 %.1f fps\n",
            per_iter, per_iter > 0 ? 1000.0 / per_iter : 0.0,
            per_iter > 0 ? 1000.0 / per_iter / G.num_ch : 0.0);

    fprintf(stderr, "\n-- 리더 스레드 (프레임당 평균 / min / max, ms) --\n");
    for (int i = 0; i < G.num_ch; i++) {
        channel_t *c = &G.ch[i];
        fprintf(stderr, "  ch%d  read  %7.3f %7.3f %7.3f | flush %6.3f %6.3f %6.3f | wait_free %7.3f\n",
                i,
                stat_mean(&c->st_read),  stat_lo(&c->st_read),  stat_hi(&c->st_read),
                stat_mean(&c->st_flush), stat_lo(&c->st_flush), stat_hi(&c->st_flush),
                stat_mean(&c->st_wait_free));
    }

    fprintf(stderr, "\n-- 해석 --\n");
    if (stat_mean(&G.st_hw) > stat_mean(&G.st_starve))
        fprintf(stderr, "  HW 체인이 병목(hw_wait=%.2f > starve=%.2f).\n"
                        "  -> 33.3ms를 넘으면 PL0/HLS 처리시간을 우선 분석할 것.\n",
                stat_mean(&G.st_hw), stat_mean(&G.st_starve));
    else
        fprintf(stderr, "  프레임 공급이 병목(starve=%.2f > hw_wait=%.2f).\n"
                        "  -> VCU/FIFO read와 cache flush 구간을 우선 분석할 것.\n",
                stat_mean(&G.st_starve), stat_mean(&G.st_hw));
    fprintf(stderr, "  (30fps x %d채널 = 반복당 %.1fms 이하여야 함)\n",
            G.num_ch, 1000.0 / (30.0 * G.num_ch));
}

// -----------------------------------------------------------------------------
// 셋업
// -----------------------------------------------------------------------------
static void usage(const char *argv0) {
    fprintf(stderr,
      "사용법: sudo %s [옵션] 640 360 <ch0_fifo_or_file> [ch1_fifo ... ch3_fifo]\n"
      "  (입력은 반드시 사전에 640x360으로 리사이즈되어 있어야 함)\n"
      "  (경로 인자 개수 = 채널 수, 최대 %d채널, 공유 HW 체인을 channel_select로 시분할)\n"
      "\n"
      "옵션:\n"
      "  -n <frames>    최대 프레임 (기본 100000)\n"
      "  -o <dir>       CSV 로그 디렉터리 (기본: 안 씀)\n"
      "  -u <name>      입력 u-dma-buf 이름 (기본 udmabuf0)\n"
      "  -U <name>      출력 u-dma-buf 이름 (기본 udmabuf1)\n"
      "  -M <name>      MOG2 상태 u-dma-buf 이름 (기본 udmabuf2)\n"
      "  -s <n>         입력 Ring 슬롯 수 (기본 2)\n"
      "  -t <n>         Patch LIF threshold Q3.13 (기본 819)\n"
      "  -H <n>         Main history threshold (기본 10)\n"
      "  -a <n>         Main CCL min_area (기본 10)\n"
      "  -R <n>         Main CCL 최대 ROI 수 1..32 (기본 32)\n"
      "  -S <n>         MOG CCL 최대 ROI 수 1..48 (기본 48)\n"
      "  -A <n>         MOG2 CCL min_area 고정값으로 지정 (지정 시 자동조정 자동으로 꺼짐)\n"
      "  -v <n>         MOG2 variance threshold (기본 40)\n"
      "  -w <n>         MOG2 warmup frames (기본 30)\n"
      "  --adaptive     min_area 자동조정(2<->6) 강제로 켬 (기본값이라 보통 필요 없음)\n"
      "  --no-adaptive  min_area 자동조정 끄고 고정값(기본 10) 사용\n"
      "  ** min_area 자동조정(직전 30프레임 평균 ROI 수 기준 2<->6)이 기본값입니다.\n"
      "     별도 옵션 없이 실행하면 검증된 자동조정 동작을 씁니다. **\n"
      "  -p <bytes>     FIFO 크기 (기본 16777216, 0=안 건드림)\n"
      "  -d <host:port> ROI를 UDP로 전송\n"
      "  --legacy       예전 경로(O_SYNC 비캐시 + malloc 바운스 + 8바이트 복사)로 A/B\n"
      "  --diag         프레임마다 Patch/History/MOG2 상태 레지스터를 stderr에 출력\n"
      "\n"
      "stdout은 render_roi_video_pc.py 호환 JSONL이다.\n"
      "예) sudo %s -n 150 -o /tmp/kr260_perf 640 360 /tmp/row709_nv12.fifo\n"
      "예) sudo %s -n 150 640 360 /tmp/ch0.fifo /tmp/ch1.fifo /tmp/ch2.fifo /tmp/ch3.fifo\n",
      argv0, HW_MAX_CH, argv0, argv0);
}

static void setup_pipe_size(int fd, int want, int ch) {
    if (want <= 0) return;
    int sz = want;
    while (sz >= 65536) {
        if (fcntl(fd, F_SETPIPE_SZ, sz) >= 0) {
            fprintf(stderr, "  ch%d FIFO 용량 %d bytes (%.1f 프레임분)\n",
                    ch, sz, (double)sz / (double)G.frame_bytes);
            return;
        }
        sz /= 2;
    }
    // 파이프가 아니면(일반 파일) EINVAL/ESPIPE - 정상이므로 조용히 넘어간다
    if (errno != EINVAL && errno != ESPIPE)
        fprintf(stderr, "  ch%d FIFO 확대 실패(%s) - 64KB 기본값으로 진행."
                        " sysctl fs.pipe-max-size 확인\n", ch, strerror(errno));
}

int main(int argc, char **argv) {
    const char *in_name  = "udmabuf0";
    const char *out_name = "udmabuf1";
    const char *model_name = "udmabuf2";
    const char *out_dir  = NULL;
    const char *udp_spec = NULL;
    int slots_per_ch = 2;
    int pipe_size = 16 * 1024 * 1024;

    memset(&G, 0, sizeof(G));
    setvbuf(stdout, NULL, _IOFBF, 1024 * 1024);
    G.max_frames = 100000;
    G.patch_lif_threshold_q13 = 819;
    G.history_threshold = 10;
    G.min_area           = 10;
    G.main_max_roi       = CCL_MAX_ROIS;
    G.mog_max_roi        = MOG_CCL_MAX_ROIS;
    G.mog_min_area       = 10;
    G.mog_var_threshold  = 40;
    G.mog_warmup_frames  = 30;
    G.adaptive_min_area  = 1;   // 기본값: 자동조정 켬 (별도 옵션 없이 실행해도 검증된 동작을 씀)
    G.udp_fd             = -1;

    int i = 1;
    for (; i < argc && argv[i][0] == '-' && argv[i][1] != '\0'; i++) {
        if      (!strcmp(argv[i], "--legacy")) G.legacy = 1;
        else if (!strcmp(argv[i], "--diag")) G.diag = 1;
        else if (!strcmp(argv[i], "-h") || !strcmp(argv[i], "--help")) { usage(argv[0]); return 0; }
        else if (i + 1 >= argc) { usage(argv[0]); return 1; }
        else if (!strcmp(argv[i], "-n")) G.max_frames  = atol(argv[++i]);
        else if (!strcmp(argv[i], "-o")) out_dir       = argv[++i];
        else if (!strcmp(argv[i], "-u")) in_name       = argv[++i];
        else if (!strcmp(argv[i], "-U")) out_name      = argv[++i];
        else if (!strcmp(argv[i], "-M")) model_name    = argv[++i];
        else if (!strcmp(argv[i], "-s")) slots_per_ch  = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-t")) G.patch_lif_threshold_q13 = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-H")) G.history_threshold = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-a")) G.min_area    = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-R")) G.main_max_roi = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-S")) G.mog_max_roi  = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-A")) { G.mog_min_area = atoi(argv[++i]); G.adaptive_min_area = 0; }
        else if (!strcmp(argv[i], "-v")) G.mog_var_threshold = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-w")) G.mog_warmup_frames = atoi(argv[++i]);
        else if (!strcmp(argv[i], "--adaptive")) G.adaptive_min_area = 1;
        else if (!strcmp(argv[i], "--no-adaptive")) G.adaptive_min_area = 0;
        else if (!strcmp(argv[i], "-p")) pipe_size     = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-d")) udp_spec      = argv[++i];
        else { usage(argv[0]); return 1; }
    }
    if (argc - i < 3) { usage(argv[0]); return 1; }

    G.width  = atoi(argv[i++]);
    G.height = atoi(argv[i++]);
    G.num_ch = argc - i;
    if (G.width != MAIN_WIDTH || G.height != MAIN_HEIGHT)
        die("현재 비트스트림은 %dx%d(사전 리사이즈된) 입력만 지원함 (요청 %dx%d) — "
            "Main용 하드웨어 리사이즈가 삭제되어 원본을 미리 축소해야 함",
            MAIN_WIDTH, MAIN_HEIGHT, G.width, G.height);
    if (G.num_ch < 1 || G.num_ch > HW_MAX_CH)
        die("채널 수는 1..%d개여야 함 (경로 인자 개수로 결정됨, 요청 %d개)",
            HW_MAX_CH, G.num_ch);
    if (slots_per_ch < 2) die("슬롯은 채널당 최소 2개여야 함 (read와 HW를 겹치려면)");
    if (G.max_frames <= 0) die("-n은 1 이상이어야 함");
    if (G.patch_lif_threshold_q13 < 0 || G.patch_lif_threshold_q13 > 65535)
        die("Patch LIF threshold Q3.13은 0..65535 범위여야 함");
    if (G.history_threshold < 0 || G.history_threshold > 255)
        die("History threshold는 0..255 범위여야 함");
    if (G.mog_var_threshold < 0 || G.mog_var_threshold > 255)
        die("MOG2 variance threshold는 0..255 범위여야 함");
    if (G.mog_warmup_frames < 0 || G.mog_warmup_frames > 65535)
        die("MOG2 warmup frames는 0..65535 범위여야 함");
    if (G.main_max_roi < 1 || G.main_max_roi > CCL_MAX_ROIS)
        die("-R은 1..%d 범위여야 함", CCL_MAX_ROIS);
    if (G.mog_max_roi < 1 || G.mog_max_roi > MOG_CCL_MAX_ROIS)
        die("-S는 1..%d 범위여야 함", MOG_CCL_MAX_ROIS);
    if (G.min_area < 1 || G.mog_min_area < 1)
        die("CCL min_area는 1 이상이어야 함");

    G.mog_min_area_current = G.adaptive_min_area ? MOG_ADAPTIVE_SPARSE : G.mog_min_area;

    G.y_bytes     = (long)G.width * G.height;
    G.frame_bytes = G.y_bytes * 3 / 2;   // NV12
    uint64_t slot_stride = (((uint64_t)G.frame_bytes + SLOT_ALIGN - 1) / SLOT_ALIGN) * SLOT_ALIGN;

    pthread_mutex_init(&G.lock, NULL);
    pthread_cond_init(&G.cv_ready, NULL);
    pthread_cond_init(&G.cv_free, NULL);
    stat_init(&G.st_trigger); stat_init(&G.st_hw); stat_init(&G.st_harvest);
    stat_init(&G.st_emit);    stat_init(&G.st_starve);

    fprintf(stderr, "==== kr260_motion_option_b (%s 경로) ====\n",
            G.legacy ? "LEGACY 비캐시+복사" : "최적화 캐시드+직접read");
    fprintf(stderr, "%dch %dx%d NV12, 슬롯 %d개, 최대 %ld프레임\n",
            G.num_ch, G.width, G.height, slots_per_ch, G.max_frames);
    fprintf(stderr,
            "Patch LIF Q3.13=%d, History threshold=%d, Main/MOG min_area=%d/%d%s\n"
            "MOG2 var=%d, learning_q16=66, background_q16=45875, warmup=%d\n",
            G.patch_lif_threshold_q13, G.history_threshold,
            G.min_area, G.mog_min_area_current,
            G.adaptive_min_area ? " (자동조정 시작값)" : "",
            G.mog_var_threshold, G.mog_warmup_frames);

    // ---- u-dma-buf ----
    uint64_t in_base   = udmabuf_phys(in_name);
    uint64_t in_bytes  = udmabuf_size(in_name);
    uint64_t need      = slot_stride * (uint64_t)G.num_ch * (uint64_t)slots_per_ch;
    if (in_bytes < need)
        die("%s 용량 부족: 필요 %llu bytes(%dch x %d슬롯 x %llu), 보유 %llu bytes\n"
            "  sudo insmod u-dma-buf.ko %s=%llu udmabuf1=1048576",
            in_name, (unsigned long long)need, G.num_ch, slots_per_ch,
            (unsigned long long)slot_stride, (unsigned long long)in_bytes,
            in_name, (unsigned long long)need);
    if (in_base + need > DMA_ADDR_LIMIT)
        die("입력 버퍼가 4GB 경계를 넘음(0x%llx + %llu). AXI DMA는 32비트 주소만 낸다.",
            (unsigned long long)in_base, (unsigned long long)need);

    G.out_phys = udmabuf_phys(out_name);
    if (G.out_phys + OUTPUT_BYTES > DMA_ADDR_LIMIT)
        die("출력 버퍼가 AXI DMA 32비트 주소 범위를 벗어남: 0x%llx",
            (unsigned long long)G.out_phys);

    // 채널마다 독립된 MOG2 배경모델 버퍼가 필요하다 (공유하면 카메라끼리
    // 서로의 배경모델을 덮어씀). udmabuf 하나를 채널 수만큼 등분해서 쓴다.
    uint64_t model_base  = udmabuf_phys(model_name);
    uint64_t model_bytes = udmabuf_size(model_name);
    uint64_t model_need  = MOG2_MODEL_BYTES * (uint64_t)G.num_ch;
    if (model_bytes < model_need)
        die("%s 용량 부족: MOG2 상태에 %llu bytes 필요(%d채널 x %llu), 보유 %llu bytes",
            model_name, (unsigned long long)model_need, G.num_ch,
            (unsigned long long)MOG2_MODEL_BYTES,
            (unsigned long long)model_bytes);
    if ((model_base & 0xFU) != 0U)
        die("MOG2 상태 버퍼 주소가 16-byte 정렬되지 않음: 0x%llx",
            (unsigned long long)model_base);
    for (int c = 0; c < G.num_ch; c++)
        G.model_phys[c] = model_base + (uint64_t)c * MOG2_MODEL_BYTES;
    if (G.model_phys[G.num_ch - 1] + MOG2_MODEL_BYTES > DMA_ADDR_LIMIT)
        die("MOG2 상태 버퍼가 4GB 경계를 넘음: 0x%llx",
            (unsigned long long)G.model_phys[G.num_ch - 1]);
    fprintf(stderr, "입력 %s phys=0x%08llX size=%lluMB (슬롯 %llu bytes x %d)\n",
            in_name, (unsigned long long)in_base,
            (unsigned long long)(in_bytes >> 20),
            (unsigned long long)slot_stride, G.num_ch * slots_per_ch);
    fprintf(stderr, "출력 %s phys=0x%08llX\n", out_name, (unsigned long long)G.out_phys);
    fprintf(stderr, "MOG2 %s phys=0x%08llX size=%lluMB (채널당 %llu bytes x %d)\n",
            model_name, (unsigned long long)model_base,
            (unsigned long long)(model_bytes >> 20),
            (unsigned long long)MOG2_MODEL_BYTES, G.num_ch);

    // 입력은 캐시드(O_SYNC 없음) + 명시적 플러시. legacy면 예전대로 O_SYNC 비캐시.
    char devpath[128];
    snprintf(devpath, sizeof(devpath), "/dev/%s", in_name);
    int in_flags = O_RDWR | (G.legacy ? O_SYNC : 0);
    int fd_in = open(devpath, in_flags);
    if (fd_in < 0) die("open %s: %s", devpath, strerror(errno));

    // 출력은 516바이트뿐이라 비캐시로 둬도 비용이 작고 invalidate가 필요 없다.
    snprintf(devpath, sizeof(devpath), "/dev/%s", out_name);
    int fd_out = open(devpath, O_RDWR | O_SYNC);
    if (fd_out < 0) die("open %s: %s", devpath, strerror(errno));

    G.in_virt = mmap(NULL, in_bytes, PROT_READ|PROT_WRITE, MAP_SHARED, fd_in, 0);
    if (G.in_virt == MAP_FAILED) die("mmap 입력 버퍼: %s", strerror(errno));
    void *out_virt = mmap(NULL, 4096, PROT_READ|PROT_WRITE, MAP_SHARED, fd_out, 0);
    if (out_virt == MAP_FAILED) die("mmap 출력 버퍼: %s", strerror(errno));
    G.out_words = (volatile uint32_t *)out_virt;
    G.in_phys = in_base;

    if (!G.legacy) {
        cache_sync_init(&G.sync, in_name);
        char mode[32] = "?";
        udmabuf_read_attr(in_name, "sync_mode", mode, sizeof(mode));
        mode[strcspn(mode, "\n")] = 0;
        if (G.sync.available)
            fprintf(stderr, "캐시드 매핑 + sync_for_device 플러시 사용 (sync_mode=%s)\n", mode);
        else
            fprintf(stderr,
              "!! 경고: sync_* sysfs가 없어서 캐시 플러시를 못 한다.\n"
              "!! 이 상태로는 DMA가 stale 데이터를 읽어 결과가 깨진다. --legacy로 돌릴 것.\n");
    }

    // ---- 레지스터 매핑 ----
    int fd_mem = open("/dev/mem", O_RDWR | O_SYNC);
    if (fd_mem < 0) die("open /dev/mem (sudo로 실행): %s", strerror(errno));
    G.dma_reg = mmap(NULL, REG_MAP_SIZE, PROT_READ|PROT_WRITE,
                     MAP_SHARED, fd_mem, DMA_BASE);
    G.closing_ctrl = mmap(NULL, REG_MAP_SIZE, PROT_READ|PROT_WRITE,
                          MAP_SHARED, fd_mem, CLOSING_BASE);
    G.ccl_ctrl = mmap(NULL, REG_MAP_SIZE, PROT_READ|PROT_WRITE,
                      MAP_SHARED, fd_mem, CCL_BASE);
    G.resize_scout_ctrl = mmap(NULL, REG_MAP_SIZE, PROT_READ|PROT_WRITE,
                               MAP_SHARED, fd_mem, RESIZE_SCOUT_BASE);
    G.mog2_ctrl = mmap(NULL, REG_MAP_SIZE, PROT_READ|PROT_WRITE,
                       MAP_SHARED, fd_mem, MOG2_BASE);
    G.history_ctrl = mmap(NULL, REG_MAP_SIZE, PROT_READ|PROT_WRITE,
                          MAP_SHARED, fd_mem, HISTORY_BASE);
    G.patch_lif_ctrl = mmap(NULL, REG_MAP_SIZE, PROT_READ|PROT_WRITE,
                            MAP_SHARED, fd_mem, PATCH_LIF_BASE);
    G.mog_closing_ctrl = mmap(NULL, REG_MAP_SIZE, PROT_READ|PROT_WRITE,
                              MAP_SHARED, fd_mem, MOG_CLOSING_BASE);
    G.mog_ccl_ctrl = mmap(NULL, REG_MAP_SIZE, PROT_READ|PROT_WRITE,
                          MAP_SHARED, fd_mem, MOG_CCL_BASE);
    G.roi_merge_ctrl = mmap(NULL, REG_MAP_SIZE, PROT_READ|PROT_WRITE,
                            MAP_SHARED, fd_mem, ROI_MERGE_BASE);
    if (G.dma_reg == MAP_FAILED || G.closing_ctrl == MAP_FAILED ||
        G.ccl_ctrl == MAP_FAILED ||
        G.resize_scout_ctrl == MAP_FAILED || G.mog2_ctrl == MAP_FAILED ||
        G.history_ctrl == MAP_FAILED || G.patch_lif_ctrl == MAP_FAILED ||
        G.mog_closing_ctrl == MAP_FAILED ||
        G.mog_ccl_ctrl == MAP_FAILED || G.roi_merge_ctrl == MAP_FAILED)
        die("레지스터 mmap 실패: %s", strerror(errno));

    initialize_dma_once();
    configure_hls_once();

    // ---- UDP ----
    if (udp_spec) {
        char host[128]; int port = 0;
        const char *colon = strrchr(udp_spec, ':');
        if (!colon) die("-d는 host:port 형식이어야 함 (받은 값: %s)", udp_spec);
        size_t hl = (size_t)(colon - udp_spec);
        if (hl >= sizeof(host)) die("호스트 이름이 너무 김");
        memcpy(host, udp_spec, hl); host[hl] = 0;
        port = atoi(colon + 1);
        struct addrinfo hints, *res;
        memset(&hints, 0, sizeof(hints));
        hints.ai_family = AF_INET; hints.ai_socktype = SOCK_DGRAM;
        if (getaddrinfo(host, NULL, &hints, &res) != 0) die("호스트 %s를 못 찾음", host);
        G.udp_dst = *(struct sockaddr_in *)res->ai_addr;
        G.udp_dst.sin_port = htons((uint16_t)port);
        freeaddrinfo(res);
        G.udp_fd = socket(AF_INET, SOCK_DGRAM | SOCK_NONBLOCK, 0);
        if (G.udp_fd < 0) die("UDP 소켓 생성 실패: %s", strerror(errno));
        fprintf(stderr, "ROI를 UDP %s:%d 로 전송 (magic=KROI, 헤더 %zu바이트)\n",
                host, port, sizeof(roi_hdr_t));
    }

    // ---- CSV ----
    if (out_dir) {
        mkdir(out_dir, 0755);
        char p[512];
        snprintf(p, sizeof(p), "%s/log.csv", out_dir);
        G.csv = fopen(p, "w");
        if (G.csv) {
            fprintf(G.csv, "iter,channel,frame_idx,starve_ms,trigger_ms,hw_ms,harvest_ms,emit_ms,roi_count\n");
            fprintf(stderr, "CSV 로그: %s\n", p);
        }
    }

    // ---- 채널 초기화 ----
    int slot_no = 0;
    for (int c = 0; c < G.num_ch; c++) {
        channel_t *ch = &G.ch[c];
        ch->ch      = c;
        ch->path    = argv[i + c];
        ch->n_slots = slots_per_ch;
        ch->slots   = calloc((size_t)slots_per_ch, sizeof(slot_t));
        stat_init(&ch->st_read); stat_init(&ch->st_flush); stat_init(&ch->st_wait_free);

        for (int s = 0; s < slots_per_ch; s++, slot_no++) {
            slot_t *sl = &ch->slots[s];
            sl->state  = SLOT_FREE;
            sl->offset = slot_stride * (uint64_t)slot_no;
            sl->phys   = in_base + sl->offset;
            sl->virt   = G.in_virt + sl->offset;
            if (G.legacy) {
                sl->bounce = malloc((size_t)G.frame_bytes);
                if (!sl->bounce) die("바운스 버퍼 할당 실패");
            }
        }

        ch->fd = open(ch->path, O_RDONLY);
        if (ch->fd < 0) die("open %s: %s", ch->path, strerror(errno));
        fprintf(stderr, "  ch%d <- %s\n", c, ch->path);
        setup_pipe_size(ch->fd, pipe_size, c);
    }

    // ---- 스레드 시작 ----
    for (int c = 0; c < G.num_ch; c++)
        if (pthread_create(&G.ch[c].tid, NULL, reader_thread, &G.ch[c]) != 0)
            die("ch%d 리더 스레드 생성 실패", c);

    run_pipeline();

    pthread_mutex_lock(&G.lock);
    G.stop = 1;
    pthread_cond_broadcast(&G.cv_free);
    pthread_mutex_unlock(&G.lock);
    for (int c = 0; c < G.num_ch; c++) pthread_join(G.ch[c].tid, NULL);

    if (G.csv) fclose(G.csv);
    if (G.udp_fd >= 0) close(G.udp_fd);
    for (int c = 0; c < G.num_ch; c++) {
        for (int s = 0; s < G.ch[c].n_slots; s++) free(G.ch[c].slots[s].bounce);
        free(G.ch[c].slots);
        close(G.ch[c].fd);
    }
    G.dma_reg[MM2S_DMACR] = 0U;
    G.dma_reg[S2MM_DMACR] = 0U;
    mmio_barrier();
    munmap((void *)G.roi_merge_ctrl, REG_MAP_SIZE);
    munmap((void *)G.mog_ccl_ctrl, REG_MAP_SIZE);
    munmap((void *)G.mog_closing_ctrl, REG_MAP_SIZE);
    munmap((void *)G.patch_lif_ctrl, REG_MAP_SIZE);
    munmap((void *)G.history_ctrl, REG_MAP_SIZE);
    munmap((void *)G.mog2_ctrl, REG_MAP_SIZE);
    munmap((void *)G.resize_scout_ctrl, REG_MAP_SIZE);
    munmap((void *)G.ccl_ctrl, REG_MAP_SIZE);
    munmap((void *)G.closing_ctrl, REG_MAP_SIZE);
    munmap((void *)G.dma_reg, REG_MAP_SIZE);
    if (!G.legacy) cache_sync_close(&G.sync);
    munmap(G.in_virt, in_bytes);
    munmap(out_virt, 4096);
    close(fd_in); close(fd_out); close(fd_mem);
    return 0;
}
