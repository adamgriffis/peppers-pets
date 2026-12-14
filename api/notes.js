// Love notes and alarm clocks, from the website to the tanks.
// There is one tank per family member. Server settings (Vercel environment variables):
//   NOTES_PASSCODE  the passcode for the page and the tanks
//   NOTES_TANKS     the tanks' names, comma-separated
//   NOTES_BUILTIN   a tank's built-in note (shown every couple of minutes), "Name=text;Name=text".
//                   Tanks not listed keep their own default.
// POST {passcode, text, to}                    -> saves a note; to is a tank name or "all"
// POST {passcode, to, alarm:{on,time,days}}    -> sets that tank's alarm (time "HH:MM", days 0 = Sunday)
// GET  ?passcode=...&after=<id>&tank=Name      -> {notes, tanks, alarm, builtIn} for that tank
//                                                 (notes newer than <id>, oldest first; the tank polls this)
// GET  ?passcode=...                           -> {notes, tanks, alarms} (the page)
// Everything lives in one Vercel Blob file. The tank's polls hit the blob's edge cache,
// and overwriting the file clears that cache (Vercel says this can take up to 60 s).
import { put, head } from '@vercel/blob';

const FILE = 'notes/latest.json';
const KEEP = 20;
const MAX_LEN = 60; // the tank's caption fits about 40 characters on a line, two lines at most

// The file's public URL comes from the store id inside the token, so a poll needs no blob API
// call: it is a plain read that the edge cache answers. Only a cache miss counts against the quota.
function fileUrl() {
  const id = (process.env.BLOB_READ_WRITE_TOKEN || '').split('_')[3] || '';
  return `https://${id.toLowerCase()}.public.blob.vercel-storage.com/${FILE}`;
}

// fresh: ask the blob API for the latest copy (used before a write, so two quick changes both stay)
async function readData(fresh) {
  const empty = { notes: [], alarms: {} };
  try {
    let url = fileUrl();
    if (fresh) { const meta = await head(FILE); url = `${meta.url}?v=${Date.parse(meta.uploadedAt)}`; }
    const r = await fetch(url);
    if (!r.ok) return empty;
    const d = await r.json();
    return { notes: Array.isArray(d.notes) ? d.notes : [], alarms: d.alarms && typeof d.alarms === 'object' ? d.alarms : {} };
  } catch {
    return empty; // nothing saved yet
  }
}
async function writeData(d) {
  await put(FILE, JSON.stringify({ notes: d.notes.slice(-KEEP), alarms: d.alarms }), {
    access: 'public', addRandomSuffix: false, allowOverwrite: true,
    contentType: 'application/json', cacheControlMaxAge: 3600, // overwriting the file clears the edge cache
  });
}

function clean(text) {
  // The tank's font is plain ASCII. Keep hearts as <3.
  return String(text || '')
    .replace(/[❤♥\u{1F495}-\u{1F49F}]️?/gu, '<3')
    .replace(/[‘’]/g, "'").replace(/[“”]/g, '"')
    .replace(/[^\x20-\x7E]/g, '')
    .replace(/\s+/g, ' ')
    .trim()
    .slice(0, MAX_LEN);
}
function cleanAlarm(a) {
  const m = /^([01]?\d|2[0-3]):([0-5]\d)$/.exec(String(a && a.time || ''));
  if (!m) return null;
  const days = [...new Set((Array.isArray(a.days) ? a.days : []).map(Number).filter(d => d >= 0 && d <= 6))].sort();
  return { on: !!a.on, time: `${m[1].padStart(2, '0')}:${m[2]}`, days };
}

export default async function handler(req, res) {
  res.setHeader('Cache-Control', 'no-store');
  const pass = process.env.NOTES_PASSCODE;
  if (!pass) return res.status(500).json({ error: 'The notes passcode is not set on the server.' });
  const given = req.method === 'POST' ? (req.body && req.body.passcode) : req.query.passcode;
  if (given !== pass) return res.status(401).json({ error: 'Wrong passcode.' });

  const tanks = (process.env.NOTES_TANKS || '').split(',').map(s => s.trim()).filter(Boolean);
  const same = (a, b) => String(a).toLowerCase() === String(b).toLowerCase();
  const tankKey = name => tanks.find(n => same(n, name));

  if (req.method === 'GET') {
    const after = Number(req.query.after) || 0, tank = req.query.tank;
    const d = await readData();
    const notes = d.notes.filter(n => n.id > after && (!tank || !n.to || n.to === 'all' || same(n.to, tank)));
    if (!tank) return res.status(200).json({ notes, tanks, alarms: d.alarms });
    const key = tankKey(tank);
    const builtIn = (process.env.NOTES_BUILTIN || '').split(';').map(s => s.split('=')).find(([n]) => same(n.trim(), tank));
    return res.status(200).json({
      notes, tanks,
      alarm: (key && d.alarms[key]) || { on: false, time: '07:00', days: [] },
      builtIn: builtIn ? clean(builtIn.slice(1).join('=')) : null,
    });
  }
  if (req.method === 'POST') {
    const body = req.body || {};
    if (body.alarm) {
      const key = tankKey(body.to), alarm = cleanAlarm(body.alarm);
      if (!key) return res.status(400).json({ error: 'Pick a tank for the alarm.' });
      if (!alarm) return res.status(400).json({ error: 'Set a time for the alarm.' });
      const d = await readData(true);
      d.alarms[key] = alarm;
      await writeData(d);
      return res.status(200).json({ ok: true, alarms: d.alarms });
    }
    const text = clean(body.text);
    if (!text) return res.status(400).json({ error: 'Write a note first.' });
    const want = String(body.to || 'all');
    const to = want === 'all' ? 'all' : tankKey(want);
    if (!to) return res.status(400).json({ error: 'Pick a tank to send to.' });
    const d = await readData(true);
    const note = { id: Date.now(), text, to, at: new Date().toISOString() };
    d.notes.push(note);
    await writeData(d);
    return res.status(200).json({ ok: true, note });
  }
  res.setHeader('Allow', 'GET, POST');
  return res.status(405).json({ error: 'Use GET or POST.' });
}
