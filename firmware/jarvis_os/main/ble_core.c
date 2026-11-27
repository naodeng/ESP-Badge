// NimBLE 共享核心 —— 见 ble_core.h。
#include "ble_core.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "host/ble_hs.h"
#include "host/util/util.h"
#include "services/gap/ble_svc_gap.h"
#include "services/gatt/ble_svc_gatt.h"
#include <stdio.h>

static const char *TAG = "ble_core";

extern const struct ble_gatt_svc_def BLE_TRAVEL_SVCS[]; // ble_travel.c
void ble_store_config_init(void);                       // NimBLE 绑定存储(NVS_PERSIST 开启后落盘)
int app_moto_gps_count_ble_gatt(void);
int app_moto_gps_add_ble_gatt(void);

static bool     s_inited, s_synced;
static uint8_t  s_addr_type;
static void   (*s_sync_cb)(uint8_t);
static StaticSemaphore_t s_sync_signal_storage;
static SemaphoreHandle_t s_sync_signal;
static char s_device_name[32]="Jarvis_OS";

static void on_sync(void) {
    ble_hs_id_infer_auto(0, &s_addr_type);
    s_synced = true;
    if (s_sync_signal) xSemaphoreGive(s_sync_signal);
    if (s_sync_cb) s_sync_cb(s_addr_type);
}
static void on_reset(int reason) { ESP_LOGW(TAG, "nimble reset, reason=%d", reason); }

static void host_task(void *param) {
    (void)param;
    nimble_port_run();
    nimble_port_freertos_deinit();
}

bool ble_core_start(void (*sync_cb)(uint8_t)) {
    s_sync_cb = sync_cb;                        // 前台 app 接管 sync 后续动作
    if (s_inited) {
        if (s_synced && s_sync_cb) s_sync_cb(s_addr_type);
        return true;
    }
    const uint32_t controller_caps =
        MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT | MALLOC_CAP_DMA;
    const size_t controller_free = heap_caps_get_free_size(controller_caps);
    const size_t controller_largest =
        heap_caps_get_largest_free_block(controller_caps);
    ESP_LOGI(TAG, "BLE controller memory before init: DMA free=%u largest=%u",
             (unsigned)controller_free, (unsigned)controller_largest);
    s_sync_signal = xSemaphoreCreateBinaryStatic(&s_sync_signal_storage);
    if (s_sync_signal == NULL) {
        ESP_LOGE(TAG, "could not create static BLE sync signal");
        return false;
    }
    if (nimble_port_init() != ESP_OK) {
        ESP_LOGE(TAG,
                 "nimble_port_init failed: internal_dma_free=%u largest=%u",
                 (unsigned)controller_free, (unsigned)controller_largest);
        return false;
    }

    ble_svc_gap_init();
    ble_svc_gatt_init();
    if(ble_svc_gap_device_name_set(s_device_name)!=0) {
        ESP_LOGE(TAG,"device name setup failed");
        nimble_port_deinit();
        return false;
    }

    // Travel 写入要求加密；使用无输入输出配对并将绑定信息持久化到 NVS。
    // Just Works pairing with encryption; persist the bond in NVS.
    ble_hs_cfg.sm_bonding = 1;
    ble_hs_cfg.sm_mitm    = 0;
    ble_hs_cfg.sm_sc      = 1;
    ble_hs_cfg.sm_io_cap  = BLE_SM_IO_CAP_NO_IO;
    ble_hs_cfg.sm_our_key_dist   = BLE_SM_PAIR_KEY_DIST_ENC | BLE_SM_PAIR_KEY_DIST_ID;
    ble_hs_cfg.sm_their_key_dist = BLE_SM_PAIR_KEY_DIST_ENC | BLE_SM_PAIR_KEY_DIST_ID;
    ble_hs_cfg.store_status_cb = ble_store_util_status_rr;
    ble_hs_cfg.sync_cb  = on_sync;
    ble_hs_cfg.reset_cb = on_reset;

    int rc=ble_gatts_count_cfg(BLE_TRAVEL_SVCS);
    if(rc==0)rc=app_moto_gps_count_ble_gatt();
    if(rc==0)rc=ble_gatts_add_svcs(BLE_TRAVEL_SVCS);
    if(rc==0)rc=app_moto_gps_add_ble_gatt();
    if (rc != 0) {
        ESP_LOGE(TAG, "gatt register failed, rc=%d",rc);
        nimble_port_deinit();
        return false;
    }
    ble_store_config_init();

    s_inited = true;
    nimble_port_freertos_init(host_task);
    return true;
}

bool ble_core_wait_synced(uint32_t timeout_ms) {
    if (s_synced) return true;
    if (s_sync_signal == NULL) return false;
    return xSemaphoreTake(s_sync_signal, pdMS_TO_TICKS(timeout_ms)) == pdTRUE ||
           s_synced;
}

int ble_core_set_device_name(const char *name) {
    if(!name || !name[0])return -1;
    snprintf(s_device_name,sizeof s_device_name,"%s",name);
    return s_inited?ble_svc_gap_device_name_set(s_device_name):0;
}
