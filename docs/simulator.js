/**
 * LED závěs (led.zkusmo.cz) — interaktivní simulátor Waveshare AMOLED 2,16"
 * (480×480) a virtuálního 20×20 LED závěsu Action 3217804 (Hello Fairy).
 *
 * Kreslí přesně stejná vyhlazená písma (docs/smooth_font.js), barvy RGB565,
 * optické centrování kapitálek a 20×20 motivy jako firmware v src/amoled_ui.cpp,
 * src/motifs.cpp a src/screens.cpp.
 */
(function () {
  'use strict';

  const W = 480, H = 480;
  const CW = 20, CH = 20;

  // ─── Barvy závěsu (Hello Fairy bajty: 0..180 = hue/2, 254 = vyp, 255 = bílá) ─
  const PX_OFF = 254, PX_WHITE = 255;
  const PX_RED = 0, PX_ORANGE = 15, PX_YELLOW = 30, PX_LIME = 45;
  const PX_GREEN = 60, PX_CYAN = 90, PX_BLUE = 120, PX_PURPLE = 140, PX_PINK = 160;
  const PALETTE = [PX_RED, PX_ORANGE, PX_YELLOW, PX_GREEN, PX_CYAN, PX_BLUE, PX_PURPLE, PX_PINK, PX_WHITE, PX_OFF];

  // ─── Barvy AMOLED UI (RGB565 jako v src/amoled_ui.cpp — zelený nádech) ────
  const COL = {
    BG: 0x0000,
    PREVIEW_BG: 0x0061,
    CARD: 0x0923,
    CARD_ACTIVE: 0x12C6,
    CARD_BORDER: 0x1AC7,
    ACCENT: 0x3731,
    TEXT: 0xFFFF,
    TEXT_DIM: 0x8D93,
    OK: 0x47E9,
    OK_BG: 0x0B24,
    WARN: 0xFD20,
    WARN_BG: 0x3140,
    ERR: 0xFB88,
    ERR_BG: 0x3882,
    LED_OFF: 0x1142,
    DIVIDER: 0x11C3,
  };

  const TOP_PAD_X = 48;
  const BOT_X0 = 40, BOT_Y = 403, BOT_H = 58;
  const MID_X0 = 26, MID_W = 428;

  // ─── Převod RGB565 a Hello Fairy barev ─────────────────────────────────────
  function rgb565ToRgb(c) {
    const r = ((c >> 11) & 0x1F) * 255 / 31;
    const g = ((c >> 5) & 0x3F) * 255 / 63;
    const b = (c & 0x1F) * 255 / 31;
    return [r | 0, g | 0, b | 0];
  }
  function dim565(c, shift = 1) {
    const r = ((c >> 11) & 0x1F) >> shift;
    const g = ((c >> 5) & 0x3F) >> shift;
    const b = (c & 0x1F) >> shift;
    return (r << 11) | (g << 5) | b;
  }
  function curtainByteToRgb(c) {
    if (c === PX_OFF || (c > 180 && c !== PX_WHITE)) return null;
    if (c === PX_WHITE) return [255, 255, 255];
    const h = c * 2;
    const sector = h / 60;
    const i = Math.floor(sector) % 6;
    const f = sector - Math.floor(sector);
    let r = 0, g = 0, b = 0;
    switch (i) {
      case 0: r = 1; g = f; b = 0; break;
      case 1: r = 1 - f; g = 1; b = 0; break;
      case 2: r = 0; g = 1; b = f; break;
      case 3: r = 0; g = 1 - f; b = 1; break;
      case 4: r = f; g = 0; b = 1; break;
      case 5: r = 1; g = 0; b = 1 - f; break;
    }
    return [(r * 255) | 0, (g * 255) | 0, (b * 255) | 0];
  }
  function curtainByteTo565(c) {
    const rgb = curtainByteToRgb(c);
    if (!rgb) return COL.LED_OFF;
    return ((rgb[0] & 0xF8) << 8) | ((rgb[1] & 0xFC) << 3) | (rgb[2] >> 3);
  }
  function toUpperCs(s) {
    return String(s || '').toLocaleUpperCase('cs-CZ');
  }

  // ─── Písma z docs/smooth_font.js ───────────────────────────────────────────
  function loadFont(f) {
    const bin = atob(f.bitmap);
    const bitmap = new Uint8Array(bin.length);
    for (let i = 0; i < bin.length; i++) bitmap[i] = bin.charCodeAt(i);
    const glyphs = new Map();
    f.glyphs.forEach(g => glyphs.set(g[0], g.slice(1))); // [w, h, left, top, advance, offset]
    const gA = glyphs.get(65);
    const capMid = gA ? (gA[3] + Math.floor(gA[1] / 2)) : Math.floor(f.lh / 2);
    return { lh: f.lh, glyphs, bitmap, capMid };
  }
  const RAW_FONTS = window.PANEL_FONTS || {};
  const F = {};
  Object.keys(RAW_FONTS).forEach(k => { F[k] = loadFont(RAW_FONTS[k]); });
  const F_TITLE = F.fontTitle24;
  const F_BTN = F.fontButton22;
  const F_MENU = F.fontMenu19;
  const F_BADGE = F.fontBadge16;
  const F_SMALL = F.fontSmall16;
  const F_TINY = F.fontTiny12;

  function textWidth(font, s) {
    if (!font || !s) return 0;
    let w = 0;
    for (const ch of s) {
      const g = font.glyphs.get(ch.codePointAt(0));
      w += g ? g[4] : Math.floor(font.lh / 3);
    }
    return w;
  }

  function pickFitFont(pref, s, maxW) {
    if (!pref) return F_SMALL;
    if (textWidth(pref, s) <= maxW) return pref;
    if (pref === F_TITLE && textWidth(F_BTN, s) <= maxW) return F_BTN;
    if ((pref === F_TITLE || pref === F_BTN) && textWidth(F_MENU, s) <= maxW) return F_MENU;
    if (pref !== F_TINY && textWidth(F_BADGE, s) <= maxW) return F_BADGE;
    if (pref !== F_TINY && textWidth(F_SMALL, s) <= maxW) return F_SMALL;
    return F_TINY;
  }

  // ─── Framebuffer 480×480 RGB565 ────────────────────────────────────────────
  const fb = new Uint16Array(W * H);

  function setPx(x, y, c) {
    x |= 0; y |= 0;
    if (x >= 0 && x < W && y >= 0 && y < H) fb[y * W + x] = c;
  }
  function fillScreen(c) { fb.fill(c); }
  function fillRect(x, y, w, h, c) {
    x |= 0; y |= 0; w |= 0; h |= 0;
    const x0 = Math.max(0, x), y0 = Math.max(0, y);
    const x1 = Math.min(W, x + w), y1 = Math.min(H, y + h);
    for (let yy = y0; yy < y1; yy++) fb.fill(c, yy * W + x0, yy * W + x1);
  }
  function drawHLine(x, y, w, c) { fillRect(x, y, w, 1, c); }
  function drawVLine(x, y, h, c) { fillRect(x, y, 1, h, c); }
  function drawLine(x0, y0, x1, y1, c) {
    x0 |= 0; y0 |= 0; x1 |= 0; y1 |= 0;
    const dx = Math.abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
    const dy = -Math.abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
    let err = dx + dy;
    for (;;) {
      setPx(x0, y0, c);
      if (x0 === x1 && y0 === y1) break;
      const e2 = 2 * err;
      if (e2 >= dy) { err += dy; x0 += sx; }
      if (e2 <= dx) { err += dx; y0 += sy; }
    }
  }
  function fillCircle(cx, cy, r, c) {
    cx |= 0; cy |= 0; r |= 0;
    const r2 = r * r;
    for (let dy = -r; dy <= r; dy++) {
      const dx = Math.floor(Math.sqrt(r2 - dy * dy));
      fillRect(cx - dx, cy + dy, dx * 2 + 1, 1, c);
    }
  }
  function drawCircle(cx, cy, r, c) {
    cx |= 0; cy |= 0; r |= 0;
    let x = r, y = 0, err = 1 - x;
    while (x >= y) {
      setPx(cx + x, cy + y, c); setPx(cx + y, cy + x, c);
      setPx(cx - y, cy + x, c); setPx(cx - x, cy + y, c);
      setPx(cx - x, cy - y, c); setPx(cx - y, cy - x, c);
      setPx(cx + y, cy - x, c); setPx(cx + x, cy - y, c);
      y++;
      if (err < 0) err += 2 * y + 1;
      else { x--; err += 2 * (y - x + 1); }
    }
  }
  function drawArc(cx, cy, r1, r2, startDeg, endDeg, c) {
    for (let dy = -r2; dy <= r2; dy++) {
      for (let dx = -r2; dx <= r2; dx++) {
        const d2 = dx * dx + dy * dy;
        if (d2 < r1 * r1 || d2 > r2 * r2 + 1) continue;
        let a = Math.atan2(dy, dx) * 180 / Math.PI;
        if (a < 0) a += 360;
        const ok = startDeg <= endDeg ? (a >= startDeg && a <= endDeg) : (a >= startDeg || a <= endDeg);
        if (ok) setPx(cx + dx, cy + dy, c);
      }
    }
  }
  function fillRoundRect(x, y, w, h, r, c) {
    x |= 0; y |= 0; w |= 0; h |= 0; r = Math.min(r | 0, (w >> 1), (h >> 1));
    fillRect(x + r, y, w - 2 * r, h, c);
    fillRect(x, y + r, r, h - 2 * r, c);
    fillRect(x + w - r, y + r, r, h - 2 * r, c);
    const r2 = r * r;
    for (let dy = 0; dy < r; dy++) {
      const dx = Math.floor(Math.sqrt(r2 - (r - 1 - dy) * (r - 1 - dy)));
      const inset = r - dx;
      fillRect(x + inset, y + dy, r - inset, 1, c);
      fillRect(x + w - r, y + dy, r - inset, 1, c);
      fillRect(x + inset, y + h - 1 - dy, r - inset, 1, c);
      fillRect(x + w - r, y + h - 1 - dy, r - inset, 1, c);
    }
  }
  function drawRoundRect(x, y, w, h, r, c) {
    x |= 0; y |= 0; w |= 0; h |= 0; r = Math.min(r | 0, (w >> 1), (h >> 1));
    drawHLine(x + r, y, w - 2 * r, c);
    drawHLine(x + r, y + h - 1, w - 2 * r, c);
    drawVLine(x, y + r, h - 2 * r, c);
    drawVLine(x + w - 1, y + r, h - 2 * r, c);
    const drawCorner = (cx, cy, qx, qy) => {
      let px = r, py = 0, err = 1 - px;
      while (px >= py) {
        setPx(cx + qx * px, cy + qy * py, c);
        setPx(cx + qx * py, cy + qy * px, c);
        py++;
        if (err < 0) err += 2 * py + 1;
        else { px--; err += 2 * (py - px + 1); }
      }
    };
    drawCorner(x + r, y + r, -1, -1);
    drawCorner(x + w - 1 - r, y + r, 1, -1);
    drawCorner(x + r, y + h - 1 - r, -1, 1);
    drawCorner(x + w - 1 - r, y + h - 1 - r, 1, 1);
  }
  function drawText(font, s, x, y, fg) {
    if (!font || !s) return;
    const fgR = (fg >> 11) & 0x1F, fgG = (fg >> 5) & 0x3F, fgB = fg & 0x1F;
    let cx = x | 0;
    const y0 = y | 0;
    for (const ch of s) {
      const cp = ch.codePointAt(0);
      const g = font.glyphs.get(cp) || font.glyphs.get(63);
      if (!g) { cx += Math.floor(font.lh / 3); continue; }
      const [gw, gh, gleft, gtop, gadv, goff] = g;
      if (gw > 0 && gh > 0) {
        const bx = cx + gleft, by = y0 + gtop;
        let bitIdx = 0;
        for (let r = 0; r < gh; r++) {
          const py = by + r;
          for (let col = 0; col < gw; col++, bitIdx += 4) {
            const px = bx + col;
            const byteVal = font.bitmap[goff + (bitIdx >> 3)];
            const a4 = (bitIdx & 4) ? (byteVal & 0x0F) : (byteVal >> 4);
            if (a4 > 0 && px >= 0 && px < W && py >= 0 && py < H) {
              const idx = py * W + px;
              if (a4 === 15) {
                fb[idx] = fg;
              } else {
                const bg = fb[idx];
                const a = a4 * 17, inv = 255 - a;
                const nr = ((fgR * a + ((bg >> 11) & 0x1F) * inv + 127) / 255) | 0;
                const ng = ((fgG * a + ((bg >> 5) & 0x3F) * inv + 127) / 255) | 0;
                const nb = ((fgB * a + (bg & 0x1F) * inv + 127) / 255) | 0;
                fb[idx] = (nr << 11) | (ng << 5) | nb;
              }
            }
          }
        }
      }
      cx += gadv;
    }
  }
  function drawTextMid(font, s, cx, cy, fg) {
    const w = textWidth(font, s);
    drawText(font, s, cx - Math.floor(w / 2), cy - font.capMid, fg);
  }
  function drawTextLeftMid(font, s, x, cy, fg) {
    drawText(font, s, x, cy - font.capMid, fg);
  }

  // ─── 20×20 obrazce závěsu (1:1 podle src/motifs.cpp a src/screens.cpp) ─────
  const CHAR_COL = {
    W: PX_WHITE, R: PX_RED, O: PX_ORANGE, Y: PX_YELLOW, L: PX_LIME,
    G: PX_GREEN, T: PX_CYAN, B: PX_BLUE, V: PX_PURPLE, P: PX_PINK, '.': PX_OFF,
  };

  const BUILTIN_MOTIFS = [
    { name: 'Stromeček', rows: [
      '.........YY.........','........YYYY........','.........YY.........','.........GG.........',
      '........GGGG........','.......GGRGGG.......','......GGGGGGGG......','.......GGGGBG.......',
      '......GGYGGGGG......','.....GGGGGGRGGG.....','....GGGGGGGGGGGG....','......GGGGGGGG......',
      '.....GGBGGGGGYGG....','....GGGGGGRGGGGGG...','...GGRGGGGGGGGBGGG..','..GGGGGGGGGGGGGGGGG.',
      '.........OO.........','.........OO.........','........OOOO........','....................',
    ]},
    { name: 'Hvězda', rows: [
      '....................','.........YY.........','.........YY.........','........YYYY........',
      '........YYYY........','.......YYYYYY.......','YYYYYYYYYYYYYYYYYYYY','.YYYYYYYYYYYYYYYYYY.',
      '...YYYYYYYYYYYYYY...','.....YYYYYYYYYY.....','......YYYYYYYY......','......YYYYYYYY......',
      '.....YYYYYYYYYY.....','.....YYYYYYYYYY.....','....YYYYY..YYYYY....','....YYYY....YYYY....',
      '...YYYY......YYYY...','...YY..........YY...','..Y..............Y..','....................',
    ]},
    { name: 'Kometa', rows: [
      '....................','..............Y.....','.............YYY....','...........YYYYYYY..',
      '............YYYYY...','............YY.YY...','...........YO.......','..........YO........',
      '.........OO.........','........OO..W.......','.......OY...........','......OO.....W......',
      '.....OY.............','....OO..W...........','...OO...............','..OY........W.......',
      '.OO.................','OO....W.............','O...................','....................',
    ]},
    { name: 'Sněhová vločka', rows: [
      '....................','.........WW.........','.......W.WW.W.......','........WWWW........',
      '..W......WW......W..','...W.....WW.....W...','..W.W....WW....W.W..','.....W...WW...W.....',
      '......W..TT..W......','..........TT........','.WWWWWWWWTTTTWWWWWW.','..........TT........',
      '......W..TT..W......','.....W...WW...W.....','..W.W....WW....W.W..','...W.....WW.....W...',
      '..W......WW......W..','........WWWW........','.......W.WW.W.......','.........WW.........',
    ]},
    { name: 'Sněhulák', rows: [
      '.......BBBBBB.......','.......BBBBBB.......','.....BBBBBBBBBB.....','......WWWWWWWW......',
      '.....WW.WWWW.WW.....','.....WWWWOOWWWWW....','.....WWWWWOOOWWW....','......WW.W.W.WW.....',
      '.......WWWWWWW......','......RRRRRRRRR.....','.....WWWWWWWRRWW....','....WWWWWWWWRRWWW...',
      '...WWWWWW.WWWWWWWW..','...WWWWWWWWWWWWWWW..','...WWWWWW.WWWWWWWW..','...WWWWWWWWWWWWWWW..',
      '...WWWWWW.WWWWWWWW..','....WWWWWWWWWWWWW...','.....WWWWWWWWWWW....','....................',
    ]},
    { name: 'Zvonek', rows: [
      '....................','......RR....RR......','.....RRRR..RRRR.....','......RRRRRRRR......',
      '........RRRR........','.........YY.........','........YYYY........','.......YYYYYY.......',
      '......YYYYYYYY......','......YYYYYYYY......','......YYYYYYYY......','.....YYYYYYYYYY.....',
      '.....YYYYYYYYYY.....','....YYYYYYYYYYYY....','....YYYYYYYYYYYY....','...YYYYYYYYYYYYYY...',
      '..YYYYYYYYYYYYYYYY..','..YYYYYYYYYYYYYYYY..','.........OO.........','........OOOO........',
    ]},
    { name: 'Adventní věnec', rows: [
      '....................','..Y....Y....Y....Y..','..O....O....O....O..','.YOY..YOY..YOY..YOY.',
      '..Y....Y....Y....Y..','..W....W....W....W..','.VVV..VVV..PPP..VVV.','.VVV..VVV..PPP..VVV.',
      '.VVV..VVV..PPP..VVV.','.VVV..VVV..PPP..VVV.','.VVV..VVV..PPP..VVV.','.VVV..VVV..PPP..VVV.',
      'GGGGGGGGGGGGGGGGGGGG','GGRGGGGGGRGGGGGGGRGG','GGGGGRGGGGGGGRGGGGGG','.GGGGGGGGGGGGGGGGGG.',
      '..GGGGGGGGGGGGGGGG..','....................','....................','....................',
    ]},
    { name: 'Dárek', rows: [
      '....................','......YY....YY......','.....Y..Y..Y..Y.....','.....Y...YY...Y.....',
      '......YY.YY.YY......','........YYYY........','..RRRRRRRYYRRRRRRR..','..RRRRRRRYYRRRRRRR..',
      '..YYYYYYYYYYYYYYYY..','..RRRRRRRYYRRRRRRR..','...RRRRRRYYRRRRRR...','...RRRRRRYYRRRRRR...',
      '...RRRRRRYYRRRRRR...','...RRRRRRYYRRRRRR...','...RRRRRRYYRRRRRR...','...RRRRRRYYRRRRRR...',
      '...RRRRRRYYRRRRRR...','...RRRRRRYYRRRRRR...','...RRRRRRYYRRRRRR...','....................',
    ]},
    { name: 'Cukrová hůlka', rows: [
      '....................','........RRWWR.......','......WRRWWRRWW.....','.....RW......RRW....',
      '.....RW.......WR....','.....WR.......WR....','.....W........RW....','..............RW....',
      '..............WR....','..............WR....','.............RRW....','.............RW.....',
      '.............WW.....','.............WR.....','.............RR.....','.............RW.....',
      '.............WW.....','.............WR.....','.............RR.....','....................',
    ]},
    { name: 'Baňka', rows: [
      '.........YY.........','........Y..Y........','.........YY.........','........OOOO........',
      '........OOOO........','......RRRRRRRR......','.....RRWWRRRRRR.....','....RRWWRRRRRRRR....',
      '...RRWRRRRRRRRRRR...','...RRRRRRRRRRRRRR...','..YYYYYYYYYYYYYYYY..','..RRYRRYRRYRRYRRYR..',
      '..YYYYYYYYYYYYYYYY..','...RRRRRRRRRRRRRR...','...RRRRRRRRRRRRRR...','....RRRRRRRRRRRR....',
      '.....RRRRRRRRRR.....','......RRRRRRRR......','........RRRR........','....................',
    ]},
    { name: 'Perníček', rows: [
      '........OOOO........','.......OOOOOO.......','......OOWOOWOO......','......OOOOOOOO......',
      '......OOWWWWOO......','.......OOOOOO.......','..OOOOOOOOOOOOOOOO..','.OOOWOOOOROOOOOWOOO.',
      '.OOOWOOOOOOOOOOWOOO.','..OO...OOROOO...OO..','.......OOOOOO.......','.......OOOROO.......',
      '......OOOOOOOO......','......OOOOOOOO......','.....OOOO..OOOO.....','....OOOO....OOOO....',
      '...OWOO......OOWO...','...OWO........OWO...','...OOO........OOO...','....................',
    ]},
    { name: 'Cesmína', rows: [
      '....................','....................','..G..............G..','.GGG............GGG.',
      '.GGGG..........GGGG.','..GGGG........GGGG..','.GGGGGG......GGGGGG.','..GGGGGG....GGGGGG..',
      '...GGGGGG..GGGGGG...','....GGGGGGGGGGGG....','.....GGGGGGGGGG.....','.....RRR....RRR.....',
      '.....RWR....RWR.....','.....RRR....RRR.....','........RRRR........','........RWRR........',
      '........RRRR........','....................','....................','....................',
    ]},
    { name: 'Santova čepice', rows: [
      '....................','..............WW....','.............WWWW...','.............WWWW...',
      '............RRWW....','..........RRRR......','.........RRRRR......','........RRRRRR......',
      '.......RRRRRRR......','......RRRRRRRRR.....','.....RRRRRRRRRR.....','.....RRRRRRRRRRR....',
      '....RRRRRRRRRRRR....','....RRRRRRRRRRRRR...','...RRRRRRRRRRRRRR...','..WWWWWWWWWWWWWWWW..',
      '..WWWWWWWWWWWWWWWW..','..WWWWWWWWWWWWWWWW..','....................','....................',
    ]},
    { name: 'Kapr', rows: [
      '....................','....................','........OO..........','.......OOOO.........',
      '......YYYYYYO.......','....YYYYYYYYYYY..OO.','...YYYOYYOYYOYYYOOO.','..YYWYYYYYYYYYYYYOO.',
      '.YYYYYOYYOYYOYYYOOO.','.OYYYYYYYYYYYYYYYOO.','..YYYYOYYOYYOYYYOOO.','...YYYYYYYYYYYYYOOO.',
      '....YYYYYYYYYYY..OO.','......OYYYYYO.......','.......OO.OO........','....................',
      '....................','....TT..TT....TT....','..TT..TT..TTTT..TT..','....................',
    ]},
    { name: 'PF ' + (new Date().getMonth() === 11 ? new Date().getFullYear() + 1 : new Date().getFullYear()), pf: true },
  ];

  // 3×7 číslice pro hodiny a 3×5 znaky pro datum/PF/teplotu
  const DIG3X7 = {
    '0': ['111','101','101','101','101','101','111'],
    '1': ['010','110','010','010','010','010','111'],
    '2': ['111','001','001','111','100','100','111'],
    '3': ['111','001','001','111','001','001','111'],
    '4': ['101','101','101','111','001','001','001'],
    '5': ['111','100','100','111','001','001','111'],
    '6': ['111','100','100','111','101','101','111'],
    '7': ['111','001','001','010','010','010','010'],
    '8': ['111','101','101','111','101','101','111'],
    '9': ['111','101','101','111','001','001','111'],
  };
  const FONT3X5 = {
    '0':['111','101','101','101','111'], '1':['010','110','010','010','111'], '2':['111','001','111','100','111'],
    '3':['111','001','111','001','111'], '4':['101','101','111','001','001'], '5':['111','100','111','001','111'],
    '6':['111','100','111','101','111'], '7':['111','001','010','010','010'], '8':['111','101','111','101','111'],
    '9':['111','101','111','001','111'], 'P':['111','101','111','100','100'], 'F':['111','100','110','100','100'],
    '.':['0','0','0','0','1'], '-':['000','000','111','000','000'], '*':['11','11','00','00','00'],
  };

  function makeFrame() { return new Uint8Array(CW * CH).fill(PX_OFF); }
  function fSet(f, x, y, c) { if (x >= 0 && x < CW && y >= 0 && y < CH) f[y * CW + x] = c; }
  function fGet(f, x, y) { return (x >= 0 && x < CW && y >= 0 && y < CH) ? f[y * CW + x] : PX_OFF; }
  function fRect(f, x, y, w, h, c) { for (let yy = y; yy < y + h; yy++) for (let xx = x; xx < x + w; xx++) fSet(f, xx, yy, c); }
  function fDisc(f, cx, cy, r, c) {
    for (let y = Math.floor(cy - r - 1); y <= Math.ceil(cy + r + 1); y++)
      for (let x = Math.floor(cx - r - 1); x <= Math.ceil(cx + r + 1); x++)
        if ((x + 0.5 - cx) ** 2 + (y + 0.5 - cy) ** 2 <= r * r) fSet(f, x, y, c);
  }
  function fText3x5Width(s) {
    let w = 0;
    for (let i = 0; i < s.length; i++) {
      const g = FONT3X5[s[i]];
      w += (g ? g[0].length : 3) + (i + 1 < s.length ? 1 : 0);
    }
    return w;
  }
  function fText3x5(f, x, y, s, c) {
    let cx = x;
    for (let i = 0; i < s.length; i++) {
      const g = FONT3X5[s[i]];
      if (g) {
        for (let r = 0; r < 5; r++) for (let col = 0; col < g[r].length; col++) if (g[r][col] === '1') fSet(f, cx + col, y + r, c);
        cx += g[0].length + 1;
      } else cx += 3;
    }
  }

  function renderBuiltinMotif(idx) {
    const m = BUILTIN_MOTIFS[idx];
    const f = makeFrame();
    if (!m) return f;
    if (m.pf) {
      // PF + rok stejně jako drawPf() v motifs.cpp
      const small = makeFrame();
      fText3x5(small, 0, 0, 'PF', PX_RED);
      for (let y = 0; y < 5; y++)
        for (let x = 0; x < 7; x++)
          if (fGet(small, x, y) !== PX_OFF) fRect(f, 3 + x * 2, 1 + y * 2, 2, 2, PX_RED);
      const yr = String(new Date().getMonth() === 11 ? new Date().getFullYear() + 1 : new Date().getFullYear());
      fText3x5(f, Math.floor((CW - fText3x5Width(yr) + 1) / 2), 13, yr, PX_YELLOW);
      [[0,0],[18,1],[1,11],[19,10],[0,19],[18,19],[9,11]].forEach(([sx, sy]) => fSet(f, sx, sy, PX_WHITE));
      return f;
    }
    for (let y = 0; y < CH; y++) {
      const row = m.rows[y] || '';
      for (let x = 0; x < CW; x++) fSet(f, x, y, CHAR_COL[row[x]] ?? PX_OFF);
    }
    return f;
  }

  function renderClockFrame(date) {
    const f = makeFrame();
    const hm = String(date.getHours()).padStart(2, '0') + String(date.getMinutes()).padStart(2, '0');
    const xs = [1, 5, 12, 16];
    for (let k = 0; k < 4; k++) {
      const g = DIG3X7[hm[k]];
      if (!g) continue;
      for (let r = 0; r < 7; r++) for (let col = 0; col < 3; col++) if (g[r][col] === '1') fSet(f, xs[k] + col, 3 + r, PX_WHITE);
    }
    fRect(f, 9, 5, 2, 1, PX_WHITE);
    fRect(f, 9, 7, 2, 1, PX_WHITE);
    const dStr = `${date.getDate()}.${date.getMonth() + 1}`;
    fText3x5(f, Math.floor((CW - fText3x5Width(dStr) + 1) / 2), 13, dStr, PX_CYAN);
    return f;
  }

  const PLANE_POLY = [
    [0,-9.6],[0.9,-8.3],[1,-3.2],[9.2,1.4],[9.2,2.8],[1,0.6],[0.9,5.4],[3.8,7.8],[3.8,9],
    [0,8.4],[-3.8,9],[-3.8,7.8],[-0.9,5.4],[-1,0.6],[-9.2,2.8],[-9.2,1.4],[-1,-3.2],[-0.9,-8.3],
  ];
  function insidePoly(poly, x, y) {
    let inP = false;
    for (let i = 0, j = poly.length - 1; i < poly.length; j = i++) {
      const [xi, yi] = poly[i], [xj, yj] = poly[j];
      if (((yi > y) !== (yj > y)) && (x < (xj - xi) * (y - yi) / (yj - yi) + xi)) inP = !inP;
    }
    return inP;
  }
  function renderPlaneFrame(deg = 42, col = PX_YELLOW) {
    const f = makeFrame();
    const a = deg * Math.PI / 180, ca = Math.cos(a), sa = Math.sin(a);
    for (let y = 0; y < CH; y++) {
      for (let x = 0; x < CW; x++) {
        let hits = 0;
        for (let sy = 0; sy < 4; sy++) for (let sx = 0; sx < 4; sx++) {
          const px = x + (sx + 0.5) / 4 - 10, py = y + (sy + 0.5) / 4 - 10;
          if (insidePoly(PLANE_POLY, px * ca + py * sa, -px * sa + py * ca)) hits++;
        }
        if (hits >= 6) fSet(f, x, y, col);
      }
    }
    return f;
  }

  function renderForecastFrame(temp = 4) {
    const f = makeFrame();
    fDisc(f, 7, 4.5, 2.6, PX_YELLOW);
    for (let i = 0; i < 8; i++) {
      const a = i * Math.PI / 4;
      fSet(f, Math.floor(7 + 4.5 * Math.cos(a)), Math.floor(4.5 + 4.5 * Math.sin(a)), PX_YELLOW);
    }
    fDisc(f, 8.5, 8.4, 2.7, PX_WHITE);
    fDisc(f, 12.8, 6.8, 3.8, PX_WHITE);
    fDisc(f, 16.6, 8.6, 2.6, PX_WHITE);
    fRect(f, 7, 8, 11, 3, PX_WHITE);
    const s = `${temp}*`;
    fText3x5(f, Math.floor((CW - fText3x5Width(s) + 1) / 2), 15, s, temp < 0 ? PX_BLUE : (temp < 10 ? PX_CYAN : PX_GREEN));
    return f;
  }

  function renderRadarFrame() {
    const f = makeFrame();
    // Stylizovaný radar ČHMÚ kolem Prahy s růžovou hranicí a srážkovým pásmem
    const border = [[1,3],[2,2],[3,2],[4,1],[5,1],[6,1],[7,2],[8,2],[9,1],[10,1],[11,2],[12,3],[13,3],[14,4],[15,4],[16,5],[17,6],[18,7],[17,8],[16,9],[17,10],[18,11],[17,12],[16,13],[15,14],[14,15],[12,16],[10,16],[8,16],[6,15],[5,14],[4,13],[3,11],[2,9],[1,7],[1,5]];
    border.forEach(([x, y]) => fSet(f, x, y, PX_PINK));
    const rain = [
      [4,6,PX_BLUE],[5,6,PX_BLUE],[6,6,PX_CYAN],[5,7,PX_CYAN],[6,7,PX_GREEN],[7,7,PX_GREEN],[8,7,PX_CYAN],
      [6,8,PX_GREEN],[7,8,PX_YELLOW],[8,8,PX_GREEN],[9,8,PX_CYAN],[7,9,PX_YELLOW],[8,9,PX_ORANGE],[9,9,PX_GREEN],[10,9,PX_BLUE],
      [8,10,PX_YELLOW],[9,10,PX_GREEN],[10,10,PX_CYAN],[11,10,PX_BLUE],[9,11,PX_CYAN],[10,11,PX_BLUE],
    ];
    rain.forEach(([x, y, c]) => fSet(f, x, y, c));
    fSet(f, 10, 10, PX_WHITE); // domácí poloha
    return f;
  }

  function renderTestFrame() {
    const f = makeFrame();
    for (let x = 0; x < CW; x++) {
      fSet(f, x, 0, PX_WHITE);
      fSet(f, x, CH - 1, PX_WHITE);
      for (let y = 1; y < CH - 1; y++) fSet(f, x, y, x * 9);
    }
    return f;
  }

  // ─── Kreslení virtuálního LED závěsu 20×20 na libovolný <canvas> ──────────
  function drawVirtualCurtain(canvas, frame, brightPct = 70, enabled = true) {
    if (!canvas) return;
    const ctx = canvas.getContext('2d');
    const w = canvas.width, h = canvas.height;
    ctx.fillStyle = '#030805';
    ctx.fillRect(0, 0, w, h);

    const pad = Math.round(w * 0.055);
    const step = (w - pad * 2) / CW;
    const scale = enabled ? (0.28 + 0.72 * (brightPct / 100)) : 0;

    // Jemné svislé drátky LED závěsu
    ctx.strokeStyle = 'rgba(130, 160, 210, 0.08)';
    ctx.lineWidth = 1;
    for (let x = 0; x < CW; x++) {
      const px = pad + (x + 0.5) * step;
      ctx.beginPath();
      ctx.moveTo(px, pad * 0.3);
      ctx.lineTo(px, h - pad * 0.5);
      ctx.stroke();
    }

    for (let y = 0; y < CH; y++) {
      const py = pad + (y + 0.5) * step;
      for (let x = 0; x < CW; x++) {
        const px = pad + (x + 0.5) * step;
        const c = fGet(frame, x, y);
        const rgb = enabled ? curtainByteToRgb(c) : null;
        if (!rgb) {
          ctx.fillStyle = 'rgba(70, 88, 120, 0.25)';
          ctx.beginPath();
          ctx.arc(px, py, Math.max(1.2, step * 0.13), 0, Math.PI * 2);
          ctx.fill();
        } else {
          const [r, g, b] = rgb;
          // Světelná aura LED
          const grad = ctx.createRadialGradient(px, py, step * 0.05, px, py, step * 0.58);
          grad.addColorStop(0, `rgba(${r},${g},${b},${(0.95 * scale).toFixed(2)})`);
          grad.addColorStop(0.45, `rgba(${r},${g},${b},${(0.38 * scale).toFixed(2)})`);
          grad.addColorStop(1, `rgba(${r},${g},${b},0)`);
          ctx.fillStyle = grad;
          ctx.beginPath();
          ctx.arc(px, py, step * 0.58, 0, Math.PI * 2);
          ctx.fill();

          // Jasné jádro LED
          ctx.fillStyle = `rgba(${Math.min(255, r + 55)},${Math.min(255, g + 55)},${Math.min(255, b + 55)},${Math.min(1, 0.55 + 0.45 * scale).toFixed(2)})`;
          ctx.beginPath();
          ctx.arc(px, py, Math.max(1.8, step * 0.23), 0, Math.PI * 2);
          ctx.fill();
        }
      }
    }
  }

  // ─── Hero živá ukázka závěsu ───────────────────────────────────────────────
  const heroCanvas = document.getElementById('hero-curtain');
  const heroLabel = document.getElementById('hero-curtain-label');
  const HERO_SLIDES = [
    { label: 'STROMEČEK', make: () => renderBuiltinMotif(0) },
    { label: 'HODINY A DATUM', make: () => renderClockFrame(new Date()) },
    { label: 'SNĚHULÁK', make: () => renderBuiltinMotif(4) },
    { label: 'LETADLO · 4 KM', make: () => renderPlaneFrame(42, PX_YELLOW) },
    { label: 'RADAR ČHMÚ', make: () => renderRadarFrame() },
    { label: 'POČASÍ · 4 °C', make: () => renderForecastFrame(4) },
    { label: 'ADVENTNÍ VĚNEC', make: () => renderBuiltinMotif(6) },
    { label: 'SNĚHOVÁ VLOČKA', make: () => renderBuiltinMotif(3) },
    { label: BUILTIN_MOTIFS[14].name.toUpperCase(), make: () => renderBuiltinMotif(14) },
  ];
  let heroIdx = 0;
  function renderHero() {
    if (!heroCanvas) return;
    const s = HERO_SLIDES[heroIdx];
    drawVirtualCurtain(heroCanvas, s.make(), 88, true);
    if (heroLabel) heroLabel.textContent = s.label;
  }
  if (heroCanvas) {
    renderHero();
    let heroTimer = setInterval(() => { heroIdx = (heroIdx + 1) % HERO_SLIDES.length; renderHero(); }, 3400);
    heroCanvas.addEventListener('click', () => {
      clearInterval(heroTimer);
      heroIdx = (heroIdx + 1) % HERO_SLIDES.length;
      renderHero();
      heroTimer = setInterval(() => { heroIdx = (heroIdx + 1) % HERO_SLIDES.length; renderHero(); }, 3400);
    });
  }

  // ─── Zvuková odezva přes Web Audio ─────────────────────────────────────────
  let audioCtx = null;
  function beep(freq = 1400, durMs = 18) {
    if (!state.soundOn) return;
    try {
      if (!audioCtx) audioCtx = new (window.AudioContext || window.webkitAudioContext)();
      if (audioCtx.state === 'suspended') audioCtx.resume();
      const osc = audioCtx.createOscillator();
      const gain = audioCtx.createGain();
      osc.frequency.value = freq;
      osc.type = 'sine';
      gain.gain.setValueAtTime(0.06, audioCtx.currentTime);
      gain.gain.exponentialRampToValueAtTime(0.001, audioCtx.currentTime + durMs / 1000);
      osc.connect(gain);
      gain.connect(audioCtx.destination);
      osc.start();
      osc.stop(audioCtx.currentTime + durMs / 1000);
    } catch (_) {}
  }

  // ─── Stav simulátoru ───────────────────────────────────────────────────────
  const USER_MAX = 16;
  const MODES = ['AUTOMAT', 'HODINY', 'LETADLA', 'RADAR', 'POČASÍ', 'STŘÍDÁNÍ', 'MOTIVY'];
  const state = {
    page: 'main',           // main | modes | motifs | draw | info
    modeIdx: 0,             // 0..6
    motifId: 0,             // index do allMotifs()
    motifCycle: false,
    motifPage: 0,
    userMotifs: [],         // [{name, frame}]
    brightDay: 60,
    brightNight: 15,
    fairyEnabled: true,
    bleState: 'ready',      // ready | sending | disabled
    bleTimer: null,
    displayOn: true,
    amoledBright: 200,
    sleepSec: 60,
    soundOn: true,
    simPlane: false,
    simRain: false,
    simNight: false,
    previewFrame: null,
    previewUntil: 0,
    testUntil: 0,
    drawFrame: makeFrame(),
    drawColor: PX_RED,
    drawInited: false,
    toast: '',
    toastUntil: 0,
    logs: [],
  };

  function log(msg) {
    const d = new Date();
    const ts = [d.getHours(), d.getMinutes(), d.getSeconds()].map(v => String(v).padStart(2, '0')).join(':');
    state.logs.push(`[${ts}] ${msg}`);
    if (state.logs.length > 6) state.logs.shift();
    const el = document.getElementById('sim-log');
    if (el) el.textContent = state.logs.join('\n');
  }

  function setToast(msg, ms = 1800) {
    state.toast = msg;
    state.toastUntil = Date.now() + ms;
  }

  function allMotifs() {
    const out = [];
    for (let i = 0; i < BUILTIN_MOTIFS.length; i++) out.push({ id: i, name: BUILTIN_MOTIFS[i].name, builtin: true });
    for (let i = 0; i < state.userMotifs.length; i++) out.push({ id: 100 + i, name: state.userMotifs[i].name, builtin: false });
    return out;
  }
  function getMotifFrame(id) {
    if (id < 100) return renderBuiltinMotif(id);
    const u = state.userMotifs[id - 100];
    return u ? u.frame : makeFrame();
  }
  function getMotifName(id) {
    if (id < 100) return BUILTIN_MOTIFS[id] ? BUILTIN_MOTIFS[id].name : 'MOTIV';
    const u = state.userMotifs[id - 100];
    return u ? u.name : 'KRESBA';
  }
  function currentBrightness() {
    return state.simNight ? state.brightNight : state.brightDay;
  }
  function currentFrame() {
    const now = Date.now();
    if (state.testUntil > now) return renderTestFrame();
    if (state.previewUntil > now && state.previewFrame) return state.previewFrame;
    const m = state.modeIdx;
    if (m === 6) return getMotifFrame(state.motifId);
    if (m === 1) return renderClockFrame(new Date());
    if (m === 2) return renderPlaneFrame(42, PX_YELLOW);
    if (m === 3) return renderRadarFrame();
    if (m === 4) return renderForecastFrame(4);
    if (m === 5) return renderBuiltinMotif(0); // STŘÍDÁNÍ ukázka
    // AUTOMAT
    if (state.simNight) return renderClockFrame(new Date());
    if (state.simPlane) return renderPlaneFrame(42, PX_YELLOW);
    if (state.simRain) return renderRadarFrame();
    return renderClockFrame(new Date());
  }

  function triggerBleSend(reason) {
    if (!state.fairyEnabled) {
      state.bleState = 'disabled';
      return;
    }
    state.bleState = 'sending';
    clearTimeout(state.bleTimer);
    if (reason) log(`BLE: posílám obrázek (${reason}, jas ${currentBrightness()} %)`);
    state.bleTimer = setTimeout(() => {
      if (state.fairyEnabled) {
        state.bleState = 'ready';
        renderSim();
      }
    }, 900);
  }

  // ─── Kreslení AMOLED UI (1:1 s src/amoled_ui.cpp) ──────────────────────────
  function drawWifiIcon(cx, cy, col) {
    fillCircle(cx, cy + 5, 2, col);
    drawArc(cx, cy + 5, 5, 6, 225, 315, col);
    drawArc(cx, cy + 5, 9, 10, 225, 315, col);
    drawArc(cx, cy + 5, 13, 14, 225, 315, col);
  }
  function drawBatteryIcon(x, cy, pct, col) {
    const y = cy - 7;
    drawRoundRect(x, y, 24, 14, 3, col);
    fillRect(x + 24, cy - 3, 3, 6, col);
    const fillW = Math.max(2, Math.min(18, Math.round(pct * 18 / 100)));
    fillRect(x + 3, y + 3, fillW, 8, col);
  }
  function drawIconGrid(cx, cy, col) {
    fillRoundRect(cx - 7, cy - 7, 6, 6, 1, col);
    fillRoundRect(cx + 1, cy - 7, 6, 6, 1, col);
    fillRoundRect(cx - 7, cy + 1, 6, 6, 1, col);
    fillRoundRect(cx + 1, cy + 1, 6, 6, 1, col);
  }
  function drawIconSparkle(cx, cy, col) {
    drawVLine(cx, cy - 7, 15, col);
    drawHLine(cx - 7, cy, 15, col);
    fillRect(cx - 2, cy - 2, 5, 5, col);
    setPx(cx - 3, cy - 3, col); setPx(cx + 3, cy - 3, col);
    setPx(cx - 3, cy + 3, col); setPx(cx + 3, cy + 3, col);
  }
  function drawIconPower(cx, cy, col) {
    drawArc(cx, cy + 1, 6, 7, 305, 235, col);
    fillRect(cx - 1, cy - 7, 3, 8, col);
  }
  function drawIconInfo(cx, cy, col) {
    drawCircle(cx, cy, 7, col);
    fillRect(cx - 1, cy - 4, 2, 2, col);
    fillRect(cx - 1, cy - 1, 2, 5, col);
  }
  function drawIconMinus(cx, cy, col) { fillRoundRect(cx - 10, cy - 2, 21, 4, 2, col); }
  function drawIconPlus(cx, cy, col) {
    fillRoundRect(cx - 10, cy - 2, 21, 4, 2, col);
    fillRoundRect(cx - 2, cy - 10, 4, 21, 2, col);
  }

  function drawRoundBtn(x, y, w, h, label, active = false, borderCol = COL.CARD_BORDER, font = F_MENU, fillOverride = null) {
    const fill = fillOverride !== null ? fillOverride : (active ? COL.CARD_ACTIVE : COL.CARD);
    const bdr = active ? COL.ACCENT : borderCol;
    fillRoundRect(x, y, w, h, 15, fill);
    drawRoundRect(x, y, w, h, 15, bdr);
    const up = toUpperCs(label);
    const f = pickFitFont(font, up, w - 14);
    drawTextMid(f, up, x + Math.floor(w / 2), y + Math.floor(h / 2), COL.TEXT);
  }

  function drawNavBtn(x, y, w, h, label, iconId, active, accentCol = COL.ACCENT, fillCol = null) {
    const fill = fillCol !== null ? fillCol : (active ? COL.CARD_ACTIVE : COL.CARD);
    const bdr = active ? accentCol : COL.CARD_BORDER;
    const ic = active ? accentCol : COL.TEXT_DIM;
    fillRoundRect(x, y, w, h, 16, fill);
    drawRoundRect(x, y, w, h, 16, bdr);
    const cx = x + Math.floor(w / 2), iy = y + 18;
    if (iconId === 0) drawIconGrid(cx, iy, ic);
    else if (iconId === 1) drawIconSparkle(cx, iy, ic);
    else if (iconId === 2) drawIconPower(cx, iy, ic);
    else drawIconInfo(cx, iy, ic);
    const up = toUpperCs(label);
    const f = pickFitFont(F_BADGE, up, w - 10);
    drawTextMid(f, up, cx, y + h - 14, COL.TEXT);
  }

  function drawTopBar() {
    const cy = 22;
    drawWifiIcon(TOP_PAD_X + 12, cy, COL.OK);
    drawBatteryIcon(TOP_PAD_X + 32, cy, 86, COL.TEXT);
    drawTextLeftMid(F_BADGE, '86%', TOP_PAD_X + 64, cy, COL.TEXT_DIM);

    const d = new Date();
    const ts = `${String(d.getDate()).padStart(2,'0')}.${String(d.getMonth()+1).padStart(2,'0')}. ${String(d.getHours()).padStart(2,'0')}:${String(d.getMinutes()).padStart(2,'0')}`;
    drawTextMid(pickFitFont(F_MENU, ts, 146), ts, 240, cy, COL.TEXT);

    let bleCol = COL.OK, bleBg = COL.OK_BG, bleTxt = 'ZÁVĚS';
    if (!state.fairyEnabled || state.bleState === 'disabled') {
      bleCol = COL.TEXT_DIM; bleBg = COL.CARD; bleTxt = 'BLE VYP';
    } else if (state.bleState === 'sending') {
      bleCol = COL.ACCENT; bleBg = COL.CARD_ACTIVE; bleTxt = 'POSÍLÁM';
    }
    const tw = textWidth(F_BADGE, bleTxt);
    const pw = tw + 26;
    const px = (480 - TOP_PAD_X) - pw;
    fillRoundRect(px, 8, pw, 28, 14, bleBg);
    drawRoundRect(px, 8, pw, 28, 14, dim565(bleCol, 1));
    fillCircle(px + 11, cy, 4, bleCol);
    drawTextLeftMid(F_BADGE, bleTxt, px + 20, cy, COL.TEXT);
    drawHLine(44, 42, 392, COL.DIVIDER);
  }

  function contextLine() {
    if (state.toast && Date.now() < state.toastUntil) return toUpperCs(state.toast);
    if (state.modeIdx === 6) {
      return `MOTIV · ${toUpperCs(getMotifName(state.motifId))}${state.motifCycle ? ' (STŘÍDÁNÍ)' : ''}`;
    }
    const autoActive = state.modeIdx === 0 && !state.simNight;
    if (state.simPlane && (autoActive || state.modeIdx === 2)) return 'LETADLO OKDUD52 · 4 KM';
    if (state.simRain && (autoActive || state.modeIdx === 3)) return 'RADAR · SRÁŽKY 24 KM';
    if (autoActive || state.modeIdx === 4) return `${MODES[state.modeIdx]} · 4 °C`;
    return `${MODES[state.modeIdx]} · 192.168.1.90`;
  }

  function drawMainPage() {
    const CELL = 12, GW = 258, GH = 258, GX = 111, GY = 47;
    fillRoundRect(GX, GY, GW, GH, 18, COL.PREVIEW_BG);
    drawRoundRect(GX, GY, GW, GH, 18, COL.CARD_BORDER);

    const f = currentFrame();
    for (let y = 0; y < CH; y++) {
      for (let x = 0; x < CW; x++) {
        const c = fGet(f, x, y);
        const px = GX + 9 + x * CELL + 6;
        const py = GY + 9 + y * CELL + 6;
        if (c === PX_OFF || (c > 180 && c !== PX_WHITE)) {
          fillRect(px - 1, py - 1, 3, 3, COL.LED_OFF);
        } else {
          const rgb = curtainByteTo565(c);
          fillCircle(px, py, 5, dim565(rgb, 2));
          fillCircle(px, py, 4, rgb);
        }
      }
    }

    const ctx = contextLine();
    const ctxF = pickFitFont(F_BADGE, ctx, 386);
    const pillW = Math.min(textWidth(ctxF, ctx) + 30, 414);
    fillRoundRect(Math.floor((480 - pillW) / 2), 310, pillW, 30, 15, COL.CARD);
    drawTextMid(ctxF, ctx, 240, 325, COL.TEXT);

    const br = currentBrightness();
    fillRoundRect(MID_X0, 346, 58, 50, 15, COL.CARD);
    drawRoundRect(MID_X0, 346, 58, 50, 15, COL.CARD_BORDER);
    drawIconMinus(MID_X0 + 29, 371, COL.TEXT);

    fillRoundRect(MID_X0 + MID_W - 58, 346, 58, 50, 15, COL.CARD);
    drawRoundRect(MID_X0 + MID_W - 58, 346, 58, 50, 15, COL.CARD_BORDER);
    drawIconPlus(MID_X0 + MID_W - 29, 371, COL.TEXT);

    const BX = 94, BW = 292;
    fillRoundRect(BX, 346, BW, 50, 15, COL.CARD);
    drawRoundRect(BX, 346, BW, 50, 15, COL.CARD_BORDER);
    const fillW = Math.max(18, Math.min(BW - 8, Math.floor(br * (BW - 8) / 100)));
    fillRoundRect(BX + 4, 350, fillW, 42, 11, COL.CARD_ACTIVE);
    drawTextMid(F_BTN, `JAS ${br} %`, 240, 371, COL.TEXT);

    const NW = 94, NG = 8;
    drawNavBtn(BOT_X0 + 0 * (NW + NG), BOT_Y, NW, BOT_H, 'REŽIM', 0, false);
    drawNavBtn(BOT_X0 + 1 * (NW + NG), BOT_Y, NW, BOT_H, 'MOTIVY', 1, state.modeIdx === 6);
    drawNavBtn(BOT_X0 + 2 * (NW + NG), BOT_Y, NW, BOT_H,
               state.fairyEnabled ? 'ZÁVĚS' : 'VYPNUTO', 2, state.fairyEnabled,
               state.fairyEnabled ? COL.OK : COL.WARN,
               state.fairyEnabled ? COL.OK_BG : COL.CARD);
    drawNavBtn(BOT_X0 + 3 * (NW + NG), BOT_Y, NW, BOT_H, 'INFO', 3, false);
  }

  function drawModesPage() {
    drawTextMid(F_TITLE, 'VÝBĚR REŽIMU', 240, 68, COL.TEXT);
    for (let i = 0; i < 7; i++) {
      const col = i % 2, row = Math.floor(i / 2);
      const x = MID_X0 + col * 220, y = 92 + row * 74, w = i === 6 ? MID_W : 208;
      drawRoundBtn(x, y, w, 62, MODES[i], state.modeIdx === i, COL.CARD_BORDER, F_BTN);
    }
    drawRoundBtn(140, BOT_Y, 200, BOT_H, 'ZPĚT', false, COL.CARD_BORDER, F_BTN);
  }

  function drawMotifsPage() {
    const list = allMotifs();
    const PER = 8, pages = Math.max(1, Math.ceil(list.length / PER));
    if (state.motifPage >= pages) state.motifPage = pages - 1;
    drawTextMid(F_TITLE, `MOTIVY (${state.motifPage + 1}/${pages})`, 240, 68, COL.TEXT);
    const start = state.motifPage * PER;
    for (let i = 0; i < PER; i++) {
      const idx = start + i;
      if (idx >= list.length) break;
      const col = i % 2, row = Math.floor(i / 2);
      const x = MID_X0 + col * 220, y = 92 + row * 72;
      const active = state.modeIdx === 6 && !state.motifCycle && state.motifId === list[idx].id;
      drawRoundBtn(x, y, 208, 60, list[idx].name, active, COL.CARD_BORDER, F_MENU);
    }
    drawRoundBtn(BOT_X0, BOT_Y, 62, BOT_H, '<', false, COL.CARD_BORDER, F_TITLE);
    drawRoundBtn(BOT_X0 + 70, BOT_Y, 126, BOT_H, state.motifCycle ? 'STŘÍDAT •' : 'STŘÍDAT',
                 state.modeIdx === 6 && state.motifCycle, COL.CARD_BORDER, F_MENU);
    drawRoundBtn(BOT_X0 + 204, BOT_Y, 62, BOT_H, '>', false, COL.CARD_BORDER, F_TITLE);
    drawRoundBtn(BOT_X0 + 274, BOT_Y, 126, BOT_H, 'ZPĚT', false, COL.CARD_BORDER, F_BTN);
  }

  function drawEditorPage() {
    if (!state.drawInited) {
      state.drawFrame = currentFrame().slice();
      state.drawInited = true;
    }
    const GX = 100, GY = 52, CELL = 14;
    fillRoundRect(GX - 6, GY - 6, CW * CELL + 12, CH * CELL + 12, 12, COL.PREVIEW_BG);
    drawRoundRect(GX - 6, GY - 6, CW * CELL + 12, CH * CELL + 12, 12, COL.CARD_BORDER);
    for (let y = 0; y < CH; y++) {
      for (let x = 0; x < CW; x++) {
        const c = fGet(state.drawFrame, x, y);
        fillRect(GX + x * CELL + 1, GY + y * CELL + 1, CELL - 2, CELL - 2,
                 c === PX_OFF ? 0x0841 : curtainByteTo565(c));
      }
    }
    for (let i = 0; i < 10; i++) {
      const bx = 33 + i * 42, by = 350;
      const rgb = PALETTE[i] === PX_OFF ? COL.LED_OFF : curtainByteTo565(PALETTE[i]);
      fillRoundRect(bx, by, 36, 36, 9, rgb);
      if (PALETTE[i] === PX_OFF) {
        drawLine(bx + 8, by + 8, bx + 28, by + 28, COL.ERR);
        drawLine(bx + 28, by + 8, bx + 8, by + 28, COL.ERR);
      }
      if (state.drawColor === PALETTE[i]) {
        drawRoundRect(bx - 2, by - 2, 40, 40, 11, COL.TEXT);
        drawRoundRect(bx - 1, by - 1, 38, 38, 10, COL.TEXT);
      }
    }
    const NW = 94, NG = 8;
    drawRoundBtn(BOT_X0 + 0 * (NW + NG), BOT_Y, NW, BOT_H, 'SMAZAT', false, COL.CARD_BORDER, F_MENU);
    drawRoundBtn(BOT_X0 + 1 * (NW + NG), BOT_Y, NW, BOT_H, 'POSLAT', true, COL.ACCENT, F_MENU);
    drawRoundBtn(BOT_X0 + 2 * (NW + NG), BOT_Y, NW, BOT_H, 'ULOŽIT', false, COL.OK, F_MENU, COL.OK_BG);
    drawRoundBtn(BOT_X0 + 3 * (NW + NG), BOT_Y, NW, BOT_H, 'ZPĚT', false, COL.CARD_BORDER, F_MENU);
  }

  function drawInfoPage() {
    drawTextMid(F_TITLE, 'WEB A NASTAVENÍ', 240, 64, COL.TEXT);
    fillRoundRect(MID_X0, 84, MID_W, 120, 16, COL.CARD);
    drawRoundRect(MID_X0, 84, MID_W, 120, 16, COL.CARD_BORDER);
    drawTextLeftMid(F_MENU, 'http://192.168.1.90/', MID_X0 + 16, 102, COL.ACCENT);
    drawTextLeftMid(F_SMALL, 'http://esp32-fairy-curtain.local/', MID_X0 + 16, 129, COL.TEXT);
    const bleUp = state.fairyEnabled ? (state.bleState === 'sending' ? 'SENDING' : 'READY') : 'DISABLED';
    drawTextLeftMid(F_BADGE, `BLE: ${bleUp} · BE:29:BB:00:22:C4`, MID_X0 + 16, 156, COL.TEXT_DIM);
    drawTextLeftMid(F_BADGE, 'BATERIE: 86 % (4,09 V) · NA BATERII', MID_X0 + 16, 183, COL.OK);

    drawRoundBtn(MID_X0, 214, 136, 58, 'KRESLIT', false, COL.ACCENT, F_MENU);
    drawRoundBtn(MID_X0 + 146, 214, 136, 58, 'TEST BAREV', false, COL.CARD_BORDER, F_MENU);
    drawRoundBtn(MID_X0 + 292, 214, 136, 58, 'ZNOVU BLE', false, COL.CARD_BORDER, F_MENU);

    const bPct = Math.round(state.amoledBright * 100 / 255);
    const sTxt = state.sleepSec === 0 ? 'ZHAS: NE' : `ZHAS ${state.sleepSec} S`;
    drawRoundBtn(MID_X0, 282, 136, 58, `JAS ${bPct} %`, false, COL.CARD_BORDER, F_MENU);
    drawRoundBtn(MID_X0 + 146, 282, 136, 58, sTxt, false, COL.CARD_BORDER, F_MENU);
    drawRoundBtn(MID_X0 + 292, 282, 136, 58, state.soundOn ? 'ZVUK ZAP' : 'ZVUK VYP', state.soundOn, COL.CARD_BORDER, F_MENU);

    const hint = 'KEY: REŽIM · BOOT: ZÁVĚS · PWR/DLAŇ: DISPLEJ';
    drawTextMid(pickFitFont(F_BADGE, hint, 436), hint, 240, 372, COL.TEXT_DIM);
    drawRoundBtn(140, BOT_Y, 200, BOT_H, 'ZPĚT', false, COL.CARD_BORDER, F_BTN);
  }

  // ─── Překreslení simulátoru + virtuálního závěsu ───────────────────────────
  const simCanvas = document.getElementById('sim-canvas');
  const simCurtain = document.getElementById('sim-curtain');
  const simDesc = document.getElementById('sim-curtain-desc');
  const simBadge = document.getElementById('sim-ble-badge');
  const simCtx = simCanvas ? simCanvas.getContext('2d') : null;
  const imgData = simCtx ? simCtx.createImageData(W, H) : null;

  function flushCanvas() {
    if (!simCtx || !imgData) return;
    const d = imgData.data;
    const dimScale = state.displayOn ? (0.45 + 0.55 * (state.amoledBright / 255)) : 0;
    for (let i = 0; i < W * H; i++) {
      const c = fb[i];
      const p = i * 4;
      if (!state.displayOn || c === 0) {
        d[p] = 0; d[p + 1] = 0; d[p + 2] = 0; d[p + 3] = 255;
      } else {
        d[p] = (((c >> 11) & 0x1F) * 255 / 31 * dimScale) | 0;
        d[p + 1] = (((c >> 5) & 0x3F) * 255 / 63 * dimScale) | 0;
        d[p + 2] = ((c & 0x1F) * 255 / 31 * dimScale) | 0;
        d[p + 3] = 255;
      }
    }
    simCtx.putImageData(imgData, 0, 0);
  }

  function renderSim() {
    if (!simCanvas) return;
    fillScreen(COL.BG);
    if (state.displayOn) {
      drawTopBar();
      if (state.page === 'main') drawMainPage();
      else if (state.page === 'modes') drawModesPage();
      else if (state.page === 'motifs') drawMotifsPage();
      else if (state.page === 'draw') drawEditorPage();
      else if (state.page === 'info') drawInfoPage();
    }
    flushCanvas();

    const f = currentFrame();
    drawVirtualCurtain(simCurtain, f, currentBrightness(), state.fairyEnabled);
    if (simDesc) {
      simDesc.textContent = state.fairyEnabled
        ? `400 RGB LED · jas ${currentBrightness()} % · režim ${MODES[state.modeIdx]}`
        : 'BLE uvolněno pro mobilní aplikaci Hello Fairy';
    }
    if (simBadge) {
      if (!state.fairyEnabled) {
        simBadge.className = 'ble-badge off';
        simBadge.textContent = 'BLE: DISABLED (volné pro mobil)';
      } else if (state.bleState === 'sending') {
        simBadge.className = 'ble-badge sending';
        simBadge.textContent = 'BLE: POSÍLÁM 6× DA PAKET…';
      } else {
        simBadge.className = 'ble-badge';
        simBadge.textContent = 'BLE: READY · MTU až 517 · 20×20';
      }
    }
  }

  // ─── Obsluha dotyku / myši na 480×480 plátně ───────────────────────────────
  function hit(x, y, rx, ry, rw, rh) { return x >= rx && x < rx + rw && y >= ry && y < ry + rh; }
  function adjustBright(delta) {
    let v = currentBrightness() + delta;
    v = Math.max(5, Math.min(100, v));
    if (state.simNight) state.brightNight = v; else state.brightDay = v;
    beep(1500, 14);
    log(`Jas závěsu: ${v} %`);
    renderSim();
  }
  function setBrightAbs(pct, sound = true) {
    pct = Math.max(5, Math.min(100, pct));
    if (currentBrightness() === pct) return;
    if (state.simNight) state.brightNight = pct; else state.brightDay = pct;
    if (sound) beep(1500, 14);
    renderSim();
  }
  function toggleCurtain() {
    state.fairyEnabled = !state.fairyEnabled;
    beep(state.fairyEnabled ? 1600 : 900, 22);
    setToast(state.fairyEnabled ? 'Závěs zapnut (BLE)' : 'BLE uvolněno pro mobil');
    if (state.fairyEnabled) triggerBleSend('znovupřipojení');
    else { state.bleState = 'disabled'; log('BLE: spojení uvolněno pro mobil'); }
    renderSim();
  }
  function cycleMode() {
    state.previewUntil = 0; state.testUntil = 0;
    state.modeIdx = (state.modeIdx + 1) % MODES.length;
    beep(1400, 18);
    triggerBleSend(`režim ${MODES[state.modeIdx]}`);
    renderSim();
  }

  function handleTap(x, y) {
    if (state.page === 'main') {
      if (hit(x, y, 310, 0, 170, 48)) { state.page = 'info'; beep(); renderSim(); return; }
      if (hit(x, y, 90, 46, 300, 270)) {
        if (state.modeIdx === 6) {
          const list = allMotifs();
          const curIdx = list.findIndex(m => m.id === state.motifId);
          state.motifId = list[(curIdx + 1) % list.length].id;
          state.motifCycle = false;
          beep(1500, 16);
          triggerBleSend(`motiv ${getMotifName(state.motifId)}`);
        } else {
          state.page = 'modes'; beep();
        }
        renderSim(); return;
      }
      if (hit(x, y, 0, 345, 88, 57)) { adjustBright(-10); return; }
      if (hit(x, y, 392, 345, 88, 57)) { adjustBright(10); return; }
      if (hit(x, y, 88, 345, 304, 57)) {
        let pct = Math.round(((x - 96) * 100 / 288) / 5) * 5;
        setBrightAbs(pct, true);
        log(`Jas závěsu: ${currentBrightness()} %`);
        return;
      }
      if (y >= 402) {
        if (x < 138) { state.page = 'modes'; beep(); renderSim(); return; }
        if (x < 240) { state.page = 'motifs'; beep(); renderSim(); return; }
        if (x < 342) { toggleCurtain(); return; }
        state.page = 'info'; beep(); renderSim(); return;
      }
    } else if (state.page === 'modes') {
      for (let i = 0; i < 7; i++) {
        const col = i % 2, row = Math.floor(i / 2);
        const bx = MID_X0 + col * 220 - 5, by = 92 + row * 74 - 5, bw = (i === 6 ? MID_W : 208) + 10;
        if (hit(x, y, bx, by, bw, 72)) {
          state.modeIdx = i; state.previewUntil = 0; state.testUntil = 0;
          beep(1600, 20);
          state.page = 'main';
          triggerBleSend(`režim ${MODES[i]}`);
          renderSim(); return;
        }
      }
      if (y >= 400 && x >= 100 && x <= 380) { state.page = 'main'; beep(); renderSim(); return; }
    } else if (state.page === 'motifs') {
      const list = allMotifs(), PER = 8, pages = Math.max(1, Math.ceil(list.length / PER));
      const start = state.motifPage * PER;
      for (let i = 0; i < PER; i++) {
        const idx = start + i;
        if (idx >= list.length) break;
        const col = i % 2, row = Math.floor(i / 2);
        if (hit(x, y, MID_X0 + col * 220 - 5, 92 + row * 72 - 4, 218, 68)) {
          state.motifId = list[idx].id; state.motifCycle = false; state.modeIdx = 6;
          state.previewUntil = 0; state.testUntil = 0;
          beep(1600, 20); state.page = 'main';
          triggerBleSend(`motiv ${list[idx].name}`);
          renderSim(); return;
        }
      }
      if (y >= 400) {
        if (x < BOT_X0 + 66 && pages > 1) { state.motifPage = (state.motifPage - 1 + pages) % pages; beep(); renderSim(); return; }
        if (x >= BOT_X0 + 66 && x < BOT_X0 + 200) {
          state.motifCycle = !state.motifCycle; state.modeIdx = 6;
          beep(1500, 18); state.page = 'main';
          log(`Střídání motivů: ${state.motifCycle ? 'ZAP' : 'VYP'}`);
          renderSim(); return;
        }
        if (x >= BOT_X0 + 200 && x < BOT_X0 + 270 && pages > 1) { state.motifPage = (state.motifPage + 1) % pages; beep(); renderSim(); return; }
        if (x >= BOT_X0 + 270) { state.page = 'main'; beep(); renderSim(); return; }
      }
    } else if (state.page === 'draw') {
      const GX = 100, GY = 52, CELL = 14;
      if (hit(x, y, GX, GY, CW * CELL, CH * CELL)) {
        fSet(state.drawFrame, Math.floor((x - GX) / CELL), Math.floor((y - GY) / CELL), state.drawColor);
        renderSim(); return;
      }
      for (let i = 0; i < 10; i++) {
        if (hit(x, y, 30 + i * 42, 346, 42, 48)) { state.drawColor = PALETTE[i]; beep(1500, 12); renderSim(); return; }
      }
      if (y >= 402) {
        if (x < 138) { state.drawFrame = makeFrame(); beep(1000, 20); renderSim(); return; }
        if (x < 240) {
          state.previewFrame = state.drawFrame.slice();
          state.previewUntil = Date.now() + 60000;
          beep(1700, 24); setToast('Odesláno na závěs (60 s)');
          state.page = 'main'; triggerBleSend('vlastní kresba'); renderSim(); return;
        }
        if (x < 342) {
          if (state.userMotifs.length >= USER_MAX) {
            beep(700, 40);
            setToast('Plná paměť motivů (max 16)');
            renderSim(); return;
          }
          const name = `Kresba ${state.userMotifs.length + 1}`;
          state.userMotifs.push({ name, frame: state.drawFrame.slice() });
          state.motifId = 100 + state.userMotifs.length - 1;
          state.motifCycle = false; state.modeIdx = 6;
          beep(1800, 26); setToast('Motiv uložen');
          state.page = 'main'; triggerBleSend(`uložen ${name}`); renderSim(); return;
        }
        state.page = 'main'; beep(); renderSim(); return;
      }
    } else if (state.page === 'info') {
      if (hit(x, y, MID_X0 - 4, 210, 144, 66)) { state.drawInited = false; state.page = 'draw'; beep(); renderSim(); return; }
      if (hit(x, y, MID_X0 + 142, 210, 144, 66)) {
        state.testUntil = Date.now() + 15000; beep(1600, 20); setToast('Test barev (15 s)');
        state.page = 'main'; triggerBleSend('test barev'); renderSim(); return;
      }
      if (hit(x, y, MID_X0 + 288, 210, 144, 66)) {
        state.fairyEnabled = true; beep(1400, 20); setToast('Znovu připojuji BLE…');
        state.page = 'main'; triggerBleSend('reconnect'); renderSim(); return;
      }
      if (hit(x, y, MID_X0 - 4, 278, 144, 66)) {
        state.amoledBright = state.amoledBright < 120 ? 160 : (state.amoledBright < 210 ? 255 : 90);
        beep(); renderSim(); return;
      }
      if (hit(x, y, MID_X0 + 142, 278, 144, 66)) {
        state.sleepSec = state.sleepSec === 30 ? 60 : (state.sleepSec === 60 ? 300 : (state.sleepSec === 300 ? 0 : 30));
        beep(); renderSim(); return;
      }
      if (hit(x, y, MID_X0 + 288, 278, 144, 66)) { state.soundOn = !state.soundOn; beep(); renderSim(); return; }
      if (y >= 398 && x >= 100 && x <= 380) { state.page = 'main'; beep(); renderSim(); return; }
    }
  }

  // Pointer události na simulátoru (klik, kreslení tahem, tažení jasu, swipe)
  if (simCanvas) {
    let down = false, downX = 0, downY = 0, dragBright = false, wokeOnDown = false;
    const coords = (e) => {
      const r = simCanvas.getBoundingClientRect();
      return [Math.round((e.clientX - r.left) * W / r.width), Math.round((e.clientY - r.top) * H / r.height)];
    };
    simCanvas.addEventListener('pointerdown', (e) => {
      e.preventDefault();
      simCanvas.setPointerCapture(e.pointerId);
      const [x, y] = coords(e);
      if (!state.displayOn) {
        state.displayOn = true; wokeOnDown = true; down = true;
        log('AMOLED: probuzeno dotykem');
        renderSim(); return;
      }
      down = true; wokeOnDown = false; downX = x; downY = y;
      dragBright = state.page === 'main' && hit(x, y, 88, 345, 304, 57);
      if (state.page === 'draw' && hit(x, y, 100, 52, 280, 280)) {
        fSet(state.drawFrame, Math.floor((x - 100) / 14), Math.floor((y - 52) / 14), state.drawColor);
        renderSim();
      }
    });
    simCanvas.addEventListener('pointermove', (e) => {
      if (!down || wokeOnDown) return;
      const [x, y] = coords(e);
      if (dragBright) {
        const pct = Math.round(((x - 96) * 100 / 288) / 5) * 5;
        setBrightAbs(pct, false);
      } else if (state.page === 'draw' && hit(x, y, 100, 52, 280, 280)) {
        const gx = Math.floor((x - 100) / 14), gy = Math.floor((y - 52) / 14);
        if (fGet(state.drawFrame, gx, gy) !== state.drawColor) {
          fSet(state.drawFrame, gx, gy, state.drawColor);
          renderSim();
        }
      }
    });
    simCanvas.addEventListener('pointerup', (e) => {
      if (!down) return;
      down = false;
      if (wokeOnDown) { wokeOnDown = false; return; }
      const [x, y] = coords(e);
      const dx = x - downX, dy = y - downY;
      if (dragBright) {
        dragBright = false;
        beep(1500, 12);
        log(`Jas závěsu: ${currentBrightness()} %`);
        return;
      }
      if (state.page === 'main' && downY < 345 && Math.abs(dx) > 70 && Math.abs(dx) > Math.abs(dy)) {
        cycleMode();
        return;
      }
      handleTap(downX, downY);
    });
  }

  // Fyzická tlačítka & přepínače scénářů
  const byId = (id) => document.getElementById(id);
  if (byId('btn-key')) byId('btn-key').addEventListener('click', () => {
    if (!state.displayOn) { state.displayOn = true; log('KEY: probuzeno'); renderSim(); return; }
    if (state.page !== 'main') { state.page = 'main'; beep(); renderSim(); }
    else cycleMode();
  });
  if (byId('btn-boot')) byId('btn-boot').addEventListener('click', () => {
    if (!state.displayOn) { state.displayOn = true; log('BOOT: probuzeno'); renderSim(); return; }
    toggleCurtain();
  });
  if (byId('btn-pwr')) byId('btn-pwr').addEventListener('click', () => {
    state.displayOn = !state.displayOn;
    log(`PWR: AMOLED ${state.displayOn ? 'rozsvícen' : 'zhasnut (závěs dál běží)'}`);
    renderSim();
  });
  if (byId('btn-palm')) byId('btn-palm').addEventListener('click', () => {
    state.displayOn = false;
    log('DLAŇ: AMOLED zhasnut (závěs dál běží)');
    renderSim();
  });

  if (byId('opt-plane')) byId('opt-plane').addEventListener('change', (e) => {
    state.simPlane = e.target.checked;
    if (state.modeIdx === 0) triggerBleSend(state.simPlane ? 'letadlo v okruhu' : 'letadlo odletělo');
    renderSim();
  });
  if (byId('opt-rain')) byId('opt-rain').addEventListener('change', (e) => {
    state.simRain = e.target.checked;
    if (state.modeIdx === 0) triggerBleSend(state.simRain ? 'srážky na radaru' : 'bez srážek');
    renderSim();
  });
  if (byId('opt-night')) byId('opt-night').addEventListener('change', (e) => {
    state.simNight = e.target.checked;
    log(`Noční režim: ${state.simNight ? 'ZAP (jas 15 %)' : 'VYP'}`);
    renderSim();
  });

  // ─── Galerie 15 vestavěných motivů (#motif-gallery) ────────────────────────
  const gal = document.getElementById('motif-gallery');
  if (gal) {
    BUILTIN_MOTIFS.forEach((m, idx) => {
      const card = document.createElement('div');
      card.className = 'motif-card';
      const cv = document.createElement('canvas');
      cv.width = 160; cv.height = 160;
      drawVirtualCurtain(cv, renderBuiltinMotif(idx), 90, true);
      const lbl = document.createElement('span');
      lbl.textContent = toUpperCs(m.name);
      card.appendChild(cv);
      card.appendChild(lbl);
      card.addEventListener('click', () => {
        state.displayOn = true;
        state.page = 'main';
        state.modeIdx = 6;
        state.motifId = idx;
        state.motifCycle = false;
        state.previewUntil = 0; state.testUntil = 0;
        triggerBleSend(`motiv ${m.name}`);
        renderSim();
        const simSec = document.getElementById('simulator');
        if (simSec) simSec.scrollIntoView({ behavior: 'smooth' });
      });
      gal.appendChild(card);
    });
  }

  // ─── Interaktivní ukázka webové administrace (#web-admin) ─────────────────
  const waRoot = document.getElementById('web-admin');
  if (waRoot) {
    const waTabs = waRoot.querySelectorAll('.wa-tabs button');
    const waPanes = waRoot.querySelectorAll('.wa-pane');
    waTabs.forEach((b) => b.addEventListener('click', () => {
      waTabs.forEach((x) => {
        const active = x === b;
        x.classList.toggle('on', active);
        x.setAttribute('aria-selected', active ? 'true' : 'false');
      });
      waPanes.forEach((p) => p.classList.toggle('on', p.id === 'wa-' + b.dataset.wa));
    }));

    let waMode = 6, waMotif = 0, waBri = 60;
    const waPv = document.getElementById('wa-preview');
    const waCap = document.getElementById('wa-pv-cap');
    const waPwrPill = document.getElementById('wa-pwr-pill');
    const waBriInp = document.getElementById('wa-bri');
    const waBriVal = document.getElementById('wa-bri-val');
    const waModeNames = ['automat (hodiny)', 'hodiny', 'letadlo', 'radar ČHMÚ', 'počasí', 'střídání', 'motiv'];

    function waFrameForMode(m) {
      if (m === 6) return renderBuiltinMotif(waMotif);
      if (m === 2) return renderPlaneFrame();
      if (m === 3) return renderRadarFrame();
      if (m === 4) return renderForecastFrame();
      return renderClockFrame(new Date());
    }
    function renderWaPreview() {
      if (!waPv) return;
      drawVirtualCurtain(waPv, waFrameForMode(waMode), waBri, true);
      if (waCap) {
        waCap.textContent = (waMode === 6 ? `motiv ${BUILTIN_MOTIFS[waMotif].name}` : waModeNames[waMode]) + ' · připojeno';
      }
      if (waPwrPill) waPwrPill.innerHTML = `<i></i>Svítí · ${waBri} %`;
    }

    waRoot.querySelectorAll('#wa-modes button').forEach((b) => b.addEventListener('click', () => {
      waMode = parseInt(b.dataset.wm, 10);
      waRoot.querySelectorAll('#wa-modes button').forEach((x) => x.classList.toggle('on', x === b));
      renderWaPreview();
    }));
    if (waBriInp) waBriInp.addEventListener('input', () => {
      waBri = parseInt(waBriInp.value, 10);
      if (waBriVal) waBriVal.textContent = `${waBri} %`;
      renderWaPreview();
    });

    const waMgrid = document.getElementById('wa-mgrid');
    if (waMgrid) {
      [0, 1, 2, 3, 4, 14].forEach((idx) => {
        const item = document.createElement('div');
        item.className = 'wa-mt' + (idx === waMotif ? ' on' : '');
        const c = document.createElement('canvas');
        c.width = 96; c.height = 96;
        drawVirtualCurtain(c, renderBuiltinMotif(idx), 90, true);
        const s = document.createElement('span');
        s.textContent = BUILTIN_MOTIFS[idx].name;
        item.appendChild(c); item.appendChild(s);
        item.addEventListener('click', () => {
          waMotif = idx; waMode = 6;
          waMgrid.querySelectorAll('.wa-mt').forEach((x) => x.classList.remove('on'));
          item.classList.add('on');
          waRoot.querySelectorAll('#wa-modes button').forEach((x) => x.classList.toggle('on', x.dataset.wm === '6'));
          renderWaPreview();
        });
        waMgrid.appendChild(item);
      });
    }

    const waBanner = document.getElementById('wa-plan-banner');
    const waTilePlan = document.getElementById('wa-tile-plan');
    waRoot.querySelectorAll('#wa-off-btns button').forEach((b) => b.addEventListener('click', () => {
      const t = b.dataset.off;
      waRoot.querySelectorAll('#wa-off-btns button').forEach((x) => x.classList.toggle('on', x === b));
      if (waBanner) waBanner.innerHTML = `Dnes západ slunce v <b>16:01</b> (východ 07:45). Závěs se sám zapne v <b>16:01</b> a vypne v <b>${t}</b> — přes den ani po ${t} nesvítí.`;
      if (waTilePlan) {
        waTilePlan.textContent = `16:01 – ${t}`;
        if (waTilePlan.nextElementSibling) waTilePlan.nextElementSibling.textContent = `teď svítí · vypne v ${t}`;
      }
    }));

    const waApp = waRoot.querySelector('.wa-app');
    const waFdec = document.getElementById('wa-fdec');
    const waFinc = document.getElementById('wa-finc');
    const waThm = document.getElementById('wa-thm');
    let waLight = false, waFs = 0;
    function syncWaUi() {
      if (!waApp) return;
      waApp.classList.toggle('wa-light', waLight);
      waApp.classList.toggle('wa-fs1', waFs === 1);
      waApp.classList.toggle('wa-fs2', waFs === 2);
      if (waThm) waThm.textContent = waLight ? '🌙' : '☀';
      if (waFdec) waFdec.disabled = waFs <= 0;
      if (waFinc) waFinc.disabled = waFs >= 2;
    }
    if (waThm) waThm.addEventListener('click', () => { waLight = !waLight; syncWaUi(); });
    if (waFdec) waFdec.addEventListener('click', () => { waFs = Math.max(0, waFs - 1); syncWaUi(); });
    if (waFinc) waFinc.addEventListener('click', () => { waFs = Math.min(2, waFs + 1); syncWaUi(); });
    syncWaUi();

    renderWaPreview();
  }

  // Spuštění simulátoru a minutová aktualizace hodin
  log('Simulátor připraven · Hello Fairy 20×20 (MTU až 517)');
  renderSim();
  setInterval(() => {
    if (state.toast && Date.now() >= state.toastUntil) { state.toast = ''; renderSim(); }
    else if (state.displayOn && state.page === 'main') renderSim();
  }, 1000);
})();
