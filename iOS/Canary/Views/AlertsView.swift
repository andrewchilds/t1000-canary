import SwiftUI

struct AlertsView: View {
    @State private var isMmol: Bool = false

    @State private var urgentLowIsActive: Bool = true
    @State private var urgentLowThreshold: Int = 55
    @State private var urgentLowRepeat: Int = 30
    @State private var urgentLowEffect: Int = 15

    @State private var urgentLowSoonIsActive: Bool = true
    @State private var urgentLowSoonThreshold: Int = 70
    @State private var urgentLowSoonRepeat: Int = 30
    @State private var urgentLowSoonEffect: Int = 70

    @State private var highBgIsActive: Bool = true
    @State private var highBgThreshold: Int = 250
    @State private var highBgDuration: Int = 12
    @State private var highBgRepeat: Int = 60
    @State private var highBgEffect: Int = 82

    @State private var sensorOutOfRangeIsActive: Bool = true
    @State private var sensorOutOfRangeDuration: Int = 18
    @State private var sensorOutOfRangeRepeat: Int = 60
    @State private var sensorOutOfRangeEffect: Int = 1

    @State private var urgentLowAlertXPosition: CGFloat = 0;
    @State private var urgentLowAlertYPosition: CGFloat = 0;
    @State private var lowSoonAlertXPosition: CGFloat = 0;
    @State private var lowSoonAlertYPosition: CGFloat = 0;
    @State private var highAlertXPosition: CGFloat = 0;
    @State private var highAlertYPosition: CGFloat = 0;
    @State private var noDataAlertXPosition: CGFloat = 0;
    @State private var noDataAlertYPosition: CGFloat = 0;

    var dotSize: CGFloat = 5;

