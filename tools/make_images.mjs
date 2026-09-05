// make_images.mjs - Generate README screenshots + demo GIF from a real
// captured session of bin/hospital_system.exe.
//
//   node tools/make_images.mjs
//
// Reads:  tools/demo/capture.txt        (scripted CLI session)
//         tools/demo/tests_capture.txt  (output of bin/hospital_tests.exe)
// Writes: docs/images/*.png, docs/images/demo.gif

import { readFileSync, writeFileSync } from 'node:fs';
import { fileURLToPath } from 'node:url';
import { dirname, join } from 'node:path';
import { renderLines, encodePNG, encodeGIF } from './renderlib.mjs';

const ROOT = join(dirname(fileURLToPath(import.meta.url)), '..');
const CAP = join(ROOT, 'tools', 'demo', 'capture.txt');
const TESTS_CAP = join(ROOT, 'tools', 'demo', 'tests_capture.txt');
const OUT = join(ROOT, 'docs', 'images');

function linesOf(file) {
  const txt = readFileSync(file, 'utf8');
  return txt.replace(/\r\n/g, '\n').split('\n');
}

function findLine(lines, re, from = 0) {
  for (let i = from; i < lines.length; i++) {
    if (re.test(lines[i])) return i;
  }
  return -1;
}

function slice(fromMarker, endMarker) {
  const lines = linesOf(CAP);
  const re = (m) => (m instanceof RegExp ? m : new RegExp('^\\s*' + m.replace(/[.*+?^${}()|[\]\\]/g, '\\$&') + '\\s*$'));
  const s = findLine(lines, re(fromMarker));
  if (s < 0) throw new Error('marker not found: ' + fromMarker);
  let e;
  if (typeof endMarker === 'number') {
    e = Math.min(lines.length - 1, s + endMarker);
  } else {
    e = findLine(lines, re(endMarker), s + 1);
    if (e < 0) throw new Error('end marker not found: ' + endMarker);
  }
  return lines.slice(s, e + 1);
}

function concat(blocks) {
  return blocks.flatMap((b, i) => (i === 0 ? b : [''].concat(b)));
}

function writePng(name, block, scale) {
  const img = renderLines(block, { scale });
  writeFileSync(join(OUT, name), encodePNG(img.width, img.height, img.buffer));
  console.log('wrote', name, img.width + 'x' + img.height);
}

/* ---------------- capture-based screens ---------------- */

const mainMenu = (() => {
  const lines = linesOf(CAP);
  const s = findLine(lines, /^\+[-+]*\+$/);
  const e = findLine(lines, /^Choice \(0-6\):/, s);
  return lines.slice(s, e + 1);
})();

const doctorBlock = concat([
  slice('--- ADD DOCTOR ---', /^\[OK\] Doctor added with ID/),
  slice('--- VIEW DOCTOR ---', /^Status:/),
]);
const registerBlock = concat([
  slice('--- REGISTER NEW PATIENT ---', /^\[OK\] Patient registered with ID 1\./),
  slice('--- PATIENT LIST ---', /^-- End of list \(1 item\) --$/),
]);
const apptBlock = concat([
  slice('--- SCHEDULE APPOINTMENT ---', /^\[OK\] Appointment scheduled with ID 1\./),
  slice('--- VIEW APPOINTMENT ---', /^Created:/),
]);
const prescriptionBlock = slice('--- PATIENT PRESCRIPTIONS ---', /90d \/ x180/i);
const timelineBlock = slice('--- PATIENT TIMELINE ---', /11:00\s+Appointment/);

/* ---------------- test output screen ---------------- */

const testLines = (() => {
  const raw = linesOf(TESTS_CAP);
  const start = findLine(raw, /^Hospital Record System - test suite$/);
  const bare = start >= 0 ? raw.slice(start) : raw;
  return ['make test  (34 tests)', ''].concat(bare);
})();

/* ---------------- generate everything ---------------- */

writePng('screenshot-main-menu.png', mainMenu, 2);
writePng('screenshot-doctor.png', doctorBlock, 2);
writePng('screenshot-register.png', registerBlock, 2);
writePng('screenshot-appointment.png', apptBlock, 2);
writePng('screenshot-prescription.png', prescriptionBlock, 2);
writePng('screenshot-timeline.png', timelineBlock, 2);
writePng('screenshot-tests.png', testLines, 2);

const frames = [
  { block: mainMenu, delay: 240 },
  { block: registerBlock.slice(0, 16), delay: 300 },
  { block: registerBlock.slice(16), delay: 240 },
  { block: apptBlock, delay: 320 },
  { block: prescriptionBlock, delay: 320 },
  { block: timelineBlock, delay: 400 },
].map((f) => ({ ...renderLines(f.block, { scale: 1 }), delayCs: f.delay }));

const gif = encodeGIF(frames);
writeFileSync(join(OUT, 'demo.gif'), gif);
console.log('wrote demo.gif', gif.length + ' bytes');

console.log('done.');