// Encode only the LVGL panel readback; the simulator advances 40 ms per frame.
const fs = require("node:fs");
const sharp = require("sharp");

function pixels(src) {
    const rgb = Buffer.alloc(src.length * 3 / 2);
    for (let i = 0, p = 0; i < src.length; i += 2) {
        const c = src.readUInt16BE(i);
        rgb[p++] = (c >> 11) * 255 / 31;
        rgb[p++] = ((c >> 5) & 63) * 255 / 63;
        rgb[p++] = (c & 31) * 255 / 31;
    }
    return rgb;
}

async function scenes() {
    const frameSize = 320 * 240 * 3;
    const rgb = pixels(fs.readFileSync(".pio/day-scenes.raw"));
    if (rgb.length !== frameSize * 8) throw Error("Incomplete schedule preview");
    for (const [name, first, count] of [["countdown-roles", 0, 4], ["dingdang-day", 4, 4]]) {
        const layers = Array.from({length: count}, (_, i) => ({
            input: rgb.subarray((first+i)*frameSize, (first+i+1)*frameSize),
            raw: {width: 320, height: 240, channels: 3},
            left: (i%2)*326, top: Math.floor(i/2)*246
        }));
        await sharp({create: {width: 646, height: 486, channels: 3, background: "#192034"}})
            .composite(layers).png().toFile(".pio/previews/" + name + ".png");
    }
    // Exact panel crop without the cat or wand. Scale whole pixels only.
    const bed=pixels(fs.readFileSync(".pio/bedtime.raw"));
    const frames=13, width=106, height=58;
    if(bed.length!==frames*width*height*3)throw Error("Incomplete bedside animation");
    const zoom=await sharp(bed,{raw:{width,height:frames*height,channels:3}})
        .resize({width:width*5,kernel:"nearest"}).raw().toBuffer();
    await sharp(zoom,{raw:{width:width*5,height:frames*height*5,channels:3,pageHeight:height*5}})
        .gif({delay:Array(frames).fill(350),loop:0,dither:0,effort:5})
        .toFile(".pio/previews/bedtime-detail.gif");
}

// A 2x view of the lower half of the same panel. Keep nearest neighbours
// so motion and foot contacts remain visible at native pixel boundaries.
async function detail(rgb, frames, name) {
    const height=96, stride=320*3, rowSize=stride*2;
    const dst=Buffer.alloc(frames * height * 2 * rowSize);
    for(let n=0;n<frames;++n)for(let y=0;y<height;++y){
        const src=(n*240+108+y)*stride, row=(n*height+y)*2*rowSize;
        for(let x=0;x<stride;x+=3) for(let i=0;i<3;i++)
            dst[row+2*x+i]=dst[row+2*x+3+i]=rgb[src+x+i];
        dst.copy(dst,row+rowSize,row,row+rowSize);
    }
    await sharp(dst,{raw:{width:640,height:frames*height*2,channels:3,pageHeight:height*2}})
        .gif({delay:Array(frames).fill(40),loop:0,effort:5,dither:0.15})
        .toFile(".pio/previews/"+name+"-detail.gif");
}

async function film(kind) {
    const name = "kitten-" + kind;
    const src = fs.readFileSync(".pio/" + name + ".raw");
    const frames = src.length / (320 * 240 * 2);
    const rgb = pixels(src);
    if(kind!=="run") await detail(rgb,frames,name);
    const file = ".pio/previews/" + name + ".gif";
    await sharp(rgb, {raw: {width: 320, height: frames * 240, channels: 3, pageHeight: 240}})
        .gif({delay: Array(frames).fill(40), loop: 0, dither: 0.25, effort: 5, interFrameMaxError: 3})
        .toFile(file);
    const meta = await sharp(file, {animated: true}).metadata();
    const duration = meta.delay.reduce((a, b) => a + b, 0);
    if (meta.pageHeight !== 240 || meta.width !== 320 || meta.pages < 20 || duration !== frames * 40)
        throw Error("Invalid rendered preview " + file);
    console.log(file, meta.pages, "frames", duration, "ms");
}
scenes().then(() => film("walk")).then(() => film("run")).then(() => film("chase")).catch(e => {console.error(e);process.exitCode=1;});

