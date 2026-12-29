// Render the embedded cursor resources from the two HTML studies during the build.
// Only the offline draw routines are used. No network, font, or runtime dependency.
const fs=require('node:fs'),path=require('node:path'),os=require('node:os'),proc=require('node:child_process')
const tmp=fs.mkdtempSync(path.join(os.tmpdir(),'CadenceArt-'))
function extract(name) {
 const html=fs.readFileSync(path.join(__dirname,'../Cadence-'+name+'.html'),'utf8')
 const cut=(a,b)=>html.slice(html.indexOf(a),html.indexOf(b,html.indexOf(a)))
 return cut('const specs=', 'const notes=')+cut('function path(', 'function backdrop(')
}
const page=`<!doctype html><canvas width="2816" height="2816"></canvas><script>
const {sin,cos,PI}=Math,$=()=>({value:1}),canvas=document.querySelector('canvas'),g=canvas.getContext('2d')
let time,gear,mix,hit=0
const normal=(()=>{${extract('AutoAttack')};return draw})()
const special=(()=>{${extract('Steel-Flame')};return draw})()
// Rows per profession: peace, combat ready, AA 1-3 and living target in weapon range.
for(let p=0;p<9;p++)for(let row=0;row<7;row++)for(let k=0;k<16;k++){
 const tileId=(row===6?54+p:p*6+row)*16+k,x=(tileId%32)*88,y=Math.floor(tileId/32)*88
 mix=row>0&&row!==5?1:0
 const phase=2*PI*k/16
 time=p===6?phase/6:.55*sin(phase)
 gear=mix*phase
 g.save();g.beginPath();g.rect(x+1,y+1,86,86);g.clip()
 const alt=p===1||p===6
 ;(alt?special:normal)(g,alt?(p===1?3:5):p,x+8,y+8,70,row===5?0:Math.min(3,Math.max(0,row-1)),true,row===5)
 // AA4 keeps the profession silhouette inside four moving jade facets.
 if(row===6){
  g.translate(x+41,y+42)
  g.rotate(.08*sin(phase))
  g.shadowColor='#18eeb5';g.shadowBlur=5
  for(let i=0;i<4;i++){
   g.rotate(PI/2)
   g.beginPath();g.moveTo(-9,-29);g.lineTo(0,-36-2*cos(phase));g.lineTo(9,-29);g.lineTo(0,-32);g.closePath()
   g.fillStyle='#bfffee';g.fill();g.strokeStyle='#36e5ae';g.stroke()
  }
 }
 g.restore()
 if(g.getImageData(x+7,y+7,12,12).data.every(v=>v===0))throw Error('Empty tile')
}
const tile=document.createElement('canvas'),ctx=tile.getContext('2d'),tiles=[]
tile.width=tile.height=88
for(let y=0;y<32;y++)for(let x=0;x<32;x++){
 if(y*32+x>=1008)break
 ctx.clearRect(0,0,88,88)
 ctx.drawImage(canvas,x*88,y*88,88,88,0,0,88,88)
 tiles.push(tile.toDataURL().split(',')[1])
}
document.body.textContent=canvas.toDataURL()+'|'+tiles.join('|')+'|'
</script>`
const pagePath=path.join(tmp,'render.html')
fs.writeFileSync(pagePath,page)
const edge=path.join(process.env['ProgramFiles(x86)'],'Microsoft/Edge/Application/msedge.exe')
const result=proc.execFileSync(edge,['--headless=new','--disable-gpu','--disable-background-networking','--no-first-run','--user-data-dir='+path.join(tmp,'profile'),'--dump-dom',require('node:url').pathToFileURL(pagePath).href],{windowsHide:true,encoding:'utf8',maxBuffer:32000000,timeout:90000})
const data=result.match(/<body>data:image\/png;base64,([A-Za-z0-9+/=]+)\|/)
if(!data)throw Error('Cursor rendering failed')
const png=Buffer.from(data[1],'base64')
if(png.readUInt32BE(16)!==2816||png.readUInt32BE(20)!==2816)throw Error('Incorrect size')
fs.writeFileSync(path.join(__dirname,'Cursors.png'),png)
console.log('Rendered 1008 cursor tiles',png.length)
const tiles=result.split('|').slice(1,1009)
if(tiles.length!==1008)throw Error('Incomplete sheet')
const index=Buffer.alloc(1009*4)
let offset=index.length
const blocks=tiles.map((data,i)=>{
 const png=Buffer.from(data,'base64')
 if(png.readUInt32BE(16)!==88)throw Error('Invalid tile')
 index.writeUInt32LE(offset,4*i)
 const bytes=Buffer.alloc(4+png.length+(4-png.length%4)%4)
 bytes.writeUInt16LE(8,0);bytes.writeUInt16LE(8,2)
 png.copy(bytes,4)
 offset+=bytes.length
 return bytes
})
index.writeUInt32LE(offset,1008*4)
fs.writeFileSync(path.join(__dirname,'Native.cursors'),Buffer.concat([index,...blocks]))
