// Run with Node + sharp. Only rain.bin goes on the device.
// Original pose traced from the supplied sticker. Arm paths stay open at the shoulder.
const fs = require('node:fs')
const sharp = require('sharp')
process.chdir(__dirname)
const width = 96, height = 108, frames = 34
const delays = Array.from({length:frames}, (_,i)=>i%3===1 ? 40 : 30)
const palette = ['000000','684331','e4bd91','fffdfa','365c98','69b4ec','badff6','fff3df',
                 '935f3e','bf926a','956d56','bc9e8a','dccabe','f4d8b4','7299d4','b5cbee']
// One beat per pair of frames. The raised paw stays by the same eye.
// Head center, bounce, tilt, left/right foot x, ankle heights, tail tip x,
// paw direction. Coordinates are in a 166 x 166 design grid.
const steps = [
  [89, 0, 4, 34,129,157,157,157, 0],
  [85,-1, 3, 34,123,157,157,160, 0],
  [79,-2, 2, 33,115,157,154,152, 0],
  [73, 0, 1, 34,103,156,152,135, 0],
  [71, 3, 0, 35, 84,156,157,114, 0],
  [71, 4, 0, 35, 82,156,157,104, 0],
  [72, 1,-1, 35, 90,156,154, 80, 0],
  [74,-2,-3, 34,108,157,152, 28, 1],
  [76,-1,-4, 33,121,157,154, 14, 1],
  [80, 1,-4, 33,130,157,156,  5, 2],
  [86,-1,-3, 43,132,154,157, 18, 2],
  [92,-2,-2, 64,133,151,156, 39, 2],
  [96, 1,-1, 81,133,155,156, 62, 3],
  [97, 4, 0, 88,131,158,156, 83, 3],
  [96, 3, 1, 82,132,157,156, 96, 3],
  [94, 0, 2, 64,132,152,157,136, 2],
  [91,-1, 4, 45,132,153,157,149, 1]
]
// The hand flicks between two contours twice as fast as the hip swing.
const flick = [
  ['M21 105 Q2 100 6 85 C8 75 27 76 24 86 Q23 90 17 90 L29 90',
   'M21 105 Q8 101 0 89 C-7 80 7 75 13 83 Q19 90 29 90'],
  ['M22 103 C8 102 4 81 14 77 Q29 73 28 84 L20 88',
   'M23 101 Q13 90 10 85 C5 72 22 71 26 81 L30 89'],
  ['M24 96 C15 78 22 69 32 73 Q41 76 38 84 L31 85',
   'M24 92 Q19 77 22 73 Q39 66 42 87'],
  ['M26 93 Q29 69 42 75 Q49 79 40 88 L39 97',
   'M25 92 Q29 69 42 75 Q48 77 52 91 L40 93']
]
function pose(f) {
  const [cx,dy,tilt,l,r,ly,ry,tip,gesture] = steps[f>>1]
  const mid=(l+r)/2, dir=tip>mid?1:-1
  const arch=Math.min(ly,ry)-12
  const a=cx-43, b=cx+41
  return Buffer.from(`<svg xmlns="http://www.w3.org/2000/svg" width="384" height="432" viewBox="0 0 96 108">
    <g transform="translate(1 10) scale(.56)" stroke="#684331" stroke-width="5.7" stroke-linecap="round" stroke-linejoin="round">
      <g transform="translate(${tip} 144) scale(${dir*Math.min(1,Math.abs(tip-mid)/56)} 1)">
        <path fill="#e4bd91" d="M-60 -24 Q-25 -3 -4 -9 Q8 -2 -4 9 Q-25 12 -60 -5"/>
        <path d="M-5 0 h5"/>
      </g>
      <path fill="#fffdfa" d="M${a} 76 Q${a-1} 110 ${(a+l)/2} 132
        Q${l-6} ${ly+7} ${l+4} ${ly}
        Q${mid} ${arch-5} ${r-5} ${ry}
        Q${r+7} ${ry+6} ${(b+r)/2} 132 Q${b+1} 109 ${b} 75"/>
      <g transform="translate(${cx} ${dy}) rotate(${tilt} 0 70)">
        <path fill="#fffdfa" stroke="none" d="M-40 94 L-31 30 H28 L40 94 Z"/>
        <path fill="#e4bd91" stroke="none" d="M-67 57 L-46 34 Q-30 -5 -17 25 H22 Q54 -6 49 34 L67 61 L56 90 H39 C15 57 19 38 0 37 Q-17 33 -37 90 H-57 Z"/>
        <path fill="none" d="M-67 57 L-46 34 Q-30 -5 -17 25 H22 Q54 -6 49 34 L67 61
          M61 68 l4 6 M56 81 l3 9 H42 M-64 66 l-4 7 M-57 81 l-3 9 H-43"/>
        <path stroke="#365c98" stroke-width="8.5" d="M-20 49 v17 M19 49 v17"/>
        <path fill="#fffdfa" d="M-39 88 Q-29 68 -14 62 C-1 56 3 69 -5 72 Q-15 75 -23 101"/>
        <path fill="#fffdfa" d="${flick[gesture][f%2]}"/>
      </g>
    </g>
  </svg>`)
}
function rgb565(r,g,b) {
  return (Math.round(r*31/255)<<11)|(Math.round(g*63/255)<<5)|Math.round(b*31/255)
}
async function pack() {
  const png = await sharp('rain.png').png({palette:true,colours:16,dither:0}).toBuffer()
  const {data,info} = await sharp(png).removeAlpha().raw().toBuffer({resolveWithObject:true})
  if (info.width!==320 || info.height!==240) throw Error('Expected 320x240')
  const paper = [], indices = []
  for (let p=0; p<data.length; p+=3) {
    const c=rgb565(data[p],data[p+1],data[p+2])
    if (!paper.includes(c)) paper.push(c)
    indices.push(paper.indexOf(c))
  }
  if (paper.length>16) throw Error('Background palette overflow')
  while (paper.length<16) paper.push(0)
  const colors=palette.map(hex=>[...Buffer.from(hex,'hex')])
  const out=[]
  for (const c of [...paper,...colors.map(rgb=>rgb565(...rgb))]) out.push(c>>8,c&255)
  for (let i=0;i<indices.length;i+=2) out.push(16*indices[i]+indices[i+1])
  // 0 is transparent. Each run stores length-1 and a color in two nibbles.
  // Lengths 16..271 use one extension byte. Runs may cross row boundaries.
  let previous
  for (let f=0;f<frames;f++) {
    const img=await sharp(pose(f)).resize(width,height).ensureAlpha().raw().toBuffer()
    let pixels=[]
    for (let i=0;i<img.length;i+=4) {
      const a=img[i+3]/255
      if (a<.38) { pixels.push(0); continue }
      const rgb=[0,1,2].map(j=>a*img[i+j]+(1-a)*[247,239,224][j])
      let best=Infinity, index=0
      for(let k=1;k<colors.length;k++) {
        const error=colors[k].reduce((sum,c,j)=>sum+(c-rgb[j])**2,0)
        if(error<best) {best=error;index=k}
      }
      pixels.push(index)
    }
    if (pixels.length!==width*height) throw Error('Wrong frame size')
    // Even frames restore the entire local canvas, odd frames move only one paw.
    let x=0,y=0,w=width,h=height
    if (f%2) {
      let right=0,bottom=0
      x=width; y=height
      pixels.forEach((v,i)=>{
        if(v===previous[i]) return
        const u=i%width, v0=Math.floor(i/width)
        x=Math.min(x,u); y=Math.min(y,v0)
        right=Math.max(right,u); bottom=Math.max(bottom,v0)
      })
      w=right-x+1; h=bottom-y+1
      if(w<=0 || h<=0) throw Error('Duplicate pose')
      pixels=Array.from({length:w*h},(_,i)=>pixels[(y+Math.floor(i/w))*width+x+i%w])
    } else previous=pixels
    out.push(x,y,w,h)
    for(let i=0;i<pixels.length;) {
      let run=1
      while(run<271 && pixels[i+run]===pixels[i]) run++
      out.push((Math.min(run-1,15)<<4)|pixels[i])
      if(run>=16) out.push(run-16)
      i+=run
    }
  }
  fs.writeFileSync('../src/Clock/assets/rain.bin',Buffer.from(out))
  console.log(out.length,'bytes')
}
async function sticker() {
  fs.mkdirSync('../.pio/previews',{recursive:true})
  const pages = []
  for(let f=0;f<frames;f++) {
    pages.push(await sharp(pose(f)).resize(192,216).ensureAlpha().raw().toBuffer())
  }
  const raw = {width:192, height:216*frames, pageHeight:216, channels:4}
  await sharp(Buffer.concat(pages),{raw}).gif({delay:delays,loop:0,colours:64,dither:0}).toFile('../.pio/previews/raccoon-sticker.gif')
}
;(process.argv.includes('--sticker') ? sticker() : pack()).catch(e=>{console.error(e);process.exitCode=1})

