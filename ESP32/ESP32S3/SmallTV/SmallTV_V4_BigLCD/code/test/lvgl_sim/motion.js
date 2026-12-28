// Encode only the simulated panel readback. No interpolation or postprocessing.
const fs = require("node:fs");
const sharp = require("sharp");
async function exportDemo() {
    const src=fs.readFileSync(".pio/motion.raw");
    const frames=src.length/(320*240*2);
    const rgb=Buffer.alloc(src.length/2*3);
    for(let i=0,p=0;i<src.length;i+=2) {
        let c=src.readUInt16BE(i);
        rgb[p++]=(c>>11)*255/31;
        rgb[p++]=((c>>5)&63)*255/63;
        rgb[p++]=(c&31)*255/31;
    }
    const file=".pio/previews/motion.gif";
    await sharp(rgb,{raw:{width:320,height:240*frames,channels:3,pageHeight:240}})
        .gif({delay:Array(frames).fill(40),loop:0,effort:4,dither:0.4,interFrameMaxError:4}).toFile(file);
    const meta=await sharp(file,{animated:true}).metadata();
    if(meta.pageHeight!==240 || meta.width!==320 || meta.pages<2)throw Error("bad frame size");
    console.log(meta.width,meta.pageHeight,meta.pages,meta.delay.reduce((a,b)=>a+b,0),"ms");
}
exportDemo().catch(error=>{console.error(error);process.exitCode=1;});
