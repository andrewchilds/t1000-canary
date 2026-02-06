#include <Arduino.h>
#include <NimBLEDevice.h>
#include <algorithm> // For std::reverse
#include <vector> // For std::vector

#include <nvs.h>
#include <nvs_flash.h>
#include <esp_partition.h>

#include "Accelerometer.h"
#include "Alerts.h"
#include "BatteryUtils.h"
#include "BLEManager.h"
#include "Dates.h"
#include "Display.h"
#include "PrintUtils.h"
#include "SleepUtils.h"
#include "Globals.h"
#include "Utils.h"

NimBLEUUID serviceUuid("ad5eac61-ba3c-45cb-9d32-ca512d71fba4");

uint32_t ClientCallbacks::onPassKeyRequest() {
  safePrintln("Client Passkey Request");
  return PASSKEY;
};

bool ClientCallbacks::onConfirmPIN(uint32_t pass_key){
  safePrint("The passkey YES/NO number: ");
  safePrintln(pass_key);
  /** Return false if passkeys don't match. */
  return true;
};

static ClientCallbacks clientCB;

namespace BLE {

  bool nvsInitialized = false;
  bool bleInitialized = false;

  void initNVS() {
    if (nvsInitialized == true) {
      return;
    }

    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
      // NVS partition was truncated and needs to be erased
      nvs_flash_erase();
      // Retry nvs_flash_init
      err = nvs_flash_init();
    }

