# Home Assistant – Mosquitto + MQTT integrace

## 1. Mosquitto broker add-on

1. **Nastavení → Doplňky → Obchod s doplňky** → nainstalujte **Mosquitto broker**
2. **Konfigurace** → vložte obsah z `mosquitto-addon-config.yaml`
3. Heslo u uživatele `beehive` změňte na vlastní silné heslo
4. **Informace** → zapněte **Spustit při startu** → **Restart**

### Ověření add-onu

- Stav: **Běží**
- V logu add-onu bez chyb `Opening ipv4 listen socket on port 1883`

---

## 2. MQTT integrace v Home Assistant

### Nová instalace

1. **Nastavení → Zařízení a služby → Přidat integraci → MQTT**
2. Broker: `core-mosquitto` (nebo `192.168.0.107`)
3. Port: `1883`
4. Username: `beehive`
5. Password: stejné jako v add-onu

### Už máte MQTT integraci

1. **Nastavení → Zařízení a služby → MQTT** → tři tečky → **Překonfigurovat**
2. Zadejte uživatele `beehive` a heslo

---

## 3. ESP32 firmware

V souboru `config.h` nastavte **stejné** `MQTT_USER` a `MQTT_PASS` jako v Mosquitto, nahrajte firmware.

| Síť          | MQTT adresa      |
|--------------|------------------|
| dlink-07BC   | 192.168.0.107    |
| Suez1        | 81.200.61.57     |

Port forwarding **1883** → **192.168.0.107:1883** (už máte).

---

## 4. Test

### V Home Assistant

**Nástroje pro vývojáře → Akce → MQTT: Publish**

- Topic: `beehive/test`
- Payload: `ahoj`

**Listen to a topic:** `beehive/#`

Po startu ESP byste měli vidět např. `beehive/gateway/status` = `online`.

### Serial monitor ESP

```
home mqtt          (nebo extern mqtt)
MQTT pripojeno
```

---

## 5. Entity po připojení ESP

- **Vceli ul 1** / **Vceli ul 2** – senzory (váha, teplota, …)
- **Beehive Gateway** – Offset 0/1, Cal 0/1 (editovatelné)

---

## Řešení problémů

| Problém | Řešení |
|---------|--------|
| ESP `MQTT selhalo, rc=-2` | Špatné heslo nebo broker neběží |
| ESP `rc=-4` | Špatné uživatelské jméno |
| Doma OK, Suez1 ne | Port forwarding / firewall na routeru |
| Entity se neobjeví | Restart HA, poslouchejte `homeassistant/#` |
| Staré entity | Smažte nepoužívaná MQTT zařízení a restartujte ESP |
