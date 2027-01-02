#!/bin/bash
# Compila Master Check, l'instal·la per a Logic i crea el DMG a dist/.
cd "$(dirname "$0")" || exit 1
./build_mac.sh && ./make_dmg.sh
echo ""
read -r -p "Acabat. Prem Enter per tancar..." _
