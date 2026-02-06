import SwiftUI

struct TimelineView: View {
    var logs: [LogEntry]

    var body: some View {
        GeometryReader { geometry in
            Canvas { context, size in
                let windowDuration: CGFloat = 6 * 60 * 60
                let endTime = Date()
                let startTime = Calendar.current.date(byAdding: .hour, value: -6, to: endTime)!

                var backgroundPeriods: [(start: Date, end: Date)] = []
                var lastBackgroundEntry: Date?

                // Collect periods of background activity
                for log in logs.sorted(by: { $0.date < $1.date }) {
                    if log.date >= startTime && log.date <= endTime {
                        if log.type == .appBackground {
                            lastBackgroundEntry = log.date
                        } else if log.type == .appActive, let lastBackground = lastBackgroundEntry {
                            backgroundPeriods.append((start: lastBackground, end: log.date))
                            lastBackgroundEntry = nil
                        }
                    }
                }

                // Draw solid gray lines for background periods
                for period in backgroundPeriods {
                    let startSeconds = period.start.timeIntervalSince(startTime)
                    let endSeconds = period.end.timeIntervalSince(startTime)
                    let startX = (size.width * CGFloat(startSeconds)) / windowDuration
                    let endX = (size.width * CGFloat(endSeconds)) / windowDuration

                    context.fill(Path(CGRect(x: startX, y: 20, width: endX - startX, height: 10)), with: .color(.gray.opacity(0.5)))
                }

                for log in logs {
                    if log.date >= startTime && log.date <= endTime && (log.type == .bleRead || log.type == .serverFetch || log.type == .cachedServerFetch) {
                        // Calculate seconds since the start of the window
                        let secondsSinceStartOfWindow = log.date.timeIntervalSince(startTime)

                        // Map the log's time to an x position within the window
                        let xPosition = (size.width * CGFloat(secondsSinceStartOfWindow)) / windowDuration

                        // Determine color based on event type
                        let color: Color = eventColor(for: log.type)

                        // Determine y position based on event type
                        let yPosition = eventYPosition(for: log.type)

                        // Draw a thin rectangle for each entry:
                        context.fill(Path(roundedRect: CGRect(x: xPosition - 3, y: yPosition, width: 3, height: 9), cornerRadius: 1), with: .color(color))
                    }
                }

                // Draw vertical lines for each hour
                for hour in 1...6 {
                    let xPosition = (size.width / 6) * CGFloat(hour)
                    context.stroke(Path { path in
                        path.move(to: CGPoint(x: xPosition - 1, y: 0))
                        path.addLine(to: CGPoint(x: xPosition - 1, y: size.height))
                    }, with: .color(.gray.opacity(0.3)), style: .init(lineWidth: 1, lineCap: .round))
                }
            }
            .padding(.horizontal, 4)
        }
        .frame(height: 30)
        .padding(.vertical, 8)
    }

    private func eventColor(for eventType: EventType) -> Color {
        switch eventType {
            case .bleRead: return .blue
            case .serverFetch: return .orange
            case .cachedServerFetch: return .yellow
            case .appBackground: return .gray
            case .appActive: return .green
            case .info: return .white
            case .error: return .red
        }
    }

    private func eventYPosition(for eventType: EventType) -> CGFloat {
        switch eventType {
            case .bleRead: return 0
            case .serverFetch, .cachedServerFetch: return 10
            case .appBackground, .appActive: return 20
            case .info, .error: return 30
        }
    }
}

struct LogView: View {
    var logs: [LogEntry]

    var body: some View {
        Section(header: Text("Logs")) {
            TimelineView(logs: logs)
            ForEach(logs) { entry in
                VStack(alignment: .leading) {
                    Text(formatDate(entry.date) + " " + formatTimeSinceLastLog(entry.msSinceLastLog))
                        .font(.caption)
                        .foregroundColor(.gray)
                    Text(entry.message)
                    if let data = entry.data { // Only display data if it's not nil
                        Text(data)
                            .font(.system(size: 11, design: .monospaced))
                            .lineLimit(1) // Ensure text is limited to a single line
                            .truncationMode(.tail) // Truncate the text at the end
                            .fixedSize(horizontal: false, vertical: true) // Add fixedSize to ensure it occupies the full width available
                            .padding(8)
                            .overlay(
                                RoundedRectangle(cornerRadius: 5)
                                    .stroke(Color.gray.opacity(0.2), lineWidth: 1)
                            )
                    }
                }
                .padding(.vertical, 4)
            }
        }
    }
}
