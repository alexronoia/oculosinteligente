/*
 * ============================================================
 * PROJETO: ÓCULOS INTELIGENTE (versão v7 - VOLUME POR POTENCIÔMETRO)
 * ============================================================
 * Hardware:
 *   - Arduino Nano
 *   - 3x sensores VL53L0X (GY-530 / V2)
 *   - 1x DFPlayer Mini + cartão microSD + alto-falante/fone
 *   - 1x potenciômetro (10 kΩ, linear) para o volume
 *   - 1x LED de status (opcional) em D13 (LED interno do Nano)
 *
 * ALIMENTAÇÃO (sem computador):
 *   Opção A (mais simples): power bank USB -> cabo USB no Nano.
 *     Atenção: muitos power banks desligam sozinhos com consumo
 *     baixo. Use um com "modo baixa corrente" ou botão sempre ligado.
 *   Opção B: bateria 7,4 V (2x 18650 em série / LiPo 2S) ou 9 V
 *     -> pino VIN do Nano (+) e GND (-). Use um interruptor no (+).
 *   Opção C: 4x pilhas AA (6 V) -> pino VIN.
 *   NUNCA ligue mais de 5,5 V no pino 5V, nem mais de 12 V no VIN.
 *   Coloque um capacitor de 470 uF - 1000 uF entre 5V e GND
 *   perto do DFPlayer (evita estalos e reinícios quando toca áudio).
 *
 * Ligações dos sensores (todos):
 *   VCC -> 5V | GND -> GND | SCL -> A5 | SDA -> A4
 * XSHUT: Frontal -> D3 (0x30) | Esquerdo -> D4 (0x31) | Direito -> D5 (0x32)
 *
 * Ligações do DFPlayer Mini:
 *   VCC -> 5V | GND -> GND
 *   TX  -> D10 | RX -> D11 (resistor 1 kΩ)
 *   SPK_1 / SPK_2 -> alto-falante
 *
 * Ligações do potenciômetro (volume):
 *   Terminal 1 (lateral) -> GND
 *   Terminal central     -> A0
 *   Terminal 3 (lateral) -> 5V
 *   (se o volume ficar invertido, troque os terminais laterais
 *    ou mude VOLUME_INVERTIDO para true)
 *
 * SD (FAT32), pasta /MP3:
 *   0001 Obstáculo à frente | 0002 à esquerda | 0003 à direita
 *   0004 Sistema iniciado   | 0005 Caminho bloqueado
 *   0006 Esquerda e frente  | 0007 Direita e frente
 *   0008 Esquerda e direita (NOVO)
 *
 * O QUE MUDOU NESTA VERSÃO (v7):
 *   - Volume ajustado em tempo real por um potenciômetro em A0.
 *     Há filtro de ruído e histerese para o volume não "tremer".
 *   - Novo alerta: obstáculos na esquerda E na direita (frente
 *     livre) toca o áudio 0008.
 *
 * CÓDIGOS DO LED (D13):
 *   Aceso fixo por 1 s ........ sistema iniciou
 *   1 piscada rápida repetida . nenhum sensor encontrado (tentando)
 *   2 piscadas rápidas ........ DFPlayer sem resposta (sem áudio)
 *   Pisca curto a cada 2 s .... funcionando (batimento)
 * ============================================================
 */

#include <Wire.h>
#include <VL53L0X.h>
#include <SoftwareSerial.h>
#include <DFRobotDFPlayerMini.h>
#include <avr/wdt.h>

// ============================================================
// OPÇÕES
// ============================================================

// true = mostra mensagens no Monitor Serial (só para testes no PC)
const bool DEBUG_SERIAL = false;

#define LOG(x)   do { if (DEBUG_SERIAL) Serial.print(x);   } while (0)
#define LOGLN(x) do { if (DEBUG_SERIAL) Serial.println(x); } while (0)

const uint8_t PINO_LED = 13;

// ============================================================
// CONFIGURAÇÃO DOS SENSORES (0 = frontal | 1 = esquerdo | 2 = direito)
// ============================================================

const uint8_t TOTAL_SENSORES = 3;

const char *const NOMES[TOTAL_SENSORES] = { "Frontal", "Esquerdo", "Direito" };
const uint8_t PINOS_XSHUT[TOTAL_SENSORES] = { 3, 4, 5 };
const uint8_t ENDERECOS[TOTAL_SENSORES] = { 0x30, 0x31, 0x32 };

const uint8_t TENTATIVAS_INICIALIZACAO = 3;
const uint16_t DISTANCIA_MAXIMA_MM = 2000;
const unsigned long INTERVALO_EXIBICAO_MS = 200;

