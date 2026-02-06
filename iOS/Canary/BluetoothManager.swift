import CoreBluetooth
import UIKit
import CoreData
import Foundation

class BluetoothManager: NSObject, ObservableObject, CBPeripheralManagerDelegate {
    let serviceUUID = CBUUID(string: "ad5eac61-ba3c-45cb-9d32-ca512d71fba4")
    let kickoffCharacteristicUUID = CBUUID(string: "59106d49-6280-46d6-9f4b-dcb0464e69df")
    let settingsCharacteristicUUID = CBUUID(string: "246e55b0-b515-412c-984c-c3bf2fe76553")
    let valuesCharacteristicUUID = CBUUID(string: "d2a450b1-daeb-4511-aac4-2c3873781530")
    let watchDataCharacteristicUUID = CBUUID(string: "744be5f5-8d6b-4179-83ee-ac0c1d8daa28")

    func handleAppDidEnterBackground() {
        LogManager.shared.addLog("App entered background.", type: .appBackground)
    }

    func handleAppDidEnterForeground() {
        LogManager.shared.addLog("App entered foreground.", type: .appActive)
    }

    func peripheralManagerDidUpdateState(_ peripheral: CBPeripheralManager) {
        switch peripheral.state {
        case .poweredOn:
            LogManager.shared.addLog("Bluetooth is powered on.", type: .info)
            startAdvertising()
        case .poweredOff:
            LogManager.shared.addLog("Bluetooth is powered off", type: .info)
            // Handle Bluetooth being turned off
        case .unauthorized:
            // Handle the case where the user has not granted permission for Bluetooth
            LogManager.shared.addLog("Bluetooth is unauthorized", type: .info)
        case .unsupported:
            LogManager.shared.addLog("This device does not support Bluetooth", type: .info)
        case .resetting:
            LogManager.shared.addLog("Bluetooth is resetting", type: .info)
        case .unknown:
            LogManager.shared.addLog("Bluetooth state is unknown...?", type: .info)
        @unknown default:
            LogManager.shared.addLog("A new state was added that is not handled", type: .info)
        }
    }

    var peripheralManager: CBPeripheralManager?
    var advertisingStatusCheckTimer: Timer?
    var lastKnownAdvertisingStatus: Bool = false

    var context: NSManagedObjectContext

    @Published var latestDataString: String?

    init(context: NSManagedObjectContext) {
        self.context = context
        super.init()
        peripheralManager = CBPeripheralManager(delegate: self, queue: nil, options: [CBPeripheralManagerOptionRestoreIdentifierKey: "yourPeripheralManagerIdentifier"])
    }

    func startAdvertising() {
        let kickoffCharacteristic = CBMutableCharacteristic(
            type: kickoffCharacteristicUUID,
            properties: [.read, .notifyEncryptionRequired],
            value: nil,
            permissions: [.readable, .readEncryptionRequired]
        )

        let settingsCharacteristic = CBMutableCharacteristic(
            type: settingsCharacteristicUUID,
            properties: [.read, .notifyEncryptionRequired],
            value: nil,
            permissions: [.readable, .readEncryptionRequired]
        )

        let valuesCharacteristic = CBMutableCharacteristic(
            type: valuesCharacteristicUUID,
            properties: [.read, .notifyEncryptionRequired],
            value: nil,
            permissions: [.readable, .readEncryptionRequired]
        )

        let watchDataCharacteristic = CBMutableCharacteristic(
            type: watchDataCharacteristicUUID,
            properties: [.writeWithoutResponse],
            value: nil,
            permissions: [.writeable, .writeEncryptionRequired]
        )

        let service = CBMutableService(type: serviceUUID, primary: true)
        service.characteristics = [kickoffCharacteristic,   settingsCharacteristic, valuesCharacteristic, watchDataCharacteristic]

        peripheralManager?.add(service)
        peripheralManager?.startAdvertising([CBAdvertisementDataServiceUUIDsKey: [serviceUUID]])
    }

