import AppKit
import AVFoundation
import IOKit.ps
import ServiceManagement
import UniformTypeIdentifiers

final class LiteWall: NSObject, NSApplicationDelegate, NSMenuDelegate {
    let defaults = UserDefaults.standard
    let status = NSStatusBar.system.statusItem(withLength: NSStatusItem.squareLength)
    let player = AVPlayer()
    var windows = [NSWindow]()
    var recent: [String] { defaults.stringArray(forKey: "recent") ?? [] }
    let modes: [AVLayerVideoGravity] = [.resizeAspectFill, .resizeAspect, .resize]
    var mode: Int { defaults.integer(forKey: "mode") }
    var paused = false
    var inactive = Set<Notification.Name>()
    var reason = ""
    var pending: Task<Void, Never>?
    var current: URL?
    var observation: NSKeyValueObservation?
    var idle: Timer?
    var position = CMTime.zero

    func applicationDidFinishLaunching(_ notification: Notification) {
        defaults.register(defaults: ["covered": true, "battery": true])
        status.button?.image = NSImage(systemSymbolName: "play.rectangle.fill", accessibilityDescription: "LiteWall")
        status.button?.toolTip = "LiteWall"
        status.menu = NSMenu()
        status.menu?.delegate = self
        player.isMuted = true
        player.preventsDisplaySleepDuringVideoPlayback = false
        player.actionAtItemEnd = .none
        let center = NotificationCenter.default
        center.addObserver(self, selector: #selector(layout), name: NSApplication.didChangeScreenParametersNotification, object: nil)
        center.addObserver(self, selector: #selector(loop), name: AVPlayerItem.didPlayToEndTimeNotification, object: nil)
        for name in [NSWorkspace.screensDidSleepNotification, NSWorkspace.screensDidWakeNotification,
                     NSWorkspace.sessionDidResignActiveNotification, NSWorkspace.sessionDidBecomeActiveNotification,
                     NSWorkspace.willSleepNotification, NSWorkspace.didWakeNotification] {
            NSWorkspace.shared.notificationCenter.addObserver(self, selector: #selector(session), name: name, object: nil)
        }
        let timer = Timer.scheduledTimer(timeInterval: 2, target: self, selector: #selector(update), userInfo: nil, repeats: true)
        timer.tolerance = 0.5
        if pending == nil && current == nil {
            if let path = recent.first { select(URL(fileURLWithPath: path)) }
            else { DispatchQueue.main.async { self.choose() } }
        }
    }

    func application(_ application: NSApplication, open urls: [URL]) {
        if let url = urls.first { select(url) }
    }

    private var picker: NSOpenPanel?

    func applicationShouldHandleReopen(_ sender: NSApplication, hasVisibleWindows flag: Bool) -> Bool {
        choose()
        return false
    }

    @objc func choose() {
        NSApp.activate(ignoringOtherApps: true)
        if let picker {
            picker.makeKeyAndOrderFront(nil)
            return
        }
        let panel = NSOpenPanel()
        picker = panel
        panel.title = "LiteWall"
        panel.message = "Choose a video wallpaper. Use the play icon in the menu bar for controls."
        panel.prompt = "Set Wallpaper"
        panel.allowedContentTypes = [.movie]
        panel.collectionBehavior.insert(.moveToActiveSpace)
        panel.begin { [weak self] response in
            self?.picker = nil
            if response == .OK, let url = panel.url { self?.select(url) }
        }
        panel.makeKeyAndOrderFront(nil)
    }

    func alert(_ message: String) {
        let box = NSAlert()
        box.messageText = "LiteWall"
        box.informativeText = message
        NSApp.activate(ignoringOtherApps: true)
        box.runModal()
    }

    func select(_ url: URL) {
        pending?.cancel()
        pending = Task { @MainActor in
            let asset = AVURLAsset(url: url)
            do {
                guard url.isFileURL, try await asset.load(.isPlayable),
                      try await !asset.loadTracks(withMediaType: .video).isEmpty else {
                    throw CocoaError(.fileReadCorruptFile)
                }
                guard !Task.isCancelled else { return }
                defaults.set([url.path] + recent.filter { $0 != url.path }.prefix(7), forKey: "recent")
                current = url
                paused = false
                position = .zero
                unload()
                layout()
                loadItem(url)
                update()
            } catch {
                if !Task.isCancelled { alert("Cannot open \(url.lastPathComponent). \(error.localizedDescription)") }
            }
        }
    }

    @objc func layout() {
        windows.forEach { $0.orderOut(nil) }
        windows.removeAll()
        guard current != nil else { return }
        for screen in NSScreen.screens {
            let window = NSWindow(contentRect: screen.frame, styleMask: .borderless, backing: .buffered, defer: false)
            window.level = .init(rawValue: Int(CGWindowLevelForKey(.desktopWindow)) + 2)
            window.collectionBehavior = [.canJoinAllSpaces, .stationary, .ignoresCycle]
            window.ignoresMouseEvents = true
            window.hasShadow = false
            window.isOpaque = false
            window.backgroundColor = .clear
            let layer = AVPlayerLayer(player: player)
            layer.videoGravity = modes[max(0, min(mode, modes.count - 1))]
            let view = NSView(frame: NSRect(origin: .zero, size: screen.frame.size))
            view.wantsLayer = true
            layer.frame = view.bounds
            layer.autoresizingMask = [.layerWidthSizable, .layerHeightSizable]
            layer.backgroundColor = player.currentItem == nil ? nil : NSColor.black.cgColor
            view.layer?.addSublayer(layer)
            window.contentView = view
            windows.append(window)
            window.orderFrontRegardless()
        }
    }

    @objc func session(_ event: Notification) {
        switch event.name {
        case NSWorkspace.screensDidWakeNotification: inactive.remove(NSWorkspace.screensDidSleepNotification)
        case NSWorkspace.didWakeNotification: inactive.remove(NSWorkspace.willSleepNotification)
        case NSWorkspace.sessionDidBecomeActiveNotification: inactive.remove(NSWorkspace.sessionDidResignActiveNotification)
        default: inactive.insert(event.name)
        }
        update()
    }

    var savingPower: Bool {
        if ProcessInfo.processInfo.isLowPowerModeEnabled { return true }
        guard let info = IOPSCopyPowerSourcesInfo()?.takeRetainedValue() else { return false }
        return IOPSGetProvidingPowerSourceType(info)?.takeUnretainedValue() as String? == "Battery Power"
    }

    @objc func loop(_ event: Notification) {
        guard let item = event.object as? AVPlayerItem, item === player.currentItem else { return }
        player.seek(to: .zero) { [weak self] finished in
            guard finished, let self, self.reason.isEmpty else { return }
            self.player.play()
        }
    }

    func playerLayer(in window: NSWindow) -> AVPlayerLayer? {
        window.contentView?.layer?.sublayers?.first(where: { $0 is AVPlayerLayer }) as? AVPlayerLayer
    }

    func loadItem(_ url: URL) {
        let item = AVPlayerItem(url: url)
        player.replaceCurrentItem(with: item)
        observation = item.observe(\.status, options: [.initial, .new]) { [weak self] item, _ in
            guard item.status == .failed else { return }
            DispatchQueue.main.async {
                guard let self, item === self.player.currentItem else { return }
                self.current = nil
                self.unload()
                self.alert(item.error?.localizedDescription ?? "Playback failed.")
            }
        }
        player.seek(to: position)
        windows.forEach { playerLayer(in: $0)?.backgroundColor = NSColor.black.cgColor }
    }

    func unload() {
        idle?.invalidate()
        idle = nil
        observation = nil
        player.replaceCurrentItem(with: nil)
        windows.forEach { $0.orderOut(nil) }
    }

    @objc func update() {
        guard let url = current else { return }
        if paused { reason = "Paused" }
        else if !inactive.isEmpty { reason = "Session inactive" }
        else if defaults.bool(forKey: "battery") && savingPower { reason = "Paused to save power" }
        else if defaults.bool(forKey: "covered") && !windows.contains(where: { $0.occlusionState.contains(.visible) }) {
            reason = "Desktop covered"
        } else { reason = "" }

        if !reason.isEmpty {
            player.pause()
            // Keep windows ordered so AppKit can report when the desktop is visible again.
            if idle == nil && player.currentItem != nil {
                idle = Timer.scheduledTimer(withTimeInterval: 30, repeats: false) { [weak self] _ in
                    guard let self else { return }
                    let time = self.player.currentTime()
                    if time.isNumeric { self.position = time }
                    self.observation = nil
                    self.player.replaceCurrentItem(with: nil)
                    self.windows.forEach { self.playerLayer(in: $0)?.backgroundColor = nil }
                }
            }
            return
        }
        idle?.invalidate()
        idle = nil
        if player.currentItem == nil {
            loadItem(url)
        }
        if player.rate == 0 { player.play() }
    }

    func menuNeedsUpdate(_ menu: NSMenu) {
        menu.removeAllItems()
        func add(_ title: String, _ action: Selector? = nil, checked: Bool = false, tag: Int = 0) {
            let item = menu.addItem(withTitle: title, action: action, keyEquivalent: "")
            item.target = self
            item.state = checked ? .on : .off
            item.tag = tag
        }
        add(current?.lastPathComponent ?? "LiteWall")
        if current != nil { add(reason.isEmpty ? "Playing" : reason) }
        menu.addItem(.separator())
        add("Choose Video…", #selector(choose))
        let submenu = NSMenu()
        for path in recent {
            let item = submenu.addItem(withTitle: (path as NSString).lastPathComponent, action: #selector(reopen), keyEquivalent: "")
            item.target = self
            item.representedObject = path
            item.toolTip = path
        }
        menu.addItem(withTitle: "Recent Videos", action: nil, keyEquivalent: "").submenu = submenu
        add("Pause", #selector(toggle), checked: paused)
        menu.addItem(.separator())
        for (index, title) in ["Fill Screen", "Fit", "Stretch"].enumerated() {
            add(title, #selector(resize), checked: mode == index, tag: index)
        }
        menu.addItem(.separator())
        add("Pause When Covered", #selector(toggle), checked: defaults.bool(forKey: "covered"), tag: 1)
        add("Pause on Battery or Low Power Mode", #selector(toggle), checked: defaults.bool(forKey: "battery"), tag: 2)
        add("Open at Login", #selector(login), checked: SMAppService.mainApp.status == .enabled)
        menu.addItem(.separator())
        add("Quit LiteWall", #selector(quit))
    }

    @objc func reopen(_ item: NSMenuItem) {
        if let path = item.representedObject as? String { select(URL(fileURLWithPath: path)) }
    }

    @objc func resize(_ item: NSMenuItem) {
        defaults.set(item.tag, forKey: "mode")
        for window in windows {
            playerLayer(in: window)?.videoGravity = modes[item.tag]
        }
    }

    @objc func toggle(_ item: NSMenuItem) {
        if item.tag == 0 { paused.toggle() }
        else {
            let key = item.tag == 1 ? "covered" : "battery"
            defaults.set(!defaults.bool(forKey: key), forKey: key)
        }
        update()
    }

    @objc func login() {
        let service = SMAppService.mainApp
        do {
            switch service.status {
            case .enabled: try service.unregister()
            case .requiresApproval: SMAppService.openSystemSettingsLoginItems()
            default: try service.register()
            }
        } catch { alert(error.localizedDescription) }
    }

    @objc func quit() { NSApp.terminate(nil) }
}

let app = NSApplication.shared
let delegate = LiteWall()
app.delegate = delegate
app.run()
