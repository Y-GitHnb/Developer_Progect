// Run from code/ with node and sharp. The exported RGB565A8 pixels are
// checked in so PlatformIO and the simulator consume exactly the same art.
const fs = require("node:fs");
const sharp = require("sharp");
const { strict: assert } = require("node:assert");
const file = "src/Display/assets/home_assets.bin";
const width = 40, height = 40, slot = 2 * width * height * 3;
const start = 320 * 240 * 2 * 3 + 2 * 68 * 68 * 3;
const source = "img/bedtime-source.png";

async function compile() {
    const home = fs.readFileSync(file);
    const meta = await sharp(source).metadata();
    assert(meta.width===1254 && meta.height===1254 && meta.hasAlpha);
    assert(home.length===564540);
    const out = Buffer.from(home);
    out.fill(0, start, start+2*slot);
    for(let side=0;side<2;side++)for(let sleep=0;sleep<2;sleep++){
        const tile = await sharp(source).extract({left:side*627,top:sleep*627,width:627,height:627})
            .resize(width,height,{kernel:"lanczos3"}).sharpen({sigma:0.6,m1:0.4,m2:1.15}).raw().toBuffer();
        let offset=start+side*slot+sleep*width*height*3;
        for(let i=0;i<tile.length;i+=4){
            const alpha=tile[i+3];
            if(alpha>=12){
                const rgb=(tile[i]>>3)<<11 | (tile[i+1]>>2)<<5 | tile[i+2]>>3;
                out.writeUInt16BE(rgb,offset);
                out[offset+2]=alpha;
            }
            offset+=3;
        }
    }
    if(process.argv.includes("--check"))assert(out.equals(home),"bedtime atlas needs rebuilding");
    else if(!out.equals(home))fs.writeFileSync(file,out);
    console.log("Bedtime atlas: 2 characters x 2 poses, compact RGB565A8");
}
compile().catch(e=>{console.error(e);process.exitCode=1});

