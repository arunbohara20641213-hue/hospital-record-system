// renderlib.mjs - Minimal terminal-text -> PNG / GIF renderer.
//
// Pure Node (no npm deps):
//   * embeds a public-domain 8x8 pixel font (IBM VGA derived, see
//     https://github.com/dhepper/font8x8)
//   * PNG encoding via node:zlib (RGBA, filter 0)
//   * GIF89a encoding with a standard LZW compressor
//
// Usage is via make_images.mjs (see tools/make_images.mjs).

import { deflateSync } from 'node:zlib';

/* ------------------------------------------------------------------ */
/* 8x8 pixel font (public domain, IBM-VGA-derived).                     */
/* Each glyph is 8 bytes stored as 16 hex chars (2 hex per row byte).   */
/* ------------------------------------------------------------------ */

// prettier-ignore
const F = {
  ' ': '0000000000000000', '!': '183c3c1818001800', '"': '3636000000000000',
  '#': '36367f367f363600', '$': '0c3e031e301f0c00', '%': '006333180c666300',
  '&': '1c361c6e3b336e00', "'": '0606030000000000', '(': '180c0606060c1800',
  ')': '060c1818180c0600', '*': '00663cff3c660000', '+': '000c0c3f0c0c0000',
  ',': '00000000000c0c06', '-': '0000003f00000000', '.': '00000000000c0c00',
  '/': '006030180c060300',
  '0': '3e6363636363633e', '1': '0c1c0c0c0c0c0c1e', '2': '3e636030180c067f',
  '3': '3e63603c6063633e', '4': '30383c36337f3030', '5': '7f03033f6063633e',
  '6': '1c06033f6363633e', '7': '7f636030180c0606', '8': '3e6363633e63633e',
  '9': '3e6363637e60601e', ':': '00000c0c000c0c00', ';': '00000c0c000c0c06',
  '<': '180c0603060c1800', '=': '00003f00003f0000', '>': '060c1830180c0600',
  '?': '1e3330180c000c00', '@': '3c666e6e0e663c00',
  'A': '1c366363637f636300', 'B': '3f66663e66663f00',
  'C': '1e33030303331e00', 'D': '3e63636363633e00',
  'E': '7f03031f03037f00', 'F': '7f03031f03030300',
  'G': '1e33030373331e00', 'H': '6363637f63636300',
  'I': '3f0c0c0c0c0c3f00', 'J': '7830303033331e00',
  'K': '63666c786c666300',
  'L': '0f06060646667f00', 'M': '63777f7f6b636300',
  'N': '63676f7b73636300', 'O': '1c36636363361c00',
  'P': '3f66663e06060f00', 'Q': '1e3333333b1e3800',
  'R': '3f66663e36666700', 'S': '1e33070e38331e00',
  'T': '3f2d0c0c0c0c1e00', 'U': '3333333333333f00',
  'V': '33333333331e0c00', 'W': '6363636b7f776300',
  'X': '6363361c1c366300', 'Y': '3333331e0c0c1e00',
  'Z': '7f6331184c667f00',
  '[': '1e06060606061e00', '\\': '03060c1830604000',
  ']': '1e18181818181e00', '^': '081c366300000000',
  '_': '00000000000000ff', '`': '0c0c180000000000',
  'a': '00001e303e336e00', 'b': '0706063e66663b00',
  'c': '00001e3303331e00', 'd': '38303e3333336e00',
  'e': '00001e333f031e00', 'f': '1c36060f06060f00',
  'g': '00006e33333e301f', 'h': '0706366e66666700',
  'i': '0c000e0c0c0c1e00', 'j': '300030303033331e',
  'k': '070666361e366700', 'l': '0e0c0c0c0c0c1e00',
  'm': '0000337f7f6b6300', 'n': '00001f3333333300',
  'o': '00001e3333331e00', 'p': '00003b66663e060f',
  'q': '00006e33333e3078', 'r': '00003b6e66060f00',
  's': '00003e031e301f00', 't': '080c3e0c0c2c1800',
  'u': '0000333333336e00', 'v': '00003333331e0c00',
  'w': '0000636b7f7f3600', 'x': '000063361c366300',
  'y': '00003333333e301f', 'z': '00003f190c263f00',
  '{': '380c0c070c0c3800', '|': '1818180018181800',
  '}': '070c0c380c0c0700', '~': '6e3b000000000000',
};

// prettier-ignore
const COLORS = {
  bg:    [11, 18, 32],
  fg:    [201, 212, 232],
  accent: [77, 216, 230],
  accentDim: [44, 58, 85],
  dim:   [93, 109, 140],
  ok:    [85, 217, 140],
  err:   [255, 107, 107],
  warn:  [255, 207, 92],
};

function glyphBytes(ch) {
  const h = F[ch];
  if (!h) return null;
  return Array.from({ length: 8 }, (_, r) => parseInt(h.substr(r * 2, 2), 16));
}

