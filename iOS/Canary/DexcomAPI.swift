import Foundation

let keychain = KeychainSwift()

let dexcomAppId = "d89443d2-327c-4a6f-89e5-496bbb0317db"

// Struct to decode JSON data into.
struct DexcomEntry: Decodable {
    let WT: String
    let Value: Int
    let Trend: String
}

class DexcomAPI {
    let username: String
    let password: String
    let isOutOfUnitedStates: Bool

    private var sessionID: String? = nil
    private var baseURL: URL {
        return isOutOfUnitedStates ? URL(string: "https://shareous1.dexcom.com/ShareWebServices/Services")!
          : URL(string: "https://share2.dexcom.com/ShareWebServices/Services")!
    }

    init(username: String, password: String, isOutOfUnitedStates: Bool) {
        self.username = username
        self.password = password
        self.isOutOfUnitedStates = isOutOfUnitedStates
    }

    func createSession(completion: @escaping (Bool, Error?) -> Void) {
        authenticateUser { [weak self] (accountId, authError) in
            guard authError == nil, let accountId = accountId else {
                completion(false, authError)
                return
            }

            self?.loginUser(accountId: accountId) { (sessionId, loginError) in
                guard loginError == nil, let sessionId = sessionId else {
                    completion(false, loginError)
                    return
                }

                self?.sessionID = sessionId
                completion(true, nil)
            }
        }
    }

    func getGlucoseReadings(minutes: Int = 1440, maxCount: Int = 288, retry: Bool = false, completion: @escaping (String?, Error?) -> Void) {
        guard let sessionID = sessionID else {
            completion(nil, NSError(domain: "DexcomAPI", code: -1, userInfo: [NSLocalizedDescriptionKey: "Session ID not set"]))
            return
        }

        let endpoint = baseURL.appendingPathComponent("/Publisher/ReadPublisherLatestGlucoseValues")
        var request = URLRequest(url: endpoint)
        request.httpMethod = "POST"
        request.setValue("application/json", forHTTPHeaderField: "Content-Type")

        let body = [
            "sessionId": sessionID,
            "minutes": minutes,
            "maxCount": maxCount
        ] as [String : Any]

        request.httpBody = try? JSONSerialization.data(withJSONObject: body)

        URLSession.shared.dataTask(with: request) { data, response, error in
            guard let data = data, error == nil else {
                completion(nil, error)
                return
            }

            // print(data)

            if let dataString = String(data: data, encoding: .utf8) {
                // print(dataString)

                // if dataString contains "Bad gateway" or "cloudflare", then retry once:
                if dataString.contains("Bad gateway") || dataString.contains("cloudflare") {
                    if retry {
                        LogManager.shared.addLog("Dexcom service issue.", type: .info)
                        completion(nil, NSError(domain: "DexcomAPI", code: -3, userInfo: [NSLocalizedDescriptionKey: "Failed to fetch data"]))
                        return
                    } else {
                        LogManager.shared.addLog("Dexcom service issue, retrying...", type: .info)
                        DispatchQueue.main.asyncAfter(deadline: .now() + 1) {
                            self.getGlucoseReadings(minutes: minutes, maxCount: maxCount, retry: true, completion: completion)
                        }
                        return
                    }
                }

                let processedString = processGlucoseData(jsonString: dataString)
                completion(processedString, nil)
            } else {
                completion(nil, NSError(domain: "DexcomAPI", code: -2, userInfo: [NSLocalizedDescriptionKey: "Failed to decode data"]))
            }
        }.resume()
    }

    // MARK: Private Helpers

    private func authenticateUser(completion: @escaping (String?, Error?) -> Void) {
        let endpoint = baseURL.appendingPathComponent("/General/AuthenticatePublisherAccount")
        var request = URLRequest(url: endpoint)
        request.httpMethod = "POST"
        request.setValue("application/json", forHTTPHeaderField: "Content-Type")

        let body = [
            "accountName": username,
            "password": password,
            "applicationId": dexcomAppId
        ]

        request.httpBody = try? JSONSerialization.data(withJSONObject: body)

        URLSession.shared.dataTask(with: request) { data, response, error in
            guard let data = data, error == nil else {
                completion(nil, error)
                return
            }

            // Convert Data to String
            if let accountId = String(data: data, encoding: .utf8)?.trimmingCharacters(in: CharacterSet(charactersIn: "\"")) {
                completion(accountId, nil)
            } else {
                completion(nil, NSError(domain: "DexcomAPI", code: -2, userInfo: [NSLocalizedDescriptionKey: "Could not decode account ID"]))
            }
        }.resume()
    }

