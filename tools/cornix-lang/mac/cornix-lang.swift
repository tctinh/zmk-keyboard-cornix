// Tells the Cornix dongle when Vietnamese input is on, so its cat wears a non la.
//
// The signal is the keyboard's Kana light, which the dongle has but nothing else
// uses. Its Compose light tells the dongle that this is a Mac, for its symbols. Nothing you type is read, but macOS guards every keyboard connection with
// its Input Monitoring permission, so it will ask for that.
//
//   cornix-lang            keep watching (the installed service runs this)
//   cornix-lang --status   show what is detected, once
//   cornix-lang --set vi   switch the hat on (or "us": off) once, to test

import AppKit
import Carbon
import IOKit.hid

let vendor = 0x1D50
let product = 0x615E
let openKey = "com.tuyenmai.openkey"

// MARK: - Language

func inputSource() -> String {
    guard let source = TISCopyCurrentKeyboardInputSource()?.takeRetainedValue(),
        let id = TISGetInputSourceProperty(source, kTISPropertyInputSourceID)
    else { return "unknown" }
    return Unmanaged<CFString>.fromOpaque(id).takeUnretainedValue() as String
}

/// OpenKey works on top of the US layout, so macOS does not see its language.
/// It saves the choice in its settings. nil when OpenKey is not running.
func openKeyVietnamese() -> Bool? {
    guard !NSRunningApplication.runningApplications(withBundleIdentifier: openKey).isEmpty
    else { return nil }
    CFPreferencesAppSynchronize(openKey as CFString)
    let value = CFPreferencesCopyAppValue("InputMethod" as CFString, openKey as CFString)
    return (value as? NSNumber)?.intValue == 1
}

func isVietnamese() -> Bool {
    if openKeyVietnamese() == true { return true }
    let id = inputSource().lowercased()
    return ["vietnam", "telex", "vni", "viqr", "unikey", "bamboo"].contains { id.contains($0) }
}

// MARK: - Dongle

let manager = IOHIDManagerCreate(kCFAllocatorDefault, IOOptionBits(kIOHIDOptionsTypeNone))

func startManager() -> IOReturn {
    IOHIDManagerSetDeviceMatching(
        manager,
        [
            kIOHIDVendorIDKey: vendor, kIOHIDProductIDKey: product,
            kIOHIDDeviceUsagePageKey: kHIDPage_GenericDesktop,
            kIOHIDDeviceUsageKey: kHIDUsage_GD_Keyboard,
        ] as CFDictionary)
    IOHIDManagerScheduleWithRunLoop(
        manager, CFRunLoopGetMain(), CFRunLoopMode.defaultMode.rawValue)
    return IOHIDManagerOpen(manager, IOOptionBits(kIOHIDOptionsTypeNone))
}

func name(_ device: IOHIDDevice) -> String {
    IOHIDDeviceGetProperty(device, kIOHIDProductKey as CFString) as? String ?? ""
}

func dongles() -> [IOHIDDevice] {
    let found = IOHIDManagerCopyDevices(manager) as? Set<IOHIDDevice> ?? []
    return found.filter { name($0).lowercased().contains("cornix") }
}

@discardableResult
func setLight(_ device: IOHIDDevice, _ usage: Int, _ on: Bool) -> Bool {
    let match = [
        kIOHIDElementUsagePageKey: kHIDPage_LEDs, kIOHIDElementUsageKey: usage,
    ]
    let elements =
        IOHIDDeviceCopyMatchingElements(
            device, match as CFDictionary, IOOptionBits(kIOHIDOptionsTypeNone)) as? [IOHIDElement]
    guard let light = elements?.first(where: { IOHIDElementGetType($0) == kIOHIDElementTypeOutput })
    else { return false }
    let value = IOHIDValueCreateWithIntegerValue(
        kCFAllocatorDefault, light, mach_absolute_time(), on ? 1 : 0)
    return IOHIDDeviceSetValue(device, light, value) == kIOReturnSuccess
}

/// The language, and that this is a Mac.
@discardableResult
func send(_ device: IOHIDDevice, vietnamese: Bool) -> Bool {
    let mac = setLight(device, kHIDUsage_LED_Compose, true)
    return setLight(device, kHIDUsage_LED_Kana, vietnamese) && mac
}

// MARK: - Commands

func allowed() -> Bool {
    IOHIDCheckAccess(kIOHIDRequestTypeListenEvent) == kIOHIDAccessTypeGranted
}

func status() -> Int32 {
    print("Input source: \(inputSource())")
    if let on = openKeyVietnamese() { print("OpenKey: \(on ? "Vietnamese" : "English")") }
    print("Language: \(isVietnamese() ? "Vietnamese" : "not Vietnamese")")
    print("Input Monitoring permission: \(allowed() ? "yes" : "NO")")
    _ = startManager()
    let found = dongles()
    print("Dongle: \(found.isEmpty ? "not found" : found.map(name).joined(separator: ", "))")
    return found.isEmpty || !allowed() ? 1 : 0
}

func setOnce(_ on: Bool) -> Int32 {
    _ = IOHIDRequestAccess(kIOHIDRequestTypeListenEvent)
    _ = startManager()
    let found = dongles()
    let done = !found.isEmpty && found.allSatisfy { send($0, vietnamese: on) }
    print(found.isEmpty ? "Dongle not found." : done ? "Done." : "macOS refused. Check Input Monitoring.")
    return done ? 0 : 1
}

var shown: Bool?
var sentTo = Set<IOHIDDevice>()
var sentAt = Date.distantPast

/// Sends changes at once, and repeats the state now and then in case macOS or
/// a sleeping dongle lost it.
func update() {
    let on = isVietnamese()
    let found = Set(dongles())
    if on == shown && found == sentTo && Date().timeIntervalSince(sentAt) < 10 { return }
    for device in found { send(device, vietnamese: on) }
    shown = on
    sentTo = found
    sentAt = Date()
}

func watch() -> Never {
    if !IOHIDRequestAccess(kIOHIDRequestTypeListenEvent) {
        FileHandle.standardError.write(
            Data("Waiting for the Input Monitoring permission.\n".utf8))
        // launchd starts this again, and the permission only counts from a new start.
        sleep(20)
        exit(1)
    }
    _ = startManager()
    DistributedNotificationCenter.default().addObserver(
        forName: NSNotification.Name(kTISNotifySelectedKeyboardInputSourceChanged as String),
        object: nil, queue: .main
    ) { _ in update() }
    Timer.scheduledTimer(withTimeInterval: 0.5, repeats: true) { _ in update() }
    RunLoop.main.run()
    exit(0)
}

switch Array(CommandLine.arguments.dropFirst()) {
case []: watch()
case ["--status"]: exit(status())
case ["--set", "vi"]: exit(setOnce(true))
case ["--set", "us"]: exit(setOnce(false))
default:
    print("Usage: cornix-lang [--status | --set vi | --set us]")
    exit(2)
}