    // MARK: - CBPeripheralManagerDelegate Methods

    func peripheralManager(_ peripheral: CBPeripheralManager, didUpdateState newState: CBManagerState) {
        // Handle state updates
    }

    func peripheralManager(_ peripheral: CBPeripheralManager, willRestoreState dict: [String : Any]) {
        // Handle state restoration for peripheral manager
    }

    func peripheralManager(_ peripheral: CBPeripheralManager, didAdd service: CBService, error: Error?) {
        if let error = error {
            LogManager.shared.addLog("Error adding service: \(error.localizedDescription)", type: .info)
            return
        }
    }

    func handleKickoffCharacteristicReadRequest(_ peripheral: CBPeripheralManager, didReceiveRead request: CBATTRequest) {
        LogManager.shared.addLog("Received Kickoff BLE read request, fetching updated data...", type: .info)

        if (!DataManager.shared.shouldUseCachedData()) {
            DataManager.shared.fetchData { success, dataString in
                if success {
                    LogManager.shared.addLog("Successfully fetched updated data", type: .info)
                } else {
                    LogManager.shared.addLog("Failed to fetch updated data", type: .error)
                }
            }
        }

        if let lastFetchedTimestamp = DataManager.shared.getLastFetchedTimestamp() {
            let timestampString = String(lastFetchedTimestamp)
            request.value = timestampString.data(using: .utf8)
            LogManager.shared.addLog("Sending response to Kickoff BLE read request", type: .info, data: timestampString)
        } else {
            LogManager.shared.addLog("Failed to get last fetched timestamp", type: .error)
            peripheral.respond(to: request, withResult: .unlikelyError)
            return
        }

        peripheral.respond(to: request, withResult: .success)
    }

    func handleSettingsCharacteristicReadRequest(_ peripheral: CBPeripheralManager, didReceiveRead request: CBATTRequest) {
        LogManager.shared.addLog("Received Settings BLE read request", type: .info)

        // Fetch the latest data
        DataManager.shared.fetchData { success, dataString in
            if success {
                guard let dataString = dataString else {
                    request.value = "-1".data(using: .utf8)
                    peripheral.respond(to: request, withResult: .success)
                    return
                }

                self.latestDataString = dataString

                // Prepare and send the fetched data in response to the read request
                if let dataToSend = self.extractSettingsFromDataString(dataString).data(using: .utf8) {
                    request.value = dataToSend
                    LogManager.shared.addLog("Received settings read request, sending data:", type: .bleRead, data: self.extractSettingsFromDataString(dataString))
                    peripheral.respond(to: request, withResult: .success)
                } else {
                    peripheral.respond(to: request, withResult: .unlikelyError)
                }
            } else {
                // Handle the failure case, possibly by sending a default or error message
                request.value = "-2".data(using: .utf8)
                peripheral.respond(to: request, withResult: .success)
            }
        }
    }

    func handleValuesCharacteristicReadRequest(_ peripheral: CBPeripheralManager, didReceiveRead request: CBATTRequest) {
        let dataString = self.latestDataString ?? ""

        // Prepare and send the fetched data in response to the read request
        if let dataToSend = self.extractValuesFromDataString(dataString).data(using: .utf8) {
            request.value = dataToSend
            LogManager.shared.addLog("Received CGM read request, sending data:", type: .bleRead, data: self.extractValuesFromDataString(dataString))
            peripheral.respond(to: request, withResult: .success)
        } else {
            request.value = "-2".data(using: .utf8)
            peripheral.respond(to: request, withResult: .success)
        }
    }