// Tempo entre novas tentativas de sensores que falharam (ms).
const unsigned long INTERVALO_RETENTATIVA_MS = 10000;

// ============================================================
// VOLUME (POTENCIÔMETRO)
// ============================================================

const uint8_t PINO_POT = A0;

// O DFPlayer aceita volume de 0 a 30.
// VOLUME_MINIMO > 0 evita deixar os alertas mudos sem querer
// quando o potenciômetro está todo para baixo. Use 0 se quiser
// permitir silêncio total.
const uint8_t VOLUME_MINIMO = 3;
const uint8_t VOLUME_MAXIMO = 30;

// Troque para true se girar para a direita diminuir o volume.
const bool VOLUME_INVERTIDO = false;

// Com que frequência o potenciômetro é lido (ms).
const unsigned long INTERVALO_POT_MS = 100;

// Zona morta (em unidades do ADC, 0-1023): o volume só muda se o
// potenciômetro se mover mais que isso desde a última mudança.
const uint16_t HISTERESE_ADC = 12;

// ============================================================
// DFPLAYER E ALERTAS
// ============================================================

const uint8_t PINO_DF_RX = 10;
const uint8_t PINO_DF_TX = 11;

const uint8_t AUDIO_FRONTAL    = 1;
const uint8_t AUDIO_ESQUERDO   = 2;
const uint8_t AUDIO_DIREITO    = 3;
const uint8_t AUDIO_INICIADO   = 4;
const uint8_t AUDIO_BLOQUEIO   = 5;
const uint8_t AUDIO_ESQ_FRENTE = 6;
const uint8_t AUDIO_DIR_FRENTE = 7;
const uint8_t AUDIO_ESQ_DIR    = 8;  // NOVO: esquerda e direita

const uint8_t AUDIOS_SENSORES[TOTAL_SENSORES] = {
  AUDIO_FRONTAL, AUDIO_ESQUERDO, AUDIO_DIREITO
};

const int8_t ALERTA_BLOQUEIO   = TOTAL_SENSORES;
const int8_t ALERTA_ESQ_FRENTE = TOTAL_SENSORES + 1;
const int8_t ALERTA_DIR_FRENTE = TOTAL_SENSORES + 2;
const int8_t ALERTA_ESQ_DIR    = TOTAL_SENSORES + 3;  // NOVO

const uint8_t MIN_SENSORES_BLOQUEIO = 3;
const uint16_t DISTANCIA_ALERTA_CM = 200;
const unsigned long INTERVALO_MINIMO_AUDIO_MS = 3000;
const unsigned long INTERVALO_REPETICAO_MS = 3000;

// ============================================================
// ESTADO
// ============================================================

VL53L0X sensores[TOTAL_SENSORES];
bool sensorAtivo[TOTAL_SENSORES] = { false, false, false };
uint16_t distanciaCm[TOTAL_SENSORES] = { 0, 0, 0 };

SoftwareSerial serialDF(PINO_DF_RX, PINO_DF_TX);
DFRobotDFPlayerMini dfPlayer;
bool dfPlayerAtivo = false;

int8_t ultimoAlerta = -1;
unsigned long instanteUltimoAudio = 0;
unsigned long instanteUltimaRetentativa = 0;
bool iniciadoAnunciado = false;

// Volume
uint8_t volumeAtual = VOLUME_MINIMO;
uint16_t adcFiltrado = 0;      // leitura suavizada do potenciômetro
uint16_t adcUltimoAplicado = 0; // leitura que gerou o último volume

// ============================================================
// LED
// ============================================================

// Pisca n vezes (bloqueante, curto). Alimenta o watchdog.
void piscarLed(uint8_t vezes) {
  for (uint8_t i = 0; i < vezes; i++) {
    digitalWrite(PINO_LED, HIGH);
    delay(120);
    digitalWrite(PINO_LED, LOW);
    delay(180);
    wdt_reset();
  }
}

// Batimento: pisca curto a cada 2 s sem bloquear.
void batimento() {
  static unsigned long ultimo = 0;
  unsigned long agora = millis();
  unsigned long t = agora - ultimo;

  if (t >= 2000) {
    ultimo = agora;
    digitalWrite(PINO_LED, HIGH);
  } else if (t >= 40) {
    digitalWrite(PINO_LED, LOW);
  }
}

// ============================================================
// VOLUME (POTENCIÔMETRO)
// ============================================================

