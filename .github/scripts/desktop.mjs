import assert from "node:assert/strict";
import {execFileSync as exec} from "node:child_process";
import {copyFileSync,existsSync,mkdirSync,mkdtempSync,readFileSync,writeFileSync} from "node:fs";
import {join,resolve,relative,sep} from "node:path";
import {packager} from "@electron/packager";
import {icon} from "../../tools/engine/icon.mjs";
import {filesAt,manifest,root,sha,title,version,zip} from "./production.mjs";

const {name,id,electron,runtimes}=manifest("data/desktop.json");
const {width,height}=manifest("data/stages.json").view;
const cache=resolve(process.env.HMH_ELECTRON_CACHE || join(root,"electron"));
const web=manifest(join(root,"web.json"));
const site=join(root,web.site);
assert.equal(web.edition.version,version);
assert.deepEqual(filesAt(site),web.rows,"Web payload has changed");
const targets={darwin:"macOS",linux:"Linux",win32:"Windows"};
const platform=process.argv[2] || process.platform;
assert(Object.hasOwn(targets,platform),"Expected darwin, linux or win32");
const target=targets[platform], mac=platform==="darwin";
if(mac) assert.equal(process.platform,"darwin","Build the universal bundle on macOS");
const stage=mkdtempSync(join(root,platform+"-"));
const src=join(stage,"shell");
mkdirSync(src);
mkdirSync(cache,{recursive:true});
const write=(file,data)=>writeFileSync(join(src,file),JSON.stringify(data)+"\n");
write("package.json",{name,version,main:"main.cjs",productName:name,private:true});
write("player.json",{width,height,files:web.rows.map(r=>r.path)});
for(const f of ["main.cjs","files.cjs"]) copyFileSync(join("src/platform/desktop",f),join(src,f));
writeFileSync(join(src,"icon.png"),icon(512));

// Verify official runtime archives before handing them to Packager.
for(const arch of mac?["arm64","x64"]:["x64"]){
  const key=platform+"-"+arch,filename="electron-v"+electron+"-"+key+".zip";
  const file=join(cache,filename);
  if(!existsSync(file)){
    const url="https://github.com/electron/electron/releases/download/v"+electron+"/"+filename;
    exec("curl",["--fail","--show-error","--silent","--location","--retry","3",url,"-o",file]);
  }
  assert.equal(sha(readFileSync(file)),runtimes[key],filename);
}

let badge;
if(mac) {
  const icons=join(stage,name+".iconset");
  mkdirSync(icons);
  for(const side of [16,32,128,256,512]) for(const scale of [1,2])
    writeFileSync(join(icons,"icon_"+side+"x"+side+(scale===2?"@2x":"")+".png"),icon(side*scale));
  badge=join(stage,name+".icns");
  exec("iconutil",["-c","icns",icons,"-o",badge]);
} else if(platform==="win32"){
  // ICO directory with PNG images at the standard Explorer and taskbar sizes.
  const sizes=[16,24,32,48,64,128,256];
  const images=sizes.map(icon);
  const header=Buffer.alloc(6+16*sizes.length);
  header.writeUInt16LE(1,2);
  header.writeUInt16LE(sizes.length,4);
  let offset=header.length;
  images.forEach((image,i)=>{
    const p=6+16*i;
    header[p]=header[p+1]=sizes[i]%256;
    header.writeUInt16LE(1,p+4); header.writeUInt16LE(32,p+6);
    header.writeUInt32LE(image.length,p+8); header.writeUInt32LE(offset,p+12);
    offset+=image.length;
  });
  badge=join(stage,name+".ico");
  writeFileSync(badge,Buffer.concat([header,...images]));
}
const [folder]=await packager({
  // Packager clears its temporary root. Parallel targets must never share it.
  dir:src, tmpdir:stage, out:join(stage,"package"), name, platform, arch:mac?"universal":"x64",
  appBundleId:id, appCategoryType:"public.app-category.arcade-games", executableName:name,
  appVersion:version, buildVersion:version, electronVersion:electron, electronZipDir:cache,
  asar:true,prune:false,icon:badge,extraResource:[site],
  win32metadata:{CompanyName:name,ProductName:name,FileDescription:"Hold My Hand: Chaos Run"}
});
const bundle=join(folder,name+".app");
const resources=mac?join(bundle,"Contents/Resources"):join(folder,"resources");
const binary=mac?join(bundle,"Contents/MacOS",name):join(folder,name+(platform==="win32"?".exe":""));
assert(existsSync(binary) && existsSync(join(resources,"app.asar")));
assert.deepEqual(filesAt(join(resources,"site")),web.rows,"Packaged files differ");
if(mac) {
  // Local RC signature only. No Developer ID credentials or upload to Apple.
  const slices=exec("lipo",["-archs",binary],{encoding:"utf8"}).trim().split(/\s+/).sort();
  assert.deepEqual(slices,["arm64","x86_64"]);
  assert.equal(sha(readFileSync(join(resources,"electron.icns"))),sha(readFileSync(badge)));
  exec("codesign",["--force","--deep","--sign","-","--timestamp=none",bundle],{stdio:"inherit"});
  exec("codesign",["--verify","--strict","--deep",bundle]);
}
for(const license of ["LICENSE","LICENSES.chromium.html"]) assert(existsSync(join(folder,license)),license);
zip(folder,target);
const path=f=>relative(root,f).split(sep).join("/");
const result={...web.edition,electron,platform,arch:mac?"universal":"x64",binary:path(binary),
  folder:path(folder),archive:title+target+".zip"};
writeFileSync(join(root,target+".json"),JSON.stringify(result,null,2)+"\n");
console.log(result);
