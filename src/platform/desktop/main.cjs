const {app,BrowserWindow,Menu,net,protocol,session}=require("electron");
const {join}=require("node:path");
const {pathToFileURL}=require("node:url");
const {scheme,home,resource}=require("./files.cjs");
const {name,version}=require("./package.json");
const {width,height,files}=require("./player.json");
const allowed=new Set(files);
const site=join(process.resourcesPath,"site");
const policy=["default-src 'self'","script-src 'self' 'wasm-unsafe-eval'","style-src 'self' 'unsafe-inline'",
  "img-src 'self' data:","worker-src 'self'","object-src 'none'","base-uri 'none'","frame-src 'none'"].join("; ");
app.setName(name);
protocol.registerSchemesAsPrivileged([{scheme,privileges:{
  standard:true,secure:true,supportFetchAPI:true,corsEnabled:true,stream:true
}}]);

async function serve(request) {
  const file=resource(request.url,allowed);
  if(!file || request.method!=="GET") return new Response(null,{status:404});
  const data=await net.fetch(pathToFileURL(join(site,file)).href);
  const headers=new Headers(data.headers);
  headers.set("Content-Security-Policy",policy);
  headers.set("X-Content-Type-Options","nosniff");
  if(file.endsWith(".wasm")) headers.set("Content-Type","application/wasm");
  if(file.endsWith(".js")) headers.set("Content-Type","text/javascript");
  return new Response(data.body,{status:data.status,headers});
}

function launch(){
  const view=new BrowserWindow({width,height,useContentSize:true,show:false,
    title:name,backgroundColor:"#152939",icon:join(__dirname,"icon.png"),
    webPreferences:{sandbox:true,contextIsolation:true,nodeIntegration:false,webSecurity:true,webviewTag:false}});
  view.webContents.setWindowOpenHandler(()=>({action:"deny"}));
  view.webContents.on("will-navigate",(event,url)=>{
    if(resource(url,allowed)!=="index.html") event.preventDefault();
  });
  view.webContents.on("will-redirect",event=>event.preventDefault());
  view.webContents.on("page-title-updated",event=>event.preventDefault());
  view.once("ready-to-show",()=>view.show());
  view.loadURL(home);
}
app.whenReady().then(()=>{
  const s=session.defaultSession;
  s.setPermissionRequestHandler((_view,_name,respond)=>respond(false));
  s.setPermissionCheckHandler(()=>false);
  s.on("will-download",event=>event.preventDefault());
  s.webRequest.onBeforeRequest({urls:["http://*/*","https://*/*","ws://*/*","wss://*/*"]},
    (_request,answer)=>answer({cancel:true}));
  protocol.handle(scheme,serve);
  const mac=process.platform==="darwin";
  const title=name+" "+version;
  Menu.setApplicationMenu(Menu.buildFromTemplate([
    {label:name,submenu:[{label:title,enabled:false},...(mac?[{role:"hide"},{role:"hideOthers"}]:[]),{role:"quit"}]},
    {label:"View",submenu:[{role:"togglefullscreen"},{role:"minimize"}]}
  ]));
  launch();
  app.on("activate",()=>{if(!BrowserWindow.getAllWindows().length)launch()});
});
app.on("window-all-closed",()=>{if(process.platform!=="darwin") app.quit()});