// Lê o potenciômetro com média de 4 amostras (reduz ruído).
uint16_t lerPotenciometro() {
  uint16_t soma = 0;

  for (uint8_t i = 0; i < 4; i++) {
    soma += analogRead(PINO_POT);
  }

  uint16_t valor = soma / 4;

  if (VOLUME_INVERTIDO) {
    valor = 1023 - valor;
  }

  return valor;
}

// Converte uma leitura do ADC (0-1023) em volume (mínimo-máximo).
uint8_t adcParaVolume(uint16_t adc) {
  return VOLUME_MINIMO +
         (uint32_t)adc * (VOLUME_MAXIMO - VOLUME_MINIMO) / 1023;
}

// Define o volume inicial lendo o potenciômetro (sem histerese).
void lerVolumeInicial() {
  adcFiltrado = lerPotenciometro();
  adcUltimoAplicado = adcFiltrado;
  volumeAtual = adcParaVolume(adcFiltrado);

  LOG(F("Volume inicial: "));
  LOGLN(volumeAtual);
}

// Atualiza o volume em tempo real. Chamada a cada volta do loop,
// mas só lê o potenciômetro a cada INTERVALO_POT_MS.
void atualizarVolume() {
  static unsigned long ultimaLeitura = 0;
  unsigned long agora = millis();

  if (agora - ultimaLeitura < INTERVALO_POT_MS) {
    return;
  }

  ultimaLeitura = agora;

  // Filtro exponencial: 75% do valor antigo + 25% do novo.
  uint16_t leitura = lerPotenciometro();
  adcFiltrado = (adcFiltrado * 3 + leitura) / 4;

  // Histerese: ignora pequenas oscilações.
  uint16_t diferenca = (adcFiltrado > adcUltimoAplicado)
                         ? adcFiltrado - adcUltimoAplicado
                         : adcUltimoAplicado - adcFiltrado;

  if (diferenca < HISTERESE_ADC) {
    return;
  }

  uint8_t novoVolume = adcParaVolume(adcFiltrado);
  adcUltimoAplicado = adcFiltrado;

  if (novoVolume == volumeAtual) {
    return;
  }

  volumeAtual = novoVolume;

  LOG(F("Volume: "));
  LOGLN(volumeAtual);

  if (dfPlayerAtivo) {
    dfPlayer.volume(volumeAtual);
  }
}

// ============================================================
// SETUP
// ============================================================

void setup() {
  // Garante que o watchdog de uma reinicialização anterior não
  // fique reiniciando em loop durante o setup.
  wdt_disable();

  pinMode(PINO_LED, OUTPUT);

  if (DEBUG_SERIAL) {
    Serial.begin(115200);
  }

  // Dá tempo da bateria / fonte estabilizar antes de ligar tudo.
  delay(1500);

  Wire.begin();
  Wire.setWireTimeout(25000, true);  // evita travar o I2C por mau contato

  // Lê o potenciômetro antes de iniciar o DFPlayer, para que o
  // áudio de início já toque no volume escolhido.
  lerVolumeInicial();

  inicializarDFPlayer();

  desligarTodosSensores();
  uint8_t ativos = inicializarSensores();

  // Sem sensores: não trava. Pisca o LED e tenta de novo até achar.
  while (ativos == 0) {
    LOGLN(F("ERRO: nenhum VL53L0X inicializado. Tentando de novo..."));
    piscarLed(1);
    delay(1500);
    desligarTodosSensores();
    ativos = inicializarSensores();
  }

  LOGLN(F("OCULOS INTELIGENTE INICIADO"));

  digitalWrite(PINO_LED, HIGH);
  delay(1000);
  digitalWrite(PINO_LED, LOW);

  tocarAudio(AUDIO_INICIADO);
  iniciadoAnunciado = true;

  // Watchdog de 8 s: se o loop travar, o Nano reinicia sozinho.
  // (8 s porque a retentativa do DFPlayer/sensores no loop pode
  // levar alguns segundos.)
  wdt_enable(WDTO_8S);
}

// ============================================================
// LOOP
// ============================================================

void loop() {
  wdt_reset();

  atualizarVolume();
  lerSensores();
  verificarAlertas();
  exibirDistancias();
  tentarRecuperarFalhas();
  batimento();
}

// ============================================================
// DFPLAYER
// ============================================================

