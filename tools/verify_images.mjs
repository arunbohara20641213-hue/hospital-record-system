// verify_images.mjs - Programmatic sanity checks for generated PNGs/GIFs.
import { readFileSync, readdirSync } from 'node:fs';
import { inflateSync } from 'node:zlib';
import { join, basename } from 'node:path';
import { fileURLToPath } from 'node:url';

const ROOT = join(dirname(fileURLToPath(import.meta.url)), '..', 'docs', 'images');
let fail = 0;

function dirname(p) {
  return p.replace(/[\\/][^\\/]*$/, '');
}

function crc32(buf) {
  const t = new Uint32Array(256);
  for (let n = 0; n < 256; n++) {
    let c = n;
    for (let k = 0; k < 8; k++) c = c & 1 ? 0xedb88320 ^ (c >>> 1) : c >>> 1;
    t[n] = c >>> 0;
  }
  let c = 0xffffffff;
  for (let i = 0; i < buf.length; i++) c = t[(c ^ buf[i]) & 0xff] ^ (c >>> 8);
  return (c ^ 0xffffffff) >>> 0;
}

function verifyPng(file) {
  const buf = readFileSync(file);
  const sig = Buffer.from([0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a]);
  if (!buf.subarray(0, 8).equals(sig)) throw new Error('bad signature');
  let o = 8;
  let width = 0, height = 0, idat = null;
  while (o < buf.length) {
    const len = buf.readUInt32BE(o);
    const type = buf.toString('ascii', o + 4, o + 8);
    const data = buf.subarray(o + 8, o + 8 + len);
    const crc = buf.readUInt32BE(o + 8 + len);
    const calc = crc32(buf.subarray(o + 4, o + 8 + len));
    if (crc !== calc) throw new Error('crc mismatch in ' + type);
    if (type === 'IHDR') {
      width = data.readUInt32BE(0);
      height = data.readUInt32BE(4);
    } else if (type === 'IDAT') {
      idat = idat ? Buffer.concat([idat, data]) : Buffer.from(data);
    }
    o += 12 + len;
  }
  if (!idat) throw new Error('no IDAT');
  const raw = inflateSync(idat);
  const expected = width * 4 * height + height; // +1 filter byte per row
  if (raw.length !== expected) throw new Error(`raw ${raw.length} != ${expected}`);
  // count non-background pixels
  let content = 0;
  for (let y = 0; y < height; y++) {
    const rowStart = y * (width * 4 + 1) + 1;
    for (let x = 0; x < width * 4; x += 4) {
      const r = raw[rowStart + x], g = raw[rowStart + x + 1], b = raw[rowStart + x + 2];
      if (!(r === 11 && g === 18 && b === 32)) content++;
    }
  }
  console.log(`PNG ok  ${basename(file)}  ${width}x${height}  contentPx=${content}`);
}

function verifyGif(file) {
  const buf = readFileSync(file);
  if (buf.toString('ascii', 0, 6) !== 'GIF89a') throw new Error('bad gif signature');
  const flags = buf[10];
  const paletteSize = 1 << ((flags & 0x07) + 1);
  let o = 13 + paletteSize * 3;

  function readBlock() {
    let out = [];
    for (;;) {
      const len = buf[o];
      o += 1;
      if (len === 0) break;
      for (let i = 0; i < len; i++) { out.push(buf[o]); o += 1; }
    }
    return out;
  }

  let images = 0;
  while (o < buf.length) {
    const b = buf[o];
    if (b === 0x3b) break;
    if (b === 0x21) {
      o += 2;             // 0x21 label
      readBlock();        // extension sub-blocks
      continue;
    }
    if (b === 0x2c) {
      images++;
      const left = buf.readUInt16LE(o + 1);
      const top = buf.readUInt16LE(o + 3);
      const w = buf.readUInt16LE(o + 5);
      const h = buf.readUInt16LE(o + 7);
      o += 10;
      const minCode = buf[o];
      o += 1;
      const data = readBlock();
      const indices = lzwDecode(minCode, data);
      if (indices.length !== w * h) {
        throw new Error(`frame ${images} decoded ${indices.length} != ${w * h} at (${left},${top})`);
      }
      continue;
    }
    o++;
  }
  if (images < 4) throw new Error('expected >= 4 image descriptors');
  console.log(`GIF ok  ${basename(file)}  frames=${images}  bytes=${buf.length}  (LZW decodes)`);
}

/* GIF LZW decoder (bit reader, LSB-first). */
function lzwDecode(minCodeSize, bytes) {
  const clear = 1 << minCodeSize;
  const eoi = clear + 1;
  let codeSize = minCodeSize + 1;
  let dictLimit = 1 << codeSize;

  const dict = [];
  for (let i = 0; i < clear; i++) dict.push([i]);
  let nextCode = eoi + 1;

  let bitPos = 0;
  function readCode() {
    let code = 0;
    for (let i = 0; i < codeSize; i++) {
      const byte = bytes[bitPos >> 3];
      const bit = (byte >> (bitPos & 7)) & 1;
      code |= bit << i;
      bitPos++;
    }
    return code;
  }

  const out = [];
  let prev = null;
  for (;;) {
    const code = readCode();
    if (code === eoi) break;
    if (code === clear) {
      dict.length = 0;
      for (let i = 0; i < clear; i++) dict.push([i]);
      nextCode = eoi + 1;
      codeSize = minCodeSize + 1;
      dictLimit = 1 << codeSize;
      prev = null;
      continue;
    }
    let entry;
    if (code < dict.length) {
      entry = dict[code];
    } else if (code === nextCode && prev) {
      entry = prev.concat(prev[0]);
    } else {
      throw new Error('invalid LZW code ' + code);
    }
    for (const v of entry) out.push(v);
    if (prev) {
      dict[nextCode] = prev.concat(entry[0]);
      nextCode++;
      if (nextCode === dictLimit && codeSize < 12) {
        codeSize++;
        dictLimit = 1 << codeSize;
      }
    }
    prev = entry;
  }
  return out;
}

for (const f of readdirSync(ROOT)) {
  try {
    if (f.endsWith('.png')) verifyPng(join(ROOT, f));
    if (f.endsWith('.gif')) verifyGif(join(ROOT, f));
  } catch (e) {
    fail++;
    console.log(`FAIL ${f}: ${e.message}`);
  }
}
process.exit(fail ? 1 : 0);