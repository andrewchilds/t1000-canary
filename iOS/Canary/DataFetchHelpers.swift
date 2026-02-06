import CoreData

func fetchTodayStepCounts(context: NSManagedObjectContext) -> Int {
    let fetchRequest: NSFetchRequest<WatchData> = WatchData.fetchRequest()
    let calendar = Calendar.current
    let todayStart = calendar.startOfDay(for: Date())
    let todayEnd = calendar.date(byAdding: .day, value: 1, to: todayStart)!

    fetchRequest.predicate = NSPredicate(format: "timestamp >= %@ AND timestamp < %@", todayStart as NSDate, todayEnd as NSDate)

    do {
        let results = try context.fetch(fetchRequest)
        let totalSteps = results.reduce(0) { $0 + Int($1.stepCount) }
        return totalSteps
    } catch {
        print("Error fetching today's step counts: \(error)")
        return 0
    }
}

func fetchStepCountData(context: NSManagedObjectContext) -> [WatchData] {
    let days: Int = 3;
    let fetchRequest: NSFetchRequest<WatchData> = WatchData.fetchRequest()
    let calendar = Calendar.current
    let now = Date()
    let last24Hours = calendar.date(byAdding: .hour, value: -(24 * days), to: now)!

    fetchRequest.predicate = NSPredicate(format: "timestamp >= %@", last24Hours as NSDate)
    fetchRequest.sortDescriptors = [NSSortDescriptor(key: "timestamp", ascending: true)]

    do {
        let results = try context.fetch(fetchRequest)
        return results
    } catch {
        print("Error fetching step count data: \(error)")
        return []
    }
}

func fetchStepCountDataForToday(context: NSManagedObjectContext) -> [WatchData] {
    let fetchRequest: NSFetchRequest<WatchData> = WatchData.fetchRequest()
    let calendar = Calendar.current
    let todayStart = calendar.startOfDay(for: Date())
    let todayEnd = calendar.date(byAdding: .day, value: 1, to: todayStart)!

    fetchRequest.predicate = NSPredicate(format: "timestamp >= %@ AND timestamp < %@", todayStart as NSDate, todayEnd as NSDate)
    fetchRequest.sortDescriptors = [NSSortDescriptor(key: "timestamp", ascending: true)]

    do {
        let results = try context.fetch(fetchRequest)
        return results
    } catch {
        print("Error fetching step count data for today: \(error)")
        return []
    }
}

func fetchBatteryDataForDay(context: NSManagedObjectContext, day: Date) -> [WatchData] {
    let fetchRequest: NSFetchRequest<WatchData> = WatchData.fetchRequest()
    let calendar = Calendar.current
    let dayStart = calendar.startOfDay(for: day)
    let dayEnd = calendar.date(byAdding: .day, value: 1, to: dayStart)!

    fetchRequest.predicate = NSPredicate(format: "timestamp >= %@ AND timestamp < %@", dayStart as NSDate, dayEnd as NSDate)
    fetchRequest.sortDescriptors = [NSSortDescriptor(key: "timestamp", ascending: true)]

    do {
        let results = try context.fetch(fetchRequest)
        return results
    } catch {
        print("Error fetching battery data for day: \(error)")
        return []
    }
}

func fetchBatteryDataSinceTime(context: NSManagedObjectContext, time: Date) -> [WatchData] {
    let fetchRequest: NSFetchRequest<WatchData> = WatchData.fetchRequest()
    fetchRequest.predicate = NSPredicate(format: "timestamp >= %@", time as NSDate)
    fetchRequest.sortDescriptors = [NSSortDescriptor(key: "timestamp", ascending: true)]

    do {
        let results = try context.fetch(fetchRequest)
        return results
    } catch {
        print("Error fetching battery data since time: \(error)")
        return []
    }
}

func fetchCPUTemperatureDataSinceTime(context: NSManagedObjectContext, time: Date) -> [WatchData] {
    let fetchRequest: NSFetchRequest<WatchData> = WatchData.fetchRequest()
    fetchRequest.predicate = NSPredicate(format: "timestamp >= %@", time as NSDate)
    fetchRequest.sortDescriptors = [NSSortDescriptor(key: "timestamp", ascending: true)]

    do {
        let results = try context.fetch(fetchRequest)
        return results
    } catch {
        print("Error fetching CPU temperature data since time: \(error)")
        return []
    }
}

func fetchBatteryDataForDays(context: NSManagedObjectContext, days: Int) -> [WatchData] {
    let fetchRequest: NSFetchRequest<WatchData> = WatchData.fetchRequest()
    let calendar = Calendar.current
    let now = Date()
    let last24Hours = calendar.date(byAdding: .hour, value: -(24 * days), to: now)!

    fetchRequest.predicate = NSPredicate(format: "timestamp >= %@", last24Hours as NSDate)
    fetchRequest.sortDescriptors = [NSSortDescriptor(key: "timestamp", ascending: true)]

    do {
        let results = try context.fetch(fetchRequest)
        return results
    } catch {
        print("Error fetching battery data: \(error)")
        return []
    }
}
