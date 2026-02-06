import SwiftUI

@main
struct CanaryApp: App {
    let persistenceController = PersistenceController.shared

    @StateObject private var bluetoothManager: BluetoothManager

    init() {
        let context = persistenceController.container.viewContext
        _bluetoothManager = StateObject(wrappedValue: BluetoothManager(context: context))
    }

    @Environment(\.scenePhase) private var scenePhase

    var body: some Scene {
        WindowGroup {
            ContentView()
                .environmentObject(bluetoothManager)
                .environment(\.managedObjectContext, persistenceController.container.viewContext)
                .onChange(of: scenePhase) { newScenePhase in
                    switch newScenePhase {
                    case .active:
                        bluetoothManager.handleAppDidEnterForeground()
                    case .background:
                        bluetoothManager.handleAppDidEnterBackground()
                        saveContext()
                    default:
                        break
                    }
                }
        }
    }

    // Save context function
    private func saveContext() {
        let context = persistenceController.container.viewContext
        if context.hasChanges {
            do {
                try context.save()
            } catch {
                let nserror = error as NSError
                fatalError("Unresolved error \(nserror), \(nserror.userInfo)")
            }
        }
    }
}
