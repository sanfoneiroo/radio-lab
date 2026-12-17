# Laboratório de Rádio IP — Icecast + Liquidsoap

Projeto de uma estação de rádio digital utilizando Icecast como servidor de streaming e Liquidsoap como mecanismo de reprodução e gerenciamento da programação musical.

A infraestrutura utiliza containers Docker em uma VM Debian, permitindo transmissão contínua de arquivos de áudio e acesso aos streams pela rede local ou VPN.

**Arquitetura do laboratório:**

- **Icecast:** servidor responsável por receber e distribuir os streams.
- **Liquidsoap:** mecanismo responsável pela playlist e transmissão automatizada.
- **FFmpeg:** ferramenta utilizada para conversão e preparação dos arquivos de áudio.
- **Docker:** isolamento e gerenciamento dos serviços.
- **Nginx:** proxy reverso para disponibilizar os streams por um endereço HTTP mais amigável.

---

## Servidor Icecast

O Icecast é responsável por receber o áudio enviado pelo Liquidsoap e disponibilizá-lo aos ouvintes.

Neste laboratório, o Icecast já está instalado em um container Docker independente.

### Preparação inicial

Para uma instalação nova, a estrutura de diretórios pode ser organizada assim:

```bash
sudo mkdir -p /opt/radio/{config,music}
sudo chown -R $USER:$USER /opt/radio
cd /opt/radio
```

### Exemplo de configuração Docker Compose

Para uma implantação inicial independente:

Criar `docker-compose.yml`:

```yaml
services:
  icecast:
    image: libretime/icecast:2.5.0
    container_name: radio-icecast
    restart: unless-stopped

    ports:
      - "8000:8000"

    volumes:
      - ./config/icecast.xml:/etc/icecast.xml:ro

    environment:
      ICECAST_SOURCE_PASSWORD: SUA_SENHA_SOURCE
      ICECAST_ADMIN_PASSWORD: SUA_SENHA_ADMIN
      ICECAST_RELAY_PASSWORD: SUA_SENHA_RELAY
      ICECAST_HOSTNAME: radio.local
```

###  Configuração do Icecast

Criar o arquivo:

```bash
nano config/icecast.xml
```

Exemplo de configuração:

```xml
<icecast>
    <location>Laboratorio</location>
    <admin>radio@localhost</admin>

    <limits>
        <clients>20</clients>
        <sources>2</sources>
        <queue-size>524288</queue-size>
        <client-timeout>30</client-timeout>
        <header-timeout>15</header-timeout>
        <source-timeout>10</source-timeout>
    </limits>

    <authentication>
        <source-password>SUA_SENHA_SOURCE</source-password>
        <relay-password>SUA_SENHA_RELAY</relay-password>
        <admin-user>admin</admin-user>
        <admin-password>SUA_SENHA_ADMIN</admin-password>
    </authentication>

    <hostname>radio.local</hostname>

    <listen-socket>
        <port>8000</port>
    </listen-socket>

    <fileserve>1</fileserve>
</icecast>
```

As senhas devem ser substituídas pelos valores correspondentes. A configuração do XML e as variáveis de ambiente devem permanecer coerentes com o mecanismo de configuração da imagem utilizada.

### Inicializar o servidor

```bash
docker compose up -d
```

Verificar o container:

```bash
docker ps
```

A interface de status do Icecast fica disponível em:

```text
http://IP_DA_VM:8000/status.xsl
```

---

## Teste inicial de transmissão com FFmpeg

Antes de automatizar a programação musical, é possível testar o funcionamento do Icecast enviando diretamente um arquivo de áudio pelo FFmpeg.

```bash
ffmpeg -re -i musica.ogg \
-c:a copy \
-content_type audio/ogg \
-f ogg \
icecast://source:SUA_SENHA@IP_DA_VM:8000/radio.ogg
```

Parâmetros:
- `-re`: reproduz o arquivo na velocidade normal.
- `-c:a copy`: copia o áudio sem recodificação.
- `-content_type audio/ogg`: define o tipo de conteúdo.
- `-f ogg`: utiliza o contêiner OGG.
- `icecast://`: protocolo de transmissão para o Icecast.

O mountpoint `/radio.ogg` será disponibilizado pelo servidor enquanto a transmissão estiver ativa.

Esse procedimento é útil para testar o servidor antes de configurar uma fonte automatizada.

---

## Preparação do ambiente Liquidsoap

