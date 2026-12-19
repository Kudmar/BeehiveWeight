# BeehiveWeight – projektová specifikace

## Rozhodnutí: firmware = ESPHome

Gateway (ESP32 + LoRa) bude programována přes **ESPHome**, ne Arduino.

**Důvody:**
- Zařízení se vůči Home Assistant chová jako senzory (váha, teplota, napětí, kalibrace).
- ESPHome má nativní OTA, entity, `number` pro offset/cal a těsnou vazbu na HA.
- LoRa příjem a parsování vlastního formátu půjde jako **custom / external komponenta** (C++) uvnitř ESPHome YAML.

**Arduino skici v repu** (`LoraReciever05-oldBlynk`, `LoraReceiver-HomeAssistant`, `MqttConnectionTest`) slouží jako **referenční logika a testy**, ne jako cílová platforma.

---

## Fáze 1 (teď): jen příjem dat

Gateway přijme LoRa zprávu a beze změny významu ji pošle do HA. Žádný průměr ADC, žádný výpočet váhy, žádný offset/cal.

V HA se objeví hodnoty ze zprávy: ADC0, ADC1, TEMP0, TEMP1, VOLTAGE, RSSI, SNR.

## Cíl systému

1. Vysílač u váhy pošle LoRa zprávu.
2. Gateway zprávu přijme a pošle ji webhookem do HA.
3. **Gateway musí fungovat z domácí i z externí sítě** (`dlink-07BC` i `Suez1`).
4. Uživatel data vidí odkudkoli přes **Nabu Casa**.

---

## Připojení: externí síť je povinná

### Požadavky (pevné)

| Požadavek | Stav |
|-----------|------|
| ESP gateway z domácí WiFi (`dlink-07BC`) | povinné |
| ESP gateway z externí WiFi (`Suez1`) | **povinné** |
| Uživatel vzdáleně (mobil) | **Nabu Casa** |
| Otevřít inbound port na domácí veřejné IP (`81.200.61.57`) | **nechceme** |

### Zvolené řešení: Nabu Casa webhook

MQTT se **nepoužívá** (ani lokální Mosquitto, ani cloud broker).

Gateway z obou sítí udělá odchozí **HTTPS POST** na cloudhook `https://hooks.nabu.casa/…`. Nabu Casa požadavek doručí do Home Assistantu. Domácí porty zůstávají zavřené.

```
LoRa vysílač
    ↓
ESPHome gateway
    ├─ WiFi dlink-07BC  ──┐
    └─ WiFi Suez1       ──┼──►  HTTPS POST hooks.nabu.casa
                          │
                    Home Assistant
                          │
                    Nabu Casa UI ──► mobil
```

| Vrstva | Technologie | Směr |
|--------|-------------|------|
| Gateway → data | **Webhook** (HTTPS POST) | ESP → Nabu Casa → HA |
| Váha, offset, cal | entity v HA | výpočet v HA z posledních ADC |
| Uživatel → UI | **Nabu Casa** | klient → HA Cloud |
| MQTT | **ne** | — |
| Veřejná IP / port forward | **ne** | — |

Ve fázi 1 webhook přenáší jen přijaté hodnoty. Průměr, váha a kalibrace jsou až další fáze.

Stejná webhook URL platí doma i na `Suez1`.

### JSON tělo POST

```json
{
  "secret": "<sdileny klic>",
  "guid": "1",
  "adc0": 1383.18,
  "adc1": 1395.65,
  "temp0": 22.8,
  "temp1": 22.8,
  "voltage": 3.9,
  "rssi": -90,
  "snr": 10
}
```

URL webhooku a `secret` jsou v `secrets`, ne v gitu. Automatizace v HA `secret` zkontroluje a podle `guid` zapíše hodnoty úlu 1 nebo 2.

Když POST nedostane HTTP 2xx, ESP zprávu zopakuje. Čas na OLED se mění jen po úspěšném odeslání.

---

## Hardware

| Položka | Hodnota |
|---------|---------|
| Deska | TTGO LoRa **V2.0** OLED (`LORA_V2_0_OLED`) |
| Frekvence LoRa | **868 MHz** |
| Role | Receiver (`LORA_SENDER = 0`) |
| OLED | SSD1306, adresa `0x3C`, SDA=21, SCL=22 |

### LoRa piny (TTGO V2.0)

| Signál | GPIO |
|--------|------|
| MOSI | 27 |
| MISO | 19 |
| SCK / CLK | 5 |
| NSS / CS | 18 |
| RST | 23 |
| DIO0 | 26 |

---

## Formát LoRa zprávy

```
GUID = 1;ADC0 1383.18;ADC1 1395.65;TEMP0 22.8;TEMP1 22.8;VOLTAGE 3.9;RSSI -90;SNR 10;
```

| Pole | Popis | Příklad |
|------|--------|---------|
| `GUID` | ID vysílače / úlu | `1`, `2` |
| `ADC0` | Surový ADC kanál 0 (float) | `1383.18` |
| `ADC1` | Surový ADC kanál 1 (float) | `1395.65` |
| `TEMP0` | Teplota 0 (°C) | `22.8` |
| `TEMP1` | Teplota 1 (°C) | `22.8` |
| `VOLTAGE` | Napětí baterie (V) | `3.9` |
| `RSSI` | RSSI z vysílače (dBm) | `-90` |
| `SNR` | SNR z vysílače (dB) | `10` |

