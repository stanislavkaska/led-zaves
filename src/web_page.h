/**
 * @file    web_page.h
 * @brief   Vestavěná webová administrace ESP32 Fairy Curtain (HTML + CSS + JS).
 *
 * Tmavé smaragdově zelené AMOLED téma sladěné s webem led.zkusmo.cz a dotykovým
 * displejem krabičky. 100% soběstačné bez externích souborů (funguje i v AP
 * režimu bez internetu). Všechny vstupy mají data-k="<key>" shodný se Settings.
 */
#pragma once

#include <pgmspace.h>

static const char WEB_PAGE[] PROGMEM = R"HTML(<!doctype html>
<html lang="cs"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>LED závěs — ovládání a nastavení</title>
<link rel="icon" href="data:image/svg+xml,<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 100 100'><rect width='100' height='100' rx='22' fill='%23168744'/><circle cx='18' cy='18' r='5.6' fill='%2307381b'/><circle cx='34' cy='18' r='5.6' fill='%2307381b'/><circle cx='50' cy='18' r='5.6' fill='%23ffffff'/><circle cx='66' cy='18' r='5.6' fill='%2307381b'/><circle cx='82' cy='18' r='5.6' fill='%2307381b'/><circle cx='18' cy='34' r='5.6' fill='%2307381b'/><circle cx='34' cy='34' r='5.6' fill='%23ffffff'/><circle cx='50' cy='34' r='5.6' fill='%23ffffff'/><circle cx='66' cy='34' r='5.6' fill='%23ffffff'/><circle cx='82' cy='34' r='5.6' fill='%2307381b'/><circle cx='18' cy='50' r='5.6' fill='%2307381b'/><circle cx='34' cy='50' r='5.6' fill='%23ffffff'/><circle cx='50' cy='50' r='5.6' fill='%23ffffff'/><circle cx='66' cy='50' r='5.6' fill='%23ffffff'/><circle cx='82' cy='50' r='5.6' fill='%2307381b'/><circle cx='18' cy='66' r='5.6' fill='%23ffffff'/><circle cx='34' cy='66' r='5.6' fill='%23ffffff'/><circle cx='50' cy='66' r='5.6' fill='%23ffffff'/><circle cx='66' cy='66' r='5.6' fill='%23ffffff'/><circle cx='82' cy='66' r='5.6' fill='%23ffffff'/><circle cx='18' cy='82' r='5.6' fill='%2307381b'/><circle cx='34' cy='82' r='5.6' fill='%2307381b'/><circle cx='50' cy='82' r='5.6' fill='%23ffffff'/><circle cx='66' cy='82' r='5.6' fill='%2307381b'/><circle cx='82' cy='82' r='5.6' fill='%2307381b'/></svg>">
<style>
:root{
  color-scheme:dark;font-size:15px;
  --bg:#040806;--bg2:#09130d;--card:#0c1a13;--card2:#102419;
  --ln:#163a27;--ln2:#22593b;--tx:#f0f8f3;--dim:#9ec0ac;--mut:#688a77;
  --ac:#22c55e;--ac2:#34e388;--acl:#6ee7a8;--ok:#42ff52;--warn:#f59e0b;--bad:#ef4444;
  --glow:rgba(34,197,94,.22)
}
html.fs1{font-size:17.5px}
html.fs2{font-size:20px}
html.light{
  color-scheme:light;
  --bg:#f1f7f3;--bg2:#e6f2ea;--card:#ffffff;--card2:#eaf5ee;
  --ln:#cde2d5;--ln2:#8ec2a3;--tx:#0e2418;--dim:#335943;--mut:#587a66;
  --ac:#16a34a;--ac2:#15803d;--acl:#15803d;--ok:#16a34a;--glow:rgba(22,163,74,.18)
}
html,body{overflow-x:clip}
*{box-sizing:border-box;margin:0;padding:0;-webkit-tap-highlight-color:transparent}
button,input,select,label{touch-action:manipulation}
body{
  font:1rem/1.5 system-ui,-apple-system,"Segoe UI",Roboto,sans-serif;
  background:radial-gradient(ellipse 80% 42% at 50% -10%,rgba(20,122,67,.22),transparent 70%),var(--bg);
  color:var(--tx);min-height:100vh;-webkit-font-smoothing:antialiased;padding-bottom:calc(84px + env(safe-area-inset-bottom))
}
html.light body{background:radial-gradient(ellipse 80% 42% at 50% -10%,rgba(22,163,74,.12),transparent 70%),var(--bg)}
a{color:var(--acl);text-decoration:none}a:hover{text-decoration:underline}
.wrap{max-width:900px;margin:0 auto;padding:0 16px}

