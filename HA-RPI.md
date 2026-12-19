# Home Assistant na Raspberry Pi

Poznámka pro další session. Specifikace gateway je v `PROJECT.md`. Tahle stránka je jen o tom, jak se sahá na Pi a co je na instanci hotové.

## 18. 12. 2026: formát z úlu a test na stole

Živý vysílač u úlu neposílá `GUID = 1;ADC0 …`. Blynk skládá řádek v terminálu až po příjmu. Ve vzduchu je věta dlouhá 40–60 znaků:

```text
789e723f842d;883510;920600;0.25;0.25;3.77
```

| Pole | Význam |
|------|--------|
| `789e723f842d` | úl 1 (v HA `guid` 1) |
| `0C205662215B` | úl 2 |
| další dvě čísla | ADC0 a ADC1, v HA se dělí 1000 (883.51 a 920.60) |
| další tři čísla | temp0, temp1, napětí |
| RSSI, SNR | ve větě nejsou; doplní je rádio přijímače |

Parser je v `esphome/include/lora_message.h` a v `C:\esphome\config\include\lora_message.h`. Starý popisný formát `GUID = …` parser bere dál.

| Deska | Stav 18. 12. večer |
|-------|--------------------|
| T-Beam s OLED, COM4, `beehive-gateway-oled.yaml` | nahraný produkční FW s tímto parserem |
| XIAO ESP32S3 + Wio-SX1262, COM8, `beehive-xiao-sx1262-tx.yaml` | vysílá stejný tvar, čísla jsou zkušební a mění se po 10 s |
| T-Beam 1.1 bez OLED, COM7 | parser v YAML je stejný, na desku se 18. 12. nenahrával |
| `beehive-gateway-oled-rx-test.yaml` | jen počítadlo na OLED, webhook neposílá; na COM4 není |

Na stole prošlo: XIAO → OLED gateway → hotspot v telefonu → Nabu Casa → HA. `ul1_temp0` se mění jednou za rámec. `ul1_vaha` dvakrát ve stejné sekundě, protože automatizace **Ul 1 prepocet vahy** běží zvlášť po zápisu ADC0 a ADC1. Gateway rámec neposílá dvakrát.

U úlu má OLED gateway chytit větu z Arduina. Čas `TX` na displeji se změní až po úspěšném webhooku. Bez hotspotu bere gateway `Suez1`. XIAO u úlu zároveň s Arduinem by do HA míchal dvě váhy.

18. 12. 2026 večer: test přímo u úlu dopadl. OLED gateway přijala větu z Arduina a data došla do HA.

## Přístup

Home Assistant běží v **Dockeru na Raspberry Pi**. LAN adresa instance je `http://192.168.0.117:8123`. Uživatel v UI je Martin (admin).

Na Pi po startu běží worker Grok Build:

```
cursor-agent worker start --name "raspberry-pi"
```

Worker drží odchozí spojení do Grok Build (My Machines). Na Pi se kvůli tomu nic z internetu neotvírá. Příkazy, Docker a soubory (`/config`, databáze recorderu) běží na Pi tehdy, když je úkol spuštěný s cílem **My Machines → raspberry-pi**. Stejný cíl je `worker=raspberry-pi`.

Tenhle chat běží na Windows (`DESKTOP-3EJ808M`, `192.168.0.231`). Worker `raspberry-pi` se z něj nepřebírá. Workery v logu Cursoru na tomhle počítači patří jen lokálním složkám (BeehiveWeight, Figurka, ScoreBoard, RfID-reader, `C:\GIT`).

Z Windows na HA jde HTTP na port `8123` (webhook). Úprava databáze, restart kontejneru a update systému jdou přes worker na Pi.

Původní Blynk Legacy běží na **`192.168.0.107`**. Živý Home Assistant je **`192.168.0.117`**.

### Nabu Casa (vzdálené UI)

Cloud je zapnutý, remote UI běží (`remote_connected: true`).

