#include <Wire.h>

// ==================================================
// 1. CONFIGURACAO DO PROJETO
// ==================================================

// Comente esta linha para utilizar sem o shield
 // #define USE_LCD_KEYPAD_SHIELD

// Endereco I2C do KT0803L(Hw-158)
#define FM_ADDR 0x3E

// Frequencias em MHz
const float FREQUENCIA_PADRAO = 98.6;
const float FREQUENCIA_MINIMA = 87.5;
const float FREQUENCIA_MAXIMA = 108.0;

const float PASSO_FREQUENCIA = 0.1;
const float PASSO_RAPIDO = 1.0;

// Configuracao do Watchdog (em milissegundos)
const unsigned long INTERVALO_WATCHDOG = 2000;
unsigned long ultimaVerificacaoWatchdog = 0;

// Estado do transmissor
float frequenciaAtual = FREQUENCIA_PADRAO;
bool transmissorDisponivel = false;


// ==================================================
// 2. MODULO TRANSMISSOR FM - KT0803L
// ==================================================

byte escreverRegistro(byte reg, byte valor) {

  Wire.beginTransmission(FM_ADDR);
  Wire.write(reg);
  Wire.write(valor);

  return Wire.endTransmission();
}


// Configura a frequencia do transmissor
byte configurarFrequencia(float frequencia) {

  if (frequencia < FREQUENCIA_MINIMA ||
      frequencia > FREQUENCIA_MAXIMA) {
    return 4;
  }

  unsigned int chsel =
    (unsigned int)(frequencia * 20 + 0.5);

  byte reg0 = (chsel >> 1) & 0xFF;
  byte reg1 = 0xC0 | ((chsel >> 9) & 0x07);
  byte reg2 = 0x40 | ((chsel & 0x01) << 7);

  reg2 &= ~(1 << 3); // MUTE desligado

  byte erro;

  erro = escreverRegistro(0x00, reg0);
  if (erro != 0) return erro;

  delay(10);

  erro = escreverRegistro(0x01, reg1);
  if (erro != 0) return erro;

  delay(10);

  erro = escreverRegistro(0x02, reg2);
  if (erro != 0) return erro;

  frequenciaAtual = frequencia;

  return 0;
}


// Inicializacao do transmissor
bool iniciarTransmissor() {

  Wire.begin();
  Wire.setClock(100000);

  transmissorDisponivel = false;

  byte erro = configurarFrequencia(FREQUENCIA_PADRAO);

  if (erro == 0) {
    transmissorDisponivel = true;
  }

  return transmissorDisponivel;
}


// Diagnostico pelo Monitor Serial
void diagnosticoTransmissor() {

  Serial.println("----------------------");

  if (transmissorDisponivel) {

    Serial.println("KT0803L RESPONDEU I2C");
    Serial.println("CONFIGURACAO ENVIADA");

    Serial.print("Frequencia configurada: ");
    Serial.print(frequenciaAtual, 1);
    Serial.println(" MHz");

    unsigned int chsel =
      (unsigned int)(frequenciaAtual * 20 + 0.5);

    byte reg0 = (chsel >> 1) & 0xFF;
    byte reg1 = 0xC0 | ((chsel >> 9) & 0x07);
    byte reg2 = 0x40 | ((chsel & 0x01) << 7);

    reg2 &= ~(1 << 3);

    Serial.print("CHSEL: ");
    Serial.println(chsel);

    Serial.print("REG00: 0x");
    Serial.println(reg0, HEX);

    Serial.print("REG01: 0x");
    Serial.println(reg1, HEX);

    Serial.print("REG02: 0x");
    Serial.println(reg2, HEX);

  }
  else {

    Serial.println("KT0803L AUSENTE");
    Serial.println("FALHA NA COMUNICACAO I2C");

  }

  Serial.println("----------------------");
}


// ==================================================
// 3. MODULO SHIELD LCD + 5 BOTOES
// ==================================================

// ==================================================
// TIPOS DO FIRMWARE
// ==================================================

typedef enum {
  NENHUM,
  CIMA,
  BAIXO,
  ESQUERDA,
  DIREITA,
  SELECT
} Botao;

// ==================================================
// PROTOTIPOS DAS FUNCOES
// ==================================================

#ifdef USE_LCD_KEYPAD_SHIELD

Botao lerBotao();
void processarBotao(Botao botao);
void iniciarShield();
void loopShield();
void mostrarFrequencia();
void mostrarErro();

#endif

#ifdef USE_LCD_KEYPAD_SHIELD

#include <LiquidCrystal.h>

// Pinagem LCD
LiquidCrystal lcd(8, 9, 4, 5, 6, 7);

// Pinagem adicional
const int LEDdisplay = 10;
const int botaoAnalogico = A0;

Botao ultimoBotao = NENHUM;

unsigned long ultimoPressionamento = 0;
const unsigned long debounce = 180;


// Leitura dos botoes analogicos
Botao lerBotao() {

  int leitura = analogRead(botaoAnalogico);

  if (leitura < 100) {
    return DIREITA;
  }
  else if (leitura < 200) {
    return CIMA;
  }
  else if (leitura < 400) {
    return BAIXO;
  }
  else if (leitura < 600) {
    return ESQUERDA;
  }
  else if (leitura < 800) {
    return SELECT;
  }

  return NENHUM;
}


// Tela de frequencia
void mostrarFrequencia() {

  lcd.setCursor(0, 0);
  lcd.print("Lab-Radio FM   ");

  lcd.setCursor(0, 1);
  lcd.print("FREQ: ");

  lcd.print(frequenciaAtual, 1);
  lcd.print(" MHz   ");
}


