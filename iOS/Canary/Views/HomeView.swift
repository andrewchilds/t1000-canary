import SwiftUI
import CoreBluetooth

// From https://github.com/gagebenne/pydexcom/blob/9771363adccbb1f774bdb7f7e109f90d5f9eaf91/pydexcom/const.py#L29
// DEXCOM_TREND_DIRECTIONS: Dict[str, int] = {
//     "None": 0,  # unconfirmed
//     "DoubleUp": 1,
//     "SingleUp": 2,
//     "FortyFiveUp": 3,
//     "Flat": 4,
//     "FortyFiveDown": 5,
//     "SingleDown": 6,
//     "DoubleDown": 7,
//     "NotComputable": 8,  # unconfirmed
//     "RateOutOfRange": 9,  # unconfirmed
// }

// example data string:
// 1712681332064|1712680422000|1|188,179,170,157,150,143,136,129,121,115,111,104,95,97,100,106,116,121

func parseCGMData(_ dataString: String) -> [Int] {
    let values = dataString.split(separator: "|")[3]
    return values.split(separator: ",").compactMap { Int($0) }
}

func parseLastReadingDate(_ dataString: String) -> Date {
    let dateString = dataString.split(separator: "|")[1]
    guard let timestamp = Double(dateString) else { return Date() }
    return Date(timeIntervalSince1970: timestamp / 1000)
}

func parseLastReadingAsString(_ date: Date) -> String {
    let now = Date()

    let diffInSeconds = now.timeIntervalSince(date)
    let diffInMinutes = diffInSeconds / 60

    if diffInMinutes < 1 {
        return "Now"
    } else if diffInMinutes < 2 {
        return "1 min ago"
    } else if diffInMinutes < 30 {
        // For use within a 30-minute window
        return "\(Int(diffInMinutes)) mins ago"
    } else {
        // For dates more than 30 minutes old, display "no data"
        return "no data"
    }
}

func parseTrendNumber(_ dataString: String) -> Int {
    let trendNumber = dataString.split(separator: "|")[2].trimmingCharacters(in: .whitespaces)

    return Int(trendNumber) ?? 0;
}

class BLEManager: NSObject, ObservableObject, CBPeripheralManagerDelegate {
    @Published var isBLEEnabled = false
    private var peripheralManager: CBPeripheralManager?

    override init() {
        super.init()
        let backgroundQueue = DispatchQueue(label: "bleManager.background", attributes: .concurrent)
        peripheralManager = CBPeripheralManager(delegate: self, queue: backgroundQueue)
    }

    func peripheralManagerDidUpdateState(_ peripheral: CBPeripheralManager) {
        switch peripheral.state {
        case .poweredOn:
            isBLEEnabled = true
        default:
            isBLEEnabled = false
        }
    }
}

func calculateBgProjection(cgmValues: [Int], length: Int = 4) -> [Int] {
    guard cgmValues.count >= length else { return [] }

    let velocities: [Int] = (1..<cgmValues.count).map { index in
        cgmValues[index] - cgmValues[index - 1]
    }.suffix(length)

    let velocityDeltas: [Int] = (2..<velocities.count).map { index in
        velocities[index] - velocities[index - 1]
    }.suffix(length)

    // print(velocities)
    // print(velocityDeltas)

    // Calculate avgVelocity using a simple average of the velocities
    let avgVelocity = Double(velocities.reduce(0, +)) / Double(velocities.count)

    // Calculate avgDelta using a simple average of the velocityDeltas
    let avgDelta = Double(velocityDeltas.reduce(0, +)) / Double(velocityDeltas.count)

    // print(avgVelocity)
    // print(avgDelta)

    // Project future BG values
    var projection = [Int]()
    var currentProjection = Double(cgmValues.last!)
    var currentAvgVelocity = avgVelocity
    for _ in 0..<length {
        currentProjection += currentAvgVelocity
        currentAvgVelocity += (avgDelta / 2) // dampening the avgDelta to be more conservative with the projection
        projection.append(Int(round(currentProjection)))
    }

    // print(projection)
    return projection
}

//func calculateBgProjectionNew(cgmValues: [Int], length: Int = 4) -> [Int] {
//    // looking at the last [length] values, calculate the velocity
//    // e.g. [(0 - 1)], [(0 - 2) / 2], [(0 - 3) / 3], [(0 - 4) / 4]
//    // disregard any that are +/- 40 from adjacent values as sensor errors
//    // calculate the average velocity from the four velocities
//    // return the projected values using [length]
//
//    guard cgmValues.count >= length else { return [] }
//
//    var velocities: [Int] = []
//
//}