| Položka | Hodnota |
|---------|---------|
| Remote UI | `https://4jad9btzrmemcbzdpumgkpbtqgv2r3cp.ui.nabu.casa` |
| BeeHive GRAF | `https://4jad9btzrmemcbzdpumgkpbtqgv2r3cp.ui.nabu.casa/dashboard-beehive/graf` |
| BeeHive SETUP | `https://4jad9btzrmemcbzdpumgkpbtqgv2r3cp.ui.nabu.casa/dashboard-beehive/setup` |
| LAN | `http://192.168.0.117:8123` |

Webhook cloudhook URL sem nepatří (Nastavení → Cloud → Webhooks → Manage).

### Raspberry Pi Connect

Remote shell (po přihlášení Raspberry Pi ID):

`https://connect.raspberrypi.com/devices/3629eb22-b0b0-46ec-a2d4-92de7f1e6d27/remote-shell-session`

HA config na Pi: `/home/pi/HomeAssistant/config` (Docker kontejner `homeassistant`). Účet OS `pi` je ve skupině `docker`. `www` je root — soubory do `/config/www` kopírovat `docker cp`.

### Uživatel JIRKA (jen BeeHive)

| Položka | Hodnota |
|---------|---------|
| Jméno | JIRKA |
| Username | `jirka` |
| Skupina | `system-users` (ne admin) |
| User id | `75d8398700c447279aa6ba53d1755fca` |
| Heslo | **nepatří do MD** (nastavené v HA, změnit po prvním přihlášení) |

Kiosk na BeeHive (`kiosk_mode.user_settings` pro `JIRKA` / `jirka`): skrytý sidebar, výchozí cesta `/dashboard-beehive/graf`. HA neschová přímé URL jiných dashboardů (např. `/dashboard-incubator`).

### Dashboard BeeHive (19. 12. 2026)

Záložky **graf** a **setup**.

| Přístup | URL |
|---------|-----|
| LAN graf | `http://192.168.0.117:8123/dashboard-beehive/graf` |
| Remote graf | `https://4jad9btzrmemcbzdpumgkpbtqgv2r3cp.ui.nabu.casa/dashboard-beehive/graf` |
| LAN setup | `http://192.168.0.117:8123/dashboard-beehive/setup` |
| Remote setup | `https://4jad9btzrmemcbzdpumgkpbtqgv2r3cp.ui.nabu.casa/dashboard-beehive/setup` |

GRAF kreslí vlastní karta `/home/pi/HomeAssistant/config/www/beehive-span-card.js`. Lovelace resource: `/local/beehive-span-card.js?v=15`. Závislost: ApexCharts card v2.2.3.

Rozsah přepíná `input_select.ul1_graf_span`: `1d`, `3d`, `1w`, `1M`, `3M`, `6M`, `1Y`.

| Rozsah | Krok skupiny |
|--------|----------------|
| `1d` | 10 min |
| `3d` | 30 min |
| `1w` | 1 h |
| `1M` | 6 h |
| `3M` | 12 h |
| `6M` | 1 d |
| `1Y` | 1 d |

Série: **Hmotnost** (kg, 1 desetinné místo), **Teplota 0** (°C), **Napětí** (V). Společná osa X, tři osy Y. Levá osa kg je bez nadpisu a přisunutá doleva. Vpravo zůstávají °C a V.

Tlačítka předchozích let od 2023 kreslí stejné období posunuté o rok, čárkovaně, do stejné osy X. Legenda má jednu položku na veličinu. Vypnutá veličina zůstane vypnutá i po zapnutí minulých let. Historické čáry se v legendě neukazují zvlášť.

Osy mají režim včetně offsetu: minimum grafu minus offset, maximum grafu plus offset.

| Entity | Účel |
|--------|------|
| `input_select.ul1_osa_kg_typ` / `_t0_typ` / `_v_typ` | režim osy kg / °C / V |
| `input_number.ul1_osa_kg_offset` / `_min` / `_max` | osa kg |
| `input_number.ul1_osa_t0_offset` / `_min` / `_max` | osa °C |
| `input_number.ul1_osa_v_offset` / `_min` / `_max` | osa V |

