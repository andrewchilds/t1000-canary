import Foundation

func formatDate(_ date: Date) -> String {
    let formatter = DateFormatter()
    formatter.dateStyle = .short
    formatter.timeStyle = .medium
    return formatter.string(from: date)
}

func formatTimeSinceLastLog(_ ms: Int) -> String {
    let seconds = ms / 1000
    let minutes = seconds / 60
    let hours = minutes / 60

    let remainingSeconds = seconds % 60
    let remainingMinutes = minutes % 60

    var formattedString = ""

    if hours > 0 {
        formattedString += "\(hours)h "
        formattedString += "\(remainingMinutes)m "
    } else if minutes > 0 {
        formattedString += "\(remainingMinutes)m "
        formattedString += "\(remainingSeconds)s"
    } else if seconds > 0 {
        formattedString += "\(remainingSeconds)s"
    } else if ms > 0 {
        return "+\(ms)ms" // Only show ms if less than a second
    } else {
        return "+0ms"
    }

    return "+\(formattedString.trimmingCharacters(in: .whitespaces))"
}

func formatBGValue(_ value: Double, isMmol: Bool) -> String {
    // if isMmol is true, convert the value to mmol/L
    if isMmol {
        return String(format: "%.1f", value / 18.0)
    }
    return String(format: "%.0f", value)
}
