// The two original links from the game menu, shared by the review and release icons.
import { PNG } from "pngjs";
import { read } from "./metrics.mjs";
const {palette}=read("lettering");
const rgb=k=>Buffer.from(palette[k].slice(0,6),"hex");
const ink=rgb("ink"),gold=rgb("gold"),paper=rgb("paper");
const angle=38*Math.PI/180;
const link=(x,y)=>Math.abs(Math.hypot(Math.max(0,Math.abs(x*Math.cos(angle)-y*Math.sin(angle))-7.5),
  x*Math.sin(angle)+y*Math.cos(angle))-7)-2;
export function icon(w) {
  const image=new PNG({width:w,height:w});
  const px=64/w;
  const cover=d=>Math.min(1,Math.max(0,.5-d/px));
  for(let i=0;i<w*w;++i) {
    const x=(i%w+.5)*px-32,y=(Math.floor(i/w)+.5)*px-32;
    const a=cover(link(x+10,y)),b=cover(link(x-10,y));
    const edge=Math.hypot(Math.max(0,Math.abs(x)-16),Math.max(0,Math.abs(y)-16))-12;
    for(let k=0;k<3;++k) {
      const under=ink[k]*(1-a)+gold[k]*a;
      image.data[4*i+k]=Math.round(under*(1-b)+paper[k]*b);
    }
    image.data[4*i+3]=Math.round(255*cover(edge));
  }
  return PNG.sync.write(image);
}
