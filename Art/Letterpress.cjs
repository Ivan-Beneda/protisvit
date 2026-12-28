// Gallery signs, cyanotypes and a two-strike font atlas. This file runs offline.
'use strict'
const { createCanvas, GlobalFonts } = require('@napi-rs/canvas')
const fs = require('node:fs')
const path = require('node:path')
const [work, label] = process.argv.slice(2)
if (!work) throw Error('Usage: node Letterpress.cjs WORK [--rebuild]')
const target = path.join(work,'Textures')
const faces = ['Atkinson','Barlow','Plex']
for (const [i,f] of ['AtkinsonHyperlegible-Regular','BarlowCondensed-SemiBold','IBMPlexMono-Medium'].entries()) {
    if (!GlobalFonts.registerFromPath(path.join(work,'Fonts',f+'.ttf'),faces[i])) throw Error('Font '+f)
}
let seed=1125603
function random() {
    seed=(Math.imul(seed,1664525)+1013904223)>>>0
    return seed/4294967296
}
function write(file, content) {
    const data=Buffer.from(content)
    if (fs.existsSync(file)) {
        if (fs.readFileSync(file).equals(data)) return
        if (label!=='--rebuild') throw Error('Review '+path.basename(file))
    }
    fs.mkdirSync(path.dirname(file),{recursive:true})
    fs.writeFileSync(file,data,{flag:label==='--rebuild'?'w':'wx'})
    if (!fs.readFileSync(file).equals(data)) throw Error('Write mismatch')
}
function image(name,w,h,body) {
    const canvas=createCanvas(w,h)
    const ctx=canvas.getContext('2d')
    const draw={
        box(x,y,a,b,c) {ctx.fillStyle=c;ctx.fillRect(x,y,a,b)},
        text(s,x,y,size,face,col,align='left') {
            ctx.fillStyle=col; ctx.font=size+'px '+faces[face]
            ctx.textAlign=align;ctx.textBaseline='alphabetic'
            ctx.fillText(s,x,y)
        },
        line(x,y,a,b,width,c) {
            ctx.strokeStyle=c;ctx.lineWidth=width;ctx.beginPath()
            ctx.moveTo(x,y);ctx.lineTo(a,b);ctx.stroke()
        },
        disk(x,y,r,c,width=0) {
            ctx.beginPath();ctx.arc(x,y,r,0,Math.PI*2)
            if (width) {ctx.strokeStyle=c;ctx.lineWidth=width;ctx.stroke()}
            else {ctx.fillStyle=c;ctx.fill()}
        },
        poly(p,c) {
            ctx.fillStyle=c;ctx.beginPath()
            p.forEach(([x,y],i)=>i ? ctx.lineTo(x,y) : ctx.moveTo(x,y))
            ctx.closePath();ctx.fill()
        },
        grain(range=12) {
            const pixels=ctx.getImageData(0,0,w,h),v=pixels.data
            for (let i=0;i<v.length;i+=4) {
                const f=(random()+random()-1)*range
                v[i]+=f;v[i+1]+=f;v[i+2]+=f
            }
            ctx.putImageData(pixels,0,0)
        }
    }
    body(draw,ctx)
    write(path.join(target,name+'.png'),canvas.toBuffer('image/png'))
    console.log(name,w,h)
}

const letters=Array.from(new Set(Array.from({length:95},(_,i)=>String.fromCodePoint(i+32)).join('')+
    'áäčďéěíĺľňóôŕšťúůýžÁÄČĎÉĚÍĹĽŇÓÔŔŠŤÚŮÝŽôÖöüÜÄäñÑçÇß•·×°±—–…‘’“”„«»©®/→←↑↓'))
if (letters.length>198) throw Error('Atlas overflow')
const advances=[]
for (let face=0;face<faces.length;face++) {
    image(faces[face]+'_Type',2048,2048,(d,ctx)=>{
        const advance=[]
        for (const [size,cell,cols,base] of [[74,112,18,0],[32,56,36,1344]]) {
            for (const [i,c] of letters.entries()) {
                ctx.font=size+'px '+faces[face]
                const m=ctx.measureText(c)
                if (size===74) advance.push(Math.round(m.width*100))
                const x=(i%cols)*cell+cell*.125
                const y=Math.floor(i/cols)*cell+base+cell*.75
                d.text(c,x,y,size,face,'#ffffff')
            }
        }
        advances.push(advance)
    })
}
const definitions=['// Generated from Art/Letterpress.cjs. Advances expressed in hundredths of 74 px.',
    '#pragma once','#include <cstdint>','namespace V6::Type',
    '{','inline constexpr int Count='+letters.length+';',
    'inline constexpr std::uint16_t Codes[Count]={'+letters.map(c=>c.codePointAt(0)).join(',')+'};',
    'inline constexpr std::uint16_t Advance[3][Count]={',
    ...advances.map(row=>'  {'+row.join(',')+'},'),'};','}',''].join('\n')