    private func loginUser(accountId: String, completion: @escaping (String?, Error?) -> Void) {
        let endpoint = baseURL.appendingPathComponent("/General/LoginPublisherAccountById")
        var request = URLRequest(url: endpoint)
        request.httpMethod = "POST"
        request.setValue("application/json", forHTTPHeaderField: "Content-Type")

        let body = [
            "accountId": accountId,
            "password": password,
            "applicationId": dexcomAppId
        ]

        request.httpBody = try? JSONSerialization.data(withJSONObject: body)

        URLSession.shared.dataTask(with: request) { data, response, error in
            guard let data = data, error == nil else {
                completion(nil, error)
                return
            }

            // Convert Data to String
            if let sessionId = String(data: data, encoding: .utf8)?.trimmingCharacters(in: CharacterSet(charactersIn: "\"")) {
                completion(sessionId, nil)
            } else {
                completion(nil, NSError(domain: "DexcomAPI", code: -3, userInfo: [NSLocalizedDescriptionKey: "Could not decode session ID"]))
            }
        }.resume()
    }
}

func fetchRecentDexcomReadings(completion: @escaping (String?, Error?) -> Void) {
    LogManager.shared.addLog("Starting request to Dexcom...", type: .info)

    let username = keychain.get("dexcomUsername") ?? ""
    let password = keychain.get("dexcomPassword") ?? ""
    let isOutOfUnitedStates = keychain.getBool("dexcomIsOutsideUS") ?? false

    guard !username.isEmpty, !password.isEmpty else {
        completion(nil, NSError(domain: "DexcomAPI", code: -1, userInfo: [NSLocalizedDescriptionKey: "Dexcom credentials not set"]))
        return
    }

    let dexcomAPI = DexcomAPI(username: username, password: password, isOutOfUnitedStates: isOutOfUnitedStates)

    dexcomAPI.createSession { success, error in
        guard success else {
            print("Failed to create session: \(error?.localizedDescription ?? "Unknown error")")
            completion(nil, error ?? NSError(domain: "DexcomAPI", code: -1, userInfo: [NSLocalizedDescriptionKey: "Failed to create session"]))
            return
        }

        LogManager.shared.addLog("Dexcom session created...", type: .info)

        dexcomAPI.getGlucoseReadings(minutes: 120, maxCount: 24) { result, error in
            if let result = result {
                completion(result, nil)
            } else if let error = error {
                completion(nil, error)
            } else {
                print("Unknown error fetching Dexcom data (-2)")
                completion(nil, NSError(domain: "DexcomAPI", code: -2, userInfo: [NSLocalizedDescriptionKey: "Unknown error"]))
            }
        }
    }
}

func convertTrendStringToInt(_ trendString: String) -> Int {
    switch trendString {
        case "DoubleUp": return 1
        case "SingleUp": return 2
        case "FortyFiveUp": return 3
        case "Flat": return 4
        case "FortyFiveDown": return 5
        case "SingleDown": return 6
        case "DoubleDown": return 7
        default: return 0
    }
}

func processGlucoseData(jsonString: String) -> String? {
    let jsonData = Data(jsonString.utf8)

    do {
        // Decode the JSON data
        let dexcomEntries = try JSONDecoder().decode([DexcomEntry].self, from: jsonData)

        guard let mostRecentEntry = dexcomEntries.first else { return nil }

        // Extract the most recent time from the WT field
        let regex = try NSRegularExpression(pattern: "\\d+")
        guard let match = regex.firstMatch(in: mostRecentEntry.WT, options: [], range: NSRange(location: 0, length: mostRecentEntry.WT.utf8.count)),
              let range = Range(match.range, in: mostRecentEntry.WT) else { return nil }

        let mostRecentTime = Int64(mostRecentEntry.WT[range]) ?? 0

        // Prepare the output array with 0s for missing values
        var outputValues = Array(repeating: 0, count: 23)
        let fiveMinutesInMillis: Int64 = 5 * 60 * 1000

        // Fill the output array with found values
        for entry in dexcomEntries {
            if let match = regex.firstMatch(in: entry.WT, options: [], range: NSRange(location: 0, length: entry.WT.utf8.count)),
               let range = Range(match.range, in: entry.WT),
               let entryTime = Int64(entry.WT[range]) {
                let timeDifference = mostRecentTime - entryTime

                // Determine the interval by rounding the division
                // we're looking for halfway between the interval to avoid mismatches
                // e.g. when the previous entry is 5 minutes and 1 second back, it may be skipped.
                let index = Int((timeDifference + fiveMinutesInMillis / 2) / fiveMinutesInMillis)

                // probably don't need this line but leaving it in just in case.
                // index = max(0, min(index, outputValues.count - 1))

                if index < outputValues.count && index >= 0 {
                    outputValues[index] = entry.Value
                }
            }
        }

        let valuesString = outputValues.reversed().map { String($0) }.joined(separator: ",")

        // Add the current time to the string
        let currentTime = Date().timeIntervalSince1970
        let currentTimeString = String(Int64(currentTime * 1000))

        // Construct the final output string
        let output = "\(currentTimeString)|\(mostRecentTime)|\(convertTrendStringToInt(mostRecentEntry.Trend))|\(valuesString)"

        // LogManager.shared.addLog("Returning formatted Dexcom data.", type: .info)
        // print(output)

        return output
    } catch {
        LogManager.shared.addLog("Error processing Dexcom data!", type: .info)

        print("Error processing data: \(error)")
        return nil
    }
}
