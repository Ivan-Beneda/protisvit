// Seamless microstructure for close-up housings. Independent worn enamel,
// brushed sheet, woven canvas and tanned leather. No runtime image synthesis.
'use strict'
const { createCanvas }=require('@napi-rs/canvas')
const fs=require('node:fs')
const path=require('node:path')
const [folder,rebuild]=process.argv.slice(2)
if(!folder) throw Error('Usage: node Finishes.cjs WORK [--rebuild]')
const N=512
function noise(x,y,a=1) {
    let v=Math.imul(x^33007,2347939)^Math.imul(y^540138,9910373)^Math.imul(a,4497241)
    v=Math.imul(v^(v>>>16),1287637291)
    return ((v^(v>>>11))>>>0)/4294967296
}
function mix(x,y,t) { return x+(y-x)*t }
function eased(t) { return t*t*(3-2*t) }
function field(x,y,s,t=s) {
    const u=x*s/N,v=y*t/N
    const a=Math.floor(u),b=Math.floor(v)
    const p=(a+1)%s,q=(b+1)%t
    const k=eased(u-a),j=eased(v-b)
    return mix(mix(noise(a,b,s),noise(p,b,s),k),mix(noise(a,q,s),noise(p,q,s),k),j)-.5
}
function pack(x) { return Math.min(255,Math.max(0,Math.round(x))) }
function save(label,pixels) {
    const c=createCanvas(N,N),ctx=c.getContext('2d')
    const data=ctx.createImageData(N,N)
    data.data.set(pixels)
    ctx.putImageData(data,0,0)
    const bytes=c.toBuffer('image/png')
    const to=path.join(folder,'Textures',label+'.png')
    if(fs.existsSync(to)) {
        if(fs.readFileSync(to).equals(bytes)) return
        if(rebuild!=='--rebuild') throw Error('Review '+label)
    }
    fs.mkdirSync(path.dirname(to),{recursive:true})
    fs.writeFileSync(to,bytes,{flag:rebuild==='--rebuild'?'w':'wx'})
    if (!fs.readFileSync(to).equals(bytes)) throw Error('Write mismatch')
}
function surface(label,style,scale) {
    const color=new Uint8Array(N*N*4)
    const normal=new Uint8Array(N*N*4)
    const mask=new Uint8Array(N*N*4)
    const h=new Float32Array(N*N)
    for(let i=0;i<N*N;i++) {
        const x=i%N,y=(i/N)|0,k=4*i
        const shade=style(x,y,noise(x,y)-.5,field(x,y,17),field(x,y,6))
        h[i]=shade[0]
        color[k]=color[k+1]=color[k+2]=pack(shade[1])
        mask[k]=pack(shade[3]);mask[k+1]=pack(shade[2]);mask[k+2]=0
        mask[k+3]=color[k+3]=255
    }
    for(let i=0;i<N*N;i++) {
        const x=i%N,y=(i/N)|0,k=4*i
        const u=(h[y*N+(x+N-1)%N]-h[y*N+(x+1)%N])*scale
        const v=(h[((y+1)%N)*N+x]-h[((y+N-1)%N)*N+x])*scale
        const z=127/Math.hypot(u,v,1)
        normal[k]=pack(128+u*z);normal[k+1]=pack(128+v*z)
        normal[k+2]=pack(128+z);normal[k+3]=255
    }
    save(label+'_Color',color);save(label+'_Mask',mask);save(label+'_Normal',normal)
    console.log(label)
}
surface('Hairline',(x,y,dust,a,b)=>{
    const stroke=field(x,y,12,512)*.8+field(x,y,6,211)*.3
    return [stroke+dust*.41,225+stroke*42+a*12+b*15,171+stroke*68+a*26+dust*25,249+stroke*12]
},.18)
surface('Stove',(x,y,dust,a,b)=>{
    const pit=field(x,y,66)*.42+field(x,y,244)+dust*.32
    const chip=pit<-.58 ? 1 : 0
    return [pit*.32-chip,227+pit*13+b*15-chip*82,179+pit*36+b*71+chip*66,248-chip*67]
},.28)
surface('Tanned',(x,y,dust,a,b)=>{
    let first=9,second=9
    for(let i=-1;i<2;i++) for(let j=-1;j<2;j++) {
        const ix=Math.floor(x/8)+i,iy=Math.floor(y/8)+j
        const d=Math.hypot(x/8-ix-noise((ix+64)%64,(iy+64)%64,6)+a*.37,
                          y/8-iy-noise((ix+64)%64,(iy+64)%64,12)+b*.41)
        if(d<first) { second=first;first=d }
        else if(d<second) second=d
    }
    const hide=Math.min(1,(second-first)*3.3)+dust*.23
    return [hide,182+hide*49+a*33,209-hide*41+a*57,183+hide*70]
},.49)
surface('Twill',(x,y,dust,a,b)=>{
    const t=Math.PI*.5
    const v=Math.sin(x*t)*.73+Math.cos(y*t)*.61+Math.sin((x+y)*t*.5)*.81+dust*.7
    return [v,202+v*22+a*24,219+v*9+b*13,217+v*19]
},.22)
