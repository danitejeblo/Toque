#!/bin/bash
# Compila Abismo i crea Abismo-1.1.0.dmg en aquesta carpeta.
cd "$(dirname "$0")" || exit 1
bash crear_dmg.sh
echo ""
read -r -p "Acabat. Prem Enter per tancar..." _