SETUP: hodnoty úlu, kalibrace, osy Y.

ApexCharts card zůstává v `/config/www/community/apexcharts-card/` (v2.2.3), resource `/local/community/apexcharts-card/apexcharts-card.js?v=2.2.3`.

## Webhook (fáze 1)

Automatizace **BeehiveWebhook**, `local_only: false`, metody POST a PUT.

Lokální URL, která automatizaci opravdu spustila:

```
http://192.168.0.117:8123/api/webhook/-lZsdHbE33Iy6CpSmF-EqQKW4
```

`webhook_id` v uložené automatizaci musí zůstat `-lZsdHbE33Iy6CpSmF-EqQKW4`. Soubor `LoraReceiver-HomeAssistant/homeassistant/webhook-automation.yaml` má pořád placeholder `beehive_lora`.

JSON: `secret`, `guid`, `adc0`, `adc1`, `temp0`, `temp1`, `voltage`, `rssi`, `snr`. Hodnota `secret` je v `LoraReceiver-HomeAssistant/config.h` (`WEBHOOK_SECRET`). Do gitu ani do tohodle souboru nepatří, stejně jako cloudhook URL a hesla WiFi.

Cloudhook URL **není stálá**. Živá adresa je v HA: Nastavení → Domácí asistent v cloudu → Webhooks → BeehiveWebhook → **Manage**. Tu samou hodnotu mít v `esphome/secrets.yaml` (`webhook_url`) a v `LoraReceiver-HomeAssistant/config.h` (`WEBHOOK_URL`). URL z 12. 12. 2026 v původním `config.h` (token začínal `gAAAAABrHUoo…`) už HA nespouštěla. 13. 12. 2026 se zapnul cloudhook a zapsala se nová URL (token `gAAAAABrHuVV…`). Celý řetězec sem nepatří.

Cloudhook u BeehiveWebhook musí být **zapnutý**. Jinak Nabu Casa vrátí HTTP 200 a HA se nespustí.

### ESPHome POST musí mít JSON hlavičku

Automatizace čte `trigger.json.secret` a `trigger.json.guid`. Home Assistant naplní `trigger.json` jen když request má `Content-Type: application/json`.

Arduino gateway to měl (`http.addHeader("Content-Type", "application/json")`). ESPHome `http_request.post` + `json:` **hlavičku samo nepřidá**. Bez ní Nabu Casa vrátí HTTP 200 (`content-type: application/octet-stream`, `Server: nginx`), podmínka v automatizaci padne a entity se nezmění. Test z PC s JSON hlavičkou prošel, deska bez ní ne.

V YAML u každého POST:

```yaml
request_headers:
  Content-Type: application/json
```

`verify_ssl: false` u `http_request` je schválně (Arduino `setInsecure()`). Na Suez1 často nejde SNTP a ověření certifikátu pak selže.

14. 12. 2026: cloudhook z PC funguje (`gAAAAABrHuVV…` → HA `ul1_adc0`). Desky na COM4/COM7 teď nebyly. Externí selhání je typicky DNS/firewall na Suez1, ne mrtvý cloudhook. ESPHome 2025.12 už **nemá** `wifi.dns1` na rootu — DNS `8.8.8.8`/`1.1.1.1` se nastaví v `wifi.on_connect` přes `esp_netif_set_dns_info`. Webhook po WiFi **nečeká** na NTP (timeout 30 s), TX se doplní v `on_time_sync`. Na OLED při Suez1: SSID `Suez1`, `TX HH:MM:SS` (OK) vs `ERR`/`E…` (POST selhal). HTTP 200 na ESP **nestačí** — ověřit změnu v HA.

Automatizace bere jen `guid == '1'`. Startovní test z desky proto posílá guid 1 (ne 0).

Activity / logbook u `input_number` zapisuje **jen změnu hodnoty**. Další POST se stejným číslem (např. znovu `0.0`) nový řádek neudělá. Pro ověření posílat jiné `adc0`.