struct CGMGraphView: View {
    let cgmValues: [Int]
    let trendNumber: Int
    let lastReading: Date
    let lastReadingString: String
    let minYValue: CGFloat = 40
    var projectionData: [Int] = []

    @AppStorage("isMmol") var isMmol: Bool = false

    @AppStorage("chartHeight") var chartHeight: Int = 300
    @AppStorage("chartLowLine") var chartLowLine: Int = 70
    @AppStorage("chartHighLine") var chartHighLine: Int = 250

    // Initializer to calculate projection on instantiation
    init(cgmValues: [Int], projectionData: [Int] = [], trendNumber: Int, lastReading: Date) {
        self.cgmValues = cgmValues
        self.projectionData = projectionData
        self.trendNumber = trendNumber
        self.lastReading = lastReading
        self.lastReadingString = parseLastReadingAsString(lastReading)
    }

    var body: some View {
        // Display the current BG value, and the projected 20 minute value, as numbers above the graph:
        VStack {
            Text(lastReadingString)
                .foregroundColor(.gray)

            HStack(alignment: .firstTextBaseline, spacing: 6) {
                if let lastValue = cgmValues.last {
                    Text(formatBGValue(Double(lastValue), isMmol: isMmol))
                        .font(.title)
                        .fontWeight(.semibold)

                    // Render arrows based on the trend name
                    switch trendNumber {
                        case 1:
                            Image(systemName: "arrow.up")
                            Image(systemName: "arrow.up")
                        case 2: Image(systemName: "arrow.up")
                        case 3: Image(systemName: "arrow.up.right")
                        case 4: Image(systemName: "arrow.right")
                        case 5: Image(systemName: "arrow.down.right")
                        case 6: Image(systemName: "arrow.down")
                        case 7:
                            Image(systemName: "arrow.down")
                            Image(systemName: "arrow.down")
                        default: Image(systemName: "questionmark")
                    }

                    // Calculate the delta between the last two CGM values
                    if cgmValues.count >= 2 && lastValue != cgmValues[cgmValues.count - 2] {
                        let delta = lastValue - cgmValues[cgmValues.count - 2]
                        Text("(\(delta >= 0 ? "+" : "")\(formatBGValue(Double(delta), isMmol: isMmol)))")
                            .foregroundColor(.gray)
                            .fontWeight(.regular)
                    }
                }
            }
            .padding(EdgeInsets(top: 6, leading: 0, bottom: 2, trailing: 0))

            GeometryReader { geometry in
                let totalDataPoints = cgmValues.count + projectionData.count // Include space for projections
                ForEach(Array(cgmValues.enumerated()), id: \.offset) { index, value in
                    Circle()
                        .fill(Color.blue)
                        .frame(width: 5, height: 5)
                        .position(x: xPosition(for: index, in: geometry.size.width, totalDataPoints: totalDataPoints),
                                y: yPosition(for: value, in: geometry.size))
                }

                ForEach(Array(projectionData.enumerated()), id: \.offset) { index, value in
                    let totalItems = projectionData.count
                    // Calculate the linear scaling factor
                    let opacityDecreasePerItem = (1.0 - 0.4) / Double(totalItems - 1)
                    // Calculate the opacity for the current item
                    let opacity = 1.0 - (opacityDecreasePerItem * Double(index))

                    Circle()
                        .fill(Color.purple.opacity(opacity))
                        .frame(width: 5, height: 5)
                        .position(x: xPosition(for: cgmValues.count + index, in: geometry.size.width, totalDataPoints: totalDataPoints),
                                y: yPosition(for: value, in: geometry.size))
                }

                // Draw uncertainty cone
                Path { path in
                    if let firstProjectedPoint = cgmValues.last {
                        let startIndex = cgmValues.count - 1
                        let firstX = xPosition(for: startIndex, in: geometry.size.width, totalDataPoints: totalDataPoints)
                        let firstY = yPosition(for: firstProjectedPoint, in: geometry.size)

                        path.move(to: CGPoint(x: firstX, y: firstY))

                        // Upper edge of the cone
                        for (index, value) in projectionData.enumerated() {
                            let x = xPosition(for: startIndex + index + 1, in: geometry.size.width, totalDataPoints: totalDataPoints)
                            let y = yPosition(for: value - ((index + 1) * (index + 1) * 2), in: geometry.size)
                            path.addLine(to: CGPoint(x: x, y: y))
                        }

                        // Lower edge of the cone, in reverse
                        for (index, value) in projectionData.enumerated().reversed() {
                            let x = xPosition(for: startIndex + index + 1, in: geometry.size.width, totalDataPoints: totalDataPoints)
                            let y = yPosition(for: value + ((index + 1) * (index + 1) * 2), in: geometry.size)
                            path.addLine(to: CGPoint(x: x, y: y))
                        }

                        path.closeSubpath()
                    }
                }
                .fill(LinearGradient(gradient: Gradient(colors: [Color.purple.opacity(0.8), Color.purple.opacity(0.15)]), startPoint: .leading, endPoint: .trailing))

                // Draw a red line at chartLowLine
                Path { path in
                    let y = yPosition(for: chartLowLine, in: geometry.size)
                    path.move(to: CGPoint(x: 0, y: y))
                    path.addLine(to: CGPoint(x: geometry.size.width, y: y))
                }
                .stroke(Color.red.opacity(0.6), lineWidth: 1)

                if chartHighLine <= chartHeight {
                    // Draw a yellow line at chartHighLine
                    Path { path in
                        let y = yPosition(for: chartHighLine, in: geometry.size)
                        path.move(to: CGPoint(x: 0, y: y))
                        path.addLine(to: CGPoint(x: geometry.size.width, y: y))
                    }
                    .stroke(Color.yellow.opacity(0.6), lineWidth: 1)
                }

                // Draw a vertical line at the current time:
                Path { path in
                    let x = xPosition(for: cgmValues.count - 1, in: geometry.size.width, totalDataPoints: totalDataPoints, useOffset: false)
                    path.move(to: CGPoint(x: x, y: 0))
                    path.addLine(to: CGPoint(x: x, y: geometry.size.height))
                }
                .stroke(Color.gray, lineWidth: 1)
                .opacity(0.4)

                Text("Now")
                    .position(x: xPosition(for: cgmValues.count - 1, in: geometry.size.width, totalDataPoints: totalDataPoints, useOffset: false), y: geometry.size.height + 10)
                    .font(.caption)
                    .foregroundColor(.gray)

                Text(formatBGValue(40, isMmol: isMmol))
                    .position(x: geometry.size.width + 14, y: yPosition(for: 40, in: geometry.size))
                    .font(.caption)
                    .foregroundColor(.gray)
                    .opacity(0.8)

                Text(formatBGValue(100, isMmol: isMmol))
                    .position(x: geometry.size.width + 14, y: yPosition(for: 100, in: geometry.size))
                    .font(.caption)
                    .foregroundColor(.gray)
                    .opacity(0.8)

                Text(formatBGValue(200, isMmol: isMmol))
                    .position(x: geometry.size.width + 14, y: yPosition(for: 200, in: geometry.size))
                    .font(.caption)
                    .foregroundColor(.gray)
                    .opacity(0.8)

                Text(formatBGValue(300, isMmol: isMmol))
                    .position(x: geometry.size.width + 14, y: yPosition(for: 300, in: geometry.size))
                    .font(.caption)
                    .foregroundColor(.gray)
                    .opacity(0.8)

                if chartHeight > 300 {
                    Text(formatBGValue(400, isMmol: isMmol))
                        .position(x: geometry.size.width + 14, y: yPosition(for: 400, in: geometry.size))
                        .font(.caption)
                        .foregroundColor(.gray)
                        .opacity(0.8)
                }

                Text(formatBGValue(Double(chartLowLine), isMmol: isMmol))
                    .position(x: geometry.size.width + 14, y: yPosition(for: chartLowLine, in: geometry.size))
                    .font(.caption)
                    .foregroundColor(.red)
                    .opacity(0.8)

                if chartHighLine <= chartHeight {
                    Text(formatBGValue(Double(chartHighLine), isMmol: isMmol))
                        .position(x: geometry.size.width + 14, y: yPosition(for: chartHighLine, in: geometry.size))
                        .font(.caption)
                        .foregroundColor(.yellow)
                        .opacity(0.8)
                }
            }
            .frame(height: 180)
        }
    }

