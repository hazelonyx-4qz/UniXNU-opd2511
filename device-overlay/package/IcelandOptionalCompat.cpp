// SPDX-License-Identifier: BSD-2-Clause-Patent
// OPD2511 Phase 6 link-time definitions for optional platform hooks that shared XNU, ArmCpu,
// GopFramebuffer/NativeLegacyDisplay and Adreno740 code references as weak_import on the full
// SM8850P stack. OPD2511 Phase 6 V1 does not enable the sheng SM8550 sleep/standby/scheduler
// providers this tree does not carry:
//   - display standby notification/wait are no-ops; NativeLegacyDisplay keeps its normal power path;
//   - DPU hardware-vblank registration reports unsupported (-1), so NativeLegacyDisplay keeps its
//     own software vsync timer and never sets gopHwVblank (arm/last_abs remain unused fallbacks);
//   - GPU display-wait hint is a no-op (no sheng GPU DCVS governor in this build);
//   - scheduler hints report no active sheng-tracked GPU render and do nothing;
//   - PSCI idle hook pointers are NULL storage (ArmCpu::start may publish its own callbacks; the
//     unmodified iceland XNU idle path does not invoke them, so idle falls back to WFI);
//   - sheng_system_sleeping is 0 (no sheng platform-sleep coordinator reports suspended).
// These do not stand in for any peripheral driver: touch, USB, audio, Wi-Fi, Bluetooth, legacy
// display, AES, GPU and UFS are compiled from the real device drivers in the sibling archives.
#include <stdint.h>
#include <mach/boolean.h>
#include <pexpert/pexpert.h>
#include <IOKit/IOReturn.h>

class IOService;

extern "C" {

/* Storage for the PSCI idle hooks declared by UniXNU/drivers/ArmCpu/ArmCpu.cpp. */
boolean_t (*arm64_platform_idle_enter_hook)(cpu_id_t cpu_id, boolean_t no_local_timer,
                                            boolean_t (*migrate_local_timers)(void)) = nullptr;
void (*arm64_platform_idle_resume_hook)(cpu_id_t cpu_id) = nullptr;

/* ArmCpu PSCI idle telemetry/hold hooks referenced (weak_import) by IcelandBatteryProbe /
 * IcelandDwc3; this tree does not enable the PSCI idle path, so the counters stay zero
 * and the hold request is a no-op. */
volatile uint64_t armcpu_psci_idle_entries[8] = {};
volatile uint32_t armcpu_psci_idle_fails[8] = {};
volatile uint32_t armcpu_sleep_psci_depth = 0;
volatile uint32_t armcpu_sleep_psci_entries = 0;
void armcpu_psci_idle_hold(uint32_t bit, bool hold) { (void)bit; (void)hold; }

/* ArmCpu::psciIdleEnter reads these display-state flags through weak_import. */
volatile uint32_t native_external_display_active = 0;
volatile uint32_t native_legacy_panel_off = 0;

/* NativeGOPPresenter binds/delivers to NativeLegacyDisplay; absent on this board's
 * legacy-display build, so keep them as no-ops (single-panel, no external display). */
void native_legacy_gpu_bind(void *display, IOService *presenter) { (void)display; (void)presenter; }
void native_legacy_gpu_delivered(void *display) { (void)display; }

/* Optional sheng scheduler/GPU-power coordination hooks (absent providers -> conservative defaults). */
volatile uint32_t sheng_system_sleeping = 0;
bool sheng_sched_has_active_gpu_render(void) { return false; }
void sheng_sched_note_gpu_client_thread(void) {}
void sheng_gpu_note_display_wait(void) {}

/* Optional sheng SM8550 panel standby / DPU vblank hooks (not provided for OPD2511 in Phase 6 V1). */
void sheng_display_standby_notify(bool off) { (void)off; }
void sheng_display_standby_wait_awake(void) {}
int sheng_dpu_vblank_register(void (*cb)(void *), void *ctx) { (void)cb; (void)ctx; return -1; }
void sheng_dpu_vblank_arm(bool enable) { (void)enable; }
uint64_t sheng_dpu_vblank_last_abs(void) { return 0; }

} /* extern "C" */

/* Adreno740 multi-ring preemption restore: the A840 single-ring path never drives a
 * ring switch, so the unresolved multi-ring entry is kept as an unsupported stub. */
class NativeAdrenoRing {
public:
    IOReturn restorePreemptState(uint64_t (*now_us)(void *), void *clock_cookie, uint32_t timeout_us);
};

IOReturn NativeAdrenoRing::restorePreemptState(uint64_t (*now_us)(void *), void *clock_cookie, uint32_t timeout_us) {
    (void)now_us; (void)clock_cookie; (void)timeout_us;
    return kIOReturnUnsupported;
}
