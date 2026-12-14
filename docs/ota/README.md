# BeehiveWeight OTA (GitHub Pages)

Statické soubory pro HTTP pull OTA. Gateway stahuje `manifest.json` + `firmware.ota.bin` přes HTTPS.

## URL po zapnutí Pages

```
https://<GITHUB_USER>.github.io/BeehiveWeight/ota/tbeam11-gateway/manifest.json
https://<GITHUB_USER>.github.io/BeehiveWeight/ota/beehive-lora-gateway/manifest.json
```

V `esphome/secrets.yaml`:

```yaml
ota_manifest_url_tbeam11: "https://<GITHUB_USER>.github.io/BeehiveWeight/ota/tbeam11-gateway/manifest.json"
ota_manifest_url_oled: "https://<GITHUB_USER>.github.io/BeehiveWeight/ota/beehive-lora-gateway/manifest.json"
```

Pak ještě jednou USB flash (URL je v binárce).

## Zapnutí GitHub Pages (jedna z cest)

**A — branch /docs (jednodušší):**  
Settings → Pages → Source: **Deploy from a branch** → `master`/`main` → folder **/docs**.

**B — Actions:**  
Settings → Pages → Source: **GitHub Actions** (workflow `.github/workflows/pages.yml`).

Po 1–2 minutách ověř v prohlížeči (musí jít **bez** loginu):  
`https://<USER>.github.io/BeehiveWeight/ota/tbeam11-gateway/manifest.json`

## Nový FW

```powershell
# 1) Zvedni project.version ve YAML
# 2) Sestav a zapis do docs/ota/...
.\esphome\ota\publish.ps1 -Device tbeam11 -Version 1.0.1
# 3) Commit + push docs/ota/...
```