bool inicializarDFPlayer() {
  serialDF.begin(9600);
  delay(800);
  wdt_reset();

  if (!dfPlayer.begin(serialDF, true, true)) {
    wdt_reset();
    dfPlayerAtivo = false;
    LOGLN(F("ERRO: DFPlayer nao encontrado ou sem cartao SD."));
    piscarLed(2);
    return false;
  }

  dfPlayerAtivo = true;
  dfPlayer.setTimeOut(500);
  dfPlayer.volume(volumeAtual);  // volume vindo do potenciômetro
  dfPlayer.outputDevice(DFPLAYER_DEVICE_SD);

  LOGLN(F("DFPlayer Mini OK."));
  return true;
}

void tocarAudio(uint8_t numero) {
  instanteUltimoAudio = millis();

  LOG(F(">> Audio "));
  LOGLN(numero);

  if (dfPlayerAtivo) {
    dfPlayer.playMp3Folder(numero);
  }
}

// ============================================================
// RECUPERAÇÃO AUTOMÁTICA (sem computador para ver os erros)
// - Sensor que falhou no início: tenta de novo a cada 10 s.
// - DFPlayer que falhou: tenta de novo a cada 10 s.
// ============================================================

void tentarRecuperarFalhas() {
  unsigned long agora = millis();

  if (agora - instanteUltimaRetentativa < INTERVALO_RETENTATIVA_MS) {
    return;
  }

  instanteUltimaRetentativa = agora;

  // Só tenta se estiver tudo parado (sem obstáculo próximo).
  if (ultimoAlerta != -1) {
    return;
  }

  // Sensores desativados.
  for (uint8_t i = 0; i < TOTAL_SENSORES; i++) {
    if (!sensorAtivo[i]) {
      LOG(F("Retentando sensor "));
      LOGLN(NOMES[i]);
      sensorAtivo[i] = inicializarSensor(i);
    }
  }

  // DFPlayer.
  if (!dfPlayerAtivo) {
    LOGLN(F("Retentando DFPlayer..."));
    if (inicializarDFPlayer()) {
      tocarAudio(AUDIO_INICIADO);
    }
  }
}

// ============================================================
// LÓGICA DE ALERTAS
// ============================================================

void verificarAlertas() {
  int8_t maisProximo = -1;
  uint16_t menorDistancia = DISTANCIA_ALERTA_CM + 1;

  uint8_t ativos = 0;
  uint8_t comObstaculo = 0;
  bool obstaculo[TOTAL_SENSORES] = { false, false, false };

  for (uint8_t i = 0; i < TOTAL_SENSORES; i++) {
    if (!sensorAtivo[i]) {
      continue;
    }

    ativos++;

    if (distanciaCm[i] == 0) {
      continue;
    }

    if (distanciaCm[i] <= DISTANCIA_ALERTA_CM) {
      obstaculo[i] = true;
      comObstaculo++;

      if (distanciaCm[i] < menorDistancia) {
        menorDistancia = distanciaCm[i];
        maisProximo = i;
      }
    }
  }

  if (maisProximo < 0) {
    ultimoAlerta = -1;
    return;
  }

  bool bloqueado = (ativos >= MIN_SENSORES_BLOQUEIO && comObstaculo == ativos);
  bool esqFrente = (comObstaculo == 2 && obstaculo[0] && obstaculo[1]);
  bool dirFrente = (comObstaculo == 2 && obstaculo[0] && obstaculo[2]);
  bool esqDir    = (comObstaculo == 2 && obstaculo[1] && obstaculo[2]);  // NOVO

  int8_t alertaAtual;
  uint8_t audioAtual;

  if (bloqueado) {
    alertaAtual = ALERTA_BLOQUEIO;
    audioAtual = AUDIO_BLOQUEIO;
  } else if (esqFrente) {
    alertaAtual = ALERTA_ESQ_FRENTE;
    audioAtual = AUDIO_ESQ_FRENTE;
  } else if (dirFrente) {
    alertaAtual = ALERTA_DIR_FRENTE;
    audioAtual = AUDIO_DIR_FRENTE;
  } else if (esqDir) {
    alertaAtual = ALERTA_ESQ_DIR;
    audioAtual = AUDIO_ESQ_DIR;
  } else {
    alertaAtual = maisProximo;
    audioAtual = AUDIOS_SENSORES[maisProximo];
  }

  unsigned long agora = millis();
  unsigned long desdeUltimoAudio = agora - instanteUltimoAudio;

  if (desdeUltimoAudio < INTERVALO_MINIMO_AUDIO_MS) {
    return;
  }

  bool alertaMudou = (alertaAtual != ultimoAlerta);

  if (alertaMudou || desdeUltimoAudio >= INTERVALO_REPETICAO_MS) {
    ultimoAlerta = alertaAtual;
    tocarAudio(audioAtual);
  }
}

