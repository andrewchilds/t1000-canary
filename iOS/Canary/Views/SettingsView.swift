import SwiftUI
import CoreData

let defaultChartHeight = 300
let defaultChartLowLine = 80
let defaultChartHighLine = 250

struct SettingsView: View {
    @State private var username: String = ""
    @State private var password: String = ""
    @State private var isOutsideUS: Bool = false
    @State private var showingDexcomForm: Bool = false

    @State private var showAlert = false
    @State private var showResetAlert = false
    @State private var alertMessage = ""

    @State private var credentialsStored = false

    @State private var isDeveloperMode: Bool = false
    @State private var isMmol: Bool = false

    @State private var chartHeight: Int = defaultChartHeight
    @State private var chartLowLine: Int = defaultChartLowLine
    @State private var chartHighLine: Int = defaultChartHighLine

    @Environment(\.managedObjectContext) var managedObjectContext

    let keychain = KeychainSwift()

    var body: some View {
        NavigationView {
            List {
                if credentialsStored {
                    Section(header: Text("Dexcom Credentials")) {
                        HStack {
                            Image(systemName: "checkmark.shield.fill")
                                .foregroundColor(.green)
                                .imageScale(.large)
                            Text("Your credentials are stored securely in your Keychain.")
                        }
                        Button("Forget credentials") {
                            forgetCredentials()
                        }
                    }
                } else {
                    Section(header: Text("Dexcom Credentials")) {
                        Button("Add credentials") {
                            showingDexcomForm = true
                        }
                        .foregroundColor(.orange)
                    }
                }

                Section(header: Text("Chart Settings")) {
                    Text("These settings affect both the app and the watch. Any changes will be reflected on the next data sync.")
                        .padding([.top, .bottom], 4)

                    Picker("Unit of Measure", selection: $isMmol) {
                        Text("mg/dL").tag(false)
                        Text("mmol/L").tag(true)
                    }
                    .onChange(of: isMmol) { newValue in
                        UserDefaults.standard.set(newValue, forKey: "isMmol")
                    }

                    Picker("Chart Height", selection: $chartHeight) {
                        Text(formatBGValue(300, isMmol: isMmol) + (isMmol ? " mmol/L" : " mg/dL")).tag(300)
                        Text(formatBGValue(400, isMmol: isMmol) + (isMmol ? " mmol/L" : " mg/dL")).tag(400)
                    }
                    .onChange(of: chartHeight) { newValue in
                        UserDefaults.standard.set(newValue, forKey: "chartHeight")
                    }

                    Picker("Low Line", selection: $chartLowLine) {
                        ForEach(Array(stride(from: 55, through: 90, by: 5)), id: \.self) { value in
                            Text(formatBGValue(Double(value), isMmol: isMmol) + (isMmol ? " mmol/L" : " mg/dL")).tag(value)
                        }
                    }
                    .onChange(of: chartLowLine) { newValue in
                        UserDefaults.standard.set(newValue, forKey: "chartLowLine")
                    }

                    Picker("High Line", selection: $chartHighLine) {
                        ForEach(Array(stride(from: 120, through: 400, by: 10)), id: \.self) { value in
                            Text(formatBGValue(Double(value), isMmol: isMmol) + (isMmol ? " mmol/L" : " mg/dL")).tag(value)
                        }
                    }
                    .onChange(of: chartHighLine) { newValue in
                        UserDefaults.standard.set(newValue, forKey: "chartHighLine")
                    }
                }

                Section(header: Text("Developer Mode")) {
                    Toggle(isOn: $isDeveloperMode) {
                        Text("Developer Mode")
                    }
                    .onChange(of: isDeveloperMode) { newValue in
                        UserDefaults.standard.set(newValue, forKey: "isDeveloperMode")
                    }
                }

                Section(header: Text("Danger Zone")) {
                    Text("This will require another confirmation before resetting all settings.")
                        .padding([.top, .bottom], 4)

                    Button("Factory Reset") {
                        factoryReset()
                    }
                    .foregroundColor(.red)
                }
            }
            .navigationTitle("Settings")
            .sheet(isPresented: $showingDexcomForm) {
                dexcomFormView
            }
        }
        .onAppear(perform: {
            checkForCredentials()
            loadUserDefaults()
        })
        .alert(isPresented: $showAlert) {
            Alert(title: Text("Success"), message: Text(alertMessage), dismissButton: .default(Text("OK")))
        }
        .alert(isPresented: $showResetAlert) {
            Alert(
                title: Text("Factory Reset"),
                message: Text(alertMessage),
                primaryButton: .destructive(Text("Reset")) {
                    performFactoryReset()
                },
                secondaryButton: .cancel()
            )
        }

    }

