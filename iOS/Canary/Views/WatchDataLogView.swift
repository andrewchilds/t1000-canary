import SwiftUI

struct WatchDataLogView: View {
    @Environment(\.managedObjectContext) private var context

    @State private var totalSteps: Int = 0
    @State private var stepData: [WatchData] = []
    @State private var watchData: [WatchData] = []

    @State private var isDeveloperMode: Bool = false

    let chartHeight: CGFloat = 90

    let dotSize: CGFloat = 3
    let oneDayInSeconds: TimeInterval = 1 * 24 * 60 * 60

    var body: some View {
        let calendar = Calendar.current
        let referenceMidnight = calendar.startOfDay(for: Date())
        let now = Date()
        let timeSpan = now.timeIntervalSince(referenceMidnight)  // timeSpan now represents the duration from midnight to now.

        NavigationView {
            List {
                if watchData.isEmpty {
                    Text("Loading...")
                        .onAppear {
                            fetchData()
                        }
                } else {
                    Section(header: Text("Today's Total Step Counts")) {
                        Text("\(totalSteps)")
                            .font(.largeTitle)
                            .fontWeight(.bold)
                            .padding()
                    }

                    Section(header: Text("Step Counts, Today")) {
                        // Determine the sum of the steps for the day, round it up to the nearest thousand, and use that as the maxY for the chart:
                        let maxY = Double((totalSteps + 999) / 1000) * 1000
                        GeometryReader { geometry in
                            VStack {
                                Canvas { context, size in
                                    let now = Date()
                                    let timeSpan: TimeInterval = oneDayInSeconds
                                    var stepTally: Int16 = 0

                                    // Draw grid lines and labels:
                                    let yPositions: [CGFloat] = [
                                        0,
                                        size.height * 0.5,
                                        size.height
                                    ]

                                    for y in yPositions {
                                        context.stroke(Path { path in
                                            path.move(to: CGPoint(x: 0, y: y))
                                            path.addLine(to: CGPoint(x: size.width, y: y))
                                        }, with: .color(.gray.opacity(0.5)), lineWidth: 0.5)
                                    }

                                    // X-axis labels
                                    let xPositions: [CGFloat] = [
                                        0,
                                        size.width * 0.25,
                                        size.width * 0.5,
                                        size.width * 0.75,
                                        size.width
                                    ]

                                    for x in xPositions {
                                        context.stroke(Path { path in
                                            path.move(to: CGPoint(x: x, y: 0))
                                            path.addLine(to: CGPoint(x: x, y: size.height))
                                        }, with: .color(.gray.opacity(0.5)), lineWidth: 0.5)
                                    }

                                    for (index, data) in stepData.enumerated() {
                                        stepTally += data.stepCount
                                        let timeIntervalSinceMidnight = data.timestamp?.timeIntervalSince(referenceMidnight) ?? 0
                                        let xPosition = size.width * CGFloat(timeIntervalSinceMidnight / timeSpan)
                                        let yPosition = min(size.height, size.height * (1 - CGFloat(Double(stepTally) / maxY)))

                                        context.fill(
                                            Path(ellipseIn: CGRect(x: xPosition - (dotSize / 2), y: yPosition - (dotSize / 2), width: dotSize, height: dotSize)),
                                            with: .color(.blue)
                                        )
                                    }
                                }
                                .frame(height: chartHeight)
                                .padding(EdgeInsets(top: 0, leading: 40, bottom: 0, trailing: 0))
                                .overlay(
                                    VStack {
                                        Text("\(Int(maxY))")
                                            .font(.caption)
                                        Spacer()
                                        Text("\(Int(maxY / 2))")
                                            .font(.caption)
                                        Spacer()
                                        Text("0")
                                            .font(.caption)
                                    }
                                    .frame(height: chartHeight)
                                    .frame(alignment: .leading)
                                    .padding(.leading, 0), alignment: .leading
                                )
                                .overlay(
                                    HStack {
                                        Text("12am")
                                            .font(.caption)
                                        Spacer()
                                        Text("6am")
                                            .font(.caption)
                                        Spacer()
                                        Text("Noon")
                                            .font(.caption)
                                        Spacer()
                                        Text("6pm")
                                            .font(.caption)
                                        Spacer()
                                        Text("12pm")
                                            .font(.caption)
                                    }
                                    .padding(EdgeInsets(top: 0, leading: 40, bottom: -30, trailing: 0)), alignment: .bottom
                                )
                            }
                        }
                        .frame(height: chartHeight)
                        .padding()
                    }

                    if (isDeveloperMode) {
                        Section(header: Text("Battery")) {
                            GeometryReader { geometry in
                                VStack {
                                    Canvas { context, size in
                                        let maxY = 1540.0
                                        let minY = 1200.0
                                        let now = Date()
                                        let timeSpan: TimeInterval = oneDayInSeconds * 7

                                        // Draw grid lines and labels:
                                        let yPositions: [CGFloat] = [
                                            0,
                                            size.height * 0.25,
                                            size.height * 0.5,
                                            size.height * 0.75,
                                            size.height
                                        ]

                                        for (y) in yPositions {
                                            context.stroke(Path { path in
                                                path.move(to: CGPoint(x: 0, y: y))
                                                path.addLine(to: CGPoint(x: size.width, y: y))
                                            }, with: .color(.gray.opacity(0.5)), lineWidth: 0.5)
                                        }

                                        // X-axis labels
                                        let xPositions: [CGFloat] = [
                                            0,
                                            size.width * (1 / 7),
                                            size.width * (2 / 7),
                                            size.width * (3 / 7),
                                            size.width * (4 / 7),
                                            size.width * (5 / 7),
                                            size.width * (6 / 7),
                                            size.width
                                        ]

                                        for x in xPositions {
                                            context.stroke(Path { path in
                                                path.move(to: CGPoint(x: x, y: 0))
                                                path.addLine(to: CGPoint(x: x, y: size.height))
                                            }, with: .color(.gray.opacity(0.5)), lineWidth: 0.5)
                                        }

                                        for (index, data) in watchData.enumerated() {
                                            if (data.batteryVoltage > 0) {
                                                let timeIntervalSinceStart = data.timestamp?.timeIntervalSince(now.addingTimeInterval(timeSpan * -1)) ?? 0
                                                let xPosition = size.width * CGFloat(timeIntervalSinceStart / timeSpan)
                                                let yPosition = max(min(size.height, size.height * (1 - CGFloat((Double(data.batteryVoltage) - minY) / (maxY - minY)))), 0)

                                                context.fill(
                                                    Path(ellipseIn: CGRect(x: xPosition - (dotSize / 2), y: yPosition - (dotSize / 2), width: dotSize, height: dotSize)),
                                                    with: .color(.red)
                                                )
                                            }
                                        }
                                    }
                                    .frame(height: chartHeight)
                                    .padding(EdgeInsets(top: 0, leading: 40, bottom: 0, trailing: 0))
                                    .overlay(
                                        VStack {
                                            Text("100%")
                                                .font(.caption)
                                            Spacer()
                                            Text("50%")
                                                .font(.caption)
                                            Spacer()
                                            Text("0%")
                                                .font(.caption)
                                        }
                                        .frame(height: chartHeight)
                                        .frame(alignment: .leading)
                                        .padding(.leading, 0), alignment: .leading
                                    )
                                    .overlay(
                                        HStack {
                                            Text("-7d")
                                                .font(.caption)
                                            Spacer()
                                            Text("-6d")
                                                .font(.caption)
                                            Spacer()
                                            Text("-5d")
                                                .font(.caption)
                                            Spacer()
                                            Text("-4d")
                                                .font(.caption)
                                            Spacer()
                                            Text("-3d")
                                                .font(.caption)
                                            Spacer()
                                            Text("-2d")
                                                .font(.caption)
                                            Spacer()
                                            Text("-1d")
                                                .font(.caption)
                                            Spacer()
                                            Text("Now")
                                                .font(.caption)
                                        }
                                        .padding(EdgeInsets(top: 0, leading: 40, bottom: -30, trailing: 0)), alignment: .bottom
                                    )
                                }
                            }
                            .frame(height: chartHeight)
                            .padding()
                        }

                        Section(header: Text("CPU Temp")) {
                            GeometryReader { geometry in
                                VStack {
                                    Canvas { context, size in
                                        let maxY = 140.0
                                        let minY = 80.0
                                        let now = Date()
                                        let timeSpan: TimeInterval = oneDayInSeconds

                                        // Draw grid lines and labels:
                                        let yPositions: [CGFloat] = [
                                            0,
                                            size.height * 0.5,
                                            size.height
                                        ]

                                        for (y) in yPositions {
                                            context.stroke(Path { path in
                                                path.move(to: CGPoint(x: 0, y: y))
                                                path.addLine(to: CGPoint(x: size.width, y: y))
                                            }, with: .color(.gray.opacity(0.5)), lineWidth: 0.5)
                                        }

                                        // X-axis labels
                                        let xPositions: [CGFloat] = [
                                            0,
                                            size.width * 0.25,
                                            size.width * 0.5,
                                            size.width * 0.75,
                                            size.width
                                        ]

                                        for x in xPositions {
                                            context.stroke(Path { path in
                                                path.move(to: CGPoint(x: x, y: 0))
                                                path.addLine(to: CGPoint(x: x, y: size.height))
                                            }, with: .color(.gray.opacity(0.5)), lineWidth: 0.5)
                                        }

                                        for (index, data) in watchData.enumerated() {
                                            if (data.cpuTemp > 0) {
                                                let timeIntervalSinceStart = data.timestamp?.timeIntervalSince(now.addingTimeInterval(timeSpan * -1)) ?? 0
                                                let xPosition = size.width * CGFloat(timeIntervalSinceStart / timeSpan)
                                                let yPosition = max(min(size.height, size.height * (1 - CGFloat((Double(data.cpuTemp) - minY) / (maxY - minY)))), 0)

                                                context.fill(
                                                    Path(ellipseIn: CGRect(x: xPosition - (dotSize / 2), y: yPosition - (dotSize / 2), width: dotSize, height: dotSize)),
                                                    with: .color(.orange)
                                                )
                                            }
                                        }
                                    }
                                    .frame(height: chartHeight)
                                    .padding(EdgeInsets(top: 0, leading: 40, bottom: 0, trailing: 0))
                                    .overlay(
                                        VStack {
                                            Text("140 F")
                                                .font(.caption)
                                            Spacer()
                                            Text("110 F")
                                                .font(.caption)
                                            Spacer()
                                            Text("80 F")
                                                .font(.caption)
                                        }
                                        .frame(height: chartHeight)
                                        .frame(alignment: .leading)
                                        .padding(.leading, 0), alignment: .leading
                                    )
                                    .overlay(
                                        HStack {
                                            Text("-24hr")
                                                .font(.caption)
                                            Spacer()
                                            Text("-12hr")
                                                .font(.caption)
                                            Spacer()
                                            Text("Now")
                                                .font(.caption)
                                        }
                                        .padding(EdgeInsets(top: 0, leading: 40, bottom: -30, trailing: 0)), alignment: .bottom
                                    )
                                }
                            }
                            .frame(height: chartHeight)
                            .padding()
                        }

                        Section(header: Text("Acceleration")) {
                            GeometryReader { geometry in
                                VStack {
                                    Canvas { context, size in
                                        let maxY = 500.0
                                        let minY = 0.0
                                        let now = Date()
                                        let timeSpan: TimeInterval = oneDayInSeconds

                                        // Draw grid lines and labels:
                                        let yPositions: [CGFloat] = [
                                            0,
                                            size.height * 0.5,
                                            size.height
                                        ]

                                        for (y) in yPositions {
                                            context.stroke(Path { path in
                                                path.move(to: CGPoint(x: 0, y: y))
                                                path.addLine(to: CGPoint(x: size.width, y: y))
                                            }, with: .color(.gray.opacity(0.5)), lineWidth: 0.5)
                                        }

                                        // X-axis labels
                                        let xPositions: [CGFloat] = [
                                            0,
                                            size.width * 0.25,
                                            size.width * 0.5,
                                            size.width * 0.75,
                                            size.width
                                        ]

                                        for x in xPositions {
                                            context.stroke(Path { path in
                                                path.move(to: CGPoint(x: x, y: 0))
                                                path.addLine(to: CGPoint(x: x, y: size.height))
                                            }, with: .color(.gray.opacity(0.5)), lineWidth: 0.5)
                                        }

                                        for (index, data) in watchData.enumerated() {
                                            if (data.acceleration > 0) {
                                                let timeIntervalSinceStart = data.timestamp?.timeIntervalSince(now.addingTimeInterval(timeSpan * -1)) ?? 0
                                                let xPosition = size.width * CGFloat(timeIntervalSinceStart / timeSpan)
                                                let yPosition = max(min(size.height, size.height * (1 - CGFloat((Double(data.acceleration) - minY) / (maxY - minY)))), 0)

                                                context.fill(
                                                    Path(ellipseIn: CGRect(x: xPosition - (dotSize / 2), y: yPosition - (dotSize / 2), width: dotSize, height: dotSize)),
                                                    with: .color(.purple)
                                                )
                                            }
                                        }
                                    }
                                    .frame(height: chartHeight)
                                    .padding(EdgeInsets(top: 0, leading: 40, bottom: 0, trailing: 0))
                                    .overlay(
                                        VStack {
                                            Text("500")
                                                .font(.caption)
                                            Spacer()
                                            Text("250")
                                                .font(.caption)
                                            Spacer()
                                            Text("0")
                                                .font(.caption)
                                        }
                                        .frame(height: chartHeight)
                                        .frame(alignment: .leading)
                                        .padding(.leading, 0), alignment: .leading
                                    )
                                    .overlay(
                                        HStack {
                                            Text("-24hr")
                                                .font(.caption)
                                            Spacer()
                                            Text("-12hr")
                                                .font(.caption)
                                            Spacer()
                                            Text("Now")
                                                .font(.caption)
                                        }
                                        .padding(EdgeInsets(top: 0, leading: 40, bottom: -30, trailing: 0)), alignment: .bottom
                                    )
                                }
                            }
                            .frame(height: chartHeight)
                            .padding()
                        }

                        Section(header: Text("Time awake")) {
                            GeometryReader { geometry in
                                VStack {
                                    Canvas { context, size in
                                        let maxY = 30000.0
                                        let minY = 0.0
                                        let now = Date()
                                        let timeSpan: TimeInterval = oneDayInSeconds

                                        // Draw grid lines and labels:
                                        let yPositions: [CGFloat] = [
                                            0,
                                            size.height * 0.5,
                                            size.height
                                        ]

                                        for (y) in yPositions {
                                            context.stroke(Path { path in
                                                path.move(to: CGPoint(x: 0, y: y))
                                                path.addLine(to: CGPoint(x: size.width, y: y))
                                            }, with: .color(.gray.opacity(0.5)), lineWidth: 0.5)
                                        }

                                        // X-axis labels
                                        let xPositions: [CGFloat] = [
                                            0,
                                            size.width * 0.25,
                                            size.width * 0.5,
                                            size.width * 0.75,
                                            size.width
                                        ]

                                        for x in xPositions {
                                            context.stroke(Path { path in
                                                path.move(to: CGPoint(x: x, y: 0))
                                                path.addLine(to: CGPoint(x: x, y: size.height))
                                            }, with: .color(.gray.opacity(0.5)), lineWidth: 0.5)
                                        }

                                        for (index, data) in watchData.enumerated() {
                                            if (data.millis > 0) {
                                                let timeIntervalSinceStart = data.timestamp?.timeIntervalSince(now.addingTimeInterval(timeSpan * -1)) ?? 0
                                                let xPosition = size.width * CGFloat(timeIntervalSinceStart / timeSpan)
                                                let yPosition = max(min(size.height, size.height * (1 - CGFloat((Double(data.millis) - minY) / (maxY - minY)))), 0)

                                                context.fill(
                                                    Path(ellipseIn: CGRect(x: xPosition - (dotSize / 2), y: yPosition - (dotSize / 2), width: dotSize, height: dotSize)),
                                                    with: .color(.purple)
                                                )
                                            }
                                        }
                                    }
                                    .frame(height: chartHeight)
                                    .padding(EdgeInsets(top: 0, leading: 40, bottom: 0, trailing: 0))
                                    .overlay(
                                        VStack {
                                            Text("30s")
                                                .font(.caption)
                                            Spacer()
                                            Text("15s")
                                                .font(.caption)
                                            Spacer()
                                            Text("0")
                                                .font(.caption)
                                        }
                                        .frame(height: chartHeight)
                                        .frame(alignment: .leading)
                                        .padding(.leading, 0), alignment: .leading
                                    )
                                    .overlay(
                                        HStack {
                                            Text("-24hr")
                                                .font(.caption)
                                            Spacer()
                                            Text("-12hr")
                                                .font(.caption)
                                            Spacer()
                                            Text("Now")
                                                .font(.caption)
                                        }
                                        .padding(EdgeInsets(top: 0, leading: 40, bottom: -30, trailing: 0)), alignment: .bottom
                                    )
                                }
                            }
                            .frame(height: chartHeight)
                            .padding()
                        }

                    }
                }
            }
            .onAppear {
                fetchData()
            }
        }
    }

    private func fetchData() {
        isDeveloperMode = UserDefaults.standard.bool(forKey: "isDeveloperMode")

        totalSteps = fetchTodayStepCounts(context: context)
        stepData = fetchStepCountDataForToday(context: context)
        watchData = fetchBatteryDataSinceTime(context: context, time: Date().addingTimeInterval(-7 * 24 * 60 * 60))
    }
}