    private func xPosition(for index: Int, in totalWidth: CGFloat, totalDataPoints: Int, useOffset: Bool = true) -> CGFloat {
        // subtract self.lastReading from the current time, and use that as a negative offset:
        let currentTime = Date()
        let timeSinceLastReading = currentTime.timeIntervalSince(lastReading)

        let widthPerInterval = totalWidth / CGFloat(totalDataPoints - 1)

        // print("Time since last reading: \(timeSinceLastReading)")
        // print("Width per interval: \(widthPerInterval) for \(totalDataPoints) data points")

        // Time since last reading: 252.63060700893402 / 60 = 4.21 minutes
        // Width per interval: 14.476190476190476 for 22 data points
        let offset = CGFloat(timeSinceLastReading / 60) * (widthPerInterval / 5)
        // Offset: 4.21 * 14.476190476190476 / 5 = 12.0
        // print("Offset: \(offset)")

        if !useOffset {
            return widthPerInterval * CGFloat(index)
        }

        return (widthPerInterval * CGFloat(index)) - offset
    }

    private func yPosition(for value: Int, in size: CGSize) -> CGFloat {
        let valueRange = CGFloat(chartHeight) - minYValue
        let valuePosition = (CGFloat(value) - minYValue) / valueRange
        return size.height - (valuePosition * size.height) // Invert y-axis to match traditional graph orientation
    }
}

