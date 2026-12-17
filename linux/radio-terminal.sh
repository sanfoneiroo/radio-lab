
#!/bin/bash

# Radio Terminal - macOS
# Reprodução Icecast com seleção de saída AudioToolbox

clear

echo "=========================================="
echo "           RADIO TERMINAL"
echo "=========================================="
echo

# Verifica FFmpeg
if ! command -v ffmpeg >/dev/null 2>&1; then
    echo "FFmpeg não encontrado."
    echo "Instale com: brew install ffmpeg"
    exit 1
fi

# Lista dispositivos
echo "Dispositivos de saída disponíveis:"
echo

DEVICES=$(ffmpeg -hide_banner \
    -f lavfi -i "anullsrc=r=44100:cl=stereo" \
    -t 0.01 \
    -f audiotoolbox \
    -list_devices true \
    -y /dev/null 2>&1 | grep -E '^\[AudioToolbox.*\[[0-9]+\]')

echo "$DEVICES"

echo
read "DEVICE?Digite o número do dispositivo: "

if [[ ! "$DEVICE" =~ ^[0-9]+$ ]]; then
    echo "Índice inválido."
    exit 1
fi

echo
read "STREAM?Mountpoint do stream Icecast: "

if [[ -z "$STREAM" ]]; then
    echo "Mountpoint não informado."
    exit 1
fi

echo
echo "=========================================="
echo "             RADIO AO VIVO"
echo "=========================================="
echo "Saída: dispositivo $DEVICE"
echo "Mountpoint: $STREAM"
echo
echo "Conectando..."
echo "Pressione Q para encerrar."
echo "=========================================="

ffmpeg -hide_banner \
    -nostats \
    -loglevel warning \
    -i http://192.168.10.2:8000/"$STREAM" \
    -vn \
    -f audiotoolbox \
    -audio_device_index "$DEVICE" \
    -