// ============================================================
// XSHUT
// ============================================================

void desligarSensor(uint8_t indice) {
  pinMode(PINOS_XSHUT[indice], OUTPUT);
  digitalWrite(PINOS_XSHUT[indice], LOW);
}

void ligarSensor(uint8_t indice) {
  pinMode(PINOS_XSHUT[indice], INPUT);
}

// Desliga todos os sensores (XSHUT em LOW) para reiniciar a
// sequência de endereçamento.
void desligarTodosSensores() {
  for (uint8_t i = 0; i < TOTAL_SENSORES; i++) {
    desligarSensor(i);
    sensorAtivo[i] = false;
  }

  delay(100);
}

// ============================================================
// INICIALIZAÇÃO DOS SENSORES
// ============================================================

uint8_t inicializarSensores() {
  uint8_t ativos = 0;

  for (uint8_t i = 0; i < TOTAL_SENSORES; i++) {
    sensorAtivo[i] = inicializarSensor(i);

    if (sensorAtivo[i]) {
      ativos++;
    }
  }

  if (DEBUG_SERIAL) {
    Serial.println();
    Serial.println(F("Resumo dos sensores:"));

    for (uint8_t i = 0; i < TOTAL_SENSORES; i++) {
      Serial.print(F("  "));
      Serial.print(NOMES[i]);
      Serial.print(F(" (XSHUT D"));
      Serial.print(PINOS_XSHUT[i]);
      Serial.print(F(") = "));

      if (sensorAtivo[i]) {
        Serial.print(F("OK, endereco 0x"));
        Serial.println(ENDERECOS[i], HEX);
      } else {
        Serial.println(F("FALHOU"));
      }
    }
  }

  return ativos;
}

bool inicializarSensor(uint8_t indice) {
  for (uint8_t tentativa = 1; tentativa <= TENTATIVAS_INICIALIZACAO; tentativa++) {
    wdt_reset();

    ligarSensor(indice);
    delay(50);

    sensores[indice].setTimeout(100);

    if (sensores[indice].init()) {
      sensores[indice].setAddress(ENDERECOS[indice]);
      delay(10);

      if (enderecoResponde(ENDERECOS[indice])) {
        sensores[indice].startContinuous();
        return true;
      }

      LOG(F("Sensor "));
      LOG(NOMES[indice]);
      LOGLN(F(": nao respondeu no novo endereco."));
    } else {
      LOG(F("Sensor "));
      LOG(NOMES[indice]);
      LOG(F(": falha no init (tentativa "));
      LOG(tentativa);
      LOGLN(F(")."));
    }

    desligarSensor(indice);
    delay(50);
  }

  desligarSensor(indice);
  return false;
}

bool enderecoResponde(uint8_t endereco) {
  Wire.beginTransmission(endereco);
  return Wire.endTransmission() == 0;
}

// ============================================================
// LEITURA
// ============================================================

void lerSensores() {
  for (uint8_t i = 0; i < TOTAL_SENSORES; i++) {
    if (sensorAtivo[i]) {
      distanciaCm[i] = lerDistanciaCentimetros(i);
    } else {
      distanciaCm[i] = 0;
    }
  }
}

uint16_t lerDistanciaCentimetros(uint8_t indice) {
  uint16_t distanciaMm = sensores[indice].readRangeContinuousMillimeters();

  if (sensores[indice].timeoutOccurred()) {
    return 0;
  }

  if (distanciaMm > DISTANCIA_MAXIMA_MM) {
    return 0;
  }

  return distanciaMm / 10;
}

// ============================================================
// MONITOR SERIAL (só se DEBUG_SERIAL = true)
// ============================================================

void exibirDistancias() {
  if (!DEBUG_SERIAL) {
    return;
  }

  static unsigned long ultimaExibicao = 0;
  unsigned long agora = millis();

  if (agora - ultimaExibicao < INTERVALO_EXIBICAO_MS) {
    return;
  }

  ultimaExibicao = agora;

  for (uint8_t i = 0; i < TOTAL_SENSORES; i++) {
    Serial.print(NOMES[i]);
    Serial.print(F(": "));

    if (!sensorAtivo[i]) {
      Serial.print(F("OFF"));
    } else if (distanciaCm[i] == 0) {
      Serial.print(F("---"));
    } else {
      Serial.print(distanciaCm[i]);
      Serial.print(F(" cm"));
    }

    if (i < TOTAL_SENSORES - 1) {
      Serial.print(F(" | "));
    }
  }

  Serial.println();
}