/* Hlavička */
header{
  position:sticky;top:0;z-index:40;background:rgba(4,8,6,.88);
  backdrop-filter:blur(12px);border-bottom:1px solid var(--ln);
  transition:background .2s,box-shadow .2s
}
header.scrolled{
  background:rgba(4,8,6,.96);
  box-shadow:0 12px 28px rgba(0,0,0,.55)
}
html.light header{background:rgba(241,247,243,.92)}
html.light header.scrolled{
  background:rgba(241,247,243,.97);
  box-shadow:0 8px 22px rgba(14,36,24,.10)
}
.h-in{display:flex;align-items:center;justify-content:space-between;gap:10px;padding:11px 0;flex-wrap:wrap}
.brand{display:flex;align-items:center;gap:11px}
.bico{
  width:38px;height:38px;border-radius:11px;flex:none;display:grid;place-items:center;
  background:linear-gradient(135deg,#147a3f,#22c55e);box-shadow:0 0 18px var(--glow)
}
.brand h1{font-size:1.14rem;font-weight:700;line-height:1.15;letter-spacing:-.01em}
#sub{font-size:.8rem;color:var(--mut)}
.h-right{display:flex;align-items:center;gap:8px;flex-wrap:wrap}
.pills{display:flex;gap:6px;flex-wrap:wrap}
.pill{
  display:inline-flex;align-items:center;gap:6px;padding:4px 10px;border-radius:999px;
  font-size:.8rem;font-weight:600;border:1px solid var(--ln);background:var(--card);color:var(--dim)
}
.pill i{width:7px;height:7px;border-radius:50%;background:var(--mut)}
.pill.ok{border-color:rgba(66,255,82,.38);background:rgba(16,52,30,.7);color:#a6f7b5}
.pill.ok i{background:var(--ok);box-shadow:0 0 8px var(--ok)}
.pill.warn{border-color:rgba(245,158,11,.45);background:rgba(64,42,10,.6);color:#fde68a}
.pill.warn i{background:var(--warn)}
.pill.bad{border-color:rgba(239,68,68,.45);background:rgba(68,18,18,.6);color:#fecaca}
.pill.bad i{background:var(--bad)}
html.light .pill.ok{border-color:#86efac;background:#dcfce7;color:#14532d}
html.light .pill.warn{border-color:#fcd34d;background:#fef3c7;color:#78350f}
html.light .pill.bad{border-color:#fca5a5;background:#fee2e2;color:#7f1d1d}
.tctls{display:flex;gap:4px;align-items:center}
.tbtn{
  border:1px solid var(--ln2);background:var(--card);color:var(--tx);
  padding:4px 9px;border-radius:9px;font:inherit;font-size:.82rem;font-weight:700;
  cursor:pointer;line-height:1.25;transition:.15s
}
.tbtn:hover{border-color:var(--ac);background:var(--card2)}
.tbtn:disabled{opacity:.38;cursor:not-allowed}

/* Navigace (5 hlavních záložek) */
nav{
  display:grid;grid-template-columns:repeat(5,minmax(0,1fr));gap:6px;
  padding:4px 0 14px
}
nav button{
  border:1px solid var(--ln);background:var(--card);color:var(--dim);
  padding:8px 6px;border-radius:11px;font:inherit;font-size:.88rem;font-weight:600;
  cursor:pointer;transition:.15s;white-space:nowrap;overflow:hidden;text-overflow:ellipsis
}
nav button:hover{border-color:var(--ln2);color:var(--tx);background:var(--card2)}
nav button.on{
  background:linear-gradient(135deg,#15803d,#22c55e);border-color:transparent;
  color:#fff;box-shadow:0 4px 16px var(--glow)
}

main.wrap{padding:18px 16px 24px}
section{display:none}section.on{display:block}

/* Karty a rozvržení */
.card{
  background:var(--card);border:1px solid var(--ln);border-radius:16px;
  padding:16px 18px;margin-bottom:14px
}
html.light .card,html.light .tile{box-shadow:0 2px 10px rgba(14,36,24,.05)}
.card h2{
  font-size:1rem;font-weight:700;margin-bottom:11px;display:flex;align-items:center;
  justify-content:space-between;gap:8px;color:var(--tx)
}
.card h2 .tag{font-size:.74rem;font-weight:600;color:var(--acl);background:rgba(34,197,94,.12);border:1px solid var(--ln);padding:2px 8px;border-radius:999px}
.hero-grid{display:grid;grid-template-columns:252px minmax(0,1fr);gap:18px;align-items:start}
.grid2{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:12px}
.tiles{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:10px;margin-bottom:14px}
.tile{
  background:var(--card);border:1px solid var(--ln);border-radius:14px;padding:12px 14px;
  display:flex;flex-direction:column;gap:3px
}
.tile b{font-size:.74rem;text-transform:uppercase;letter-spacing:.05em;color:var(--mut)}
.tile strong{font-size:1rem;color:var(--tx);font-weight:700}
.tile span{font-size:.82rem;color:var(--dim)}
.tile.click{cursor:pointer;transition:.15s}.tile.click:hover{border-color:var(--ac2);background:var(--card2)}

/* Zářící náhled závěsu */
.pv-box{
  background:radial-gradient(circle at 50% 0%,rgba(20,96,54,.24),#030805 72%);
  border:1px solid var(--ln2);border-radius:18px;padding:12px;
  box-shadow:0 12px 34px rgba(0,0,0,.45),0 0 28px rgba(34,197,94,.1)
}
html.light .pv-box{background:#0b1a11;box-shadow:0 8px 24px rgba(14,36,24,.18)}
#pv{display:block;width:100%;aspect-ratio:1;border-radius:11px;background:#020604}
#pvt{margin-top:9px;text-align:center;font-size:.8rem;color:#6ee7a8;font-weight:600}

/* Formulářové řádky */
.row{
  display:flex;justify-content:space-between;align-items:center;gap:12px;
  padding:9px 0;border-top:1px solid var(--ln)
}
.row:first-of-type{border-top:0;padding-top:2px}
.row label{flex:1;font-size:.94rem;color:var(--tx)}
.row small{display:block;color:var(--mut);font-size:.8rem;margin-top:1px}
input[type=number],input[type=text],input[type=password],input[type=time],select{
  width:170px;max-width:52%;padding:8px 11px;border:1px solid var(--ln2);border-radius:10px;
  background:var(--bg2);color:var(--tx);font:inherit;font-size:.93rem;outline:none
}
select{
  width:auto;min-width:170px;max-width:64%;padding:8px 12px;
  background-color:#11281c;border-color:#2c754d;font-weight:600;cursor:pointer
}
select:hover{border-color:var(--ac2);background-color:#163424}
select option{background:#0c1a13;color:#f0f8f3;font-weight:500}
html.light select{background-color:#ffffff;border-color:#74b991;color:#0e2418}
html.light select:hover{background-color:#f0faf4;border-color:var(--ac)}
html.light select option{background:#ffffff;color:#0e2418}
input:focus,select:focus{border-color:var(--ac2);box-shadow:0 0 0 2px rgba(52,227,136,.18)}
input[type=range]{width:170px;accent-color:var(--ac);cursor:pointer}
input[type=checkbox]{width:20px;height:20px;accent-color:var(--ac);cursor:pointer}

/* Tlačítka a přepínače */
.seg{display:flex;gap:6px;flex-wrap:wrap}
.seg button{
  border:1px solid var(--ln2);background:var(--bg2);color:var(--dim);
  padding:8px 12px;border-radius:10px;cursor:pointer;font:inherit;font-size:.88rem;font-weight:600;transition:.15s
}
.seg button:hover{color:var(--tx);border-color:var(--ac)}
.seg button.on{background:linear-gradient(135deg,#15803d,#22c55e);color:#fff;border-color:transparent;box-shadow:0 3px 12px var(--glow)}
.seg button:disabled,input:disabled,select:disabled{opacity:.38;cursor:not-allowed}

.btn{
  border:1px solid transparent;background:linear-gradient(135deg,#15803d,#22c55e);color:#fff;
  padding:9px 15px;border-radius:10px;font:inherit;font-size:.93rem;font-weight:600;cursor:pointer;transition:.15s
}
.btn:hover{filter:brightness(1.08)}
.btn.sec{background:var(--card2);border-color:var(--ln2);color:var(--tx)}
.btn.sec:hover{border-color:var(--ac)}
.btn.bad{background:#7f1d1d;border-color:#b91c1c;color:#fee2e2}
html.light .btn.bad{background:#dc2626;border-color:#b91c1c;color:#fff}
.btn.sm{padding:5px 10px;font-size:.82rem;border-radius:8px}
.btns{display:flex;gap:8px;flex-wrap:wrap;margin-top:10px}

.qctl{display:flex;flex-direction:column;gap:14px}
.qblk label.qlab{display:flex;justify-content:space-between;font-size:.8rem;font-weight:700;text-transform:uppercase;letter-spacing:.05em;color:var(--acl);margin-bottom:7px}
.bri-bar{display:flex;align-items:center;gap:10px;background:var(--bg2);border:1px solid var(--ln);border-radius:12px;padding:9px 12px}
.bri-bar input{flex:1;width:auto}
.bri-val{font-weight:700;min-width:48px;text-align:right;color:var(--tx);font-variant-numeric:tabular-nums}

.banner{
  background:rgba(20,96,54,.18);border:1px solid var(--ln2);border-left:3px solid var(--ac);
  border-radius:12px;padding:11px 14px;margin-bottom:12px;font-size:.9rem;color:var(--dim)
}
html.light .banner{background:#e3f5ea}
.banner b{color:var(--tx)}
.warn{color:#d97706;font-size:.88rem;margin-bottom:8px}
.mut{color:var(--mut);font-size:.86rem;margin-top:6px}
.kv{display:grid;grid-template-columns:auto 1fr;gap:5px 16px;font-size:.9rem}
.kv b{font-weight:500;color:var(--mut)}
.kv span{color:var(--tx);word-break:break-word}
.list div{padding:9px 10px;border-top:1px solid var(--ln);cursor:pointer;border-radius:8px;transition:.12s}
.list div:first-child{border-top:0}
.list div:hover{background:var(--card2)}
progress{width:100%;height:10px;accent-color:var(--ac);margin-top:8px}

/* Galerie motivů + Editor */
.mgrid{display:grid;grid-template-columns:repeat(auto-fill,minmax(108px,1fr));gap:10px}
.mt{
  background:var(--bg2);border:1px solid var(--ln);border-radius:12px;padding:7px;
  text-align:center;font-size:.82rem;transition:.15s
}
.mt:hover{border-color:var(--ln2)}
.mt.on{border-color:var(--ac2);box-shadow:0 0 0 1px var(--ac2),0 4px 16px var(--glow)}
.mt canvas{width:100%;aspect-ratio:1;background:#020604;border-radius:8px;display:block;margin-bottom:5px;cursor:pointer}
.mt .mn{font-weight:600;color:var(--tx);white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
.mt .mb{display:flex;gap:4px;justify-content:center;flex-wrap:wrap;margin-top:5px}
.mt button{
  font:inherit;font-size:.75rem;padding:3px 7px;border:1px solid var(--ln2);
  background:var(--card);color:var(--dim);border-radius:6px;cursor:pointer
}
.mt button:hover{color:var(--tx);border-color:var(--ac)}
#ecv{
  display:block;width:100%;max-width:380px;aspect-ratio:1;margin:8px auto;
  background:#020604;border:1px solid var(--ln2);border-radius:12px;touch-action:none;cursor:crosshair
}
.pal{display:flex;gap:8px;flex-wrap:wrap;align-items:center;justify-content:center;margin:10px 0}
.pal b{width:30px;height:30px;border-radius:50%;border:2px solid var(--ln2);cursor:pointer;display:inline-block}
.pal b.on{border-color:var(--tx);box-shadow:0 0 0 2px var(--ac)}

/* Přilepená lišta uložení změn */
#savebar{
  position:fixed;left:50%;bottom:14px;transform:translate(-50%,120px);z-index:50;
  width:min(620px,calc(100% - 24px));background:rgba(10,30,19,.96);
  border:1px solid var(--ac);border-radius:14px;padding:10px 14px;
  display:flex;align-items:center;justify-content:space-between;gap:10px;
  box-shadow:0 12px 36px rgba(0,0,0,.65),0 0 24px var(--glow);transition:transform .22s ease
}
html.light #savebar{background:rgba(255,255,255,.97);box-shadow:0 10px 30px rgba(14,36,24,.18)}
#savebar.show{transform:translate(-50%,0)}
#savebar span{font-size:.9rem;font-weight:600;color:var(--tx)}

#toast{
  position:fixed;left:50%;top:18px;transform:translate(-50%,-16px);z-index:60;
  background:#0d2e1b;border:1px solid var(--ac2);color:#fff;padding:9px 16px;border-radius:10px;
  font-size:.9rem;font-weight:600;opacity:0;pointer-events:none;transition:.25s;
  box-shadow:0 8px 24px rgba(0,0,0,.5)
}
#toast.on{opacity:1;transform:translate(-50%,0)}

footer{text-align:center;color:var(--mut);font-size:.84rem;padding:6px 16px 24px}
footer a{color:var(--acl);font-weight:600}

.off-box{display:flex;flex-direction:column;align-items:flex-end;gap:6px}
@media(max-width:740px){
  .wrap{padding:0 12px}
  header{position:static}
  .h-in{padding:10px 0 6px;gap:8px}
  .h-right{width:100%;justify-content:space-between}
  nav{display:flex;flex-wrap:wrap;gap:6px;padding:4px 0 8px}
  nav button{flex:1 1 30%;min-height:42px;padding:8px 6px}
  main.wrap{padding:14px 12px 24px}
  .card{padding:14px 13px;border-radius:14px;margin-bottom:12px}
  .hero-grid,.grid2{grid-template-columns:1fr;gap:14px}
  .pv-box{max-width:240px;margin:0 auto}
  .tiles{grid-template-columns:repeat(2,minmax(0,1fr));gap:8px}
  .tiles .tile:first-child{grid-column:1 / -1}
  #modes{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:7px}
  #modes button[data-m="AUTO"]{grid-column:1 / -1}
  #modes button,.btn,.tbtn{min-height:42px}
  .tbtn{padding:6px 12px}
  .qacts{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:8px}
  .qacts #qfairy{grid-column:1 / -1}
  .bri-bar{padding:11px 12px}
  input[type=range]{height:28px}
  input[type=checkbox]{width:24px;height:24px;flex:none}
  .mgrid{grid-template-columns:repeat(3,minmax(0,1fr));gap:8px}
  .pal b{width:36px;height:36px}
  #savebar{bottom:max(10px,env(safe-area-inset-bottom));width:calc(100% - 20px);padding:10px 12px;flex-wrap:wrap}
  #savebar>div{margin-left:auto}
}
@media(max-width:560px){
  .tiles{grid-template-columns:1fr}
  .row{flex-direction:column;align-items:stretch;gap:7px;padding:10px 0}
  .row:has(input[type=checkbox]){flex-direction:row;align-items:center}
  input[type=number],input[type=text],input[type=password],input[type=time],select,input[type=range]{max-width:100%;width:100%;min-height:42px}
  .off-box{width:100%;align-items:stretch}
  #quick-off{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:6px}
  #quick-off button{width:100%;min-height:38px}
  .kv{grid-template-columns:minmax(84px,auto) 1fr;gap:6px 12px}
}
@media(max-width:360px){
  .mgrid{grid-template-columns:repeat(2,minmax(0,1fr))}
}
</style></head><body>

<header><div class="wrap">
  <div class="h-in">
    <div class="brand">
      <div class="bico" aria-hidden="true">
        <svg viewBox="0 0 24 24" width="26" height="26" fill="none">
          <circle cx="3.6" cy="3.6" r="1.45" fill="#063318"/><circle cx="7.8" cy="3.6" r="1.45" fill="#063318"/><circle cx="12" cy="3.6" r="1.45" fill="#fff"/><circle cx="16.2" cy="3.6" r="1.45" fill="#063318"/><circle cx="20.4" cy="3.6" r="1.45" fill="#063318"/>
          <circle cx="3.6" cy="7.8" r="1.45" fill="#063318"/><circle cx="7.8" cy="7.8" r="1.45" fill="#fff"/><circle cx="12" cy="7.8" r="1.45" fill="#fff"/><circle cx="16.2" cy="7.8" r="1.45" fill="#fff"/><circle cx="20.4" cy="7.8" r="1.45" fill="#063318"/>
          <circle cx="3.6" cy="12" r="1.45" fill="#063318"/><circle cx="7.8" cy="12" r="1.45" fill="#fff"/><circle cx="12" cy="12" r="1.45" fill="#fff"/><circle cx="16.2" cy="12" r="1.45" fill="#fff"/><circle cx="20.4" cy="12" r="1.45" fill="#063318"/>
          <circle cx="3.6" cy="16.2" r="1.45" fill="#fff"/><circle cx="7.8" cy="16.2" r="1.45" fill="#fff"/><circle cx="12" cy="16.2" r="1.45" fill="#fff"/><circle cx="16.2" cy="16.2" r="1.45" fill="#fff"/><circle cx="20.4" cy="16.2" r="1.45" fill="#fff"/>
          <circle cx="3.6" cy="20.4" r="1.45" fill="#063318"/><circle cx="7.8" cy="20.4" r="1.45" fill="#063318"/><circle cx="12" cy="20.4" r="1.45" fill="#fff"/><circle cx="16.2" cy="20.4" r="1.45" fill="#063318"/><circle cx="20.4" cy="20.4" r="1.45" fill="#063318"/>
        </svg>
      </div>
      <div><h1>LED závěs</h1><div id="sub">načítám…</div></div>
    </div>
    <div class="h-right">
      <div class="pills">
        <span class="pill" id="p-ble"><i></i><span>BLE</span></span>
        <span class="pill" id="p-pwr"><i></i><span>Závěs</span></span>
        <span class="pill" id="p-bat"><i></i><span>—</span></span>
      </div>
      <div class="tctls">
        <button type="button" class="tbtn" id="b-fdec" onclick="stepFs(-1)" title="Zmenšit písmo">A−</button>
        <button type="button" class="tbtn" id="b-finc" onclick="stepFs(1)" title="Zvětšit písmo">A+</button>
        <button type="button" class="tbtn" id="b-thm" onclick="toggleTheme()" title="Přepnout světlý / tmavý režim">☀</button>
      </div>
    </div>
  </div>
  <nav id="nav"></nav>
</div></header>

<main class="wrap">

<!-- 1. PŘEHLED -->
<section id="s-prehled">
  <div class="card">
    <div class="hero-grid">
      <div class="pv-box">
        <canvas id="pv" width="240" height="240"></canvas>
        <div id="pvt">načítám…</div>
      </div>
      <div class="qctl">
        <div class="qblk">
          <label class="qlab"><span>Režim zobrazení</span><span id="q-mode-txt"></span></label>
          <div class="seg" id="modes">
            <button data-m="AUTO">Automat</button>
            <button data-m="MOTIF">Motivy</button>
            <button data-m="CLOCK">Hodiny</button>
            <button data-m="FORECAST">Počasí</button>
            <button data-m="PLANE">Letadla</button>
            <button data-m="RADAR">Radar</button>
            <button data-m="ROTATE">Střídání</button>
          </div>
        </div>
        <div class="qblk">
          <label class="qlab"><span>Jas LED závěsu</span><span id="qbri-note">okamžitá změna</span></label>
          <div class="bri-bar">
            <input type="range" id="qbri" min="1" max="100" value="60">
            <span class="bri-val" id="qbriv">60 %</span>
          </div>
        </div>
        <div class="qblk">
          <label class="qlab"><span>Rychlé akce</span></label>
          <div class="btns qacts" style="margin-top:0">
            <button class="btn" id="qfairy" onclick="toggleFairy()">Závěs: ZAPNUTO</button>
            <button class="btn sec" onclick="post('/api/curtain/test')">Test barev</button>
            <button class="btn sec" onclick="tab('motivy')">Vybrat motiv</button>
          </div>
        </div>
      </div>
    </div>
  </div>

  <div class="tiles">
    <div class="tile click" onclick="tab('plan')">
      <b>Plán svícení</b>
      <strong id="t-plan">—</strong>
      <span id="t-sun">západ slunce: —</span>
    </div>
    <div class="tile click" onclick="tab('data')">
      <b>Počasí</b>
      <strong id="t-fc">—</strong>
      <span id="t-fc2">—</span>
    </div>
    <div class="tile click" onclick="tab('data')">
      <b>Letadla a radar</b>
      <strong id="t-air">—</strong>
      <span id="t-rain">—</span>
    </div>
  </div>

  <div class="card">
    <h2>Stav krabičky</h2>
    <div class="kv" id="st"></div>
  </div>
</section>

<!-- 2. MOTIVY & KRESLENÍ -->
<section id="s-motivy">
  <div class="card">
    <h2>15 vánočních motivů <span class="tag">klepnutím zobrazíte</span></h2>
    <div class="mgrid" id="mlib"></div>
  </div>
  <div class="card">
    <h2>Moje motivy <span class="tag" id="mcnt">0/16</span></h2>
    <div class="mgrid" id="muser"></div>
    <p class="mut" id="mnone">Zatím žádné. Nakreslete si vlastní v editoru níže nebo zkopírujte vánoční motiv.</p>
  </div>
  <div class="card">
    <h2>Střídání motivů</h2>
    <div class="row"><label>Střídat všechny motivy<small>jinak zůstane jen ten vybraný</small></label><input type="checkbox" data-k="motifCycle"></div>
    <div class="row"><label>Doba jednoho motivu<small>sekundy, minimálně 10 s</small></label><input type="number" min="10" max="3600" data-k="motifCycleS"></div>
  </div>
  <div class="card">
    <h2>Editor obrázku 20 × 20</h2>
    <div class="row"><label>Název motivu</label><input type="text" id="ename" maxlength="23" placeholder="Můj motiv"></div>
    <p class="mut" id="einfo"></p>
    <canvas id="ecv" width="400" height="400"></canvas>
    <div class="pal" id="epal"></div>
    <div class="row"><label>Vlastní odstín<small>závěs umí barvu bodu, jas je společný</small></label><input type="range" id="ehue" min="0" max="180" value="60"></div>
    <div class="seg" id="etools" style="margin:8px 0"><button data-t="pen" class="on">Kreslit</button><button data-t="fill">Vyplnit plochu</button><button data-t="pick">Kapátko</button></div>
    <div class="row"><label>Živě na závěsu<small>každá změna se hned pošle (~3 s)</small></label><input type="checkbox" id="elive"></div>
    <div class="btns">
      <button class="btn" onclick="edSave(false)">Uložit</button>
      <button class="btn sec" onclick="edSave(true)">Uložit jako nový</button>
      <button class="btn sec" onclick="edPreview()">Ukázat na závěsu</button>
      <button class="btn sec" onclick="edNew()">Nový</button>
      <button class="btn sec" onclick="edClear()">Vymazat</button>
    </div>
  </div>
</section>

<!-- 3. PLÁN & JAS -->
<section id="s-plan">
  <div class="card">
    <h2>Kdy má LED závěs svítit <span class="tag" id="sun-tag">západ —</span></h2>
    <div class="banner" id="plan-summary">Načítám plán svícení…</div>
    <div class="row">
      <label>Režim plánování<small>určuje, kdy závěs svítí a kdy se automaticky vypne</small></label>
      <select data-k="nightMode" data-type="int" id="nightModeSel" onchange="planUi()">
        <option value="3">Západ slunce → nastavená hodina</option>
        <option value="0">Svítit stále</option>
        <option value="1">Pevný noční čas (Od – Do)</option>
        <option value="2">Noční útlum (západ → východ)</option>
      </select>
    </div>
    <div class="row" id="row-start">
      <label id="lbl-start">Vypnout závěs v<small id="sub-start">zapne se sám při západu slunce; po této hodině i celý další den nesvítí</small></label>
      <div class="off-box">
        <input type="time" data-k="nightStart" id="inp-start" oninput="planUi()">
        <div class="btns" id="quick-off" style="margin-top:0">
          <button type="button" class="btn sec sm" onclick="setOff('20:00')">20:00</button>
          <button type="button" class="btn sec sm" onclick="setOff('21:00')">21:00</button>
          <button type="button" class="btn sec sm" onclick="setOff('22:00')">22:00</button>
          <button type="button" class="btn sec sm" onclick="setOff('23:00')">23:00</button>
        </div>
      </div>
    </div>
    <div class="row" id="row-end"><label>Konec noci (Do)<small>kdy se ráno vrátí denní provoz</small></label><input type="time" data-k="nightEnd" oninput="planUi()"></div>
    <div class="row" id="row-act"><label>Akce v noci</label><select data-k="nightAction" data-type="int" onchange="planUi()"><option value="0">ztlumit jas</option><option value="1">úplně vypnout závěs</option></select></div>
    <div class="row" id="row-clk"><label>V noci jen hodiny<small>bez letadel a radaru (při ztlumení)</small></label><input type="checkbox" data-k="nightClockOnly"></div>
  </div>

  <div class="card">
    <h2>Jas závěsu</h2>
    <div class="row"><label>Hlavní jas (večer / ve dne)<small id="bdv">60 %</small></label><input type="range" min="1" max="100" data-k="brightDay" oninput="bdv.textContent=this.value+' %'"></div>
    <div class="row" id="row-bn"><label>Noční ztlumený jas<small id="bnv">15 %</small></label><input type="range" min="1" max="100" data-k="brightNight" oninput="bnv.textContent=this.value+' %'"></div>
  </div>

  <div class="grid2">
    <div class="card">
      <h2>Automatický režim</h2>
      <div class="row"><label>Letadla<small>když je letadlo v okruhu</small></label><select data-k="autoPlane" data-type="int"><option value="0">ukázat ihned</option><option value="1">občas</option><option value="2">nikdy</option></select></div>
      <div class="row"><label>Občas: zobrazit na<small>sekundy</small></label><input type="number" min="10" max="600" data-k="autoPlaneShow"></div>
      <div class="row"><label>Občas: pauza<small>sekundy</small></label><input type="number" min="10" max="3600" data-k="autoPlaneEvery"></div>
    </div>
    <div class="card">
      <h2>Střídání obrazovek</h2>
      <div class="row"><label>Hodiny</label><input type="checkbox" data-k="rotClock"></div>
      <div class="row"><label>Předpověď počasí</label><input type="checkbox" data-k="rotForecast"></div>
      <div class="row"><label>Radar ČHMÚ</label><input type="checkbox" data-k="rotRadar"></div>
      <div class="row"><label>Radar i bez deště</label><input type="checkbox" data-k="rotRadarDry"></div>
      <div class="row"><label>Letadlo (když letí)</label><input type="checkbox" data-k="rotPlane"></div>
      <div class="row"><label>Vánoční / vlastní motiv</label><input type="checkbox" data-k="rotMotif"></div>
      <div class="row"><label>Interval<small>sekundy, min. 10 s</small></label><input type="number" min="10" max="3600" data-k="rotS"></div>
    </div>
  </div>
</section>

<!-- 4. DATA & POLOHA -->
<section id="s-data">
  <div class="card">
    <h2>Poloha závěsu <span class="tag">západ slunce · radar · letadla</span></h2>
    <div class="row"><label>Vyhledat obec<small>využívá internet v telefonu / PC</small></label><input type="text" id="q" placeholder="např. Brno"></div>
    <div class="list" id="geo"></div>
    <div class="row"><label>Název místa</label><input type="text" data-k="place"></div>
    <div class="row"><label>Zeměpisná šířka (Lat)</label><input type="number" step="0.0001" data-k="lat"></div>
    <div class="row"><label>Zeměpisná délka (Lon)</label><input type="number" step="0.0001" data-k="lon"></div>
  </div>

  <div class="grid2">
    <div class="card">
      <h2>Hodiny a počasí</h2>
      <div class="row"><label>Barva času</label><select class="col" data-k="clockCol" data-type="int"></select></div>
      <div class="row"><label>Zobrazit datum</label><input type="checkbox" data-k="clockDate"></div>
      <div class="row"><label>Barva data</label><select class="col" data-k="dateCol" data-type="int"></select></div>
      <div class="row"><label>Předpověď Open-Meteo</label><input type="checkbox" data-k="fcOn"></div>
      <div class="row"><label>Hodiny mezi předpověďmi<small>sekundy</small></label><input type="number" min="5" max="3600" data-k="fcEvery"></div>
      <div class="row"><label>Doba předpovědi<small>sekundy</small></label><input type="number" min="5" max="600" data-k="fcShow"></div>
    </div>

    <div class="card">
      <h2>Srážkový radar</h2>
      <p class="warn" id="radarNo" hidden>Tato deska nemá PSRAM, radar není k dispozici.</p>
      <div class="row"><label>Zobrazovat radar</label><input type="checkbox" data-k="radarOn"></div>
      <div class="row"><label>Zdroj dat</label><select data-k="radarSrc" data-type="int"><option value="0">ČHMÚ</option><option value="2">RainViewer</option></select></div>
      <div class="row"><label>Okruh srážek<small>km, 5–500</small></label><input type="number" min="5" max="500" data-k="rainRadius"></div>
      <div class="row"><label>Práh intenzity<small>dBZ (20 déšť, 40 silný)</small></label><input type="number" min="4" max="60" step="4" data-k="rainDbz"></div>
      <div class="row"><label>Hranice ČR</label><input type="checkbox" data-k="radarBorder"></div>
    </div>
  </div>

  <div class="card">
    <h2>Letadla (adsb.fi) a směr výhledu</h2>
    <div class="grid2">
      <div>
        <div class="row"><label>Zobrazovat letadla</label><input type="checkbox" data-k="planeOn"></div>
        <div class="row"><label>Okruh<small>km, 1–100</small></label><input type="number" min="1" max="100" data-k="planeRadius" oninput="viewDraw()"></div>
        <div class="row"><label>Min. výška<small>m</small></label><input type="number" min="0" max="15000" step="50" data-k="planeMinAlt"></div>
        <div class="row"><label>Jen s volacím znakem</label><input type="checkbox" data-k="planeCallsign"></div>
        <div class="row"><label>Interval dotazů<small>s, 5–300</small></label><input type="number" min="5" max="300" data-k="planePeriod"></div>
        <div class="row"><label>Zobrazit aspoň<small>s</small></label><input type="number" min="0" max="120" data-k="planeMinShow"></div>
        <div class="row"><label>Barva podle výšky</label><input type="checkbox" data-k="planeColAlt"></div>
        <div class="row"><label>Jinak barva</label><select class="col" data-k="planeCol" data-type="int"></select></div>
      </div>
      <div>
        <div class="row"><label>Používat směr výhledu</label><input type="checkbox" data-k="viewOn" onchange="viewDraw()"></div>
        <div class="row"><label>Směr okna</label><select data-k="viewDir" data-type="int" onchange="viewDraw()"><option value="0">S – sever</option><option value="45">SV – severovýchod</option><option value="90">V – východ</option><option value="135">JV – jihovýchod</option><option value="180">J – jih</option><option value="225">JZ – jihozápad</option><option value="270">Z – západ</option><option value="315">SZ – severozápad</option></select></div>
        <div class="row"><label>Šířka výhledu<small>± stupňů, 5–90</small></label><input type="number" min="5" max="90" data-k="viewHalf" oninput="viewDraw()"></div>
        <div class="row"><label>Dosah ve výhledu<small>km, 1–50</small></label><input type="number" min="1" max="50" data-k="viewRange" oninput="viewDraw()"></div>
        <svg id="viewSvg" viewBox="-110 -110 220 220" style="width:190px;height:190px;display:block;margin:10px auto 0"></svg>
      </div>
    </div>
  </div>
</section>

<!-- 5. NASTAVENÍ (Závěs, Wi-Fi, Systém) -->
<section id="s-nastaveni">
  <div class="card">
    <h2>Bluetooth závěs (Hello Fairy)</h2>
    <div class="kv" id="cst" style="margin-bottom:10px"></div>
    <div class="btns" style="margin-bottom:10px">
      <button class="btn" onclick="post('/api/curtain/test')">Testovací obrázek</button>
      <button class="btn sec" onclick="post('/api/curtain/reconnect')">Znovu připojit</button>
      <button class="btn bad" onclick="if(confirm(L('Zapomenout tento závěs?','Forget this curtain?')))post('/api/curtain/forget')">Zapomenout závěs</button>
    </div>
    <div class="row"><label>Ovládat závěs<small>vypnuto = uvolní Bluetooth pro mobilní aplikaci Hello Fairy</small></label><input type="checkbox" data-k="fairyOn"></div>
    <div class="row"><label>MAC adresa závěsu<small>prázdné = první nalezený Hello Fairy</small></label><input type="text" maxlength="17" placeholder="be:29:bb:00:22:c4" data-k="fairyMac"></div>
    <div class="list" id="seen"></div>
    <div class="row"><label>Znovu poslat obraz<small>minuty (0 = nikdy); přebije IR ovladač</small></label><input type="number" min="0" max="1440" data-k="fairyRefresh"></div>
    <div class="row"><label>Otočení závěsu</label><select data-k="fairyRot" data-type="int"><option value="0">0°</option><option value="90">90°</option><option value="180">180°</option><option value="270">270°</option></select></div>
    <div class="row"><label>Zrcadlit vodorovně</label><input type="checkbox" data-k="fairyFlipH"></div>
    <div class="row"><label>Zrcadlit svisle</label><input type="checkbox" data-k="fairyFlipV"></div>
  </div>

  <div class="grid2">
    <div class="card">
      <h2>Wi-Fi připojení</h2>
      <div class="kv" id="wst" style="margin-bottom:10px"></div>
      <div class="row"><label>Název sítě (SSID)</label><input type="text" id="wssid" autocomplete="off"></div>
      <div class="row"><label>Heslo</label><input type="password" id="wpass"></div>
      <div class="btns">
        <button class="btn" onclick="wifiConnect()">Připojit</button>
        <button class="btn sec" onclick="scan()">Nalezené sítě</button>
        <button class="btn bad" onclick="if(confirm(L('Opravdu zapomenout WiFi?','Forget WiFi?')))post('/api/wifi/forget')">Zapomenout Wi-Fi</button>
      </div>
      <div class="list" id="nets" style="margin-top:8px"></div>
    </div>

    <div class="card">
      <h2>Systém a aktualizace</h2>
      <div class="row"><label>Jazyk názvů motivů<small>vánoční knihovna (CS / EN)</small></label><select data-k="lang" onchange="setLang(this.value)"><option value="cs">čeština</option><option value="en">English</option></select></div>
      <div class="row"><label>Název v síti<small><span id="hn"></span>.local</small></label><input type="text" maxlength="31" data-k="hostname"></div>
      <div class="row"><label>Časové pásmo</label><select id="tzsel"></select></div>
      <div class="row"><label>Vlastní POSIX TZ</label><input type="text" data-k="tz"></div>
      <div class="btns">
        <a class="btn sec" href="/api/export" download="led-zaves-nastaveni.json" style="text-decoration:none">Záloha .json</a>
        <label class="btn sec">Obnovit .json<input type="file" accept=".json" hidden onchange="importCfg(this)"></label>
      </div>
      <div style="margin-top:12px;padding-top:10px;border-top:1px solid var(--ln)">
        <div class="mut" style="margin:0 0 6px">OTA aktualizace firmwaru (.bin):</div>
        <input type="file" id="fw" accept=".bin" style="max-width:100%">
        <progress id="fwp" value="0" max="100" hidden></progress>
        <div class="btns">
          <button class="btn" id="fwbtn" onclick="ota()">Nahrát firmware</button>
          <button class="btn sec" onclick="post('/api/reboot')">Restartovat</button>
          <button class="btn bad" onclick="if(confirm(L('Smazat všechna nastavení včetně WiFi?','Reset everything including WiFi?')))post('/api/reset')">Tovární reset</button>
        </div>
      </div>
    </div>
  </div>
</section>

</main>

<div id="savebar">
  <span>Máte neuložené změny</span>
  <div style="display:flex;gap:8px">
    <button class="btn sec sm" onclick="cancelDirty()">Zrušit</button>
    <button class="btn sm" onclick="save()">Uložit změny</button>
  </div>
</div>

<footer>LED závěs · <a href="https://led.zkusmo.cz" target="_blank" rel="noopener">led.zkusmo.cz</a> · jádro <a href="https://chiptron.cz" target="_blank" rel="noopener">chiptron.cz</a></footer>
<div id="toast"></div>

<script>
const $=s=>document.querySelector(s),$$=s=>[...document.querySelectorAll(s)];
let lang='cs',cfg={},lastStatus=null,dirty=false;
const L=(c,e)=>lang=='en'?e:c;
const TABS=[['prehled','Přehled','Overview'],['motivy','Motivy','Motifs'],['plan','Plán a jas','Schedule'],['data','Data a poloha','Data'],['nastaveni','Nastavení','Settings']];
const TZ=[['CET-1CEST,M3.5.0,M10.5.0/3','Střední Evropa (Praha)'],['GMT0BST,M3.5.0/1,M10.5.0','Londýn'],['EET-2EEST,M3.5.0/3,M10.5.0/4','Východní Evropa'],['UTC0','UTC'],['','vlastní…']];
const SCR={'clock':'hodiny','aircraft':'letadlo','radar':'radar','setup AP':'nastavení Wi-Fi','connecting':'připojování','IP address':'IP adresa','off (night)':'zhasnuto (plán)','forecast':'předpověď','test':'test barev','motif':'motiv','editor':'vlastní kresba'};
const COLS=[[255,'bílá'],[0,'červená'],[15,'oranžová'],[30,'žlutá'],[60,'zelená'],[90,'tyrkysová'],[120,'modrá'],[140,'fialová'],[160,'růžová']];
const CST={disabled:['uvolněno','released'],idle:['čeká na obraz','waiting'],scanning:['hledám závěs…','scanning…'],connecting:['připojuji…','connecting…'],ready:['připojeno','connected'],sending:['posílám obraz…','sending…'],backoff:['čekám na pokus','retrying…']};
const CERR={notFound:['závěs nenalezen','not found'],connect:['připojení selhalo','connect failed'],mtu:['malé MTU','small MTU'],service:['není Hello Fairy','not Hello Fairy'],subscribe:['chyba notifikací','notify failed'],write:['přenos přerušen','write failed'],noAck:['bez potvrzení','no ACK'],ping:['neodpovídá','no ping'],disconnected:['odpojeno','disconnected']};
const SRC=['ČHMÚ','ČHMÚ','RainViewer'];
const esc=s=>String(s==null?'':s).replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
const kv=(el,rows)=>el.innerHTML=rows.map(([k,v])=>`<b>${esc(k)}</b><span>${esc(v)}</span>`).join('');
const pxCss=c=>c==255?'#ffffff':c==254?'#102418':`hsl(${c*2},100%,56%)`;
function toast(t,ms){const e=$('#toast');e.textContent=t;e.classList.add('on');clearTimeout(e.t);e.t=setTimeout(()=>e.classList.remove('on'),ms||2400)}
function setDirty(on){dirty=!!on;$('#savebar').classList.toggle('show',dirty)}
async function api(u,o){const r=await fetch(u,o);if(!r.ok)throw new Error(await r.text()||r.status);const t=await r.text();try{return JSON.parse(t)}catch(e){return t}}
async function post(u,b){try{await api(u,{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(b||{})});toast(L('Hotovo','Done'))}catch(e){toast(L('Chyba: ','Error: ')+e.message)}}

$$('select.col').forEach(e=>e.innerHTML=COLS.map(([v,n])=>`<option value="${v}">${n}</option>`).join(''));
function renderNav(){
  $('#nav').innerHTML=TABS.map(([id,cs])=>`<button data-t="${id}">${cs}</button>`).join('');
  $$('#nav button').forEach(b=>b.onclick=()=>tab(b.dataset.t));
}
function tab(id){
  if(!TABS.some(t=>t[0]==id))id='prehled';
  $$('section').forEach(s=>s.classList.toggle('on',s.id=='s-'+id));
  $$('#nav button').forEach(b=>b.classList.toggle('on',b.dataset.t==id));
  location.hash=id;
  if(id=='motivy')motifsLoad();
  if(id=='nastaveni')scan();
}
async function setLang(v){lang=v;cfg.lang=v;renderNav();tab(location.hash.slice(1)||'prehled');
  try{await api('/api/config',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({lang:v})});toast(L('Jazyk uložen','Language saved'))}catch(e){toast(L('Chyba: ','Error: ')+e.message)}}

// Zářící LED matice 20x20 se svislými vlákny
function drawGlowing(cv,px,off){
  const g=cv.getContext('2d'),W=cv.width,pad=W*.05,step=(W-pad*2)/20;
  g.fillStyle='#020604';g.fillRect(0,0,W,W);
  g.strokeStyle='rgba(52,120,82,.14)';g.lineWidth=1;
  for(let x=0;x<20;x++){const pxX=pad+(x+.5)*step;g.beginPath();g.moveTo(pxX,pad*.5);g.lineTo(pxX,W-pad*.5);g.stroke()}
  for(let i=0;i<400;i++){
    const c=off?254:px[i],x=pad+(i%20+.5)*step,y=pad+(((i/20)|0)+.5)*step;
    if(c==254){g.fillStyle='#0f2317';g.beginPath();g.arc(x,y,step*.17,0,7);g.fill();continue}
    const col=pxCss(c);
    g.save();g.shadowColor=col;g.shadowBlur=step*.85;g.fillStyle=col;
    g.beginPath();g.arc(x,y,step*.33,0,7);g.fill();g.restore();
  }
}
const hexToPx=h=>{const a=[];for(let i=0;i<400;i++)a.push(h?parseInt(h.substr(i*2,2),16):254);return a};
const pxToHex=a=>a.map(c=>c.toString(16).padStart(2,'0')).join('');

function fill(){
  $$('[data-k]').forEach(e=>{const v=cfg[e.dataset.k];if(v===undefined)return;
    if(e.type=='checkbox')e.checked=v;else e.value=String(v)});
  $('#bdv').textContent=cfg.brightDay+' %';
  $('#bnv').textContent=cfg.brightNight+' %';
  $('#qbri').value=cfg.brightDay||60;
  $('#qbriv').textContent=(cfg.brightDay||60)+' %';
  $('#hn').textContent=cfg.hostname||'';
  const t=$('#tzsel');t.innerHTML=TZ.map(([v,n])=>`<option value="${v}">${n}</option>`).join('');
  t.value=TZ.some(z=>z[0]==cfg.tz)?cfg.tz:'';
  t.onchange=()=>{if(t.value){$('[data-k=tz]').value=t.value;setDirty(true)}};
  lang=cfg.lang=='en'?'en':'cs';
  setDirty(false);
  planUi();viewDraw();updateQuick();
}
function collect(){
  const o={};
  $$('[data-k]').forEach(e=>{
    const k=e.dataset.k;let v;
    if(e.type=='checkbox')v=e.checked;
    else if(e.dataset.type=='int'||e.type=='range')v=parseInt(e.value);
    else if(e.type=='number')v=e.step&&e.step.includes('.')?parseFloat(e.value):parseInt(e.value);
    else v=e.value;
    if(typeof v=='number'&&isNaN(v))return;
    o[k]=v;
  });
  return o;
}
function cancelDirty(){fill();toast(L('Změny zrušeny','Changes discarded'))}
async function save(){
  try{
    const body=collect();
    if(body.nightMode===3)body.nightAction=1;
    cfg=await api('/api/config',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(body)});
    qbriSyncAfter=qfairySyncAfter=Date.now()+1000;
    fill();toast(L('Nastavení uloženo','Settings saved'));status();
  }catch(e){toast(L('Chyba: ','Error: ')+e.message)}
}
$$('[data-k]').forEach(e=>{if(e.dataset.k!='lang')e.addEventListener(e.type=='checkbox'||e.tagName=='SELECT'?'change':'input',()=>setDirty(true))});

// Dynamické zobrazení sekce Plán & Jas
function setOff(t){$('#inp-start').value=t;setDirty(true);planUi()}
function planUi(){
  const m=+$('#nightModeSel').value;
  const st=$('#inp-start').value||'20:00';
  const en=$('[data-k=nightEnd]').value||'06:00';
  const act=+$('[data-k=nightAction]').value;
  const sun=lastStatus&&lastStatus.sun;
  const sunSet=sun?sun.set:'—',sunRise=sun?sun.rise:'—';
  $('#sun-tag').textContent=`západ ${sunSet}`;
  $('#row-start').style.display=(m==1||m==3)?'flex':'none';
  $('#quick-off').style.display=(m==3)?'flex':'none';
  $('#row-end').style.display=(m==1)?'flex':'none';
  $('#row-act').style.display=(m==1||m==2)?'flex':'none';
  $('#row-clk').style.display=(m==1||m==2)&&act==0?'flex':'none';
  $('#row-bn').style.display=(m==1||m==2)&&act==0?'flex':'none';
  if(m==3){
    $('#lbl-start').innerHTML='Vypnout závěs v<small>zapne se sám při západu slunce; po této hodině i celý další den nesvítí</small>';
    $('#plan-summary').innerHTML=`Dnes západ slunce v <b>${esc(sunSet)}</b> (východ ${esc(sunRise)}). Závěs se sám zapne v <b>${esc(sunSet)}</b> a vypne ve <b>${esc(st)}</b> — přes den ani po ${esc(st)} nesvítí.`;
  }else if(m==0){
    $('#plan-summary').innerHTML='Závěs svítí <b>nepřetržitě</b> bez automatického vypínání (používá se hlavní jas).';
  }else if(m==1){
    $('#lbl-start').innerHTML='Začátek noci (Od)<small>kdy se závěs ztlumí nebo vypne</small>';
    $('#plan-summary').innerHTML=`Každý den od <b>${esc(st)}</b> do <b>${esc(en)}</b> se závěs <b>${act==1?'úplně vypne':'ztlumí na noční jas'}</b>.`;
  }else{
    $('#plan-summary').innerHTML=`Od západu slunce (<b>${esc(sunSet)}</b>) do východu (<b>${esc(sunRise)}</b>) se závěs <b>${act==1?'vypne':'ztlumí'}</b>.`;
  }
}

// Rychlé ovládání na Přehledu
let qbriDrag=false,qbriSyncAfter=0,qfairySyncAfter=0;
const isNightDim=()=>!!(lastStatus&&lastStatus.night&&cfg.nightMode!=3&&cfg.nightAction==0);
$('#qbri').onpointerdown=()=>{qbriDrag=true};
$('#qbri').onpointerup=$('#qbri').onpointercancel=()=>{qbriDrag=false};
$('#qbri').oninput=()=>{$('#qbriv').textContent=$('#qbri').value+' %'};
$('#qbri').onchange=async()=>{
  qbriDrag=false;
  const v=+$('#qbri').value,key=isNightDim()?'brightNight':'brightDay';
  const payload={};payload[key]=v;
  try{cfg=await api('/api/config',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(payload)});
    qbriSyncAfter=Date.now()+1000;
    $(`[data-k=${key}]`).value=v;$(key=='brightNight'?'#bnv':'#bdv').textContent=v+' %';
    toast((key=='brightNight'?'Noční jas: ':'Jas nastaven na ')+v+' %');status()}
  catch(e){toast('Chyba: '+e.message)}
};
async function toggleFairy(){
  const next=!cfg.fairyOn;
  try{cfg=await api('/api/config',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({fairyOn:next})});
    qfairySyncAfter=Date.now()+1000;
    $('[data-k=fairyOn]').checked=next;updateQuick();toast(next?'Ovládání závěsu ZAPNUTO':'Bluetooth uvolněno pro mobil');status()}
  catch(e){toast('Chyba: '+e.message)}
}
function updateQuick(){
  const b=$('#qfairy');
  b.textContent=cfg.fairyOn?'Závěs: ZAPNUTO (BLE)':'Závěs: UVOLNĚNO PRO MOBIL';
  b.className=cfg.fairyOn?'btn':'btn sec';
}

function viewDraw(){
  const q=k=>$(`[data-k=${k}]`),R=90;
  const on=q('viewOn').checked,dir=+q('viewDir').value||0,half=+q('viewHalf').value||30,rng=+q('viewRange').value||5,rad=+q('planeRadius').value||10;
  const m=Math.max(rng,rad),rr=rad/m*R,vr=rng/m*R;
  const pt=(b,r)=>[(r*Math.sin(b*Math.PI/180)).toFixed(1),(-r*Math.cos(b*Math.PI/180)).toFixed(1)];
  const [x1,y1]=pt(dir-half,vr),[x2,y2]=pt(dir+half,vr),large=2*half>180?1:0;
  let s=`<circle r="${rr}" fill="none" stroke="var(--acl)" stroke-opacity=".45"/>`;
  if(on)s+=`<path d="M0 0L${x1} ${y1}A${vr} ${vr} 0 ${large} 1 ${x2} ${y2}Z" fill="#22c55e" fill-opacity=".3" stroke="var(--ac)"/>`;
  s+=`<circle r="3.5" fill="var(--ok)"/><text y="-96" text-anchor="middle" font-size="13" fill="var(--dim)">S</text><text x="100" y="4" text-anchor="middle" font-size="13" fill="var(--dim)">V</text><text y="106" text-anchor="middle" font-size="13" fill="var(--dim)">J</text><text x="-100" y="4" text-anchor="middle" font-size="13" fill="var(--dim)">Z</text>`;
  s+=`<text x="${(rr*.7).toFixed(0)}" y="${(rr*.7+12).toFixed(0)}" font-size="11" fill="var(--mut)">${rad} km</text>`;
  if(on)s+=`<text x="${pt(dir,vr+12)[0]}" y="${+pt(dir,vr+12)[1]+4}" text-anchor="middle" font-size="11" fill="var(--acl)">${rng} km</text>`;
  $('#viewSvg').innerHTML=s;
}
function fmtUp(s){const d=Math.floor(s/86400),h=Math.floor(s%86400/3600),m=Math.floor(s%3600/60);return(d?d+' d ':'')+h+' h '+m+' min'}
function fmtAge(s){return s<60?s+' s':s<3600?Math.round(s/60)+' min':Math.round(s/3600)+' h'}

async function status(){
  try{
    const s=await api('/api/status');lastStatus=s;
    $('#sub').textContent=`${s.time||'--:--'} · ${s.wifi.connected?s.wifi.ip:'bez Wi-Fi'} · v${(s.fw||'').split(' ').pop()}`;
    const c=s.curtain||{},cs=CST[c.state]||[c.state,c.state];
    // Pilulky v hlavičce
    const pb=$('#p-ble');
    pb.className='pill '+(c.state=='ready'||c.state=='sending'?'ok':c.state=='disabled'?'':'warn');
    pb.lastElementChild.textContent='BLE: '+cs[0];
    const pp=$('#p-pwr');
    const isOff=s.screen=='off (night)'||!c.power;
    if(c.state=='disabled'){
      pp.className='pill';pp.lastElementChild.textContent='Uvolněno (mobil)';
    }else if(s.screen=='off (night)'){
      pp.className='pill';pp.lastElementChild.textContent='Zhasnuto (plán)';
    }else if(!c.power){
      pp.className='pill';pp.lastElementChild.textContent='Závěs vypnut';
    }else{
      pp.className='pill ok';pp.lastElementChild.textContent=`Svítí · ${c.bright||0} %`;
    }
    const pw=s.power||{},pbat=$('#p-bat');
    let batDetail='USB';
    if(pw.bat){
      const v=((pw.mv||0)/1000).toFixed(2).replace('.',',');
      if(pw.chg){
        pbat.className='pill ok';pbat.lastElementChild.textContent=`⚡ ${pw.pct} %`;
        batDetail=`${pw.pct} % (${v} V) · nabíjí se z USB`;
      }else if(pw.done||pw.usb){
        pbat.className='pill ok';pbat.lastElementChild.textContent=`USB · ${pw.pct} %`;
        batDetail=`${pw.pct} % (${v} V) · ${pw.done?'nabito (USB)':'napájení z USB'}`;
      }else{
        pbat.className='pill '+(pw.pct<=15?'bad':pw.pct<=25?'warn':'ok');
        pbat.lastElementChild.textContent=`Baterie ${pw.pct} %`;
        batDetail=`${pw.pct} % (${v} V) · na baterii`;
      }
    }else{
      pbat.className='pill';pbat.lastElementChild.textContent='USB';
      batDetail=pw.pmu?'napájení z USB (bez baterie)':'napájení z USB';
    }
    const nowMs=Date.now();
    if(!dirty&&c.state!==undefined&&nowMs>=qfairySyncAfter){
      const fOn=c.state!='disabled';
      if(cfg.fairyOn!==fOn){cfg.fairyOn=fOn;$('[data-k=fairyOn]').checked=fOn;updateQuick()}
    }
    const nd=isNightDim();
    $('#qbri-note').textContent=nd?'noční jas · okamžitá změna':'okamžitá změna';
    if(!qbriDrag){
      const liveB=(nowMs>=qbriSyncAfter&&(s.screen!='off (night)'||cfg.nightMode==3)&&typeof c.bright=='number'&&c.bright>=1&&c.bright<=100)?c.bright:null;
      const curB=liveB!==null?liveB:(nd?(cfg.brightNight||15):(cfg.brightDay||60));
      $('#qbri').value=curB;$('#qbriv').textContent=curB+' %';
      if(!dirty&&liveB!==null){
        const bk=nd?'brightNight':'brightDay';
        if(cfg[bk]!==liveB){cfg[bk]=liveB;$(`[data-k=${bk}]`).value=liveB;$(nd?'#bnv':'#bdv').textContent=liveB+' %'}
      }
    }

    // Zářící náhled
    drawGlowing($('#pv'),hexToPx(s.frame),s.screen=='off (night)');
    $('#pvt').textContent=(SCR[s.screen]||s.screen)+' · '+cs[0];
    $('#q-mode-txt').textContent=s.mode||'';
    $$('#modes button').forEach(b=>b.classList.toggle('on',b.dataset.m==s.mode));

    // Dlaždice Přehledu
    const sun=s.sun;
    const m=cfg.nightMode;
    if(m==3){
      $('#t-plan').textContent=`${sun?sun.set:'západ'} – ${cfg.nightStart||'20:00'}`;
      $('#t-sun').textContent=isOff?'teď zhasnuto (mimo okno)':'teď svítí · vypne v '+(cfg.nightStart||'20:00');
    }else if(m==0){
      $('#t-plan').textContent='Svítí stále';
      $('#t-sun').textContent=sun?`dnes západ slunce v ${sun.set}`:'bez časovače';
    }else if(m==1){
      $('#t-plan').textContent=`Noc ${cfg.nightStart} – ${cfg.nightEnd}`;
      $('#t-sun').textContent=cfg.nightAction==1?'v noci vypnuto':'v noci ztlumeno';
    }else{
      $('#t-plan').textContent=sun?`Noc ${sun.set} – ${sun.rise}`:'Západ → východ';
      $('#t-sun').textContent=cfg.nightAction==1?'v noci vypnuto':'v noci ztlumeno';
    }
    const f=s.forecast||{};
    $('#t-fc').textContent=f.on?(f.temp!==undefined?`${f.temp} °C`:'stahuji…'):'vypnuto';
    $('#t-fc2').textContent=f.temp!==undefined?`dnes ${f.todayMin} / ${f.todayMax} °C · zítra ${f.tomorrowMin} / ${f.tomorrowMax} °C`:'Open-Meteo';
    const p=s.plane||{},r=s.radar||{};
    $('#t-air').textContent=p.nearby?`${p.callsign||p.hex} · ${p.distKm.toFixed(1)} km`:(p.on?'žádné letadlo v okruhu':'letadla vypnuta');
    $('#t-rain').textContent=r.noPsram?'bez PSRAM':(r.nearby?`déšť ${r.nearestKm} km (${r.maxDbz} dBZ)`:(r.on?`radar ${SRC[r.src]||''} · sucho`:'radar vypnut'));

    // Tabulka stavu
    kv($('#st'),[
      ['Čas a datum',s.time?`${s.time} · ${s.date}`:'čeká na NTP'],
      ['Západ / východ',sun?`západ ${sun.set} · východ ${sun.rise}`:'—'],
      ['Napájení a baterie',batDetail],
      ['Poloha',cfg.place?`${cfg.place} (${(+cfg.lat||0).toFixed(3)}, ${(+cfg.lon||0).toFixed(3)})`:'—'],
      ['Paměť / běh',`${Math.round(s.heap/1024)} kB volné · běží ${fmtUp(s.uptime)}`]
    ]);

    // Závěs diagnostika
    const er=c.error?(CERR[c.error]||[c.error]):null;
    kv($('#cst'),[
      ['Stav',cs[0]+(c.connectedS!==undefined?` (${fmtUp(c.connectedS)})`:'')],
      ['Zařízení',c.addr?`${c.name||''} · ${c.addr} (${c.rssi} dBm)`:'—'],
      ['Hardware',c.fw?`fw ${c.fw} · ${c.leds} LED ${c.cols}×${c.rows} · MTU ${c.mtu}`:'—'],
      ['Odesláno',`${c.uploads||0} obrazů`+(c.uploadFails?`, ${c.uploadFails} chyb`:'')+(c.lastUploadAgo!==undefined?` · před ${c.lastUploadAgo} s`:'')],
      ['Napájení',(c.power?'zapnuto':'vypnuto')+` · jas ${c.bright} %`],
      ['Chyba',er?`${er[0]} (před ${c.errorAgo} s)`:'žádná']
    ]);
    $('#seen').innerHTML=(c.seen||[]).map(d=>`<div data-a="${esc(d.addr)}">${esc(d.name||'?')} <span class="mut">${esc(d.addr)} · ${esc(d.rssi)} dBm</span></div>`).join('');
    $$('#seen div[data-a]').forEach(el=>el.onclick=()=>{$('[data-k=fairyMac]').value=el.dataset.a;setDirty(true);toast('Vybráno — uložte změny')});

    const w=s.wifi;
    kv($('#wst'),[
      ['Stav',w.connected?'připojeno':(w.ap?'vlastní síť '+w.apSsid:'připojuji…')],
      ['Síť',w.ssid||'—'],
      ['Adresa',w.connected?`${w.ip} (${cfg.hostname||''}.local)`:'—'],
      ['Signál',w.connected?w.rssi+' dBm':'—']
    ]);
    const rb=$('#modes [data-m=RADAR]');rb.disabled=!!r.noPsram;$('#radarNo').hidden=!r.noPsram;
    planUi();
  }catch(e){$('#sub').textContent='krabička neodpovídá'}
}
$$('#modes button').forEach(b=>b.onclick=async()=>{await post('/api/mode',{mode:b.dataset.m});status()});

async function scan(){
  $('#nets').innerHTML='<div class="mut">načítám sítě…</div>';
  try{
    const r=await api('/api/scan'),nets=(r.networks||[]).sort((a,b)=>b.rssi-a.rssi);
    $('#nets').innerHTML=nets.map(n=>`<div data-s="${encodeURIComponent(n.ssid)}">${n.open?'🔓':'🔒'} ${esc(n.ssid)} <span class="mut">${esc(n.rssi)} dBm</span></div>`).join('')||'<div class="mut">žádné uložené sítě</div>';
    $$('#nets div[data-s]').forEach(d=>d.onclick=()=>{$('#wssid').value=decodeURIComponent(d.dataset.s);$('#wpass').focus()});
  }catch(e){$('#nets').innerHTML='<div class="mut">seznam není k dispozici</div>'}
}
let wifiBusy=0;
async function wifiConnect(){
  if(wifiBusy)return;const ssid=$('#wssid').value.trim();if(!ssid){toast('Zadejte název sítě');return}
  wifiBusy=1;setTimeout(()=>wifiBusy=0,8000);
  await post('/api/wifi',{ssid,pass:$('#wpass').value});
  toast('Připojuji k domácí Wi-Fi…',6000);
}
let gt;$('#q').oninput=()=>{clearTimeout(gt);gt=setTimeout(geo,400)};
async function geo(){
  const q=$('#q').value.trim();if(q.length<2){$('#geo').innerHTML='';return}
  try{
    const r=await(await fetch('https://geocoding-api.open-meteo.com/v1/search?count=6&language=cs&name='+encodeURIComponent(q))).json();
    $('#geo').innerHTML=(r.results||[]).map(p=>`<div data-lat="${esc(p.latitude)}" data-lon="${esc(p.longitude)}" data-n="${esc(p.name)}">${esc(p.name)} <span class="mut">${esc([p.admin1,p.country].filter(Boolean).join(', '))}</span></div>`).join('')||'<div class="mut">nic nenalezeno</div>';
    $$('#geo div[data-lat]').forEach(d=>d.onclick=()=>{$('[data-k=lat]').value=(+d.dataset.lat).toFixed(4);$('[data-k=lon]').value=(+d.dataset.lon).toFixed(4);$('[data-k=place]').value=d.dataset.n;$('#geo').innerHTML='';setDirty(true);toast('Poloha vybrána — uložte změny')});
  }catch(e){$('#geo').innerHTML='<div class="mut">hledání potřebuje internet</div>'}
}
async function importCfg(inp){
  const f=inp.files[0];if(!f)return;
  try{cfg=await api('/api/import',{method:'POST',headers:{'Content-Type':'application/json'},body:await f.text()});fill();toast('Záloha obnovena')}
  catch(e){toast('Chyba: '+e.message)}inp.value='';
}
function ota(){
  const f=$('#fw').files[0],b=$('#fwbtn');if(!f){toast('Vyberte soubor .bin');return}if(b.disabled)return;
  const x=new XMLHttpRequest(),p=$('#fwp');p.hidden=false;p.value=0;b.disabled=true;
  x.upload.onprogress=e=>{if(e.lengthComputable)p.value=e.loaded/e.total*100};
  x.onload=()=>{if(x.status==200)toast('Firmware nahrán, restartuji…',6000);else{b.disabled=false;toast('Chyba: '+x.responseText)}};
  x.onerror=x.ontimeout=()=>{b.disabled=false;toast('Chyba přenosu')};
  const d=new FormData();d.append('firmware',f);x.open('POST','/update');x.send(d);
}

// Motivy & 20x20 editor
let MOT=null;const TH={};
async function thumb(id){if(!TH[id]){const m=await api('/api/motif?id='+id);TH[id]=hexToPx(m.px)}return TH[id]}
function tile(m,user){
  const d=document.createElement('div');d.className='mt'+(MOT.chosen==m.id?' on':'');d.dataset.id=m.id;
  d.innerHTML=`<canvas width="110" height="110"></canvas><div class="mn">${esc(m.name)}</div><div class="mb"><button data-a="edit">${user?'Upravit':'Kopie'}</button>${user?'<button data-a="del">Smazat</button>':''}</div>`;
  d.querySelector('canvas').onclick=async()=>{await post('/api/motif/show',{id:m.id});MOT.chosen=m.id;$$('.mt').forEach(t=>t.classList.toggle('on',t.dataset.id==m.id));status()};
  d.querySelector('[data-a=edit]').onclick=async()=>{const px=await thumb(m.id);ed.px=px.slice();ed.id=user?m.id:null;$('#ename').value=user?m.name:m.name+' (kopie)';edDraw();edInfo();$('#ecv').scrollIntoView({behavior:'smooth'})};
  if(user)d.querySelector('[data-a=del]').onclick=async()=>{if(!confirm('Smazat motiv '+m.name+'?'))return;await post('/api/motif/delete',{id:m.id});delete TH[m.id];if(ed.id==m.id){ed.id=null;edInfo()}motifsLoad()};
  return d;
}
async function motifsLoad(){
  try{MOT=await api('/api/motifs')}catch(e){return}
  const lib=$('#mlib'),us=$('#muser');lib.innerHTML='';us.innerHTML='';
  MOT.builtin.forEach(m=>lib.appendChild(tile(m,false)));MOT.user.forEach(m=>us.appendChild(tile(m,true)));
  $('#mcnt').textContent=`${MOT.user.length}/${MOT.userMax}`;$('#mnone').hidden=MOT.user.length>0;
  for(const m of MOT.builtin.concat(MOT.user)){try{const px=await thumb(m.id);const c=$(`.mt[data-id="${m.id}"] canvas`);if(c)drawGlowing(c,px,false)}catch(e){}}
}
const ed={px:new Array(400).fill(254),id:null,col:255,tool:'pen',down:false,t:0};
function edDraw(){
  const cv=$('#ecv'),g=cv.getContext('2d'),d=20;
  g.fillStyle='#020604';g.fillRect(0,0,400,400);
  g.strokeStyle='rgba(52,140,90,.12)';g.lineWidth=1;
  for(let i=1;i<20;i++){g.beginPath();g.moveTo(i*d,0);g.lineTo(i*d,400);g.moveTo(0,i*d);g.lineTo(400,i*d);g.stroke()}
  for(let i=0;i<400;i++){const c=ed.px[i];g.fillStyle=pxCss(c);g.beginPath();g.arc((i%20+.5)*d,(((i/20)|0)+.5)*d,d*(c==254?.16:.38),0,7);g.fill()}
}
function edInfo(){$('#einfo').textContent=ed.id!=null?'Upravujete uložený motiv — Uložit ho přepíše.':'Nový motiv — Uložit ho přidá do Mých motivů.'}
function edPal(){
  const cs=[[254,'zhasnuto']].concat(COLS);
  $('#epal').innerHTML=cs.map(([v,n])=>`<b data-c="${v}" title="${n}" style="background:${v==254?'repeating-linear-gradient(45deg,#102016 0 4px,#223d2c 4px 8px)':pxCss(v)}"></b>`).join('')+'<b data-c="hue" title="vlastní odstín" id="ehueb"></b>';
  $$('#epal b').forEach(b=>b.onclick=()=>{ed.col=b.dataset.c=='hue'?+$('#ehue').value:+b.dataset.c;edPalOn()});edPalOn();
}
function edPalOn(){$('#ehueb').style.background=pxCss(+$('#ehue').value);$$('#epal b').forEach(b=>b.classList.toggle('on',b.dataset.c=='hue'?(![254,...COLS.map(c=>c[0])].includes(ed.col)):+b.dataset.c==ed.col))}
$('#ehue').oninput=()=>{ed.col=+$('#ehue').value;edPalOn()};
$$('#etools button').forEach(b=>b.onclick=()=>{ed.tool=b.dataset.t;$$('#etools button').forEach(x=>x.classList.toggle('on',x==b))});
function edCell(e){const r=$('#ecv').getBoundingClientRect(),x=Math.floor((e.clientX-r.left)/r.width*20),y=Math.floor((e.clientY-r.top)/r.height*20);return x>=0&&y>=0&&x<20&&y<20?y*20+x:-1}
function edFill(i,to){const from=ed.px[i];if(from==to)return;const st=[i];while(st.length){const k=st.pop();if(ed.px[k]!=from)continue;ed.px[k]=to;const x=k%20,y=(k/20)|0;if(x>0)st.push(k-1);if(x<19)st.push(k+1);if(y>0)st.push(k-20);if(y<19)st.push(k+20)}}
function edApply(e){const i=edCell(e);if(i<0)return;if(ed.tool=='pick'){ed.col=ed.px[i];if(ed.col<=180)$('#ehue').value=ed.col;edPalOn();return}if(ed.tool=='fill'){if(e.type!='pointerdown')return;edFill(i,ed.col)}else{if(ed.px[i]==ed.col)return;ed.px[i]=ed.col}edDraw();edLive()}
const cv=$('#ecv');
cv.onpointerdown=e=>{ed.down=true;cv.setPointerCapture(e.pointerId);edApply(e)};
cv.onpointermove=e=>{if(ed.down&&ed.tool=='pen')edApply(e)};
cv.onpointerup=cv.onpointercancel=()=>ed.down=false;
function edLive(){if(!$('#elive').checked)return;clearTimeout(ed.t);ed.t=setTimeout(()=>api('/api/motif/preview',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({px:pxToHex(ed.px)})}).catch(()=>{}),800)}
async function edPreview(){await post('/api/motif/preview',{px:pxToHex(ed.px)})}
function edClear(){ed.px.fill(254);edDraw();edLive()}
function edNew(){ed.px.fill(254);ed.id=null;$('#ename').value='';edDraw();edInfo()}
async function edSave(asNew){
  const name=$('#ename').value.trim();if(!name){toast('Zadejte název motivu');$('#ename').focus();return}
  const b={name,px:pxToHex(ed.px)};if(!asNew&&ed.id!=null)b.id=ed.id;
  try{const r=await api('/api/motif/save',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(b)});ed.id=r.id;TH[r.id]=ed.px.slice();edInfo();toast('Motiv uložen');motifsLoad()}
  catch(e){toast(String(e.message).includes('full')?'Paměť je plná — smažte jiný motiv':'Chyba: '+e.message)}
}

// Motiv (tmavý / světlý) a velikost písma (uloženo v prohlížeči)
let uiLight=false,uiFs=0;
function applyUiPrefs(){
  const de=document.documentElement;
  de.classList.toggle('light',uiLight);
  de.classList.toggle('fs1',uiFs===1);
  de.classList.toggle('fs2',uiFs===2);
  $('#b-thm').textContent=uiLight?'🌙':'☀';
  $('#b-thm').title=uiLight?'Přepnout na tmavý režim':'Přepnout na světlý režim';
  $('#b-fdec').disabled=uiFs<=0;
  $('#b-finc').disabled=uiFs>=2;
}
function toggleTheme(){
  uiLight=!uiLight;try{localStorage.setItem('led_theme',uiLight?'light':'dark')}catch(e){}
  applyUiPrefs();toast(uiLight?'Světlý režim':'Tmavý režim');
}
function stepFs(d){
  uiFs=Math.max(0,Math.min(2,uiFs+d));try{localStorage.setItem('led_fs',String(uiFs))}catch(e){}
  applyUiPrefs();toast('Velikost písma: '+['100 %','115 %','130 %'][uiFs]);
}
try{uiLight=localStorage.getItem('led_theme')==='light';uiFs=Math.max(0,Math.min(2,parseInt(localStorage.getItem('led_fs')||'0',10)||0))}catch(e){}
applyUiPrefs();
const hdr=$('header');
const onScr=()=>hdr.classList.toggle('scrolled',window.scrollY>8);
window.addEventListener('scroll',onScr,{passive:true});onScr();

renderNav();edPal();edDraw();edInfo();
tab(location.hash.slice(1)||'prehled');
api('/api/config').then(c=>{cfg=c;fill();status()});
setInterval(status,2000);
</script></body></html>)HTML";