    var body: some View {
        NavigationView {
            List {
                Section {
                    Toggle(isOn: $urgentLowSoonIsActive) {
                        Text("Low Soon").font(.headline)
                    }
                    .onChange(of: urgentLowSoonIsActive) { newValue in
                        UserDefaults.standard.set(newValue, forKey: "urgentLowSoonIsActive")
                    }

                    ZStack {
                        Text("Now")
                            .font(.caption)
                            .opacity(0.7)
                            .position(x: lowSoonAlertXPosition, y: 80)

                        Image(systemName: "exclamationmark.triangle.fill")
                            .resizable()
                            .scaledToFit()
                            .frame(width: 24, height: 24)
                            .foregroundColor(.orange)
                            .position(x: lowSoonAlertXPosition, y: lowSoonAlertYPosition)

                        Canvas { context, size in
                            let padding: CGFloat = 10
                            let maxY: CGFloat = 250.0
                            let minY: CGFloat = 0.0

                            let dummyCGMData = [
                                196,
                                207,
                                218,
                                223,
                                223,
                                219,
                                210,
                                196,
                                175,
                                155,
                                135,
                                115,
                                95,
                                75,
                                55,
                                0,
                                0,
                                0,
                                0,
                                0,
                                0,
                                0,
                            ]
                            let totalDots = Double(dummyCGMData.count - 1)

                            // draw low bg threshold line:
                            let yPosition = min(size.height, size.height * (1 - CGFloat((65 - minY) / (maxY - minY))))
                            context.stroke(
                                Path { path in
                                    path.move(to: CGPoint(x: 0, y: yPosition))
                                    path.addLine(to: CGPoint(x: size.width, y: yPosition))
                                },
                                with: .color(.red),
                                lineWidth: 1.5
                            )

                            for (index, bgValue) in dummyCGMData.enumerated() {
                                if (bgValue > 0) {
                                    let xPosition = padding + ((size.width - 2 * padding) * CGFloat(Double(index) / totalDots))
                                    let yPosition = min(size.height, size.height * (1 - CGFloat((Double(bgValue) - minY) / (maxY - minY))))

                                    context.fill(
                                        Path(ellipseIn: CGRect(x: xPosition - (dotSize / 2), y: yPosition - (dotSize / 2), width: dotSize, height: dotSize)),
                                        with: .color(bgValue <= 65 ? .red.opacity(0.5) : bgValue < 135 ? .purple.opacity(0.4) : .primary)
                                    )

                                    if (bgValue == 135) {
                                        lowSoonAlertXPosition = xPosition;
                                        lowSoonAlertYPosition = yPosition - 20;
                                    }
                                }
                            }
                        }
                        .frame(height: 80)
                    }

                    Text("Your watch will vibrate when your blood glucose trend line looks like it will reach this threshold 20 minutes from now.")

                    Picker("Threshold", selection: $urgentLowSoonThreshold) {
                        ForEach(Array(stride(from: 55, through: 100, by: 5)), id: \.self) { value in
                            Text(formatBGValue(Double(value), isMmol: isMmol) + (isMmol ? " mmol/L" : " mg/dL")).tag(value)
                        }
                    }
                    .onChange(of: urgentLowSoonThreshold) { newValue in
                        UserDefaults.standard.set(newValue, forKey: "urgentLowSoonThreshold")
                    }
                    .disabled(!urgentLowSoonIsActive)

                    Picker("Repeat", selection: $urgentLowSoonRepeat) {
                        ForEach(Array(stride(from: 15, through: 60, by: 5)), id: \.self) { value in
                            Text("every \(value) minutes").tag(value)
                        }
                    }
                    .onChange(of: urgentLowSoonRepeat) { newValue in
                        UserDefaults.standard.set(newValue, forKey: "urgentLowSoonRepeat")
                    }
                    .disabled(!urgentLowSoonIsActive)

                    Picker("Haptic Effect", selection: $urgentLowSoonEffect) {
                        Text("Long Ramp Down").tag(70)
                        Text("Short Ramp Down").tag(72)
                        Text("Sugar Beat").tag(1000)
                        Text("Quickening Beat").tag(1001)
                    }
                    .onChange(of: urgentLowSoonEffect) { newValue in
                        UserDefaults.standard.set(newValue, forKey: "urgentLowSoonEffect")
                    }
                    .disabled(!urgentLowSoonIsActive)
                }
                .opacity(urgentLowSoonIsActive ? 1 : 0.5)

                Section {
                    Toggle(isOn: $urgentLowIsActive) {
                        Text("Urgent Low").font(.headline)
                    }
                    .onChange(of: urgentLowIsActive) { newValue in
                        UserDefaults.standard.set(newValue, forKey: "urgentLowIsActive")
                    }

                    ZStack {
                        Text("Now")
                            .font(.caption)
                            .opacity(0.7)
                            .position(x: urgentLowAlertXPosition, y: 80)

                        Image(systemName: "exclamationmark.triangle.fill")
                            .resizable()
                            .scaledToFit()
                            .frame(width: 24, height: 24)
                            .foregroundColor(.orange)
                            .position(x: urgentLowAlertXPosition, y: urgentLowAlertYPosition)

                        Canvas { context, size in
                            let padding: CGFloat = 10
                            let maxY: CGFloat = 250.0
                            let minY: CGFloat = 0.0

                            let dummyCGMData = [
                                192,
                                190,
                                184,
                                172,
                                158,
                                140,
                                118,
                                96,
                                76,
                                60,
                                0,
                                0,
                                0,
                                0,
                                0,
                                0,
                                0,
                                0,
                                0,
                                0,
                                0,
                                0,
                                0
                            ]
                            let totalDots = Double(dummyCGMData.count - 1)

                            // draw low bg threshold line:
                            let yPosition = min(size.height, size.height * (1 - CGFloat((65 - minY) / (maxY - minY))))
                            context.stroke(
                                Path { path in
                                    path.move(to: CGPoint(x: 0, y: yPosition))
                                    path.addLine(to: CGPoint(x: size.width, y: yPosition))
                                },
                                with: .color(.red),
                                lineWidth: 1.5
                            )

                            for (index, bgValue) in dummyCGMData.enumerated() {
                                if (bgValue > 0) {
                                    let xPosition = padding + ((size.width - 2 * padding) * CGFloat(Double(index) / totalDots))
                                    let yPosition = min(size.height, size.height * (1 - CGFloat((Double(bgValue) - minY) / (maxY - minY))))

                                    context.fill(
                                        Path(ellipseIn: CGRect(x: xPosition - (dotSize / 2), y: yPosition - (dotSize / 2), width: dotSize, height: dotSize)),
                                        with: .color(bgValue <= 65 ? .red : .primary)
                                    )

                                    if (bgValue < 65) {
                                        urgentLowAlertXPosition = xPosition;
                                        urgentLowAlertYPosition = yPosition - 20;
                                    }
                                }
                            }
                        }
                        .frame(height: 80)
                    }

                    Text("Your watch will vibrate as soon as your blood glucose reaches this threshold.")

                    Picker("Threshold", selection: $urgentLowThreshold) {
                        ForEach(Array(stride(from: 50, through: 75, by: 5)), id: \.self) { value in
                            Text(formatBGValue(Double(value), isMmol: isMmol) + (isMmol ? " mmol/L" : " mg/dL")).tag(value)
                        }
                    }
                    .onChange(of: urgentLowThreshold) { newValue in
                        UserDefaults.standard.set(newValue, forKey: "urgentLowThreshold")
                    }
                    .disabled(!urgentLowIsActive)

                    Picker("Repeat", selection: $urgentLowRepeat) {
                        ForEach(Array(stride(from: 15, through: 60, by: 5)), id: \.self) { value in
                            Text("every \(value) minutes").tag(value)
                        }
                    }
                    .onChange(of: urgentLowRepeat) { newValue in
                        UserDefaults.standard.set(newValue, forKey: "urgentLowRepeat")
                    }
                    .disabled(!urgentLowIsActive)

                    Picker("Haptic Effect", selection: $urgentLowEffect) {
                        Text("500ms Buzz").tag(14)
                        Text("750ms Buzz").tag(15)
                        Text("1000ms Buzz").tag(16)
                    }
                    .onChange(of: urgentLowEffect) { newValue in
                        UserDefaults.standard.set(newValue, forKey: "urgentLowEffect")
                    }
                    .disabled(!urgentLowIsActive)
                }
                .opacity(urgentLowIsActive ? 1 : 0.5)

                Section {
                    Toggle(isOn: $highBgIsActive) {
                        Text("High").font(.headline)
                    }
                    .onChange(of: highBgIsActive) { newValue in
                        UserDefaults.standard.set(newValue, forKey: "highBgIsActive")
                    }

                    ZStack {
                        Canvas { context, size in
                            let padding: CGFloat = 10
                            let maxY: CGFloat = 300.0
                            let minY: CGFloat = 50.0

                            let dummyCGMData = [
                                170,
                                181,
                                191,
                                202,
                                212,
                                222,
                                232,
                                240,
                                250,
                                260,
                                269,
                                278,
                                283,
                                286,
                                288,
                                0,
                                0,
                                0,
                                0,
                                0,
                                0,
                                0,
                                0
                            ]
                            let totalDots = Double(dummyCGMData.count - 1)

                            // draw high bg threshold line:
                            let yPosition = min(size.height, size.height * (1 - CGFloat((250 - minY) / (maxY - minY))))
                            context.stroke(
                                Path { path in
                                    path.move(to: CGPoint(x: 0, y: yPosition))
                                    path.addLine(to: CGPoint(x: size.width, y: yPosition))
                                },
                                with: .color(.orange),
                                lineWidth: 1.5
                            )

                            for (index, bgValue) in dummyCGMData.enumerated() {
                                if (bgValue > 0) {
                                    let xPosition = padding + ((size.width - 2 * padding) * CGFloat(Double(index) / totalDots))
                                    let yPosition = min(size.height, size.height * (1 - CGFloat((Double(bgValue) - minY) / (maxY - minY))))

                                    context.fill(
                                        Path(ellipseIn: CGRect(x: xPosition - (dotSize / 2), y: yPosition - (dotSize / 2), width: dotSize, height: dotSize)),
                                        with: .color(bgValue >= 250 ? .orange : .primary)
                                    )

                                    if (bgValue == 288) {
                                        highAlertXPosition = xPosition;
                                        highAlertYPosition = yPosition + 35;
                                    }
                                }
                            }
                        }
                        .frame(height: 80)

                        Text("Now")
                            .font(.caption)
                            .opacity(0.7)
                            .position(x: highAlertXPosition, y: 80)

                        Image(systemName: "exclamationmark.triangle.fill")
                            .resizable()
                            .scaledToFit()
                            .frame(width: 24, height: 24)
                            .foregroundColor(.orange)
                            .position(x: highAlertXPosition, y: highAlertYPosition)
                    }

                    Text("Your watch will vibrate when your blood glucose is above this threshold for the specified amount of time.")

                    Picker("Threshold", selection: $highBgThreshold) {
                        ForEach(Array(stride(from: 140, through: 300, by: 10)), id: \.self) { value in
                            Text(formatBGValue(Double(value), isMmol: isMmol) + (isMmol ? " mmol/L" : " mg/dL")).tag(value)
                        }
                    }
                    .onChange(of: highBgThreshold) { newValue in
                        UserDefaults.standard.set(newValue, forKey: "highBgThreshold")
                    }
                    .disabled(!highBgIsActive)

                    Picker("Delay", selection: $highBgDuration) {
                        ForEach(Array(stride(from: 1, through: 18, by: 1)), id: \.self) { value in
                            Text("\(value * 5) minutes").tag(value)
                        }
                    }
                    .onChange(of: highBgDuration) { newValue in
                        UserDefaults.standard.set(newValue, forKey: "highBgDuration")
                    }
                    .disabled(!highBgIsActive)

                    Picker("Repeat", selection: $highBgRepeat) {
                        ForEach(Array(stride(from: 15, through: 90, by: 5)), id: \.self) { value in
                            Text("every \(value) minutes").tag(value)
                        }
                    }
                    .onChange(of: highBgRepeat) { newValue in
                        UserDefaults.standard.set(newValue, forKey: "highBgRepeat")
                    }
                    .disabled(!highBgIsActive)

                    Picker("Haptic Effect", selection: $highBgEffect) {
                        Text("Long Ramp Up").tag(82)
                        Text("Short Ramp Up").tag(84)
                        Text("Sugar Beat").tag(1000)
                        Text("Slowing Beat").tag(1002)
                    }
                    .onChange(of: highBgEffect) { newValue in
                        UserDefaults.standard.set(newValue, forKey: "highBgEffect")
                    }
                    .disabled(!highBgIsActive)
                }
                .opacity(highBgIsActive ? 1 : 0.5)

                Section {
                    Toggle(isOn: $sensorOutOfRangeIsActive) {
                        Text("No Data").font(.headline)
                    }
                    .onChange(of: sensorOutOfRangeIsActive) { newValue in
                        UserDefaults.standard.set(newValue, forKey: "sensorOutOfRangeIsActive")
                    }

                    ZStack {
                        Text("Now")
                            .font(.caption)
                            .opacity(0.7)
                            .position(x: noDataAlertXPosition, y: 80)

                        Image(systemName: "exclamationmark.triangle.fill")
                            .resizable()
                            .scaledToFit()
                            .frame(width: 24, height: 24)
                            .foregroundColor(.orange)
                            .position(x: noDataAlertXPosition, y: noDataAlertYPosition)

                        Canvas { context, size in
                            let padding: CGFloat = 10
                            let maxY: CGFloat = 250.0
                            let minY: CGFloat = 0.0

                            let dummyCGMData = [
                                154,
                                156,
                                158,
                                160,
                                163,
                                0,
                                0,
                                0,
                                0,
                                0,
                                0,
                                0,
                                0,
                                0,
                                0,
                                0,
                                0,
                                0,
                                0,
                                0,
                                0,
                                0,
                                0,
                                0
                            ]
                            let totalDots = Double(dummyCGMData.count - 1)

                            // draw low bg threshold line:
                            let yPosition = min(size.height, size.height * (1 - CGFloat((65 - minY) / (maxY - minY))))
                            context.stroke(
                                Path { path in
                                    path.move(to: CGPoint(x: 0, y: yPosition))
                                    path.addLine(to: CGPoint(x: size.width, y: yPosition))
                                },
                                with: .color(.red),
                                lineWidth: 1.5
                            )

                            for (index, bgValue) in dummyCGMData.enumerated() {
                                let xPosition = padding + ((size.width - 2 * padding) * CGFloat(Double(index) / totalDots))
                                let yPosition = min(size.height, size.height * (1 - CGFloat((Double(bgValue) - minY) / (maxY - minY))))

                                if (bgValue > 0) {
                                    context.fill(
                                        Path(ellipseIn: CGRect(x: xPosition - (dotSize / 2), y: yPosition - (dotSize / 2), width: dotSize, height: dotSize)),
                                        with: .color(.primary)
                                    )
                                }

                                if (index == 18) {
                                    noDataAlertXPosition = xPosition;
                                    noDataAlertYPosition = 45;
                                }
                            }
                        }
                        .frame(height: 80)
                    }

                    Text("Your watch will vibrate if your CGM sensor or this phone is out of range for the specified amount of time.")

                    Picker("Delay", selection: $sensorOutOfRangeDuration) {
                        ForEach(Array(stride(from: 12, through: 24, by: 2)), id: \.self) { value in
                            Text("\(value * 5) minutes").tag(value)
                        }
                    }
                    .onChange(of: sensorOutOfRangeDuration) { newValue in
                        UserDefaults.standard.set(newValue, forKey: "sensorOutOfRangeDuration")
                    }
                    .disabled(!sensorOutOfRangeIsActive)

                    Picker("Repeat", selection: $sensorOutOfRangeRepeat) {
                        ForEach(Array(stride(from: 15, through: 90, by: 5)), id: \.self) { value in
                            Text("every \(value) minutes").tag(value)
                        }
                    }
                    .onChange(of: sensorOutOfRangeRepeat) { newValue in
                        UserDefaults.standard.set(newValue, forKey: "sensorOutOfRangeRepeat")
                    }
                    .disabled(!sensorOutOfRangeIsActive)

                    Picker("Haptic Effect", selection: $sensorOutOfRangeEffect) {
                        Text("Heartbeat").tag(1)
                    }
                    .onChange(of: sensorOutOfRangeEffect) { newValue in
                        UserDefaults.standard.set(newValue, forKey: "sensorOutOfRangeEffect")
                    }
                    .disabled(!sensorOutOfRangeIsActive)
                }
                .opacity(sensorOutOfRangeIsActive ? 1 : 0.5)

            }
            .navigationTitle("Alerts")
        }
        .onAppear(perform: {
            loadUserDefaults()
        })
    }

