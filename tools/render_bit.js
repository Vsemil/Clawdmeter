#!/usr/bin/env node
// Pack the original transparent 4 x 3 sheets into a shared indexed atlas.
// Requires ImageMagick 7. Run from the repo root, optionally --preview DIR.
'use strict';

const {execFileSync} = require('node:child_process');
const fs = require('node:fs');
const path = require('node:path');
const root = path.join(__dirname, '..');
const magick = (...args) => execFileSync('magick', args, {maxBuffer: 8 * 1024 * 1024});
const scale = 8, w = 24 * scale, h = 16 * scale;
const cell = 362;
// Centre, ground line and optional crop height. Anchor the laptop by its
// base rather than the leaning character. Leave headroom for the hat.
const sheets = {
  poses: [
    ['Idle',191,312], ['Blink',184,312], ['Left',174,312], ['Right',175,312],
    ['Busy',191,300], ['Think',185,293], ['Alert',176,301], ['Joy',177,299],
    ['Wave',193,274], ['Sleep',183,264], ['Limit',181,265], ['Step',174,273],
  ],
  motions: [
    ['Crouch',187,314], ['Spring',175,321,298], ['Leap',172,298], ['Land',174,313],
    ['Spot',182,303], ['Catch',178,302], ['Stars',170,306], ['Wink',162,306],
    ['Laptop',182,299,288], ['Type',180,299,288], ['Solved',181,299,288], ['Doze',181,299,288],
  ],
  encores: [
    ['Listen',186,326], ['RockLeft',178,324], ['Nod',170,327], ['RockRight',174,324],
    ['Bubble',185,289], ['Breathe',183,288], ['Dream',174,287], ['Pop',177,287],
    ['Hat',186,307,336], ['Hide',179,306,336], ['Wizard',174,305,336], ['Magic',173,304,336],
  ],
};
const poses = Object.values(sheets).flat();
// The seat and the desktop Overview use the same exposure sheet. A number
// after a pose holds it for that many tenths of a second (default one).
const star = 'Right:4 Spot:5 Catch:3 Land Stars:6 Joy:3 Wink:4';
const trick = 'Think:4 Hat:4 Hide:3 Hat:2 Hide:4 Wizard:4 Magic:6 Wizard:3 Hide:2 Crouch Land Wink:4';
const groove = 'Listen:5 RockLeft:3 Nod:2 RockRight:3 Nod:2 RockLeft:3 Nod:2 RockRight:3 Listen:4';
const type = 'Laptop:4 Type:2 Laptop:2 Type:3 Laptop:5 Type:2 Laptop:2 Type:3 Laptop:3 Solved:5 Laptop:3';
const bubble = 'Bubble:4 Breathe:4 Dream:7 Breathe:4 Bubble:4';
const clips = {
  Rest: [
    'Idle:15 Blink Idle:8', star, 'Idle:22 Left:5 Blink Idle:6 Blink Idle:18',
    trick, 'Idle:19 Right:7 Idle:9 Blink Idle:17',
    'Land:2 Sleep:7', bubble, 'Breathe:3 Dream:5 Pop:3 Blink Land:2 Idle:12',
    'Think:5 Idle:11', groove, 'Land:2 Idle:8 Blink Idle:12',
  ],
  Work: [
    'Think:4 Busy:3', type, 'Busy:4 Think:6 Blink Busy:4',
    'Laptop:6 Type:3 Laptop:3 Doze:5 Type:2 Laptop:4 Solved:6',
    'Land:2 Wink:4 Busy:6', type, 'Joy:4 Land:2', groove, 'Busy:4 Blink',
  ],
  Nap: ['Sleep:14', bubble, 'Sleep:9', bubble, 'Sleep:6'],
  Focus: [type, 'Laptop:4 Type:3 Laptop:2 Type:3 Laptop:4 Doze:6 Laptop:3 Solved:6'],
  Dance: [groove, 'Nod:2 RockLeft:4 Nod:2 RockRight:4 Nod:2 Listen:3'],
  Conjure: [trick, 'Idle:5', star, 'Idle:5'],
  Stargaze: ['Idle:5 Think:4', star, 'Right:4 Blink Idle:6 Left:4 Blink'],
  Drift: [bubble, 'Breathe:3 Dream:6 Pop:3 Blink Land:3 Sleep:5'],
};
const signed = n => (n >= 0 ? '+' : '')+n;
const frames = Object.entries(sheets).flatMap(([sheet, entries]) => {
  const source = path.join(root, 'assets/bit', sheet+'.png');
  if (magick('identify', '-format', '%wx%h', source).toString() !== '1448x1086')
    throw Error('Expected a 4 x 3 Bit source sheet: '+sheet);
  return entries.map(([,cx,foot,height=276], i) => {
    // The tip of the hat extends into the preceding row's bottom gutter.
    const offset = sheet === 'encores' && i >= 8 ? 24 : 0;
    const x = (i % 4) * cell, y = Math.floor(i / 4) * cell - offset;
    const width = height * 3 / 2;
    return magick(source, '-crop', cell+'x'+cell+'+'+x+'+'+y, '+repage',
      '-background', 'none', '-gravity', 'NorthWest',
      '-extent', width+'x'+height+signed(cx-Math.floor(width/2))+signed(foot+offset-height+8),
      '-resize', w+'x'+h+'!', '-depth', '8', 'rgba:-');
  });
});