/* ------------------------------------------------------------------ */
/* Palette mapping (used both by PNG rows and the GIF color table).     */
/* ------------------------------------------------------------------ */

const PALETTE = [
  COLORS.bg, COLORS.fg, COLORS.accent, COLORS.accentDim,
  COLORS.dim, COLORS.ok, COLORS.err, COLORS.warn,
];

function nearestColor(r, g, b) {
  let best = 0;
  let bestD = Infinity;
  for (let i = 0; i < PALETTE.length; i++) {
    const [pr, pg, pb] = PALETTE[i];
    const d = (pr - r) ** 2 + (pg - g) ** 2 + (pb - b) ** 2;
    if (d < bestD) { bestD = d; best = i; }
  }
  return best;
}

/* line color index for a given terminal line */
function lineColor(line) {
  const t = line.trim();
  if (!t) return 0;
  if (t.startsWith('[OK]')) return 5;
  if (t.startsWith('[ERROR]')) return 6;
  if (t.startsWith('[WARN]')) return 7;
  if (t.includes('HOSPITAL RECORD SYSTEM')) return 2;
  if (/^\+[-+]*\+$/.test(t)) return 3;
  if (/^[-]{8,}$/.test(t)) return 3;
  if (/^--- .+ ---$/.test(t)) return 2;
  if (/^[|][ -]*[|]$/.test(t)) return 3;
  if (/^[|].*[|]$/.test(t)) {
    if (t.includes('ID') && t.includes('Name') && t.includes('Age')) return 2;
    if (t.includes('ID') && t.includes('Patient') && t.includes('When')) return 2;
    if (t.includes('Medicine') && t.includes('Dosage')) return 2;
    return 1;
  }
  if (/^-- /.test(t)) return 3;
  if (/^Choice /.test(t)) return 2;
  return 1;
}

/* ------------------------------------------------------------------ */
/* Render a list of text lines into an RGBA buffer.                     */
/* ------------------------------------------------------------------ */

export function renderLines(lines, { scale = 2, pad = 14 } = {}) {
  if (!lines || lines.length === 0) lines = [''];
  const cellW = 8;
  const lineH = 12;
  const maxLen = Math.max(...lines.map((l) => String(l).length));
  const w = maxLen * cellW + pad * 2;
  const h = lines.length * lineH + pad * 2;
  const sw = w * scale;
  const sh = h * scale;

  const buf = Buffer.alloc(sw * sh * 4);
  const [br, bg, bb] = COLORS.bg;
  for (let i = 0; i < sw * sh; i++) {
    buf[i * 4] = br; buf[i * 4 + 1] = bg; buf[i * 4 + 2] = bb; buf[i * 4 + 3] = 255;
  }

  for (let li = 0; li < lines.length; li++) {
    const line = String(lines[li]);
    const baseY = pad + li * lineH;
    const ci = lineColor(line);
    const [cr, cgg, cb] = PALETTE[ci];
    let x = pad;
    for (const ch of line) {
      if (x + cellW >= w) break;
      const glyph = glyphBytes(ch);
      if (glyph) {
        for (let r = 0; r < 8; r++) {
          const row = glyph[r];
          for (let c = 0; c < 8; c++) {
            if (row & (0x80 >> c)) {
              const px = (baseY + r) * scale;
              const py = (x + c) * scale;
              for (let sy = 0; sy < scale; sy++)
                for (let sx = 0; sx < scale; sx++) {
                  const o = ((px + sy) * sw + py + sx) * 4;
                  buf[o] = cr; buf[o + 1] = cgg; buf[o + 2] = cb; buf[o + 3] = 255;
                }
            }
          }
        }
      }
      x += cellW;
    }
  }
  return { width: sw, height: sh, buffer: buf };
}

/* ------------------------------------------------------------------ */
/* PNG encoder (RGBA, 8-bit, filter 0).                                 */
/* ------------------------------------------------------------------ */

const CRC_TABLE = (() => {
  const t = new Uint32Array(256);
  for (let n = 0; n < 256; n++) {
    let c = n;
    for (let k = 0; k < 8; k++) c = c & 1 ? 0xedb88320 ^ (c >>> 1) : c >>> 1;
    t[n] = c >>> 0;
  }
  return t;
})();

function crc32(buf) {
  let c = 0xffffffff;
  for (let i = 0; i < buf.length; i++) c = CRC_TABLE[(c ^ buf[i]) & 0xff] ^ (c >>> 8);
  return (c ^ 0xffffffff) >>> 0;
}

function pngChunk(type, data) {
  const len = Buffer.alloc(4);
  len.writeUInt32BE(data.length, 0);
  const t = Buffer.from(type, 'ascii');
  const crc = Buffer.alloc(4);
  crc.writeUInt32BE(crc32(Buffer.concat([t, data])), 0);
  return Buffer.concat([len, t, data, crc]);
}