    // Load the preferred unit from UserDefaults
    func loadUserDefaults() {
        isMmol = UserDefaults.standard.bool(forKey: "isMmol")

        urgentLowIsActive = UserDefaults.standard.bool(forKey: "urgentLowIsActive")
        urgentLowThreshold = UserDefaults.standard.integer(forKey: "urgentLowThreshold") ?? 55
        urgentLowRepeat = UserDefaults.standard.integer(forKey: "urgentLowRepeat") ?? 30
        urgentLowEffect = UserDefaults.standard.integer(forKey: "urgentLowEffect") ?? 15

        urgentLowSoonIsActive = UserDefaults.standard.bool(forKey: "urgentLowSoonIsActive")
        urgentLowSoonThreshold = UserDefaults.standard.integer(forKey: "urgentLowSoonThreshold") ?? 70
        urgentLowSoonRepeat = UserDefaults.standard.integer(forKey: "urgentLowSoonRepeat") ?? 30
        urgentLowSoonEffect = UserDefaults.standard.integer(forKey: "urgentLowSoonEffect") ?? 70

        highBgIsActive = UserDefaults.standard.bool(forKey: "highBgIsActive")
        highBgThreshold = UserDefaults.standard.integer(forKey: "highBgThreshold") ?? 12
        highBgDuration = UserDefaults.standard.integer(forKey: "highBgDuration") ?? 250
        highBgRepeat = UserDefaults.standard.integer(forKey: "highBgRepeat") ?? 60
        highBgEffect = UserDefaults.standard.integer(forKey: "highBgEffect") ?? 82

        sensorOutOfRangeIsActive = UserDefaults.standard.bool(forKey: "sensorOutOfRangeIsActive")
        sensorOutOfRangeDuration = UserDefaults.standard.integer(forKey: "sensorOutOfRangeDuration") ?? 18
        sensorOutOfRangeRepeat = UserDefaults.standard.integer(forKey: "sensorOutOfRangeRepeat") ?? 60
        sensorOutOfRangeEffect = UserDefaults.standard.integer(forKey: "sensorOutOfRangeEffect") ?? 1
    }
}

struct AlertsView_Previews: PreviewProvider {
    static var previews: some View {
        AlertsView()
    }
}
