#pragma once

// Runs the isolated SoftAP OTA mode and reboots on success, button press or
// after five minutes without activity. Does not start BLE, audio or the UI.
void ota_run_ap_mode(void);
