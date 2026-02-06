#ifndef BLE_MANAGER_H
#define BLE_MANAGER_H

#include <NimBLEDevice.h>
#include <vector>

namespace BLE {
  void clearBondingInfo();
  void init();
  void deInit();
  std::vector<float> convertCSVToFloatArray(const String& input);
  void handleCGMData(String data);
  void handleSettingsData(String data);
  void startScan(int retries);
  bool hasBondedDevices();
  void reconnectToBondedDevice(bool kickedOff);
  bool initAndScanIfNeeded();
}

class ClientCallbacks : public NimBLEClientCallbacks {
public:
    uint32_t onPassKeyRequest();
    bool onConfirmPIN(uint32_t pass_key);
};

#endif // BLE_MANAGER_H
