// Desktop identity. Write the Windows boot artwork and a complete ICO family.
'use strict'
const { createCanvas, GlobalFonts } = require('@napi-rs/canvas')
const fs = require('node:fs')
const path = require('node:path')
const [work,project,flag] = process.argv.slice(2)
if(!work||!project) throw Error('Usage: node Marque.cjs WORK PROJECT')
for(const [file,face] of [['BarlowCondensed-SemiBold','Barlow'],['IBMPlexMono-Medium','Plex']]){
    if(!GlobalFonts.registerFromPath(path.join(work,'Fonts',file+'.ttf'),face)) throw Error(file)
}
function emit(folder,name,bytes) {
    fs.mkdirSync(folder,{recursive:true})
    const dest=path.join(folder,name)
    if (!fs.existsSync(dest)) fs.writeFileSync(dest,bytes,{flag:'wx'})
    else if (!fs.readFileSync(dest).equals(bytes) && flag==='--rebuild') fs.writeFileSync(dest,bytes)
    if (!fs.readFileSync(dest).equals(bytes)) throw Error('Review '+name)
    console.log(name,bytes.length)
}
const ink='#0f1c1e',cream='#fff0ce',amber='#ffb044',rust='#c24c2d'
function emblem(c,x,y,side,color,rings=7) {
    c.save()
    c.translate(x,y)
    c.scale(side,side)
    c.strokeStyle=color
    c.lineWidth=rings<4?.142:.069
    for(let i=0;i<rings;i++) {
        c.beginPath()
        c.arc(0,0,.24+i*(.756/(rings-1)),.67,Math.PI*2-.67)
        c.stroke()
    }
    c.lineWidth=rings<4?.135:.081
    c.beginPath();c.moveTo(.04,0);c.lineTo(1.055,0);c.stroke()
    c.restore()
}
function branding(side) {
    const canvas=createCanvas(side,side), c=canvas.getContext('2d')
    const r=side*.09
    c.fillStyle=ink
    c.beginPath()
    c.moveTo(r,0);c.lineTo(side-r,0);c.lineTo(side,r);c.lineTo(side,side-r)
    c.lineTo(side-r,side);c.lineTo(r,side);c.lineTo(0,side-r);c.lineTo(0,r)
    c.closePath();c.fill()
    emblem(c,side*.5,side*.5,side*.414,amber,side<41?3:7)
    return canvas
}
function boot() {
    const canvas=createCanvas(960,432),c=canvas.getContext('2d')
    const bar=(x,y,w,h,tone)=>{c.fillStyle=tone;c.fillRect(x,y,w,h)}
    const word=(s,x,y,face,size,tone)=>{
        c.font=size+'px '+face;c.fillStyle=tone;c.fillText(s,x,y)
    }
    bar(0,0,960,432,ink)
    const sun=c.createRadialGradient(823,198,16,823,198,355)
    sun.addColorStop(0,'#8e3721');sun.addColorStop(1,ink)
    bar(0,0,960,432,sun)
    c.save()
    c.beginPath();c.arc(779,218,162,0,Math.PI*2);c.clip()
    for(let n=0;n<40;n++) {
        const y=54+n*8.3
        bar(611,y,334,2+n*.095,n<22?amber:rust)
    }
    c.restore()
    c.strokeStyle=cream;c.lineWidth=1.5
    for(let n=0;n<9;n++) {
        c.beginPath();c.arc(779,218,178+n*13,.88,Math.PI*2-.88);c.stroke()
    }
    bar(556,217,404,2,cream)
    bar(778,26,2,383,cream)
    bar(778,203,2,33,ink)
    bar(765,217,28,2,ink)
    emblem(c,72,70,23,cream)
    word('GALÉRIA SLNOVRAT',114,76,'Plex',19,cream)
    word('PROTISVIT',44,253,'Barlow',114,cream)
    word('V–6     /     1986     /     06',54,298,'Plex',17,amber)
    for(let n=0;n<=36;n++) bar(54+n*11.5,367,n%6?1:2,n%6?7:16,cream)
    return canvas
}
// Uncompressed 32-bit Windows DIB, BGRA scanlines, mask required for ICO.
function bitmap(canvas,icon=false) {
    const {width:w,height:h}=canvas
    const src=canvas.getContext('2d').getImageData(0,0,w,h).data
    const mask=Math.ceil(w/32)*4
    const out=Buffer.alloc(40+w*h*4+(icon?mask*h:0))
    out.writeUInt32LE(40,0);out.writeInt32LE(w,4);out.writeInt32LE(h*(icon?2:1),8)
    out.writeUInt16LE(1,12);out.writeUInt16LE(32,14);out.writeUInt32LE(w*h*4,20)
    for(let j=0;j<h;j++) for(let i=0;i<w;i++) {
        const a=((h-1-j)*w+i)*4,b=40+(j*w+i)*4
        out[b]=src[a+2];out[b+1]=src[a+1];out[b+2]=src[a];out[b+3]=src[a+3]
        if(icon&&src[a+3]===0) out[40+w*h*4+j*mask+(i>>3)]|=128>>(i%8)
    }
    return out
}
const sizes=[16,24,32,48,64,128,256],data=[]
const header=Buffer.alloc(6+16*sizes.length)
header.writeUInt16LE(1,2);header.writeUInt16LE(sizes.length,4)
let pos=header.length
for(const [i,n] of sizes.entries()) {
    const logo=branding(n)
    const dib=bitmap(logo,true),at=6+i*16
    if(n===256) emit(path.join(work,'Identity'),'Mark.png',logo.toBuffer('image/png'))
    header[at]=header[at+1]=n%256
    header.writeUInt16LE(1,at+4);header.writeUInt16LE(32,at+6)
    header.writeUInt32LE(dib.length,at+8);header.writeUInt32LE(pos,at+12)
    data.push(dib);pos+=dib.length
}
emit(path.join(project,'Build/Windows'),'Application.ico',Buffer.concat([header,...data]))
const card=boot(),file=Buffer.alloc(14),dib=bitmap(card)
file.write('BM');file.writeUInt32LE(dib.length+14,2);file.writeUInt32LE(54,10)
emit(path.join(project,'Content/Splash'),'Splash.bmp',Buffer.concat([file,dib]))
emit(path.join(work,'Identity'),'Boot.png',card.toBuffer('image/png'))
