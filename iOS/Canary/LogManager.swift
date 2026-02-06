import Foundation

enum EventType: String {
    case bleRead = "BLE Read"
    case serverFetch = "Server Fetch"
    case cachedServerFetch = "Cached Server Fetch"
    case appBackground = "App Backgrounded"
    case appActive = "App Activated"
    case info = "Info"
    case error = "Error"
}

struct LogEntry: Identifiable {
    let id = UUID() // For SwiftUI List or ForEach
    let date: Date
    let message: String
    let data: String?
    let type: EventType
    let msSinceLastLog: Int // New property to store milliseconds since last log
}

class LogManager: ObservableObject {
    @Published var logs: [LogEntry] = []
    private var lastLogDate: Date?

    static let shared = LogManager()

    func addLog(_ message: String, type: EventType, data: String? = nil) {
        let currentDate = Date()

        // Calculate milliseconds since last log
        let msSinceLastLog: Int
        if let lastDate = lastLogDate {
            msSinceLastLog = Int(currentDate.timeIntervalSince(lastDate) * 1000)
        } else {
            msSinceLastLog = 0 // No previous log, or this is the first log
        }

        // Create a new log entry with msSinceLastLog included
        let newEntry = LogEntry(date: currentDate, message: message, data: data, type: type, msSinceLastLog: msSinceLastLog)

        // Update lastLogDate to current date
        lastLogDate = currentDate

        // Print the log to the console including milliseconds since last log:
        print("\(formatDate(newEntry.date)) \(formatTimeSinceLastLog(msSinceLastLog)) \(newEntry.message) \(newEntry.data ?? "")")

        DispatchQueue.main.async {
            self.logs.insert(newEntry, at: 0) // Newest logs at the top
        }
    }
}