    nvsInitialized = true;
  }

  // returns true if a key called "peer_sec_1" is stored in the "nimble_bond" NVS namespace
  bool hasBondedDevices() {
    // The library has getNumBonds, but it requires initializing the driver first which consumes more power,
    // so we look directly in NVS instead.
    if (nvs_flash_init() != ESP_OK) {
      safePrintln("Failed to initialize NVS");
      return false;
    }

    nvs_handle my_handle;
    esp_err_t err = nvs_open("nimble_bond", NVS_READONLY, &my_handle);
    if (err != ESP_OK) {
      safePrintln("Error opening NVS handle!");
      safePrintln(err);
      return false;
    }

    size_t required_size;
    err = nvs_get_blob(my_handle, "peer_sec_1", NULL, &required_size);
    if (err == ESP_OK) {
      safePrintln("Bonding information found.");
      nvs_close(my_handle);
      return true;
    } else {
      safePrintln("No bonding information found.");
      nvs_close(my_handle);
      return false;
    }
  }

  void clearBondingInfo() {
    initNVS();

    esp_err_t err;

    // Open NVS handle
    nvs_handle my_handle;
    err = nvs_open("nimble_bond", NVS_READWRITE, &my_handle);
    if (err != ESP_OK) {
      safePrintln("Error opening NVS handle!");
      safePrintln(err);
      return;
    }

    // Erase bonding information
    err = nvs_erase_all(my_handle);
    if (err != ESP_OK) {
      safePrintln("Error erasing NVS!");
      safePrintln(err);
    } else {
      safePrintln("Bonding information erased successfully.");
    }

    // Commit changes
    err = nvs_commit(my_handle);
    if (err != ESP_OK) {
      safePrintln("Error committing NVS changes!");
      safePrintln(err);
    } else {
      safePrintln("NVS changes committed successfully.");
    }

    // Close NVS handle
    nvs_close(my_handle);
  }

  void deInit() {
    if (bleInitialized == false) {
      return;
    }

    bleInitialized = false;
    NimBLEDevice::deinit(true);
  }

  void init() {
    if (bleInitialized == true) {
      return;
    }

    bleInitialized = true;
    NimBLEDevice::init("T1000");

    NimBLEDevice::setDeviceName("T1000");

    NimBLEDevice::setPower(ESP_PWR_LVL_P9); /** +9db */

    NimBLEDevice::setSecurityAuth(true, true, true); // bonding, mitm, sc
    NimBLEDevice::setSecurityPasskey(PASSKEY);

    // NimBLEDevice::setSecurityIOCap(BLE_HS_IO_KEYBOARD_DISPLAY); // This works!
    // NimBLEDevice::setSecurityIOCap(BLE_HS_IO_DISPLAY_YESNO); // This works, dialog says "Arduino would like to pair with your iPhone. Confirm that the code "XXXXXXX" is shown on Arduino." Followed by Cancel and Pair buttons.
    NimBLEDevice::setSecurityIOCap(BLE_HS_IO_DISPLAY_ONLY); // This works, dialog says: Arduino would like to pair with your iPhone. Enter the code shown on "Arduino".
    // NimBLEDevice::setSecurityIOCap(BLE_HS_IO_NO_INPUT_OUTPUT); // This does not work!
  }

  std::vector<float> convertCSVToFloatArray(const String& input) {
      std::vector<float> result;
      int startIdx = 0;
      int endIdx = input.indexOf(',');

      // Loop over the string to extract floats
      while (endIdx != -1) {
          float value = input.substring(startIdx, endIdx).toFloat();
          result.push_back(value);
          startIdx = endIdx + 1;
          endIdx = input.indexOf(',', startIdx);
      }

      // Handle the last (or only) value
      if (startIdx < input.length()) {
          float value = input.substring(startIdx).toFloat();
          result.push_back(value);
      }

      return result;
  }

  void handleCGMData(String data) {
    std::vector<float> bgArray;

    if (!data.isEmpty()) {
      bgArray = convertCSVToFloatArray(data);
      // Reverse the vector to have the newest values first
      std::reverse(bgArray.begin(), bgArray.end());
    } else {
      safePrintln("Invalid data format.");
    }

    velocity = calculateVelocity(bgArray);
    latestBg = bgArray[0];

    hasCGMData = false;
    // save into bgValues
    for (size_t i = 0; i < bgArray.size() && i < 23; i++) {
      bgValues[22 - i] = bgArray[i];
      if (bgArray[i] > 0) {
        hasCGMData = true;
      }
    }

    handleAlerts(bgArray);
  }

  // Settings string format:
  // 0 currentTimestamp
  // 1 timezoneOffset
  // 2 lastCGMTimestamp
  // 3 trendNumber
  // 4 isMmol
  // 5 chartHeight
  // 6 chartLowLine
  // 7 chartHighLine
  // 8 totalStepsForToday
  // 9 urgentLowIsActive = true;
  // 10 urgentLowThreshold = 55;
  // 11 urgentLowRepeat = 30;
  // 12 urgentLowEffect = 15;
  // 13 urgentLowSoonIsActive = true;
  // 14 urgentLowSoonThreshold = 70;
  // 15 urgentLowSoonRepeat = 30;
  // 16 urgentLowSoonEffect = 70;
  // 17 sensorOutOfRangeIsActive = true;
  // 18 sensorOutOfRangeDuration = 18;
  // 19 sensorOutOfRangeRepeat = 60;
  // 20 sensorOutOfRangeEffect = 1;
  // 21 highBgIsActive = true;
  // 22 highBgDuration = 12;
  // 23 highBgThreshold = 250;
  // 24 highBgRepeat = 60;
  // 25 highBgEffect = 82;
  // 26 cgmData
  void handleSettingsData(String data) {
    // UPDATE THIS IF MORE ARE ADDED:
    const int expectedParts = 27;
    const char delimiter = '|';

    String parts[expectedParts];
    int startIndex = 0;
    int partIndex = 0;

    while (startIndex < data.length() && partIndex < expectedParts) {
      int delimiterIndex = data.indexOf(delimiter, startIndex);
      if (delimiterIndex == -1) {
        delimiterIndex = data.length(); // Last part, no more delimiters
      }

      parts[partIndex++] = data.substring(startIndex, delimiterIndex);
      startIndex = delimiterIndex + 1;
    }

    if (partIndex != expectedParts) {
      // Handle error: not enough parts in the string
      return;
    }

    String currentTimestamp = parts[0];
    timezoneOffset = parts[1].toInt();
    setDateTime(currentTimestamp.c_str());

    strncpy(lastCGMTime, parts[2].c_str(), sizeof(lastCGMTime) - 1);
    lastCGMTime[sizeof(lastCGMTime) - 1] = '\0'; // Ensure null termination

    trendNumber = parts[3].toInt();
    isMmol = parts[4].toInt();
    chartHeight = parts[5].toInt();
    chartLowLine = parts[6].toInt();
    chartHighLine = parts[7].toInt();
    totalStepsForToday = parts[8].toInt();
    urgentLowIsActive = parts[9].toInt() == 1;
    urgentLowThreshold = parts[10].toInt();
    urgentLowRepeat = parts[11].toInt();
    urgentLowEffect = parts[12].toInt();
    urgentLowSoonIsActive = parts[13].toInt() == 1;
    urgentLowSoonThreshold = parts[14].toInt();
    urgentLowSoonRepeat = parts[15].toInt();
    urgentLowSoonEffect = parts[16].toInt();
    sensorOutOfRangeIsActive = parts[17].toInt() == 1;
    sensorOutOfRangeDuration = parts[18].toInt();
    sensorOutOfRangeRepeat = parts[19].toInt();
    sensorOutOfRangeEffect = parts[20].toInt();
    highBgIsActive = parts[21].toInt() == 1;
    highBgDuration = parts[22].toInt();
    highBgThreshold = parts[23].toInt();
    highBgRepeat = parts[24].toInt();
    highBgEffect = parts[25].toInt();

    handleCGMData(parts[26]);

    safePrint("Parsed settings data: ");
    for (int i = 0; i < expectedParts; i++) {
      safePrint(parts[i]);
      safePrint(" ");
    }
    safePrintln("");
  }

  void handleServiceNotFound() {
    phoneAppSeemsClosed = true;

    if (displayIsOn) {
      bluetoothIsActive = false;
      pauseLightSleepCycle = true;
      Display::fadeOut(400);
      Display::renderAppNotOpenScreen();
      delay(50);
      Display::fadeIn(400);
      pauseLightSleepCycle = false;
    }
  }

  String compileWriteData() {
    // Read the internal temperature sensor
    float tempInCelcius = temperatureRead();
    tempInCelcius = (tempInCelcius * 9.0 / 5.0) + 32.0;
    int tempInFahrenheit = (int)tempInCelcius;

    String writeData = String(getCurrentTimestamp()) + "|" +
      String(averagedVoltage) + "|" +
      String(Accelerometer::getStepCounts()) + "|" +
      String(bootCount) + "|" +
      String(tempInFahrenheit) + "|" +
      String(Accelerometer::getAccelDiff()) + "|" +
      String(millis());
    safePrint("Watch Data characteristic: ");
    safePrintln(writeData);

    return writeData;
  }

  void fetchDataFromDeviceCharacteristics(NimBLEClient *pClient, bool doKickoff) {
    NimBLERemoteService *pService = pClient->getService(serviceUuid);

    if (pService != nullptr) {
      NimBLERemoteCharacteristic *pSettingsCharacteristic = pService->getCharacteristic(SETTINGS_CHARACTERISTIC_UUID);
      NimBLERemoteCharacteristic *pWatchDataCharacteristic = pService->getCharacteristic(WATCH_DATA_CHARACTERISTIC_UUID);

      if (pSettingsCharacteristic == nullptr) {
        safePrintln("Failed to find the settings characteristic!");
        handleServiceNotFound();
        return;
      }

      phoneAppSeemsClosed = false;

      std::string value;

      value = pSettingsCharacteristic->readValue();
      safePrint("Settings characteristic: ");
      safePrintln(value.c_str());
      handleSettingsData(value.c_str());

      if (displayIsOn == true) {
        bluetoothIsActive = false;
        pauseLightSleepCycle = true;
        Display::renderCurrentFace();
        delay(50);
        pauseLightSleepCycle = false;
      }

      String writeData = compileWriteData();
      if (pWatchDataCharacteristic->writeValue(writeData.c_str(), false) == true) {
        safePrintln("Write successful!");
        Accelerometer::resetStepCounter();
      } else {
        safePrintln("Write failed!");
      }
    } else {
      // In this case, we were able to connect to the bonded device, but we couldn't find the service.
      // This most likely means that the app is not open, so we need to let the user know.
      safePrintln("Failed to find the service; app is not open.");
      handleServiceNotFound();
    }
  }

  void connectToDevice(NimBLEAdvertisedDevice *device) {
    safePrintln("Connecting to device...");

    NimBLEClient *pClient = NimBLEDevice::createClient();
    pClient->setClientCallbacks(&clientCB, false);

    if (pClient->connect(device)) {
      safePrintln("...connected!");

      // do we need to do this?
      if (pClient->secureConnection()) {
        safePrintln("secureConnection success");
      } else {
        safePrintln("secureConnection failed");
      }

      currentFace = FACE_DIGITAL;
      fetchDataFromDeviceCharacteristics(pClient, false);
    } else {
      // failed to connect
      safePrintln("failed to connect");
    }

    NimBLEDevice::deleteClient(pClient);
  }

  void startScan(int retries) {
    currentState = IS_SCANNING;
    bool connected = false;

    NimBLEScan *pScan = NimBLEDevice::getScan();
    NimBLEScanResults results = pScan->start(initialScanTimeInSeconds);

    for (int i = 0; i < results.getCount(); i++) {
      if (connected) {
        break;
      }

      NimBLEAdvertisedDevice device = results.getDevice(i);
      safePrintln(device.getName().c_str());

      if (device.isAdvertisingService(serviceUuid)) {
        connected = true;
        connectToDevice(&device);

        if (!displayIsOn) {
          goToSleep();
        }
      } else {
        safePrintln("device is not advertising service");
      }
    }

    if (!connected) {
      retries += 1;
      safePrintln("Unable to either find or connect to our device. Trying scan " + String(retries) + "...");
      // Keep trying until we either pair or go to sleep via the main task timeout.
      if (retries > 3) { // 12 * 5 = 60 seconds
        safePrintln("Failed to connect after 12 retries. Going to big sleep...");
        goToBigSleep();
      } else {
        startScan(retries);
      }
    }
  }

  void reconnectToBondedDevice(bool kickedOff) {
    currentState = IS_RECONNECTING;
    tryingToReconnect = true;

    int numBonds = NimBLEDevice::getNumBonds();

    int retries = 0;
    int maxRetries = 0;

    for (int i = 0; i < numBonds; i++) {
      NimBLEAddress bondedAddr = NimBLEDevice::getBondedAddress(i);
      if (!bondedAddr) {
        continue;  // Check for valid address
      }

      safePrint("Bonded device address: ");
      safePrintln(bondedAddr.toString().c_str());

      NimBLEClient* pClient = NimBLEDevice::getClientByPeerAddress(bondedAddr);
      if (!pClient) {
        safePrintln("Creating a new client...");
        pClient = NimBLEDevice::createClient(); // Create a new client
      }

      if (pClient->connect(bondedAddr, true)) {
        safePrintln("Reconnected successfully using bonded info.");
        currentState = IS_CONNECTED;
        tryingToReconnect = false;
        // We don't need to do pClient->secureConnection() here, since we're using bonding.
        fetchDataFromDeviceCharacteristics(pClient, kickedOff);
      } else {
        safePrintln("Failed to reconnect!");
        // Retry once:
        if (retries < maxRetries) {
          safePrintln("Retrying...");
          retries++;
          i = i - 1; // Retry the same bonded device again
        } else {
          // We don't want to do this!
          // safePrintln("Deleting bond...");
          // NimBLEDevice::deleteBond(bondedAddr);
        }
      }
      NimBLEDevice::deleteClient(pClient);
    }

    if (!displayIsOn) {
      safePrintln("Checking to see if watch is being worn...");
      int diff = Accelerometer::getAccelDiff();
      safePrintln("Accel diff: " + String(diff));
      if (diff < 35) {
        noAccelCount += 1;
      } else {
        noAccelCount = 0;
      }

      if (noAccelCount >= 3) {
        sleepUntilMovement();
      } else {
        goToSleep();
      }
    }
  }

  bool initAndScanIfNeeded() {
    bool hasBond = hasBondedDevices();
    safePrintln("hasBond = " + String(hasBond));
    if ((hasBond == false || hasCGMData == false || calculateLastCGMTimeDifferenceInSeconds() > 310) && bluetoothIsActive == false) {
      init();
      bluetoothIsActive = true;
      safePrintln("bluetoothIsActive = true");
      if (hasBond) {
        reconnectToBondedDevice(true);
      } else {
        if (!ledcInitialized) {
          Display::init();
          currentFace = FACE_PAIRING;
          // we don't need displayTurnOffTime because we're going to go to big sleep if we can't connect after 12 retries
          Display::renderCurrentFace();
          Display::fadeIn(500);
        }
        startScan(0);
      }
      bluetoothIsActive = false;
      safePrintln("bluetoothIsActive = false");
      deInit();
      return true;
    } else {
      return false;
    }
  }
}