Com o Icecast funcionando, a próxima etapa é configurar o Liquidsoap para gerenciar a programação musical.

O Liquidsoap será executado em um container Docker separado, conectado à mesma rede Docker do Icecast.

### Identificar a rede Docker

Primeiro, verificar os containers e suas respectivas redes:

```bash
sudo docker ps --format 'table {{.Names}}\t{{.Image}}\t{{.Networks}}'
```

Listar as redes existentes:

```bash
sudo docker network ls
```

Para conferir os aliases e endereços:

```bash
sudo docker inspect radio-icecast \
--format '{{json .NetworkSettings.Networks}}'
```

Não é necessário utilizar o IP da VM ou publicar uma nova porta para o Liquidsoap.

### Criar os diretórios

Preparar a estrutura de arquivos:

```bash
sudo mkdir -p /opt/radio/liquidsoap
sudo mkdir -p /opt/radio/music/playlist
```

Ajustar a propriedade:

```bash
sudo chown -R $USER:$USER /opt/radio
```

O diretório `music/playlist` armazenará as faixas.

---

## Instalação do Liquidsoap via Docker

Será utilizada a imagem `savonet/liquidsoap`, com a versão 2.3.3 fixada para manter a previsibilidade do ambiente.

### Criar o Docker Compose

Criar o arquivo:

```bash
nano /opt/radio/liquidsoap/compose.yaml
```

Configuração:

```yaml
services:
  liquidsoap:
    image: savonet/liquidsoap:v2.3.3
    container_name: radio-liquidsoap
    restart: unless-stopped

    volumes:
      - ./radio.liq:/radio.liq:ro
      - /opt/radio/music:/music:ro

    command: ["liquidsoap", "/radio.liq"]

    networks:
      - radio_default

networks:
  radio_default:
    external: true
```

**Entendendo a configuração:**

- `image`: imagem do Liquidsoap.
- `container_name`: nome do container.
- `restart`: reinicia automaticamente o serviço após falhas ou reinicializações do Docker.
- `radio.liq`: arquivo de configuração do Liquidsoap.
- `/opt/radio/music:/music:ro`: disponibiliza os arquivos musicais dentro do container, somente para leitura.
- `radio_default`: conecta o Liquidsoap à rede existente do Icecast.

A rede é declarada como `external` porque já foi criada pelo Docker Compose do serviço Icecast.

### Estrutura final dos diretórios

```text
/opt/radio/
├── config/
├── music/
│   └── playlist/
│       ├── faixa01.ogg
│       ├── faixa02.ogg
│       └── ...
│
└── liquidsoap/
    ├── compose.yaml
    └── radio.liq
```

O diretório `/opt/radio/music` é montado como `/music` dentro do container.

---

## Configuração da playlist Liquidsoap

O Liquidsoap permite criar fontes de áudio automatizadas, combinando playlists, filtros e saídas para servidores de streaming.

Neste laboratório, será utilizada uma playlist contínua com reprodução sequencial.

### Criar o script

```bash
nano /opt/radio/liquidsoap/radio.liq
```

Configuração:

```liquidsoap
# ==========================================
# RADIO - NOME DA RADIO
# Liquidsoap 2.3.3
# ==========================================

# Configuracao da playlist
musicas = playlist(
  mode = "normal",
  "/music/playlist"
)

# Mantem a fonte sempre disponivel
radio = mksafe(musicas)

# Transmissao para o Icecast
output.icecast(
  %vorbis(quality = 0.5),

  host = "radio-icecast",
  port = 8000,

  user = "source",
  password = "SUA_SENHA_SOURCE",

  mount = "/playlist.ogg",

  name = "Nome da playlist",
  description = "Transmissao continua da playlist",

  radio
)
```

### Entendendo o script

**Playlist**

```liquidsoap
musicas = playlist(
  mode = "normal",
  "/music/playlist"
)
```

Carrega os arquivos de áudio do diretório informado.

O modo `normal` reproduz as faixas sequencialmente, retornando ao início da playlist após a última faixa.

**Fonte segura**

```liquidsoap
radio = mksafe(musicas)
```

Mantém uma fonte disponível para a saída, utilizando silêncio quando a fonte original não consegue fornecer áudio.

**Saída Icecast**

```liquidsoap
output.icecast(
```

Define o destino da transmissão.

O formato:

```liquidsoap
%vorbis(quality = 0.5)
```

