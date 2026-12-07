#!/usr/bin/env bash
set -euo pipefail

# Descarga los instaladores macOS de Don-Key Plugins directo a la carpeta
# "don key plug ins" de tu SSD externo en macOS (o a la ruta que pases como argumento).
#
# Uso en Terminal de Mac:
#   curl -fsSL https://raw.githubusercontent.com/manueljcamargop/vesper-b2-vst3/main/scripts/save_mac_installers_to_ssd.sh | bash

TARGET_DIR="${1:-}"

if [ -z "$TARGET_DIR" ] && [ -d "/Volumes" ]; then
    for vol in /Volumes/*; do
        [ -d "$vol" ] || continue
        for candidate in "don key plug ins" "Don Key Plug Ins" "Don-Key Plugins" "don-key-plugins"; do
            if [ -d "$vol/$candidate" ]; then
                TARGET_DIR="$vol/$candidate"
                break 2
            fi
        done
    done
fi

if [ -z "$TARGET_DIR" ]; then
    echo "No se encontro automaticamente la carpeta 'don key plug ins' en /Volumes/*."
    if [ -d "/Volumes" ]; then
        echo "Discos conectados en /Volumes:"
        ls -1 /Volumes
    fi
    echo "Uso manual: bash $0 \"/Volumes/TU_SSD/don key plug ins\""
    exit 1
fi

mkdir -p "$TARGET_DIR"
echo ">>> Guardando instaladores de macOS en: $TARGET_DIR"
echo ""

# 1. Releases publicos directos (curl)
for repo in "manueljcamargop/vesper-b2-vst3" "manueljcamargop/donkey-salsa-perc"; do
    echo "Consultando ultimo Release de $repo..."
    JSON="$(curl -fsSL "https://api.github.com/repos/$repo/releases/latest")"
    URLS="$(echo "$JSON" | python3 -c "import sys,json; [print(a['browser_download_url']) for a in json.load(sys.stdin).get('assets',[]) if 'macOS' in a['name'] or a['name'].endswith('.pkg')]")"
    for url in $URLS; do
        fname="$(basename "$url")"
        echo " -> Descargando $fname"
        curl -fL --progress-bar -o "$TARGET_DIR/$fname" "$url"
    done
done

# 2. Artefactos de macOS en Actions (si gh CLI esta autenticado en tu Mac)
if command -v gh >/dev/null 2>&1 && gh auth status >/dev/null 2>&1; then
    echo ""
    echo "gh detectado: descargando tambien Bass, Piano y GM de GitHub Actions..."
    gh run download 47351697422 -R manueljcamargop/Don-Key-Bass -n Don-Key-Bass-macOS-Installer -D "$TARGET_DIR" || true
    gh run download 47689260774 -R manueljcamargop/Don-Key-Piano -n DonKeyPiano-macOS-Universal -D "$TARGET_DIR/Don-Key-Piano-macOS" || true
    gh run download 46911004957 -R manueljcamargop/Don-Key-GM -n Don-Key-GM-macOS-VST3 -D "$TARGET_DIR/Don-Key-GM-macOS" || true
else
    echo ""
    echo "(Nota: inicia sesion con 'gh auth login' en tu Mac si quieres bajar tambien los artefactos de Actions de Bass, Piano y GM)."
fi

echo ""
echo "¡Listo! Contenido actual de $TARGET_DIR:"
ls -lh "$TARGET_DIR"
