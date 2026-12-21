// A local preview of the web distribution. No access to the checkout,
// no public listener, and no browser flags that change WebGPU support.
import Foundation
import AppKit
import Network

let resources = Bundle.main.resourceURL!
let site = resources.appendingPathComponent("site",isDirectory:true)
struct Preview:Decodable {
    let files:Set<String>
    let port:UInt16
    let maxHeaderBytes:Int
}
let preview=try JSONDecoder().decode(Preview.self,from:Data(contentsOf:resources.appendingPathComponent("preview.json")))
let queue = DispatchQueue(label:"HoldMyHand")
let serveOnly = CommandLine.arguments.contains("--serve-only")
let local = "127.0.0.1"
let prefix = "/holdmyhand/"
let mime = ["html":"text/html;charset=utf-8","css":"text/css","wasm":"application/wasm",
            "js":"text/javascript","mjs":"text/javascript","json":"application/json","wav":"audio/wav",
            "md":"text/plain;charset=utf-8","txt":"text/plain;charset=utf-8"]

func receive(_ socket:NWConnection,_ host:String,_ partial:Data = Data()) {
    socket.receive(minimumIncompleteLength:1,maximumLength:preview.maxHeaderBytes) { chunk,_,done,error in
        guard error == nil, let chunk=chunk else { socket.cancel(); return }
        let data = partial + chunk
        guard data.count <= preview.maxHeaderBytes else { socket.cancel(); return }
        let request = String(decoding:data,as:UTF8.self)
        guard request.contains("\r\n\r\n") else {
            if done { socket.cancel() } else { receive(socket,host,data) }
            return
        }
        let lines=request.components(separatedBy:"\r\n")
        let parts=lines[0].components(separatedBy:" ")
        var code="404 Not Found", body=Data(), type="text/plain"
        if parts.count==3, ["GET","HEAD"].contains(parts[0]), parts[1].hasPrefix(prefix),
           lines.contains(where:{$0.lowercased()=="host: "+host}) {
            let raw=parts[1].components(separatedBy:"?")[0].dropFirst(prefix.count)
            let name=raw.isEmpty ? "index.html" : String(raw)
            let file=site.appendingPathComponent(name).resolvingSymlinksInPath()
            if preview.files.contains(name), file.path.hasPrefix(site.resolvingSymlinksInPath().path+"/"),
               let bytes=try? Data(contentsOf:file,options:.mappedIfSafe) {
                code="200 OK"
                body=bytes
                type=mime[file.pathExtension] ?? "application/octet-stream"
            }
        }
        let header = "HTTP/1.1 \(code)\r\nContent-Type: \(type)\r\nContent-Length: \(body.count)\r\n" +
                     "X-Content-Type-Options: nosniff\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n"
        socket.send(content:Data(header.utf8),isComplete:false,completion:.idempotent)
        socket.send(content:parts[0]=="HEAD" ? Data() : body,completion:.contentProcessed { _ in socket.cancel() })
    }
}

func fail(_ message:String) -> Never {
    if serveOnly { FileHandle.standardError.write(Data(message.utf8)) }
    else {
        let alert=NSAlert()
        alert.messageText="Could not open HoldMyHand"
        alert.informativeText=message
        alert.runModal()
    }
    exit(1)
}

class Session:NSObject,NSApplicationDelegate {
    var server:NWListener?
    var process:Process?
    var address:String?
    var browser:URL? {
        let folder=Bundle.main.bundleURL.deletingLastPathComponent()
        let test=folder.appendingPathComponent("Runtime/Google Chrome for Testing.app/Contents/MacOS/Google Chrome for Testing")
        if FileManager.default.isExecutableFile(atPath:test.path) { return test }
        for id in ["com.google.Chrome","com.microsoft.edgemac","com.google.Chrome.for.testing"] {
            if let url=NSWorkspace.shared.urlForApplication(withBundleIdentifier:id),
               let executable=Bundle(url:url)?.executableURL { return executable }
        }
        return nil
    }
    func open() {
        guard let address=address else { return }
        guard let executable=browser else {
            fail("Keep the Runtime folder alongside HoldMyHand or install Chrome or Edge.")
        }
        let data=FileManager.default.urls(for:.applicationSupportDirectory,in:.userDomainMask)[0]
        // Keep the first review's profile across the application rename.
        let profile=data.appendingPathComponent("Hold My Hand/Paris Review",isDirectory:true)
        let child=Process()
        child.executableURL=executable
        child.arguments=["--no-first-run","--no-default-browser-check","--user-data-dir="+profile.path,
                         "--app="+address]
        let owner = process==nil
        if owner {
            process=child
            child.terminationHandler={ _ in DispatchQueue.main.async { NSApp.terminate(nil) } }
        }
        do { try child.run() } catch { fail(error.localizedDescription) }
    }
    func listen(_ port:NWEndpoint.Port) {
        do {
            let params=NWParameters.tcp
            params.requiredLocalEndpoint = .hostPort(host:NWEndpoint.Host(local),port:port)
            let listener=try NWListener(using:params)
            server=listener
            listener.stateUpdateHandler={ [weak listener] state in
                switch state {
                case .ready:
                    guard let bound=listener?.port else { return }
                    let url="http://\(local):\(bound.rawValue)\(prefix)?scene=australia&preload=audio"
                    if serveOnly { FileHandle.standardOutput.write(Data((url+"\n").utf8)) }
                    else { DispatchQueue.main.async { self.address=url; self.open() } }
                case .failed(let error):
                    listener?.cancel()
                    DispatchQueue.main.async {
                        if port != .any { self.listen(.any) }
                        else { fail(error.localizedDescription) }
                    }
                default: break
                }
            }
            listener.newConnectionHandler={ [weak listener] socket in
                guard let bound=listener?.port else { socket.cancel(); return }
                socket.start(queue:queue)
                receive(socket,local+":"+String(bound.rawValue))
            }
            listener.start(queue:queue)
        } catch { fail(error.localizedDescription) }
    }
    func applicationShouldHandleReopen(_ sender:NSApplication,hasVisibleWindows:Bool) -> Bool {
        open()
        return true
    }
    func applicationWillTerminate(_ note:Notification) {
        server?.cancel()
        if let child=process,child.isRunning { child.terminate() }
    }
}

let session=Session()
// Keep the save origin stable. The development server uses the preceding port.
session.listen(serveOnly ? .any : NWEndpoint.Port(rawValue:preview.port)!)
if serveOnly { dispatchMain() }
let app=NSApplication.shared
app.delegate=session
let menu=NSMenu()
let root=menu.addItem(withTitle:"HoldMyHand",action:nil,keyEquivalent:"")
let item=NSMenu()
item.addItem(withTitle:"Quit HoldMyHand",action:#selector(NSApplication.terminate(_:)),keyEquivalent:"q")
root.submenu=item
app.mainMenu=menu
app.run()
