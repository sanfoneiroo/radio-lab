# live stream com gravaçao automatica
1. criar proxy reverso loopback:porta/live
2. criar proxy reverso dos pontos de montagem
```nginx
location = /status-json.xsl {
    proxy_pass http://127.0.0.1:8000/status-json.xsl;
    proxy_set_header Host $host;
}
```
3. disponibilizar player /live e status dos endpoints no html
4. instalar ferramentas
```bash
sudo apt update
sudo apt install -y ffmpeg curl jq
```
5. script auto-rec
```bash

#!/bin/bash

# URL do stream ao vivo
URL="http://127.0.0.1:8000/live"

# Endpoint de status do Icecast
STATUS_URL="http://127.0.0.1:8000/status-json.xsl"

# Mountpoint que será monitorado
MOUNT="/live"

# Diretório das gravações
PASTA="$HOME/radio-gravacoes"

# Intervalo entre consultas
INTERVALO=3

mkdir -p "$PASTA"

FFMPEG_PID=""

# Verifica se o mountpoint está ativo
verificar_stream() {
    local JSON
    local RESULTADO

    JSON=$(curl -fsS --max-time 5 "$STATUS_URL") || return 2

    echo "$JSON" | jq -e --arg mount "$MOUNT" '
        (.icestats.source // []) |
        (if type == "array" then . else [.] end) |
        any(.[]; (
            ((.listenurl // "") | split("?")[0] | endswith($mount))
            or
            ((.mount // "") == $mount)
        ))
    ' >/dev/null 2>&1

    RESULTADO=$?

    case "$RESULTADO" in
        0) return 0 ;; # Stream ativo
        1) return 1 ;; # Stream ausente
        *) return 2 ;; # Erro na resposta JSON
    esac
}

# Encerra o ffmpeg de forma controlada
encerrar_gravacao() {
    if [[ -n "$FFMPEG_PID" ]] && kill -0 "$FFMPEG_PID" 2>/dev/null; then
        echo "Encerrando gravação..."

        kill -INT "$FFMPEG_PID" 2>/dev/null
        wait "$FFMPEG_PID" 2>/dev/null
    fi

    FFMPEG_PID=""
}

# Permite encerrar o script com Ctrl+C
trap 'encerrar_gravacao; exit 0' INT TERM

echo "Monitorando o Icecast..."
echo "Mountpoint: $MOUNT"
echo "Status: $STATUS_URL"
echo

while true; do

    verificar_stream
    STATUS=$?

    if [[ "$STATUS" -eq 0 ]]; then

        DATA=$(date +"%Y-%m-%d_%H-%M-%S")
        ARQUIVO="$PASTA/live-$DATA.mp3"

        echo "Stream conectado!"
        echo "Iniciando gravação: $ARQUIVO"

        ffmpeg -hide_banner -nostdin \
            -i "$URL" \
            -vn \
            -c:a libmp3lame \
            -b:a 192k \
            -f mp3 \
            "$ARQUIVO" &

        FFMPEG_PID=$!

        AUSENCIAS=0

        # Mantém a gravação enquanto o stream estiver ativo
        while kill -0 "$FFMPEG_PID" 2>/dev/null; do

            sleep "$INTERVALO"

            verificar_stream
            STATUS=$?

            if [[ "$STATUS" -eq 0 ]]; then
                AUSENCIAS=0

            elif [[ "$STATUS" -eq 1 ]]; then
                AUSENCIAS=$((AUSENCIAS + 1))

                # Confirma a desconexão em duas consultas
                if [[ "$AUSENCIAS" -ge 2 ]]; then
                    echo "Stream desconectado."
                    break
                fi

            else
                echo "Erro ao consultar Icecast. Tentando novamente..."
            fi

        done

        encerrar_gravacao

        echo "Gravação finalizada."
        echo

    else
        if [[ "$STATUS" -eq 2 ]]; then
            echo "Não foi possível consultar o Icecast."
        fi

        sleep "$INTERVALO"
    fi

done
```

# testar arquivo via icecast

```bash

#!/bin/bash

# Configurações do Icecast
HOST="127.0.0.1"
PORTA="8000"
MOUNT="/teste"

echo "=================================="
echo "     REPRODUTOR DE TESTE ICECAST"
echo "=================================="
echo

# Solicita o caminho do arquivo
read -rp "Caminho do arquivo MP3: " ARQUIVO

# Remove aspas eventualmente inseridas no caminho
ARQUIVO="${ARQUIVO%\"}"
ARQUIVO="${ARQUIVO#\"}"
ARQUIVO="${ARQUIVO%\'}"
ARQUIVO="${ARQUIVO#\'}"

# Verifica se o arquivo existe
if [[ ! -f "$ARQUIVO" ]]; then
    echo "Erro: arquivo não encontrado."
    exit 1
fi

# Solicita a senha sem exibi-la
read -rsp "Senha do Icecast: " SENHA
echo
echo

echo "Arquivo: $ARQUIVO"
echo "Mountpoint: $MOUNT"
echo
echo "Iniciando transmissão..."
echo "Pressione Ctrl+C para encerrar."
echo

# Transmite o arquivo em loop
ffmpeg -hide_banner -re \
    -stream_loop -1 \
    -i "$ARQUIVO" \
    -c:a copy \
    -content_type audio/mpeg \
    -f mp3 \
    "icecast://source:${SENHA}@${HOST}:${PORTA}${MOUNT}"

# Limpa a variável da senha
unset SENHA

echo
echo "Transmissão encerrada."
```
`