Odpověď, která opravdu spustila HA:

- lokální: `Referrer-Policy: no-referrer`, `X-Frame-Options: SAMEORIGIN`, prázdný `Server`
- Nabu Casa i u úspěchu: nginx, `application/octet-stream` — o doručení rozhoduje, jestli se v Activity objeví nová hodnota, ne kód 200

## T-Beam 1.1 Gateway (aktuální deska, 13. 12. 2026)

| Položka | Hodnota |
|---------|---------|
| Deska | LilyGO TTGO T-Beam **V1.1**, bez OLED |
| USB | COM7, CH9102, sériové číslo `5675010381` |
| MAC | `b0:b2:1c:5f:57:3c` |
| ESPHome jméno | `tbeam11-gateway` |
| Friendly name | T-Beam1.1 Gateway |
| YAML | `esphome/beehive-lora-gateway.yaml` |
| Framework | ESP-IDF, ESPHome 2025.12.5 |
| API klíč | `api_encryption_key_tbeam11` v secrets |
| LED | GPIO4, aktivní v nule |
| PMU I2C 0x34 | na téhle desce NACK; LoRa SX127x se přesto inicializuje |
| LoRa CRC | **`crc_enable: false`** — Arduino-LoRa defaultně CRC nezapíná; s `true` ESPHome pakety tiše zahazuje (CRC error) |
| Flash | `esptool --port COM7` — USB auto-reset **funguje** (na T-Beamu s OLED na COM4 nefungoval, tam RST ručně) |
| Dashboard kopie | `C:\esphome\config\` držet v synchronu s gitem |

Po každém resetu: WiFi (`dlink-07BC` / `Suez1`) → 2 s → jeden webhook guid 1 se **testem do všech** helperů `ul1_*`. Hodnoty z `millis()` s desetinami (teploty 10.0–29.9), aby HA vždy zapsalo změnu. Stejné celé číslo (např. `temp0` 18 po 18) logbook/helper nezmění. Při reconnectu WiFi bez resetu se znovu neposílá (`boot_webhook_done` jen v RAM).

První ověřený POST z této desky přes Nabu Casa: 13. 12. 2026 19:53, `ul1_adc0 → 30.0`.

Python na tomhle PC: `python` (ne `py`). Kompilace: `python -m esphome compile esphome/beehive-lora-gateway.yaml`.

Druhá deska (T-Beam s OLED, COM4): YAML `esphome/beehive-gateway-oled.yaml`, ESPHome jméno `beehive-lora-gateway`, friendly **Beehive Gateway OLED**, API klíč `api_encryption_key`. Stejná LoRa/webhook logika jako T-Beam 1.1; OLED SSD1306 0x3C (WiFi OK/OFF, SSID, TX). Flash: `python -m esphome run beehive-gateway-oled.yaml --device COM4` (často ruční RST). Pinout LoRa stejný (SCK 5, MOSI 27, MISO 19, CS 18, RST 23, DIO0 26).

Pro `guid` `1` automatizace zapisuje:

| Entity | Rozsah v UI |
|--------|-------------|
| `input_number.ul1_adc0` | 0 … 100000, krok 0.01 |
| `input_number.ul1_adc1` | 0 … 100000, krok 0.01 |
| `input_number.ul1_temp0` | −40 … 80 °C, krok 0.1 |
| `input_number.ul1_temp1` | −40 … 80 °C, krok 0.1 |
| `input_number.ul1_voltage` | 0 … 6 V, krok 0.01 |
| `input_number.ul1_rssi` | −150 … 0 dBm, krok 1 |
| `input_number.ul1_snr` | −20 … 30 dB, krok 1 |

Kalibrace z Blynk (W0), výpočet v HA šablonách, ne na ESP:

| Entity | Výchozí |
|--------|---------|
| `input_number.ul1_offset0` | 460.01 |
| `input_number.ul1_offset1` | 436.299 |
| `input_number.ul1_cal0` | 29.46 |
| `input_number.ul1_cal1` | 28.49 |
| `sensor.ul1_vaha` | `(adc0−offset0)/cal0 + (adc1−offset1)/cal1` |
| `sensor.ul1_napeti` | kopie `ul1_voltage` pro graf |
| `sensor.ul1_teplota_0` | kopie `ul1_temp0` pro graf |

Nasazeno v živém HA 13. 12. 2026 (dashboard **BeeHive**):

- helpery `input_number.ul1_offset0/1`, `ul1_cal0/1` s hodnotami z Blynk
- `input_number.ul1_vaha`, `ul1_vaha0`, `ul1_vaha1` (automatizace **Ul 1 prepocet vahy**)
- GRAF / SETUP, vlastní karta rozsahu, osy Y, uživatel JIRKA, Nabu Casa remote UI — viz sekce výše

SSH na účet `pi` z Windows bez klíče neprošel; změny šly přes HA UI API a Raspberry Pi Connect. Testovací ADC z resetu gateway (např. 30 / 77) dá zápornou váhu, dokud nepřijde reálné LoRa (~880 / ~920).

## Historie z Blynk Legacy (19. 12. 2026)

Živá data dál chodí webhookem do Home Assistantu na `192.168.0.117`. Blynk na `192.168.0.107` je zdroj staré historie.

### Kde jsou původní data

Původní historie je na lokálním Blynk Legacy serveru.

| Položka | Hodnota |
|---------|---------|
| Host | `192.168.0.107` |
| SSH uživatel | `pi` |
| Složka | `/home/pi/Blynk/data/martin.kudrle@gmail.com/` |
| Zařízení úlu | `677590427-0` |
| Soubory | `history_677590427-0_v{pin}_{minute,hourly,daily}.bin` |

Piny zařízení `677590427-0`:

| Pin | Význam | Entita v HA |
|-----|--------|-------------|
| `v0` | hmotnost | `input_number.ul1_vaha` |
| `v1` | teplota 0 | `input_number.ul1_temp0` |
| `v3` | napětí | `input_number.ul1_voltage` |
| `v90` | ADC0 | `input_number.ul1_adc0` |
| `v91` | ADC1 | `input_number.ul1_adc1` |

Záznam má 16 bajtů, big-endian. Nejdřív IEEE double (hodnota), potom `uint64` timestamp v milisekundách. Python: `struct.unpack(">dQ", chunk)`.

Soubory `minute` jsou krátké klouzavé okno (řádově dny). Dlouhá historie je v `hourly` a `daily`. Při čtení přes SSH se binárka posílá jako `base64 -w0` na vzdáleném Pi a dekóduje se až lokálně. Holé `cat` přes PTY bajty poškodí.

Stav souborů 19. 12. 2026 ráno (Europe/Prague): `minute` naposledy zapsané kolem 08:24, `hourly` kolem 08:00, `daily` kolem 01:00. Blynk server historii dál zapisuje.

### Import do Home Assistant

Historie z Blynku je v `/home/pi/HomeAssistant/config/home-assistant_v2.db` na `192.168.0.117` (Docker kontejner `homeassistant`).

Ověřeno 19. 12. 2026:

| Entita | Stavů | Rozsah |
|--------|-------|--------|
| `input_number.ul1_vaha` | 45845 | 2023-04-13 08:00 až 2026-12-19 08:24 |
| `input_number.ul1_temp0` | 45869 | stejný rozsah |
| `input_number.ul1_voltage` | 45869 | stejný rozsah |
| `input_number.ul1_adc0` | 45869 | stejný rozsah |
| `input_number.ul1_adc1` | 45869 | stejný rozsah |

Záloha před importem: `/home/pi/HomeAssistant/config/home-assistant_v2.db.bak-before-blynk-20261219`.

V `configuration.yaml` je `recorder.auto_purge: false`. Výchozí purge po 10 dnech dřív smazal naimportovanou historii. Tohle nastavení musí zůstat, jinak data starší než 10 dní zase zmizí.

## Historie webhooku v HA

12. 12. 2026 lokální POST v 15:39 zapsal první reálné hodnoty (adc0 1383.18, adc1 1395.65, teploty 22.8, napětí 3.9, rssi −90, snr 10). Předtím byly helpery ve stavu `0.0`.

Pak šlo 20 POST na lokální webhook, každých 5 minut, všechny HTTP 200. Časy 15:43:09–17:18:09. Log: `LoraReceiver-HomeAssistant/webhook-history-run.log`.

### Smazat jen počáteční nuly

Až úkol běží na workeru `raspberry-pi`:

1. Najít kontejner Home Assistant a bind mount s `/config/home-assistant_v2.db`.
2. Kontejner zastavit (zápis do sqlite za běhu recorder rozbije).
3. Smazat jen stavy, které jsou nula a jsou starší než první reálný vzorek. Mez je unix `1797086340` (2026-12-12 14:39:00 UTC, tedy 15:39 místního času).
4. Kontejner znovu spustit.

`recorder.purge_entities` maže celou historii entity. Pro tenhle úkol se nehodí. Příkaz `ha core` je CLI Home Assistant OS. Tady je Docker, takže stop/start je přes `docker`.

```sql
DELETE FROM states
WHERE metadata_id IN (
  SELECT metadata_id FROM states_meta
  WHERE entity_id IN (
    'input_number.ul1_adc0',
    'input_number.ul1_adc1',
    'input_number.ul1_temp0',
    'input_number.ul1_temp1',
    'input_number.ul1_voltage',
    'input_number.ul1_rssi',
    'input_number.ul1_snr'
  )
)
AND CAST(state AS REAL) = 0
AND last_updated_ts < 1797086340;
```

Vzorky od 15:39 včetně řady 20 bodů mají zůstat.

## HTTP pull OTA (gateway na dálku, bez notebooku)

Klasické ESPHome OTA potřebuje LAN k desce. Ze Suez1 / bez notebooku: deska si FW **stáhne sama** (`ota` + `update` platform `http_request`).

- Hosting: **`docs/ota/`** na GitHub Pages (`docs/ota/README.md`).
- Publish: `.\esphome\ota\publish.ps1 -Device tbeam11 -Version x.y.z` → commit/push `docs/ota/`.
- Secrets: `ota_manifest_url_tbeam11` = `https://USER.github.io/BeehiveWeight/ota/tbeam11-gateway/manifest.json` (pak USB flash).
- Deska: kontrola ~90 s po bootu + každých 6 h, nová verze → auto-install.