**Validace (referenční):** délka cca 40–160 znaků, začíná `GUID`, obsahuje `ADC0`, `ADC1`, `VOLTAGE`.

**Parser:** `lora_message.h` (`parseLoraKeyValueMessage` / `buildLoraKeyValueMessage`).

---

## Mapování vysílačů

| GUID | Název v HA |
|------|------------|
| `1` | Vceli ul 1 |
| `2` | Vceli ul 2 |

---

## Výpočet váhy (v HA, ne na gateway)

LoRa dál nese jen ADC. Přepočet je v šablonách HA, stejný vzorec jako Blynk:

```
weight0 = (adc0 - offset0) / cal0
weight1 = (adc1 - offset1) / cal1
weight  = weight0 + weight1
```

Živé hodnoty z Blynk (13. 12. 2026, W0-OFFSET / W0-CAL):

| Parametr | Hodnota |
|----------|---------|
| offset0 | 460.01 |
| offset1 | 436.299 |
| cal0 | 29.46 |
| cal1 | 28.49 |

Kontrola: CH0 883.856 a CH1 920.061 → váha 31.367 kg (na Blynk W0-WEIGHT 31.37).

YAML: `LoraReceiver-HomeAssistant/homeassistant/packages/beehive_ul1.yaml`, graf `homeassistant/dashboards/beehive.yaml`. Živý dashboard a import historie popisuje `HA-RPI.md`.

### Zpracování ADC (referenční logika)

- Buffer **5** vzorků, klouzavý průměr.
- Po rebootu se buffer naplní aktuální hodnotou.
- Filtrace skoků: při velkém skoku se hodnota několikrát odmítne (ADC0 / ADC1 rozdílné prahy).
- Napětí mimo **3.2–4.3 V** → restart zařízení (ochrana / diagnostika).

### Kalibrace (editovatelná z HA)

| Parametr | Výchozí (Blynk W0) | Rozsah | Krok |
|----------|--------------------|--------|------|
| offset0 | 460.01 | −2000 … 5000 | 0.001 |
| offset1 | 436.299 | −2000 … 5000 | 0.001 |
| cal0 | 29.46 | 0.001 … 1000 | 0.001 |
| cal1 | 28.49 | 0.001 … 1000 | 0.001 |

- Offset a cal jsou `input_number` v HA (ne na ESP).
- Změna offset/cal → **okamžitý přepočet** šablony váhy z posledního uloženého ADC.
- Hodnoty drží HA (restore).

---

## Entity v Home Assistant (požadavek)

### Senzory (pro každý GUID / úl)

| Entity | Jednotka | Poznámka |
|--------|----------|----------|
| Celková váha | kg | `weight` |
| Váha 0 / Váha 1 | kg | `weight0`, `weight1` |
| Teplota 0 / 1 | °C | `temp0`, `temp1` |
| Napětí baterie | V | `voltage` |
| ADC 0 / 1 průměr | — | `adc0`, `adc1` |
| LoRa RSSI | dBm | ze zprávy (nebo paket) |
| LoRa SNR | dB | ze zprávy (nebo paket) |

### Kalibrace (v HA, ne na gateway)

| Entity | Typ |
|--------|-----|
| Offset 0, Offset 1 | `input_number` |
| Cal 0, Cal 1 | `input_number` |

---

## Síť a připojení k HA

### WiFi gateway (obě sítě povinné)

| SSID | Účel |
|------|------|
| `dlink-07BC` | Domácí síť |
| `Suez1` | Externí síť — **povinná** produkční cesta |

Hesla WiFi: `secrets.yaml` (mimo git).

### Nabu Casa webhook

| Položka | Hodnota |
|---------|---------|
| Datový kanál ESP → HA | **HTTPS POST** na `https://hooks.nabu.casa/…` |
| Vzdálený UI | **Nabu Casa** |
| Domácí HA IP | `192.168.0.117` (Docker na Raspberry Pi; přístup `HA-RPI.md`) |
| MQTT | **nepoužívat** |
| Veřejná IP `81.200.61.57` / port forward | **nepoužívat** |

### Secrets (ESPHome)

```yaml
# secrets.yaml (lokálně, mimo git)
wifi_ssid_home: "dlink-07BC"
wifi_password_home: "..."
wifi_ssid_away: "Suez1"
wifi_password_away: "..."
webhook_url: "https://hooks.nabu.casa/..."
webhook_secret: "..."
ota_password: "..."
```

---

## Home Assistant + Nabu Casa webhook

