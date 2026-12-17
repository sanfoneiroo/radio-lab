# Laboratório de Rádio — Streaming de áudio e retransmissão FM

Projeto experimental de integração entre distribuição de áudio por redes IP e transmissão em frequência modulada (FM), utilizando ferramentas de software livre, Arduino e um módulo transmissor FM de baixo custo.

O laboratório demonstra como distribuir áudio através de uma rede, recebê-lo em um computador e retransmiti-lo por radiofrequência, combinando tecnologias de streaming, Linux, processamento de áudio e sistemas embarcados.

## 1. Arquitetura do projeto

O sistema é organizado em três subsistemas:

- **Servidor de streaming:** recebe e distribui o áudio através do Icecast.
- **Cliente de áudio:** recebe o streaming utilizando FFmpeg e encaminha o áudio decodificado para uma saída analógica.
- **Transmissor FM:** utiliza o módulo HW-158, baseado no KT0803L, controlado por Arduino UNO, para retransmitir o sinal de áudio em FM.

### Diagrama geral

```mermaid
flowchart TB
    subgraph FONTE["1. Fonte de áudio"]
        A["Smartphone"]
        B["Outra fonte de áudio"]
    end

    subgraph SERVIDOR["2. Servidor Linux"]
        C["Icecast"]
    end

    subgraph CLIENTE["3. Computador cliente"]
        D["FFmpeg"]
        E["Saída de áudio analógica"]
    end

    subgraph TRANSMISSOR["4. Transmissor FM"]
        F["HW-158 / KT0803L"]
        G["Arduino UNO"]
        H["Antena"]
    end

    I["Receptor FM"]

    A --> C
    B --> C
    C --> D
    D --> E
    E -->|"Áudio analógico"| F
    G -->|"Controle I²C"| F
    F --> H
    H -.-> I
```

O fluxo de áudio e o controle eletrônico do transmissor são independentes:

- O áudio chega ao HW-158 pela entrada analógica.
- O Arduino comunica-se com o KT0803L através do barramento I²C, permitindo configurar e alterar a frequência de transmissão.

O servidor Icecast não precisa estar instalado no mesmo computador que executa o FFmpeg ou controla o transmissor. Os componentes podem funcionar em máquinas diferentes, desde que exista conectividade entre eles.

## 2. Componentes e tecnologias

### Hardware

| Componente | Função |
|---|---|
| Arduino UNO | Controle do transmissor FM |
| HW-158 | Módulo transmissor FM |
| KT0803L | Circuito integrado de transmissão FM |
| Cabo P2-P2 | Conexão do áudio analógico |
| Antena | Elemento de transmissão RF |
| Computador ou servidor Linux | Hospedagem do Icecast |
| Computador cliente | Recepção e reprodução do streaming |
| Smartphone | Fonte de áudio ao vivo |
| LCD Keypad Shield (opcional) | Interface de controle da frequência |

### Software e tecnologias

| Tecnologia | Aplicação |
|---|---|
| Linux / Debian | Ambiente do servidor |
| Docker | Execução dos serviços em containers |
| Docker Compose | Gerenciamento dos containers |
| Icecast | Servidor de streaming de áudio |
| FFmpeg | Recepção e decodificação do áudio |
| Arduino IDE | Desenvolvimento e gravação do firmware |
| Wire | Comunicação I²C com o KT0803L |
| LiquidCrystal | Controle opcional do display LCD |

O Liquidsoap também pode ser utilizado como ferramenta complementar para automação e processamento de áudio, mas não é obrigatório para a arquitetura básica.

## 3. Organização do repositório

O repositório está dividido em dois diretórios principais, responsáveis pelas implementações de hardware e software do laboratório.

```text
laboratorio-radio/
│
├── README.md
│
├── firmware-arduino/
│   └── firmware-arduino.ino
│
└── linux/
    ├── parte1.md
    ├── parte2.md
    └── radio-terminal.sh
```

### firmware-arduino/

Contém o firmware responsável pelo controle do módulo transmissor FM.

O código foi desenvolvido para Arduino UNO e utiliza comunicação I²C para configurar o circuito integrado KT0803L.

Principais funcionalidades:

- Inicialização e configuração do transmissor.
- Ajuste da frequência de transmissão.
- Controle opcional por LCD Keypad Shield.
- Monitoramento da comunicação I²C.
- Diagnóstico de falhas pelo Monitor Serial.
- Watchdog para detectar perda de comunicação.
- Recuperação automática após reconexão do módulo.

O firmware oferece dois modos de operação: configuração básica com frequência fixa e operação com interface LCD e cinco botões para ajuste da frequência.

### linux/

Contém a documentação e os recursos relacionados à infraestrutura de streaming e à integração dos serviços de áudio.

| Arquivo | Conteúdo |
|---|---|
| `parte1.md` | Documentação da primeira etapa da infraestrutura Linux |
| `parte2.md` | Documentação da segunda etapa da infraestrutura Linux |
| `radio-terminal.sh` | Script auxiliar para operações do laboratório pelo terminal |

Os procedimentos de instalação, configuração, execução e integração dos serviços estão documentados nesses arquivos.

## 4. Fluxo de funcionamento

O funcionamento completo do laboratório pode ser dividido nas seguintes etapas:

1. Uma fonte de áudio, como um smartphone, envia conteúdo ao servidor Icecast.
2. O servidor disponibiliza o fluxo para os clientes conectados.
3. Um computador recebe o streaming utilizando FFmpeg.
4. O áudio é decodificado e encaminhado para a saída analógica do computador.
5. A saída de áudio é conectada à entrada analógica do módulo HW-158.
6. O Arduino configura o transmissor FM através da comunicação I²C.
7. O módulo transmite o sinal de áudio por radiofrequência.
8. Um receptor FM sintonizado na frequência configurada recebe o conteúdo.

Essa arquitetura permite utilizar equipamentos distintos para hospedagem do servidor, recepção do streaming e controle do transmissor.

## 5. Testes e diagnóstico

A validação do laboratório envolve verificar individualmente cada subsistema e, posteriormente, o funcionamento integrado.

| Subsistema | Verificação |
|---|---|
| Servidor Icecast | Serviço em execução e disponibilidade do streaming |
| Fonte de áudio | Conexão e envio de conteúdo |
| Cliente FFmpeg | Recepção e reprodução do áudio |
| Saída analógica | Presença do sinal de áudio |
| Comunicação I²C | Resposta do KT0803L |
| Controle FM | Configuração da frequência |
| Recepção FM | Reprodução do conteúdo em um receptor |

O firmware também disponibiliza informações de diagnóstico através do Monitor Serial, permitindo acompanhar a inicialização e identificar falhas de comunicação com o módulo transmissor.

A resposta do circuito integrado à comunicação I²C não comprova, isoladamente, a qualidade do áudio ou a transmissão efetiva por radiofrequência. Por isso, os testes de cada etapa são importantes para validar o conjunto.

## 6. Objetivos e aplicações

O projeto tem finalidade didática e experimental, explorando a integração de diferentes áreas da tecnologia:

- Redes de computadores e distribuição de conteúdo por IP.
- Administração de sistemas Linux.
- Virtualização e conteinerização de serviços.
- Streaming e processamento digital de áudio.
- Comunicação entre microcontroladores e periféricos I²C.
- Sistemas embarcados com Arduino.
- Transmissão e recepção de sinais de radiofrequência.

A arquitetura modular permite estudar cada subsistema separadamente e compreender como diferentes tecnologias podem trabalhar em conjunto para construir uma infraestrutura de distribuição de áudio.

## 7. Considerações regulatórias

A transmissão de sinais de radiofrequência deve respeitar a legislação brasileira e as regulamentações aplicáveis da Agência Nacional de Telecomunicações (ANATEL).

A montagem experimental e a finalidade educacional não dispensam o cumprimento das exigências de autorização, homologação e demais requisitos regulatórios pertinentes.

## 8. Referências técnicas

- [Icecast — Documentation](https://icecast.org/docs/)
- [FFmpeg — Documentation](https://ffmpeg.org/documentation.html)
- [Docker — Documentation](https://docs.docker.com/)
- [Arduino — Documentation](https://docs.arduino.cc/)
- [Arduino Wire Library](https://docs.arduino.cc/language-reference/en/functions/communication/wire/)
- [Kiwi Instruments — KT0803L](https://www.kiwi.com.tw/)

---

**Laboratório de Rádio:** integração entre streaming de áudio por IP, sistemas embarcados e transmissão FM.