    func peripheralManager(_ peripheral: CBPeripheralManager, didReceiveRead request: CBATTRequest) {
        if request.characteristic.uuid == settingsCharacteristicUUID {
            handleSettingsCharacteristicReadRequest(peripheral, didReceiveRead: request)
            return
        }

        if request.characteristic.uuid == valuesCharacteristicUUID {
            handleValuesCharacteristicReadRequest(peripheral, didReceiveRead: request)
            return
        }

        if request.characteristic.uuid == kickoffCharacteristicUUID {
            handleKickoffCharacteristicReadRequest(peripheral, didReceiveRead: request)
            return
        }

        peripheral.respond(to: request, withResult: .requestNotSupported)
        return
    }

    func peripheralManager(_ peripheral: CBPeripheralManager, didReceiveWrite requests: [CBATTRequest]) {
        for request in requests {
            if request.characteristic.uuid == watchDataCharacteristicUUID {
                if let value = request.value, let dataString = String(data: value, encoding: .utf8) {
                    // Log the received data
                    LogManager.shared.addLog("Received write request with data: \(dataString)", type: .info)

                    // Save the received data to Core Data
                    // Expect the context to be passed directly, not through AppDelegate
                    saveDataToCoreData(dataString, context: context)

                    // Respond to the write request
                    peripheral.respond(to: request, withResult: .success)
                } else {
                    peripheral.respond(to: request, withResult: .unlikelyError)
                }
            } else {
                peripheral.respond(to: request, withResult: .requestNotSupported)
            }
        }
    }

    func saveDataToCoreData(_ dataString: String, context: NSManagedObjectContext) {
        let watchData = WatchData(context: context)

        let components = dataString.split(separator: "|")
        guard components.count == 7,
              let timestamp = TimeInterval(components[0]),
              let batteryVoltage = Int16(components[1]),
              let stepCount = Int16(components[2]),
              let bootCount = Int16(components[3]),
              let cpuTemp = Int16(components[4]),
              let acceleration = Int16(components[5]),
              let millis = Int16(components[6]) else {
            LogManager.shared.addLog("Failed to parse data string: \(dataString)", type: .error)
            return
        }

        watchData.timestamp = Date(timeIntervalSince1970: timestamp)
        watchData.batteryVoltage = batteryVoltage
        watchData.stepCount = stepCount
        watchData.bootCount = bootCount
        watchData.cpuTemp = cpuTemp
        watchData.acceleration = acceleration
        watchData.millis = millis

        do {
            try context.save()
            LogManager.shared.addLog("Saved data to Core Data: \(dataString)", type: .info)
        } catch {
            LogManager.shared.addLog("Failed to save data to Core Data: \(error.localizedDescription)", type: .error)
        }
    }

    // Utility functions to extract data from the data string

    func extractTimestampFromDataString(_ dataString: String) -> String {
        // Given the format: "httpRequestTimestamp|lastCgmDataTimestamp|trend|v,v,v,v,v,v,v,v,v,v,v,v,v,v,v,v,v"
        // Return only the "lastCgmDataTimestamp" value as a utf8 string

        let components = dataString.components(separatedBy: "|")

        if components.count < 2 {
            return ""
        }

        return components[1]
    }