Define a codificação do stream em OGG/Vorbis.

Os parâmetros de conexão identificam o servidor Icecast pela rede Docker:

```liquidsoap
host = "radio-icecast",
port = 8000,
```

A autenticação utiliza o usuário `source` e a senha configurada no Icecast.

O mountpoint:

```liquidsoap
mount = "/playlist.ogg",
```

---

## Inicialização do Liquidsoap

Com os arquivos preparados, iniciar o container:

```bash
cd /opt/radio/liquidsoap
sudo docker compose up -d
```

Verificar se o container está ativo:

```bash
sudo docker ps
```

### Acompanhar os logs

```bash
sudo docker logs -f radio-liquidsoap
```

Os logs permitem acompanhar o carregamento da playlist, a decodificação das faixas e a conexão com o Icecast.

## Integração com Nginx

O Nginx pode atuar como proxy reverso, disponibilizando os streams do Icecast por caminhos específicos dentro do bloco server{}.

# Proxy reverso para o Icecast

```nginx
	location = /stream {
	proxy_pass http://127.0.0.1:8000/playlist.ogg;

	    proxy_http_version 1.1;
	    proxy_buffering off;

	    proxy_set_header Host $host;
	    proxy_read_timeout 3600s;
	    proxy_send_timeout 3600s;
}
```

---

## Monitoramento e operação contínua

Os containers foram configurados com:

```yaml
restart: unless-stopped
```

Isso permite que os serviços sejam reiniciados automaticamente após falhas ou reinicializações do Docker, desde que não tenham sido explicitamente parados.

### Monitorar consumo de recursos

Para acompanhar o consumo individual de CPU, memória e rede dos containers:

```bash
sudo docker stats
```

Também é possível verificar os recursos gerais da VM:

```bash
free -h
uptime
df -h
```

O Liquidsoap realiza a leitura, decodificação e codificação do áudio continuamente. O Icecast recebe esse stream e distribui cópias aos ouvintes conectados.

O processamento do Liquidsoap permanece relativamente estável independentemente da quantidade de ouvintes. O aumento de conexões afeta principalmente a utilização de rede e os recursos do Icecast.

## Recriar o container após alterações no Compose:

```bash
cd /opt/radio/liquidsoap
sudo docker compose up -d --force-recreate
```

Parar o serviço:

```bash
sudo docker compose down
```

---

## Criar a página HTML
Primeiro, criar o diretório que armazenará a página da rádio:
```bash
sudo mkdir -p /var/www/radio
sudo chown -R $USER:$USER /var/www/radio
```

Criar o arquivo principal:
```bash
nano /var/www/radio/index.html
```

Conteúdo:

```html
<!DOCTYPE html>
<html lang="pt-BR">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Nome da Radio</title>

    <style>
        body {
            margin: 0;
            min-height: 100vh;
            display: flex;
            justify-content: center;
            align-items: center;
            background: #171717;
            color: #ffffff;
            font-family: Arial, sans-serif;
        }

        .radio {
            width: 90%;
            max-width: 500px;
            padding: 40px;
            text-align: center;
            background: #252525;
            border-radius: 12px;
        }

        h1 {
            margin-bottom: 10px;
        }

        p {
            color: #aaaaaa;
        }

        audio {
            width: 100%;
            margin-top: 25px;
        }
    </style>
</head>

<body>

    <div class="radio">
        <h1>Nome da Radio</h1>
        <p>Reproduzindo playlist.</p>

        <audio controls preload="none">
            <source src="/stream" type="audio/ogg">
            Seu navegador não suporta reprodução de áudio.
        </audio>
    </div>

</body>
</html>
```


Entendendo o player:
- audio: elemento nativo de reprodução de áudio do HTML5.
- controls: disponibiliza os controles de reprodução.
- preload="none": evita carregar o áudio antes de o usuário iniciar a reprodução.
- src="/stream": define o endereço pelo qual o Nginx disponibilizará o áudio.
O caminho /stream é relativo ao domínio ou endereço IP utilizado para acessar a página. Assim, não precisamos inserir o IP da VM ou a porta do Icecast no HTML.

## Publicar a página no Nginx

```nginx
    # Radio
	location /radio/ {
		alias /var/www/radio/;
		index index.html;
		try_files $uri $uri/ =404;
	}
```

Validar a configuração:
`sudo nginx -t`

Se não houver erros, recarregar o serviço:
`sudo systemctl reload nginx`