write(path.join(work,'Glyphs.h'),definitions)

// Warm-white porcelain plate under the live temperature indicator.
const paper='#ecdfbc',black='#172329',red='#bc3619', gold='#c17c37'
image('Meter',512,256,(d,c)=>{
    d.box(0,0,512,256,paper)
    d.text('V–6',42,206,35,1,black)
    d.text('°C',469,206,37,2,black,'right')
    d.text('40',177,100,26,2,black,'center')
    d.text('60',256,81,26,2,black,'center')
    d.text('80',335,100,26,2,red,'center')
    d.text('20',98,157,25,2,black,'center')
    d.text('100',416,157,25,2,red,'center')
    c.beginPath();c.arc(256,246,218,-2.61,-.54)
    c.strokeStyle=black;c.lineWidth=3;c.stroke()
    c.beginPath();c.arc(256,246,221,-.93,-.53)
    c.strokeStyle=red;c.lineWidth=14;c.stroke()
    d.text('TERMOSTAT',256,160,29,1,black,'center')
    d.grain(16)
})
image('Nameplate',512,256,d=>{
    d.box(0,0,512,256,black)
    d.box(16,16,480,224,paper);d.box(20,20,472,216,black)
    d.text('V–6',36,161,144,1,paper)
    d.text('SÚSTAVA',226,82,37,2,paper);d.text('24 V',226,145,54,1,gold)
    d.text('OPTIKA   .   NR 00621   /   86',38,207,24,2,paper)
    d.grain(17)
})
image('Label',512,256,d=>{
    d.box(0,0,512,256,paper)
    d.text('ŠTÚDIA',25,93,76,1,black)
    d.text('STUDY  /  04',28,143,31,2,black)
    d.box(28,163,447,3,black)
    d.text('1981    BRONZ  /  BRONZE',27,211,28,2,black)
    d.grain(12)
})
for (let i=0;i<6;i++) {
    const number='0'+(i+1)
    image('Batch'+i,512,128,d=>{
        d.box(0,0,512,128,black)
        d.text('NF   86   /   '+number,256,83,42,2,paper,'center')
    })
    image('Film'+i,512,512,d=>{
        const pale=['#e3ce9d','#e2dfb6','#c7dfd1','#eddfa4','#a7d3de','#f0c983'][i]
        const base=['#263644','#20333c','#1d5050','#1b3c44','#273d4c','#51322c'][i]
        const tone=i%2?'#8aaba4':'#628789'
        d.box(0,0,512,512,pale);d.box(10,10,492,492,base)
        d.box(31,35,450,373,tone)
        d.disk(314,156,76,pale)
        d.poly([[31,236],[480,156],[480,406],[31,406]],base)
        for(let k=0;k<8;k++) {
            const x=42+k*57
            d.line(x,74,x,343,7,base)
            d.line(x,338,256+(x-256)*2,405,3,tone)
        }
        d.poly([[31,56],[481,76],[470,120],[31,94]],base)
        d.line(31,308,477,223,13,pale)
        for(let k=0;k<20;k++) {
            d.line(31+k*23,275-k*4,31+k*23,308-k*4,2,pale)
        }
        const x=170+i*32
        d.disk(x,277,17,pale)
        d.poly([[x-12,295],[x+10,295],[x+20,358],[x,358],[x-24,358]],pale)
        d.line(x+10,312,x+43,337,9,pale)
        d.line(x+10,357,x+9,390,8,pale)
        d.line(x-12,355,x-23,390,8,pale)
        if (i===5) d.disk(x+30,300,88,pale,4)
        d.text('SLNOVRAT',32,472,56,1,pale)
        d.text('86 / '+number,476,469,31,2,pale,'right')
        d.grain(49)
    })
    const words=['VSTUP','MOST','ZÁHRADA','DVOR','ARCHÍV','KUPOLA']
    const wordsEn=['ENTRY','BRIDGE','GARDEN','COURT','ARCHIVE','DOME']
    image('Banner'+i,512,1024,(d,c)=>{
        const col=['#c24324','#204541','#b56b28','#463e45','#163c4d','#9f3024'][i]
        d.box(0,0,512,1024,paper)
        d.box(0,0,19,1024,col)
        d.text('SLNOVRAT',50,97,76,1,black)
        d.text('GALÉRIA     /    1986',52,147,29,2,black)
        d.box(56,178,405,4,black)
        d.text(number,50,456,307,1,col)
        for (let j=0;j<20;j++) {
            const y=514+15*j
            const x=244+106*Math.sin(j*.24+i*.9)
            d.line(57,y,x-9,y,7,black)
            d.line(x+8,y,458,y,7,col)
        }
        d.text(words[i],52,903,79,1,black);d.text(wordsEn[i],55,964,43,2,col)
        d.grain(16)
    })
}

