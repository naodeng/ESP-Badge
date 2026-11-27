#pragma once
// NimBLE host 只初始化一次，并在启动前注册 Travel 与 MOTO GPS 两个 GATT 服务。
// 两个页面共用 host，切换时由前台应用接管同步回调和广播。
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// 幂等。sync_cb:host 同步完成后回调(带本机地址类型,可直接开广播);
// 若已同步则立即回调。后调用者覆盖前者(前台 app 独占 BLE)。
bool ble_core_start(void (*sync_cb)(uint8_t addr_type));
bool ble_core_wait_synced(uint32_t timeout_ms);
int ble_core_set_device_name(const char *name);

#ifdef __cplusplus
}
#endif