## D1 mini webhook test (14. 12. 2026, večer) — delta proti rannímu T-Beam FW

Deska: Wemos D1 mini, COM5, YAML `esphome/d1mini-webhook-test.yaml`. Účel: ověřit externí Nabu webhook bez gateway (hotspot MyIphone / Suez1).

Proti rannímu `beehive-lora-gateway.yaml` se muselo změnit:

| Změna | Proč |
|-------|------|
| ESP8266 `d1_mini`, bez LoRa | test deska, jen WiFi + POST |
| **bez** `wifi.dns1` / `dns2` | ESP8266 ESPHome klíče odmítá; DNS z DHCP |
| sítě jen MyIphone + Suez1 | `dlink-07BC` vyřazen, ať se test nepřilepí doma |
| secrets `wifi_ssid_hotspot` / `wifi_password_hotspot` | telefonní hotspot |
| LED GPIO2 + `blink_wifi_connecting` + `on_disconnect` | ranní T-Beam měl jen wifi-ok / webhook ok|fail na GPIO4 |

Beze změny (už v ranním gateway): `Content-Type: application/json`, `verify_ssl: false`, webhook nečeká na NTP, 3× retry, guid 1 boot test.

## Jak příště spustit práci na Pi

Worker na Pi musí běžet. Nový úkol v Grok Build dostane cíl **Run in → raspberry-pi** (`worker=raspberry-pi`). Lokální Windows chat na ten worker nedosáhne.