    func extractSettingsFromDataString(_ dataString: String) -> String {
        // Given the format: "httpRequestTimestamp|lastCgmDataTimestamp|trend|v,v,v,v,v,v,v,v,v,v,v,v,v,v,v,v,v"
        let components = dataString.components(separatedBy: "|")

        if components.count < 4 {
            return ""
        }

        let currentTimestamp = Int64(Date().timeIntervalSince1970 * 1000)
        let currentTimezoneOffset = Int64(TimeZone.current.secondsFromGMT())

        print("Current timestamp: \(currentTimestamp)")
        print("Current timezone offset: \(currentTimezoneOffset)")

        var isMmol = UserDefaults.standard.bool(forKey: "isMmol") ? 1 : 0

        var chartHeight = UserDefaults.standard.integer(forKey: "chartHeight")
        chartHeight = [300, 400].contains(chartHeight) ? chartHeight : 300

        var chartLowLine = UserDefaults.standard.integer(forKey: "chartLowLine")
        chartLowLine = (55...90).contains(chartLowLine) && chartLowLine % 5 == 0 ? chartLowLine : 70

        var chartHighLine = UserDefaults.standard.integer(forKey: "chartHighLine")
        chartHighLine = (120...400).contains(chartHighLine) && chartHighLine % 10 == 0 ? chartHighLine : 250

        var stepCountForToday = fetchTodayStepCounts(context: context)

        var urgentLowIsActive = UserDefaults.standard.bool(forKey: "urgentLowIsActive") ? 1 : 0
        var urgentLowThreshold = UserDefaults.standard.integer(forKey: "urgentLowThreshold") ?? 55
        var urgentLowRepeat = UserDefaults.standard.integer(forKey: "urgentLowRepeat") ?? 30
        var urgentLowEffect = UserDefaults.standard.integer(forKey: "urgentLowEffect") ?? 15

        var urgentLowSoonIsActive = UserDefaults.standard.bool(forKey: "urgentLowSoonIsActive") ? 1 : 0
        var urgentLowSoonThreshold = UserDefaults.standard.integer(forKey: "urgentLowSoonThreshold") ?? 70
        var urgentLowSoonRepeat = UserDefaults.standard.integer(forKey: "urgentLowSoonRepeat") ?? 30
        var urgentLowSoonEffect = UserDefaults.standard.integer(forKey: "urgentLowSoonEffect") ?? 70

        var highBgIsActive = UserDefaults.standard.bool(forKey: "highBgIsActive") ? 1 : 0
        var highBgDuration = UserDefaults.standard.integer(forKey: "highBgDuration") ?? 12
        var highBgThreshold = UserDefaults.standard.integer(forKey: "highBgThreshold") ?? 250
        var highBgRepeat = UserDefaults.standard.integer(forKey: "highBgRepeat") ?? 60
        var highBgEffect = UserDefaults.standard.integer(forKey: "highBgEffect") ?? 82

        var sensorOutOfRangeIsActive = UserDefaults.standard.bool(forKey: "sensorOutOfRangeIsActive") ? 1 : 0
        var sensorOutOfRangeDuration = UserDefaults.standard.integer(forKey: "sensorOutOfRangeDuration") ?? 18
        var sensorOutOfRangeRepeat = UserDefaults.standard.integer(forKey: "sensorOutOfRangeRepeat") ?? 60
        var sensorOutOfRangeEffect = UserDefaults.standard.integer(forKey: "sensorOutOfRangeEffect") ?? 1

        // var cgm = components[3].split(separator: ",").map { Int($0) ?? 0 }

        return "\(currentTimestamp)|\(currentTimezoneOffset)|\(components[1])|\(components[2])" +
            "|\(isMmol)|\(chartHeight)|\(chartLowLine)|\(chartHighLine)|\(stepCountForToday)" +
            "|\(urgentLowIsActive)|\(urgentLowThreshold)|\(urgentLowRepeat)|\(urgentLowEffect)" +
            "|\(urgentLowSoonIsActive)|\(urgentLowSoonThreshold)|\(urgentLowSoonRepeat)|\(urgentLowSoonEffect)" +
            "|\(sensorOutOfRangeIsActive)|\(sensorOutOfRangeDuration)|\(sensorOutOfRangeRepeat)|\(sensorOutOfRangeEffect)" +
            "|\(highBgIsActive)|\(highBgDuration)|\(highBgThreshold)|\(highBgRepeat)|\(highBgEffect)" +
            "|\(components[3])"
    }

    func extractValuesFromDataString(_ dataString: String) -> String {
        // Given the format: "httpRequestTimestamp|lastCgmDataTimestamp|trend|v,v,v,v,v,v,v,v,v,v,v,v,v,v,v,v,v"
        // Extract the "v,v,v" values from the data string and return as a string using utf8 encoding
        let components = dataString.components(separatedBy: "|")

        if components.count < 3 {
            return ""
        }

        return components[3]
    }
}