    var dexcomFormView: some View {
        NavigationView {
            Group {
                Form {
                    Section {
                        Text("Your credentials are stored securely on this phone and are not shared with anyone. Please ensure Dexcom Follow is enabled in the Dexcom app settings.")
                            .multilineTextAlignment(.center)
                            .padding(EdgeInsets(top: 4, leading: 8, bottom: 4, trailing: 8))
                            .foregroundColor(.secondary)

                        TextField("Dexcom Username", text: $username)
                            .textInputAutocapitalization(.never)
                            .disableAutocorrection(true)

                        SecureField("Dexcom Password", text: $password)

                        Toggle(isOn: $isOutsideUS) {
                            Text("Outside the U.S.")
                        }
                    }
                    Section {
                        HStack {
                            Spacer()
                            Button(action: saveSettings) {
                                Text("Save")
                                    .fontWeight(.semibold)
                                    .foregroundColor(.blue)
                            }
                        }
                    }
                }
            }
            .navigationBarTitle("Add Credentials", displayMode: .inline)
            .toolbar {
                Button("Cancel") {
                    showingDexcomForm = false
                }
            }
        }
    }

    func saveSettings() {
        if username.isEmpty || password.isEmpty {
            alertMessage = "Please enter both a username and password."
            showAlert = true
            return
        }

        keychain.set(username, forKey: "dexcomUsername", withAccess: .accessibleAfterFirstUnlock)
        keychain.set(password, forKey: "dexcomPassword", withAccess: .accessibleAfterFirstUnlock)
        keychain.set(isOutsideUS ? "true" : "false", forKey: "dexcomIsOutsideUS", withAccess: .accessibleAfterFirstUnlock)

        // Update the UI state
        credentialsStored = true
        showingDexcomForm = false

        alertMessage = "Credentials successfully saved!"
        showAlert = true
    }

    func checkForCredentials() {
        let savedUsername = keychain.get("dexcomUsername") ?? ""
        let savedPassword = keychain.get("dexcomPassword") ?? ""

        if !savedUsername.isEmpty, !savedPassword.isEmpty {
            credentialsStored = true
            // Optionally, load other data if needed
        } else {
            credentialsStored = false
        }
    }

    func forgetCredentials() {
        keychain.delete("dexcomUsername")
        keychain.delete("dexcomPassword")
        keychain.delete("dexcomIsOutsideUS")

        // Reset local state
        username = ""
        password = ""
        isOutsideUS = false
        credentialsStored = false

        alertMessage = "Credentials successfully forgotten."
        showAlert = true
    }

    // Load the preferred unit from UserDefaults
    func loadUserDefaults() {
        isMmol = UserDefaults.standard.bool(forKey: "isMmol")
        isDeveloperMode = UserDefaults.standard.bool(forKey: "isDeveloperMode")

        let chartHeight = UserDefaults.standard.integer(forKey: "chartHeight")
        self.chartHeight = [300, 400].contains(chartHeight) ? chartHeight : defaultChartHeight

        let chartLowLine = UserDefaults.standard.integer(forKey: "chartLowLine")
        self.chartLowLine = (55...90).contains(chartLowLine) && chartLowLine % 5 == 0 ? chartLowLine : defaultChartLowLine

        let chartHighLine = UserDefaults.standard.integer(forKey: "chartHighLine")
        self.chartHighLine = (120...400).contains(chartHighLine) && chartHighLine % 10 == 0 ? chartHighLine : defaultChartHighLine
    }

    func factoryReset() {
        // Confirm reset action with user before executing
        alertMessage = "Are you sure you want to reset all settings? This action cannot be undone."
        showResetAlert = true
    }

    func performFactoryReset() {
        print("Starting performFactoryReset()...")
        // Clear UserDefaults
        if let bundleID = Bundle.main.bundleIdentifier {
            UserDefaults.standard.removePersistentDomain(forName: bundleID)
            print("Removed UserDefaults")
        }

        // Clear WatchData CoreData
        let fetchRequest: NSFetchRequest<NSFetchRequestResult> = NSFetchRequest(entityName: "WatchData")
        let batchDeleteRequest = NSBatchDeleteRequest(fetchRequest: fetchRequest)
        do {
            try managedObjectContext.execute(batchDeleteRequest)
            print("Removed CoreData")
        } catch {
            print("Error deleting entities: \(error)")
        }

        // Clear Keychain items
        keychain.clear()
        print("Removed Keychain data")

        // Update UI or navigate as needed
        credentialsStored = false
        isMmol = false
        isDeveloperMode = false
        chartHeight = defaultChartHeight
        chartLowLine = defaultChartLowLine
        chartHighLine = defaultChartHighLine

        alertMessage = "All settings have been reset to default."
        showAlert = true
        showResetAlert = false
        print("Done!")
    }
}

struct SettingsView_Previews: PreviewProvider {
    static var previews: some View {
        SettingsView()
    }
}