for (let i=0;i<4;i++) {
    image('Print'+i,512,768,(d,c)=>{
        const ink=['#992f1f','#14495b','#24544c','#111d25'][i]
        const shade=['#2a3739','#cc6524','#af591e','#ab361e'][i]
        d.box(0,0,512,768,paper)
        d.box(35,39,442,628,ink)
        c.save();c.beginPath();c.rect(35,39,442,628);c.clip()
        for (let n=0;n<21;n++) {
            const a=n*.16+i*.96
            d.disk(261+Math.sin(a)*114,364+Math.cos(a)*268,109+2.7*n,
                   n%5===0?shade:paper,n%5===0?8.7:3.3)
        }
        d.disk(181+31*i,403-i*48,83,shade)
        d.line(35,560-i*71,476,285-i*42,8,paper)
        c.restore()
        d.text('PROTISVIT',32,735,52,1,black)
        d.text('86 / 0'+(i+1),475,735,28,2,black,'right')
        d.grain(21)
    })
}

image('Masthead',2048,256,d=>{
    d.box(0,0,2048,256,black)
    d.text('G A L É R I A     S L N O V R A T',1024,176,145,1,paper,'center')
})
image('Entrance',1024,256,d=>{
    d.box(0,0,1024,256,black)
    d.text('PRECHOD',54,139,112,1,paper)
    d.text('PASSAGE',57,209,46,2,paper)
    d.line(721,130,926,130,12,gold)
    d.line(850,49,932,133,12,gold);d.line(850,206,932,125,12,gold)
})
image('Glass_Ink',512,512,(d,c)=>{
    const g=c.createRadialGradient(256,256,4,256,256,248)
    g.addColorStop(0,'rgba(255,255,255,1)')
    g.addColorStop(.14,'rgba(255,255,255,.62)')
    g.addColorStop(.46,'rgba(255,255,255,.14)')
    g.addColorStop(1,'rgba(255,255,255,0)')
    d.box(0,0,512,512,g)
})
image('Frame_Ink',1024,512,(d,c)=>{
    const g=c.createRadialGradient(512,256,91,512,256,555)
    g.addColorStop(0,'rgba(255,255,255,0)')
    g.addColorStop(.52,'rgba(255,255,255,.15)')
    g.addColorStop(.87,'rgba(255,255,255,.35)')
    g.addColorStop(1,'rgba(255,255,255,.95)')
    d.box(0,0,1024,512,g)
})
image('Shade_Ink',512,64,(d,c)=>{
    const g=c.createLinearGradient(0,0,512,0)
    g.addColorStop(0,'rgba(255,255,255,1)')
    g.addColorStop(.29,'rgba(255,255,255,.95)')
    g.addColorStop(.67,'rgba(255,255,255,.57)')
    g.addColorStop(1,'rgba(255,255,255,0)')
    d.box(0,0,512,64,g)
})

// Diffused optical mask for annotations on glass and polished stone.
// The soft shoulders keep a short label readable on both black and white.
image('Veil_Ink',512,256,(d,c)=>{
    const data=c.createImageData(512,256)
    for(let i=0;i<512*256;i++) {
        const x=(i%512)/255.5-1,y=(i>>9)/127.5-1
        const r=Math.hypot(x,y)
        const t=Math.min(1,Math.max(0,(r-.24)/.76))
        data.data[i*4]=data.data[i*4+1]=data.data[i*4+2]=255
        data.data[i*4+3]=Math.round(255*(1-t*t*(3-2*t)))
    }
    c.putImageData(data,0,0)
})

image('Gobo_Ink',1024,256,(d,c)=>{
    const data=c.createImageData(1024,256)
    const sm=t=>{t=Math.min(1,Math.max(0,t));return t*t*(3-2*t)}
    for(let i=0;i<1024*256;i++) {
        const x=(i%1024)/1023,y=(i>>10)/255
        data.data[i*4]=data.data[i*4+1]=data.data[i*4+2]=255
        data.data[i*4+3]=Math.round(255*sm(y/.82)*(1-sm((x-.26)/.74)))
    }
    c.putImageData(data,0,0)
})
