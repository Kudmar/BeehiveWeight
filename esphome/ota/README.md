# HTTP pull OTA → GitHub Pages

Deska si stáhne FW z HTTPS (`docs/ota/` na GitHub Pages). Lokální `ota: esphome` zůstává pro USB/LAN.

Postup hostingu: [docs/ota/README.md](../../docs/ota/README.md)

## Publish z PC

```powershell
# 1) V YAML zvedni project.version (např. 1.0.0 → 1.0.1)
.\esphome\ota\publish.ps1 -Device tbeam11 -Version 1.0.1
# 2) git add docs/ota && commit && push
```

Výstup: `docs/ota/tbeam11-gateway/{manifest.json,firmware.ota.bin,firmware.md5}`

## Secrets (po známém GitHub USER)

```yaml
ota_manifest_url_tbeam11: "https://USER.github.io/BeehiveWeight/ota/tbeam11-gateway/manifest.json"
ota_manifest_url_oled: "https://USER.github.io/BeehiveWeight/ota/beehive-lora-gateway/manifest.json"
```

Po změně URL ještě jednou USB flash. Deska kontroluje ~90 s po bootu a každých 6 h.