1. Home Assistant na `192.168.0.117` (Docker na Raspberry Pi, přístup v `HA-RPI.md`), připojený **Nabu Casa**.
2. Automatizace se spouštěčem **Webhook**. V UI se ukáže cloudhook URL `https://hooks.nabu.casa/…`.
3. ESPHome (doma i na `Suez1`) posílá POST na tuto URL. U `http_request.post` **musí** být `request_headers: Content-Type: application/json`. Bez toho HA nenaplní `trigger.json` a automatizace ticho skončí, i když cloud vrátí HTTP 200.
4. Automatizace zkontroluje `secret`, podle `guid` uloží ADC, teploty, napětí, RSSI a SNR. Živá automatizace **BeehiveWebhook** bere jen `guid` `1`. Cloudhook URL brát z HA Cloud → Webhooks → Manage, ne z historického `config.h`.
5. Provozní detaily (COM port, aktuální deska T-Beam 1.1, past webhooku): `HA-RPI.md`.
6. Fáze 1 ukládá jen přijaté ADC, teploty, napětí, RSSI a SNR.
7. MQTT integrace ani Mosquitto se pro tento projekt nezapínají.
8. Domácí porty do internetu se neotevírají.

Vzor automatizace: `LoraReceiver-HomeAssistant/homeassistant/webhook-automation.yaml`.

---

## Struktura repozitáře

| Cesta | Stav | Popis |
|-------|------|--------|
| `esphome/` | **cíl** | ESPHome YAML (`beehive-lora-gateway.yaml` = T-Beam 1.1 Gateway) |
| `LoraReciever05-oldBlynk/` | legacy | Původní Blynk Legacy gateway |
| `LoraReceiver-HomeAssistant/` | reference | Arduino: LoRa → Nabu Casa webhook |
| `MqttConnectionTest/` | nepoužívat | Starý test MQTT, není součást cíle |
| `PROJECT.md` | aktivní | Tato specifikace |
| `HA-RPI.md` | aktivní | Přístup na Pi, stav HA, graf BeeHive a import historie z Blynk |

---

## Požadavky na ESPHome implementaci

1. **Board:** ESP32, pinout TTGO LoRa V2.0, frekvence 868 MHz.
2. **LoRa RX:** příjem textových paketů ve formátu výše.
3. **Parser:** ekvivalent `lora_message.h`.
4. **Fáze 1:** přeposlat přijaté ADC, teploty, napětí, RSSI a SNR. Bez průměru a bez váhy.
5. **Webhook POST** JSON pro GUID `1` a `2`.
6. Offset, cal a váha až v další fázi.
7. **WiFi:** `dlink-07BC` i `Suez1` — obě produkční, stejná webhook URL.
8. **MQTT nepoužívat.** Žádná veřejná domácí IP.
9. **UI vzdáleně:** Nabu Casa.
10. **OTA:** lokálně `ota: esphome` (LAN/USB); na dálku / Suez1 **HTTP pull OTA** (`update` + `ota` http_request, viz `esphome/ota/README.md`).
11. OLED (128×64): řádek 1 stav WiFi (`WiFi OK` / `WiFi OFF`), řádek 2 název sítě (SSID), řádek 3 čas posledního úspěšného odeslání (`TX HH:MM:SS`). Čas se aktualizuje při každém odeslání dat.
12. Ověření: senzory + kalibrace fungují, když je ESP na **`Suez1`** a uživatel na mobilu přes Nabu Casa.

---

## Příklad očekávané zprávy (test)

```
GUID = 1;ADC0 1383.18;ADC1 1395.65;TEMP0 22.8;TEMP1 22.8;VOLTAGE 3.9;RSSI -90;SNR 10;
```

Ověření formátu: Serial monitor gateway, nebo poslouchání webhooku v HA (Nástroje pro vývojáře → stavy).

---

## Historie / kontext

- Původně: LoRa → **Blynk Legacy** (lokální `192.168.0.107:8080` / externí `81.200.61.57:8080`).
- Živá data teď chodí webhookem do **Home Assistant** na `192.168.0.117`.
- Stará historie úlu 1 zůstává na Blynk Pi `192.168.0.107` (`/home/pi/Blynk/data/martin.kudrle@gmail.com/`, zařízení `677590427-0`). Do recorderu HA je naimportovaná od 13. 4. 2023. Podrobnosti, piny a `recorder.auto_purge: false` jsou v `HA-RPI.md`.
- MQTT (lokální i cloud) bylo zvažováno a **zavrhnuto**.
- Transport: **Nabu Casa webhook**. Váha a kalibrace jsou v HA.
- Platforma firmware: **ESPHome**.
- Graf BeeHive: rozsahy `1d` `3d` `1w` `1M` `3M` `6M` `1Y` a porovnání let od 2023.

---

## Další krok

Vytvořit složku `esphome/` s:

1. V HA založit webhook automatizaci a zkopírovat cloudhook URL z Nabu Casa.
2. `beehive-lora-gateway.yaml` – WiFi HOME/AWAY, `http_request` POST na webhook, bez `mqtt:`.
3. Custom / external komponenta LoRa SX127x + parser.
4. `secrets.yaml.example` (webhook URL a secret, bez reálných hesel).
5. V HA jen entity přijatých hodnot (vzor `webhook-automation.yaml`).
6. Test: ESP na `Suez1`, POST projde, v HA (i přes Nabu Casa) jsou ADC, teploty, napětí, RSSI a SNR.
