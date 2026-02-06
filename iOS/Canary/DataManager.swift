import Foundation
import BackgroundTasks
import Combine

class DataManager: ObservableObject {
    static let shared = DataManager()

    let keychain = KeychainSwift()

    let thresholdInMilliseconds: Double = ((5 * 60) + 5) * 1000

    @Published var cgmDataString: String = ""

    // Stored property for the last fetched result and its timestamp
    private var lastFetchedData: String?
    private var lastFetchedTimestamp: Int64?

    init() {
        // if the keychain has a value for the dexcomDataString, use it and set the lastFetchedData and lastFetchedTimestamp
        if let dexcomDataString = keychain.get("dexcomDataString") {
            self.cgmDataString = dexcomDataString
            self.lastFetchedData = dexcomDataString
            self.setLastFetchedTimestampFromData(dexcomDataString)
        }
        fetchData { _, _ in }
    }

    func setLastFetchedTimestampFromData(_ data: String) {
        let components = data.split(separator: "|").map(String.init)
        if components.count >= 2,
           let mostRecentTimestampStr = components.first, let _ = Int64(mostRecentTimestampStr) {
            let lastCGMTimestampStr = String(components[1])
            if let lastCGMTimestamp = Int64(lastCGMTimestampStr) {
                self.lastFetchedTimestamp = lastCGMTimestamp
            }
        }
    }

    func getLastFetchedTimestamp() -> Int64? {
        return lastFetchedTimestamp
    }

    func shouldUseCachedData() -> Bool {
        // Check if the last fetched timestamp (last CGM value timestamp) is within the last 5 minutes
        if let lastFetchedTimestamp = lastFetchedTimestamp,
        Date().timeIntervalSince1970 * 1000 - Double(lastFetchedTimestamp) < thresholdInMilliseconds {
            return true
        }
        return false
    }

    func fetchData(completion: @escaping (Bool, String?) -> Void) {
        if shouldUseCachedData(), let lastFetchedData = lastFetchedData {
            // Use the last fetched data
            DispatchQueue.main.async {
                LogManager.shared.addLog("Sending cached data.", type: .cachedServerFetch, data: lastFetchedData)
                self.cgmDataString = lastFetchedData
            }
            completion(true, lastFetchedData)
            return
        }

        // Fetch new data
        fetchRecentDexcomReadings { result, error in
            guard let result = result, error == nil else {
                LogManager.shared.addLog("Error fetching data: \(error?.localizedDescription ?? "Unknown error")", type: .info)

                completion(false, nil)
                return
            }

            LogManager.shared.addLog("Data fetched from server", type: .serverFetch, data: result)

            self.lastFetchedData = result
            self.keychain.set(result, forKey: "dexcomDataString", withAccess: .accessibleAfterFirstUnlock)
            self.setLastFetchedTimestampFromData(result)

            DispatchQueue.main.async {
                self.cgmDataString = result
            }
            completion(true, result)
        }
    }
}