export function encodePNG(width, height, rgba) {
  const sig = Buffer.from([0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a]);
  const ihdr = Buffer.alloc(13);
  ihdr.writeUInt32BE(width, 0);
  ihdr.writeUInt32BE(height, 4);
  ihdr[8] = 8;   // bit depth
  ihdr[9] = 6;   // color type RGBA
  const stride = width * 4;
  const raw = Buffer.alloc((stride + 1) * height);
  for (let y = 0; y < height; y++) {
    raw[y * (stride + 1)] = 0; // filter: none
    rgba.copy(raw, y * (stride + 1) + 1, y * stride, (y + 1) * stride);
  }
  const idat = deflateSync(raw);
  return Buffer.concat([
    sig,
    pngChunk('IHDR', ihdr),
    pngChunk('IDAT', idat),
    pngChunk('IEND', Buffer.alloc(0)),
  ]);
}

/* ------------------------------------------------------------------ */
/* GIF89a encoder (fixed 8-color palette, LZW).                         */
/* ------------------------------------------------------------------ */

export function lzwEncode(indices, minCodeSize) {
  const clear = 1 << minCodeSize;
  const eoi = clear + 1;
  let codeSize = minCodeSize + 1;
  let codeSizeExp = 1 << codeSize;
  const dict = new Map();
  let nextCode = eoi + 1;

  const out = [];
  let bitBuf = 0;
  let bitCnt = 0;
  function pushCode(code) {
    bitBuf |= code << bitCnt;
    bitCnt += codeSize;
    while (bitCnt >= 8) {
      out.push(bitBuf & 0xff);
      bitBuf >>>= 8;
      bitCnt -= 8;
    }
  }

  pushCode(clear);
  let prefix = indices[0];
  for (let i = 1; i < indices.length; i++) {
    const k = indices[i];
    const key = prefix * 256 + k;
    const hit = dict.get(key);
    if (hit !== undefined) {
      prefix = hit;
    } else {
      pushCode(prefix);
      dict.set(key, nextCode++);
      /* GIF code-size rule: increase only when nextCode strictly
       * exceeds 2^codeSize; bumping "=" desynchronizes encoder and
       * decoder by one code. */
      if (nextCode > codeSizeExp && codeSize < 12) {
        codeSize++;
        codeSizeExp = 1 << codeSize;
      }
      prefix = k;
      if (nextCode >= 4096) {
        pushCode(clear);
        dict.clear();
        nextCode = eoi + 1;
        codeSize = minCodeSize + 1;
        codeSizeExp = 1 << codeSize;
      }
    }
  }
  pushCode(prefix);
  pushCode(eoi);
  if (bitCnt > 0) out.push(bitBuf & 0xff);
  return out;
}

export function encodeGIF(frames) {
  // frames: [{width, height, buffer (RGBA), delayCs}]
  let W = 0;
  let H = 0;
  const palIndices = frames.map(({ width, height, buffer }) => {
    W = Math.max(W, width);
    H = Math.max(H, height);
    const idx = Buffer.alloc(width * height);
    for (let i = 0; i < width * height; i++) {
      idx[i] = nearestColor(buffer[i * 4], buffer[i * 4 + 1], buffer[i * 4 + 2]);
    }
    return idx;
  });

  const MIN_CODE = 3; // 2^3 = 8 palette entries
  const chunks = [];
  const push = (b) => chunks.push(Buffer.from(b));
  push(Buffer.from('GIF89a', 'ascii'));

  const lsb = Buffer.alloc(7);
  lsb.writeUInt16LE(W, 0);
  lsb.writeUInt16LE(H, 2);
  lsb[4] = 0x80 | (7 << 4) | 2; // GCT present, 8-bit color res, size field 2 -> 2^3 = 8 entries
  lsb[5] = 0;                   // background index
  lsb[6] = 0;                   // aspect ratio
  push(lsb);

  for (const [r, g, b] of PALETTE) push([r, g, b]);

  for (let f = 0; f < frames.length; f++) {
    const { width, height, delayCs } = frames[f];
    const gce = Buffer.from([0x21, 0xf9, 0x04, 0x10, /* disposal 2 (restore bg) */
                             delayCs & 0xff, (delayCs >> 8) & 0xff, 0x00, 0x00]);
    push(gce);
    const desc = Buffer.alloc(10);
    desc[0] = 0x2c;
    desc.writeUInt16LE(0, 1);
    desc.writeUInt16LE(0, 3);
    desc.writeUInt16LE(width, 5);
    desc.writeUInt16LE(height, 7);
    desc[9] = 0;
    push(desc);
    push([MIN_CODE]);
    const coded = lzwEncode(palIndices[f], MIN_CODE);
    for (let o = 0; o < coded.length; o += 255) {
      const block = coded.slice(o, o + 255);
      push([block.length]);
      push(block);
    }
    push([0]);
  }
  push([0x3b]);
  return Buffer.concat(chunks);
}