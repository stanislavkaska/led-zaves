# LED závěs z Action na Waveshare ESP32-S3-Touch-AMOLED-2.16

Ovladač a informační displej pro **chytrý vánoční [světelný LED závěs z Action (kód 3217804)](https://www.action.com/cs-cz/p/3217804/svetelny-led-zaves/) (2×2 m, 20×20 = 400 RGB LED, aplikace Hello Fairy)** postavený na krabičce **Waveshare ESP32-S3-Touch-AMOLED-2.16**.

Krabička se k závěsu připojuje **bezdrátově přes Bluetooth LE** – bez rozebírání a bez jediného pájení. Napájí se z **USB-C** nebo přechodně z vestavěné **LiPo baterie** (stav baterie v % i nabíjení hlídá čip `AXP2101`).

---

## Co umí

### Na LED závěsu (20×20 RGB LED)
- **Hodiny a datum** (přesný čas ze sítě + hardwarové hodiny `PCF85063`, které drží čas i po odpojení).
- **Letadla nad hlavou** (data z `adsb.fi` – směr, vzdálenost, barva podle výšky).
- **Předpověď počasí** (`Open-Meteo` – teplota a ikona počasí).
- **Srážkový radar** (**ČHMÚ** pro ČR + RainViewer – animace blížícího se deště).
- **Vánoční a vlastní motivy** – vestavěná knihovna motivů + až **16 vlastních 20×20 obrázků** uložených ve Flash.
- **Režimy:** `Automat` (podle situace: letadla / déšť / hodiny + počasí), `Hodiny`, `Letadla`, `Radar`, `Počasí`, `Střídání`, `Motivy` + noční režim.

### Na dotykovém 2,16" AMOLED displeji (480×480)
- **Živý náhled 20×20 matice** v reálných barvách závěsu.
- **Okamžité ovládání jasu** závěsu (`-`, `+`, nebo klepnutí na lištu jasu).
- **Přepínání režimů** (tlačítkem `Režim` nebo tažením prstu doleva/doprava přes náhled).
- **Výběr motivů** a zapnutí střídání motivů přímo na displeji.
- **Kreslení prstem 20×20** (`Info → Kreslit`) – nakreslíš obrázek přímo na AMOLED, jedním klepnutím pošleš na závěs nebo uložíš mezi vlastní motivy.
- **Závěs ZAP / VYP** – jedním klepnutím uvolníš BLE spojení, kdybys chtěl závěs dočasně ovládat z mobilní aplikace *Hello Fairy*.
- **Stav baterie a nabíjení** (`AXP2101`) přímo v horní liště displeje (ikona + `%`, barevné varování při vybití, blesk při nabíjení) a podrobně s napětím v obrazovce `INFO` i ve webovém rozhraní; při kritickém vybití bez USB se krabička bezpečně vypne.
- **Automatické zhasnutí AMOLED displeje** po nečinnosti (30 s / 60 s / 5 min / nikdy), aby v noci neoslňoval – závěs přitom dál normálně běží a aktualizuje se. První dotyk nebo tlačítko displej hned probudí.

### Fyzická tlačítka krabičky
| Ovladač | Akce |
|---|---|
| **KEY** (GPIO 18) | Přepne režim (v podmenu vrátí zpět na hlavní obrazovku); zhasnutý displej probudí |
| **BOOT** (GPIO 0) | Zapne / vypne BLE spojení se závěsem (uvolnění pro mobil); zhasnutý displej probudí |
| **PWR** (krátký stisk) | Zhasne / rozsvítí AMOLED displej (závěs dál běží) |
| **Zakrytí dlaní** | Okamžitě zhasne AMOLED displej (závěs dál běží) |

### Webové rozhraní a editor motivů
Po připojení k domácí Wi-Fi běží přímo v krabičce kompletní české webové rozhraní v zeleném AMOLED stylu (s přepínačem **tmavého / světlého režimu**, **zvětšením písma A−/A+** a mobilní optimalizací):
- **`http://esp32-fairy-curtain.local/`** (nebo IP adresa zobrazená na displeji pod tlačítkem `INFO`)
- 5 přehledných sekcí (**Přehled**, **Motivy**, **Plán a jas**, **Data a poloha**, **Nastavení**): živý náhled 20×20, automatické svícení **od západu slunce do zvolené hodiny** (jinak zhasnuto i přes den), GPS poloha, barvy, rotace/zrcadlení zavěšení, 15 vánočních motivů, webový editor 20×20 a OTA aktualizace firmwaru.
- Prezentační web s interaktivním simulátorem: **[led.zkusmo.cz](https://led.zkusmo.cz)** (zdrojové soubory v [`docs/`](docs/)).

---

## Nahrání firmwaru

Připoj krabičku Waveshare k PC datovým USB-C kabelem a spusť:

```powershell
.\flash.ps1
```

Případně přímo přes PlatformIO:

```powershell
pio run -t upload
```

Volitelné přepínače `flash.ps1`:
- `-BuildOnly` – jen zkompiluje firmware bez nahrání
- `-Monitor` – po nahrání otevře sériový monitor (`115200 Bd`)
- `-Port COM8` – vynutí konkrétní COM port
- `-EraseFirst` – před nahráním smaže celou Flash paměť (včetně uložené Wi-Fi a nastavení)

---

## První spuštění

1. Zapoj LED závěs do zásuvky a ujisti se, že k němu není připojený mobil s aplikací *Hello Fairy*.
2. Připoj krabičku Waveshare k USB-C napájení.
3. Při prvním startu otevře krabička vlastní Wi-Fi síť **`ESP32-Fairy-Curtain-XXXX`** (zobrazí se na displeji i na závěsu jako modrá ikona Wi-Fi „AP“).
4. Připoj se k ní mobilem nebo počítačem – otevře se nastavovací stránka (případně zadej `http://192.168.4.1/`), vyber svou domácí 2,4 GHz Wi-Fi a ulož.
5. Krabička se připojí k domácí Wi-Fi, automaticky vyhledá první závěs `Hello Fairy-…`, zapamatuje si jeho MAC adresu a začne na něm zobrazovat vybraný režim.
6. V prohlížeči na `http://esp32-fairy-curtain.local/` (nebo IP z obrazovky `Info`) si nastav svou přesnou polohu pro letadla, počasí a radar ČHMÚ.

---

## Poděkování a licence

- Vlastní části projektu (AMOLED ovládání, nová webová administrace a prezentační web v `docs/`) jsou zveřejněny pod licencí **[CC BY-NC-ND 4.0](LICENSE)** (`Copyright (c) 2026 Stanislav Kaska`).
- Jádro firmwaru (BLE protokol Hello Fairy, síťové zdroje dat `adsb.fi`, `Open-Meteo`, `ČHMÚ`, `RainViewer`, knihovna motivů a JSON API) vychází z open-source projektu **[ESP32_Fairy_Curtain](https://github.com/petus/ESP32_Fairy_Curtain)** (autor *petus / chiptron.cz*, licence MIT – viz [LICENSES/ESP32_Fairy_Curtain_MIT.txt](LICENSES/ESP32_Fairy_Curtain_MIT.txt)).
- Ovladač zvukového kodeku `src/es8311.*` (Espressif Systems) se řídí licencí Apache 2.0 ([LICENSES/Apache-2.0.txt](LICENSES/Apache-2.0.txt)).
- Bitmapy písma **Selawik** (Microsoft Corporation) v `src/smooth_font.cpp` a `docs/smooth_font.js` se řídí licencí SIL Open Font License 1.1 ([LICENSES/OFL-1.1-Selawik.txt](LICENSES/OFL-1.1-Selawik.txt)).
- Přibalené knihovny ve složce `lib/` se řídí vlastními přiloženými licencemi (`GFX Library for Arduino`: BSD, `SensorLib` a `XPowersLib`: MIT). Podrobnosti v souboru [LICENSE](LICENSE).