struct HomeView: View {
    @EnvironmentObject var bluetoothManager: BluetoothManager
    @StateObject private var bleManager = BLEManager()
    @ObservedObject var logManager = LogManager.shared
    @ObservedObject private var dataManager = DataManager.shared

    let keychain = KeychainSwift()

    // Use @State for dynamic properties that will be set after view initialization
    @State private var cgmValues: [Int] = []
    @State private var projectionData: [Int] = []
    @State private var trendNumber: Int = 4
    @State private var lastReading: Date = Date()

    @State private var credentialsStored = false

    @AppStorage("isDeveloperMode") var isDeveloperMode: Bool = false

    init() {
        LogManager.shared.addLog("HomeView initialized", type: .info)
        NotificationCenter.default.addObserver(forName: UIApplication.willEnterForegroundNotification, object: nil, queue: .main) { [self] _ in
            // Call a method to update your view or fetch fresh data
            refreshData()
        }

        checkForCredentials()
    }

    var body: some View {
        NavigationView {
            List {
                if !credentialsStored {
                    Section(header: Text("Dexcom Status")) {
                        HStack {
                            Image(systemName: "exclamationmark.triangle")
                                .foregroundColor(.orange)
                            Text("Add your Dexcom credentials on the Settings page.")
                                .fontWeight(.semibold)
                                .foregroundColor(.orange)
                        }
                    }
                }

                Section(header: Text("Bluetooth Status")) {
                    HStack {
                        if !bleManager.isBLEEnabled {
                            Image(systemName: "antenna.radiowaves.left.and.right")
                                .foregroundColor(.red)
                            Text("Please enable Bluetooth.")
                                .fontWeight(.semibold)
                                .foregroundColor(.red)
                        } else {
                            Image(systemName: "antenna.radiowaves.left.and.right")
                                .foregroundColor(.green)
                            Text("Bluetooth is enabled.")
                                .fontWeight(.semibold)
                                .foregroundColor(.green)
                        }
                    }
                }

                Section(header: Text("CGM Graph")) {
                    CGMGraphView(
                        cgmValues: self.cgmValues,
                        projectionData: self.projectionData,
                        trendNumber: self.trendNumber,
                        lastReading: self.lastReading)
                        .padding(EdgeInsets(top: 8, leading: 4, bottom: 12, trailing: 18))
                }

                if (isDeveloperMode) {
                    LogView(logs: logManager.logs)
                }
            }.onReceive(dataManager.$cgmDataString) { dataString in
                if dataString.isEmpty {
                    return
                }

                checkForCredentials()
                self.cgmValues = parseCGMData(dataString)
                self.projectionData = calculateBgProjection(cgmValues: self.cgmValues)
                self.trendNumber = parseTrendNumber(dataString)
                self.lastReading = parseLastReadingDate(dataString)
            }.refreshable {
                refreshData()
            }
        }
        .navigationTitle("Settings")
    }

    func checkForCredentials() {
        let savedUsername = keychain.get("dexcomUsername") ?? ""
        let savedPassword = keychain.get("dexcomPassword") ?? ""

        if !savedUsername.isEmpty, !savedPassword.isEmpty {
            credentialsStored = true
        } else {
            credentialsStored = false
        }
    }

    func refreshData() {
        checkForCredentials()
        dataManager.fetchData { _, _ in }
    }
}

struct HomeView_Previews: PreviewProvider {
    static var previews: some View {
        HomeView()
    }
}