// Weighted median cut in premultiplied RGBA. Keep the edges translucent
// and share one palette so a colour cannot change between expressions.
const hist = new Map();
const keys = frames.map(rgba => {
  const pixels = [];
  for (let i=0; i<rgba.length; i+=4) {
    const a = rgba[i+3];
    if (a < 18) { pixels.push(null); continue; }
    const alpha = a >= 240 ? 255 : a;
    const r = rgba[i], g = rgba[i+1], b = rgba[i+2];
    const key = ((alpha>>3)<<18) | ((r>>2)<<12) | ((g>>2)<<6) | (b>>2);
    if (!hist.has(key)) hist.set(key, {n:0, v:[r*alpha/255,g*alpha/255,b*alpha/255,alpha]});
    const p = hist.get(key);
    p.n++;
    pixels.push(p);
  }
  if (pixels.length !== w * h) throw Error('Invalid frame size');
  return pixels;
});

function box(colors) {
  let total=0, axis=0, span=0;
  const min=[255,255,255,255], max=[0,0,0,0];
  for (const {n,v} of colors) {
    total += n;
    for (let k=0;k<4;k++) {
      min[k] = Math.min(min[k],v[k]);
      max[k] = Math.max(max[k],v[k]);
    }
  }
  for (let k=0;k<4;k++) {
    if (max[k]-min[k] > span) { axis=k; span=max[k]-min[k]; }
  }
  return {colors,total,axis,priority:span*Math.pow(total,0.28)};
}

// Keep opaque colours separate. A dark background must never bleed
// through the eyes or change the shading on the body.
const colors = [...hist.values()];
const boxes = [box(colors.filter(p => p.v[3] === 255)), box(colors.filter(p => p.v[3] < 255))];
while (boxes.length < 255) {
  boxes.sort((a,b) => a.priority-b.priority);
  const {colors,total,axis} = boxes.pop();
  colors.sort((a,b) => a.v[axis]-b.v[axis]);
  let split=0, count=0;
  while (count < total/2 && split < colors.length-1) count += colors[split++].n;
  boxes.push(box(colors.slice(0,split)), box(colors.slice(split)));
}
const palette = [0];
for (const {colors,total} of boxes) {
  const sum = [0,0,0,0];
  for (const p of colors) {
    p.index = palette.length;
    for (let k=0;k<4;k++) sum[k] += p.v[k]*p.n;
  }
  const [r,g,b] = sum.map(c => Math.round(c*255/sum[3]));
  const a = Math.round(sum[3]/total);
  palette.push(((a<<24) | (r<<16) | (g<<8) | b) >>> 0);
}

const lines = ['#pragma once', '#include <stdint.h>', '',
  '// Generated by node tools/render_bit.js. One byte per pixel, straight ARGB palette.',
  'namespace bit {', 'constexpr int ArtW = '+w+', ArtH = '+h+';',
  'constexpr uint32_t palette[] = {'];
for (let i=0; i<palette.length; i+=8)
  lines.push('    '+palette.slice(i,i+8).map(n=>'0x'+n.toString(16).padStart(8,'0')).join(',')+',');
lines.push('};');
for (const [i, frame] of keys.entries()) {
  const pixels = frame.map(c => c ? c.index : 0);
  // Store the occupied rectangle only. Its coordinates in the common
  // canvas keep the pose on its baseline at every display size.
  let l=w, r=-1, t=h, b=-1;
  pixels.forEach((value,k) => {
    if (!value) return;
    const x=k%w, y=Math.floor(k/w);
    l=Math.min(l,x); r=Math.max(r,x); t=Math.min(t,y); b=Math.max(b,y);
  });
  if (r<l || b<t || l===0 || r===w-1 || t===0 || b===h-1)
    throw Error('Missing or clipped pose: '+poses[i][0]+' '+[l,r,t,b]);
  lines.push('constexpr uint8_t '+poses[i][0]+'[] = {', '    '+[l,t,r-l+1,b-t+1].join(',')+',');
  for (let row=t;row<=b;row++) lines.push('    '+pixels.slice(row*w+l,row*w+r+1).join(',')+',');
  lines.push('};');
  if (process.argv[2] === '--preview') {
    const folder = process.argv[3];
    fs.mkdirSync(folder, {recursive:true});
    const rgba = Buffer.from(pixels.flatMap(p => {
      const n = palette[p];
      return [n>>16, n>>8, n, n>>>24];
    }));
    execFileSync('magick', ['-size', w+'x'+h, '-depth','8', 'rgba:-', path.join(folder, poses[i][0]+'.png')], {input:rgba});
  }
}
const names = poses.map(p=>p[0]);
lines.push('constexpr const uint8_t* frames[] = {', '    '+names.join(', '), '};');
for (const [i,name] of names.entries())
  lines.push('static_assert((int)Pose::'+name+' == '+i+', "Bit pose order");');
for (const [clip, parts] of Object.entries(clips)) {
  const ticks = parts.join(' ').split(/\s+/).flatMap(entry => {
    const [name, hold='1'] = entry.split(':');
    const index = names.indexOf(name);
    if (index < 0 || !/^[1-9]\d*$/.test(hold)) throw Error('Invalid pose or duration: '+entry);
    return Array(Number(hold)).fill(index);
  });
  lines.push('constexpr uint8_t '+clip+'[] = {');
  for (let i=0;i<ticks.length;i+=40) lines.push('    '+ticks.slice(i,i+40).join(',')+',');
  lines.push('};');
}
lines.push('}', '');
fs.writeFileSync(path.join(root, 'firmware/src/bit_art.h'), lines.join('\n'));
