#!/usr/bin/env bash
# Roda o programa da ESP32 sem a placa, no esp32sim (https://github.com/mikroverk/esp32sim), sem mudar o binário.
# A placa simulada entra numa rede de mentira, e a porta 80 dela aparece aqui:
#   http://127.0.0.1:8080        o controle, como no celular
#   http://127.0.0.1:8080/tela   a matriz ao vivo
#
# Uso: ./simular.sh [segundos]    (padrão: 3600)
# Pede o arduino-cli com o núcleo esp32:esp32 e o esp32sim em ESP32SIM_HOME (padrão ~/.local/opt/esp32sim),
# com as ROMs em roms/ (tools/fetch-rom-elfs.sh roms, dele).
set -euo pipefail
cd "$(dirname "$0")"
SIM="${ESP32SIM_HOME:-$HOME/.local/opt/esp32sim}"
SAIDA="${SAIDA:-$PWD/build/simulador}"
PORTA="${PORTA:-8080}"
PLACA=esp32:esp32:esp32s3:FlashSize=8M,PartitionScheme=default_8MB
[ -x "$SIM/esp32sim" ] || { echo "Não achei o esp32sim em $SIM." >&2; exit 1; }
arduino-cli compile -b "$PLACA" --build-path "$SAIDA" \
    --build-property 'compiler.cpp.extra_flags=-DCASA_NOME="simulada" -DCASA_SENHA="simulada123"' console_led
echo "Abra http://127.0.0.1:$PORTA e http://127.0.0.1:$PORTA/tela"
exec "$SIM/esp32sim" --board none --boot rom --rom "$SIM/roms/esp32s3_rev0_rom.elf" --console uart0 --flash-mb 8 --psram-mb 2 \
    --bootloader "$SAIDA/console_led.ino.bootloader.bin" --ptable "$SAIDA/console_led.ino.partitions.bin" \
    --app "$SAIDA/console_led.ino.bin" --elf "$SAIDA/console_led.ino.elf" --no-dump --realtime \
    --wifi ssid=simulada,psk=simulada123 --hostfwd "tcp:127.0.0.1:$PORTA-:80" --max-seconds "${1:-3600}" ${EXTRA:-}