// Tela de erro
void mostrarErro() {

  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print("KT0803L ausente");

  lcd.setCursor(0, 1);
  lcd.print("Verifique I2C");
}


// Inicializacao do shield
void iniciarShield() {

  lcd.begin(16, 2);

  pinMode(botaoAnalogico, INPUT);
  pinMode(LEDdisplay, OUTPUT);

  digitalWrite(LEDdisplay, HIGH);

  lcd.clear();

  lcd.setCursor(1, 0);
  lcd.print("Shield Arduino");

  lcd.setCursor(0, 1);
  lcd.print("KT0803L FM");

  delay(1500);

  if (transmissorDisponivel) {
    mostrarFrequencia();
  }
  else {
    mostrarErro();
  }
}


// Processamento dos botoes
void processarBotao(Botao botao) {

  if (!transmissorDisponivel) {
    return;
  }

  float novaFrequencia = frequenciaAtual;

  switch (botao) {

    case CIMA:
      novaFrequencia += PASSO_FREQUENCIA;
      break;

    case BAIXO:
      novaFrequencia -= PASSO_FREQUENCIA;
      break;

    case DIREITA:
      novaFrequencia += PASSO_RAPIDO;
      break;

    case ESQUERDA:
      novaFrequencia -= PASSO_RAPIDO;
      break;

    case SELECT:
      novaFrequencia = FREQUENCIA_PADRAO;
      break;

    default:
      return;
  }

  // Limites de frequencia
  if (novaFrequencia > FREQUENCIA_MAXIMA) {
    novaFrequencia = FREQUENCIA_MAXIMA;
  }

  if (novaFrequencia < FREQUENCIA_MINIMA) {
    novaFrequencia = FREQUENCIA_MINIMA;
  }

  // Envia nova frequencia ao KT0803L
  byte erro = configurarFrequencia(novaFrequencia);

  if (erro == 0) {

    mostrarFrequencia();

    Serial.print("Nova frequencia configurada: ");
    Serial.print(frequenciaAtual, 1);
    Serial.println(" MHz");

  }
  else {

    transmissorDisponivel = false;

    mostrarErro();

    Serial.println("ERRO AO ATUALIZAR KT0803L");

  }
}


// Loop da interface
void loopShield() {

  if (!transmissorDisponivel) {
    return;
  }

  Botao botao = lerBotao();

  unsigned long agora = millis();

  if (botao != NENHUM &&
      botao != ultimoBotao &&
      agora - ultimoPressionamento >= debounce) {

    ultimoPressionamento = agora;

    processarBotao(botao);
  }

  ultimoBotao = botao;
}

#endif


// ==================================================
// 4. WATCHDOG DO TRANSMISSOR
// ==================================================

void watchdogTransmissor() {

  unsigned long agora = millis();

  if (agora - ultimaVerificacaoWatchdog < INTERVALO_WATCHDOG) {
    return;
  }

  ultimaVerificacaoWatchdog = agora;

  // Ping I2C leve para checar presença sem interromper o audio
  Wire.beginTransmission(FM_ADDR);
  byte erro = Wire.endTransmission();

  bool respondeuAgora = (erro == 0);

  // CASO 1: Estava funcionando e caiu durante a transmissao
  if (transmissorDisponivel && !respondeuAgora) {

    transmissorDisponivel = false;

    Serial.println("\n[WATCHDOG] ALERTA: Perda de comunicacao com KT0803L!");
    diagnosticoTransmissor();

    #ifdef USE_LCD_KEYPAD_SHIELD
      mostrarErro();
    #endif
  }

  // CASO 2: Estava ausente e voltou a responder (Auto-recuperacao)
  else if (!transmissorDisponivel && respondeuAgora) {

    Serial.println("\n[WATCHDOG] AVISO: Modulo KT0803L reconectado. Reconfigurando...");

    // Reaplica a ultima frequencia conhecida no chip
    if (configurarFrequencia(frequenciaAtual) == 0) {

      transmissorDisponivel = true;
      diagnosticoTransmissor();

      #ifdef USE_LCD_KEYPAD_SHIELD
        mostrarFrequencia();
      #endif
    }
  }
}


// ==================================================
// 5. SETUP - ORQUESTRACAO
// ==================================================

void setup() {

  Serial.begin(9600);

  Serial.println();
  Serial.println("KT0803L - Transmissor FM");
  Serial.println("Inicializando...");

  // Inicializa transmissor
  bool sucesso = iniciarTransmissor();

  if (sucesso) {
    Serial.println("Transmissor configurado");
  }
  else {
    Serial.println("ERRO na configuracao I2C");
  }

  // Diagnostico
  diagnosticoTransmissor();

  // Inicializa interface, se habilitada
  #ifdef USE_LCD_KEYPAD_SHIELD

    Serial.println("Modo: LCD + 5 botoes");

    iniciarShield();

  #else

    Serial.println("Modo: transmissor basico");

    if (sucesso) {
      Serial.println("Frequencia fixa configurada");
    }
    else {
      Serial.println("Transmissor indisponivel");
    }

  #endif

  Serial.println("Inicializacao concluida.");
}


// ==================================================
// 6. LOOP - ORQUESTRACAO
// ==================================================

void loop() {

  watchdogTransmissor();

  #ifdef USE_LCD_KEYPAD_SHIELD

    loopShield();

  #endif

}