/*
 * ============================================================
 * PROJETO: ÓCULOS INTELIGENTE (com DFPlayer Mini)
 * ============================================================
 * Hardware:
 *   - Arduino Nano
 *   - 3x sensores de distância VL53L0X (módulo GY-530 / V2)
 *   - 1x DFPlayer Mini + cartão microSD + alto-falante/fone
 *
 * Bibliotecas:
 *   - VL53L0X (Pololu)
 *   - DFRobotDFPlayerMini (DFRobot)
 *   - SoftwareSerial (já vem com a IDE)
 *
 * Ligações dos sensores (todos):
 *   VCC -> 5V | GND -> GND | SCL -> A5 | SDA -> A4
 *
 * XSHUT:
 *   - Frontal  -> D3 -> endereço I2C 0x30
 *   - Esquerdo -> D4 -> endereço I2C 0x31
 *   - Direito  -> D5 -> endereço I2C 0x32
 *
 * Ligações do DFPlayer Mini:
 *   VCC   -> 5V
 *   GND   -> GND
 *   TX    -> D10 (RX do Arduino)
 *   RX    -> D11 (TX do Arduino) através de resistor de 1 kΩ
 *   SPK_1 -> alto-falante (+) | SPK_2 -> alto-falante (-)
 *            (ou DAC_R/DAC_L para fone/amplificador)
 *
 * Cartão microSD (FAT32):
 *   Crie a pasta MP3 na raiz e coloque 7 arquivos:
 *     /MP3/0001.mp3 -> "Obstáculo à frente"
 *     /MP3/0002.mp3 -> "Obstáculo à esquerda"
 *     /MP3/0003.mp3 -> "Obstáculo à direita"
 *     /MP3/0004.mp3 -> "Sistema iniciado"
 *     /MP3/0005.mp3 -> "Caminho bloqueado" (frente, esquerda e direita)
 *     /MP3/0006.mp3 -> "Esquerda e frente bloqueadas"
 *     /MP3/0007.mp3 -> "Direita e frente bloqueadas"
 *
 * Funcionamento:
 *   - Os três sensores compartilham o barramento I2C. Todos nascem
 *     no endereço 0x29, por isso são ligados um de cada vez (XSHUT)
 *     e recebem um endereço próprio.
 *   - O XSHUT do módulo trabalha em 2,8 V: para ligar o sensor o pino
 *     é SOLTO (INPUT); para desligar é puxado para LOW (OUTPUT).
 *   - Se algum sensor falhar, o sistema continua com os demais.
 *   - Quando um obstáculo fica mais perto que DISTANCIA_ALERTA_CM,
 *     o áudio do lado MAIS PRÓXIMO é tocado. Se o obstáculo continuar
 *     no mesmo lado, o áudio se repete a cada INTERVALO_REPETICAO_MS.
 *   - Se TODOS os sensores ativos (mínimo de MIN_SENSORES_BLOQUEIO)
 *     detectarem obstáculo ao mesmo tempo, toca o áudio 5 ("Caminho
 *     bloqueado").
 *   - Se apenas FRENTE + ESQUERDA detectarem obstáculo, toca o áudio 6.
 *   - Se apenas FRENTE + DIREITA detectarem obstáculo, toca o áudio 7.
 *   - Nos demais casos, toca o áudio do lado mais próximo.
 * ============================================================
 */

#include <Wire.h>
#include <VL53L0X.h>
#include <SoftwareSerial.h>
#include <DFRobotDFPlayerMini.h>

// ============================================================
// CONFIGURAÇÃO DOS SENSORES
// Índice 0 = frontal | 1 = esquerdo | 2 = direito
// ============================================================

const uint8_t TOTAL_SENSORES = 3;

const char *const NOMES[TOTAL_SENSORES] = {
  "Frontal", "Esquerdo", "Direito"
};

const uint8_t PINOS_XSHUT[TOTAL_SENSORES] = { 3, 4, 5 };

const uint8_t ENDERECOS[TOTAL_SENSORES] = { 0x30, 0x31, 0x32 };

// Tentativas de inicialização por sensor.
const uint8_t TENTATIVAS_INICIALIZACAO = 3;

// Leituras acima deste valor (mm) são consideradas fora de alcance.
// O VL53L0X devolve ~8190 mm quando não enxerga nada.
const uint16_t DISTANCIA_MAXIMA_MM = 2000;

// Intervalo de atualização do Monitor Serial (ms).
const unsigned long INTERVALO_EXIBICAO_MS = 200;

// ============================================================
// CONFIGURAÇÃO DO DFPLAYER E DOS ALERTAS
// ============================================================

const uint8_t PINO_DF_RX = 10;  // recebe do TX do DFPlayer
const uint8_t PINO_DF_TX = 11;  // envia para o RX do DFPlayer (via 1 kΩ)

// Volume do DFPlayer (0 a 30).
const uint8_t VOLUME = 20;

// Números dos arquivos na pasta /MP3 (0001.mp3, 0002.mp3, ...).
const uint8_t AUDIO_FRONTAL   = 1;
const uint8_t AUDIO_ESQUERDO  = 2;
const uint8_t AUDIO_DIREITO   = 3;
const uint8_t AUDIO_INICIADO  = 4;
const uint8_t AUDIO_BLOQUEIO  = 5;
const uint8_t AUDIO_ESQ_FRENTE = 6;  // esquerda e frente bloqueadas
const uint8_t AUDIO_DIR_FRENTE = 7;  // direita e frente bloqueadas

// Os áudios dos sensores seguem a ordem dos índices (0, 1, 2).
const uint8_t AUDIOS_SENSORES[TOTAL_SENSORES] = {
  AUDIO_FRONTAL, AUDIO_ESQUERDO, AUDIO_DIREITO
};

// Códigos internos dos alertas combinados (não são índices de sensor).
const int8_t ALERTA_BLOQUEIO   = TOTAL_SENSORES;      // 3
const int8_t ALERTA_ESQ_FRENTE = TOTAL_SENSORES + 1;  // 4
const int8_t ALERTA_DIR_FRENTE = TOTAL_SENSORES + 2;  // 5

// Mínimo de sensores ativos para considerar o caminho bloqueado.
const uint8_t MIN_SENSORES_BLOQUEIO = 3;

// Distância (cm) abaixo da qual o alerta é disparado.
const uint16_t DISTANCIA_ALERTA_CM = 200;

// Tempo mínimo entre dois áudios, para um não cortar o outro (ms).
// Ajuste conforme a duração dos seus arquivos.
const unsigned long INTERVALO_MINIMO_AUDIO_MS = 3000;

// Tempo para repetir o alerta enquanto o obstáculo continua no
// mesmo lado (ms).
const unsigned long INTERVALO_REPETICAO_MS = 3000;

// ============================================================
// ESTADO
// ============================================================

VL53L0X sensores[TOTAL_SENSORES];

bool sensorAtivo[TOTAL_SENSORES] = { false, false, false };

// Distância em centímetros. Valor 0 = leitura inválida,
// timeout ou fora de alcance.
uint16_t distanciaCm[TOTAL_SENSORES] = { 0, 0, 0 };

SoftwareSerial serialDF(PINO_DF_RX, PINO_DF_TX);
DFRobotDFPlayerMini dfPlayer;
bool dfPlayerAtivo = false;

// -1 = nenhum alerta | 0..2 = sensor | 3 = bloqueio total
// | 4 = esquerda+frente | 5 = direita+frente.
int8_t ultimoAlerta = -1;
unsigned long instanteUltimoAudio = 0;

// ============================================================
// SETUP
// ============================================================

void setup() {
  Serial.begin(115200);
  Wire.begin();

  inicializarDFPlayer();

  desligarTodosSensores();

  uint8_t ativos = inicializarSensores();

  if (ativos == 0) {
    Serial.println();
    Serial.println(F("ERRO: nenhum VL53L0X foi inicializado."));
    Serial.println(F("Confira: 5V/GND, SDA em A4, SCL em A5 e os fios XSHUT (D3, D4, D5)."));

    // Sem sensores não há o que fazer.
    while (true) {
      delay(1000);
    }
  }

  Serial.println();
  Serial.println(F("================================"));
  Serial.println(F("  OCULOS INTELIGENTE INICIADO"));
  Serial.print(F("  Sensores ativos: "));
  Serial.print(ativos);
  Serial.print(F(" de "));
  Serial.println(TOTAL_SENSORES);
  Serial.println(F("================================"));

  tocarAudio(AUDIO_INICIADO);
}

// ============================================================
// LOOP PRINCIPAL
// ============================================================

void loop() {
  lerSensores();
  verificarAlertas();
  exibirDistancias();
}

// ============================================================
// DFPLAYER MINI
// ============================================================

void inicializarDFPlayer() {
  serialDF.begin(9600);

  Serial.println(F("Iniciando DFPlayer Mini..."));

  // Dá tempo para o módulo ler o cartão SD.
  delay(1000);

  if (!dfPlayer.begin(serialDF, true, true)) {
    dfPlayerAtivo = false;
    Serial.println(F("ERRO: DFPlayer nao encontrado ou sem cartao SD."));
    Serial.println(F("Confira: TX->D10, RX->D11 (com 1k), 5V/GND e o cartao FAT32."));
    Serial.println(F("O sistema continua, mas SEM audio."));
    return;
  }

  dfPlayerAtivo = true;
  dfPlayer.setTimeOut(500);
  dfPlayer.volume(VOLUME);
  dfPlayer.outputDevice(DFPLAYER_DEVICE_SD);

  Serial.println(F("DFPlayer Mini OK."));
}

// Toca /MP3/000N.mp3 e registra o instante, para controlar
// o intervalo entre áudios.
void tocarAudio(uint8_t numero) {
  instanteUltimoAudio = millis();

  Serial.print(F(">> Audio "));
  Serial.println(numero);

  if (dfPlayerAtivo) {
    dfPlayer.playMp3Folder(numero);
  }
}

// ============================================================
// LÓGICA DE ALERTAS
// - Todos os sensores ativos com obstáculo (mínimo de
//   MIN_SENSORES_BLOQUEIO): toca "Caminho bloqueado" (áudio 5).
// - Só frente + esquerda com obstáculo: áudio 6.
// - Só frente + direita com obstáculo: áudio 7.
// - Caso contrário, toca o áudio do sensor mais próximo.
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

  // Nenhum obstáculo: zera o alerta para o próximo disparar na hora.
  if (maisProximo < 0) {
    ultimoAlerta = -1;
    return;
  }

  // Define qual alerta tocar (por prioridade):
  // bloqueio total > esquerda+frente > direita+frente > lado mais próximo.
  bool bloqueado = (ativos >= MIN_SENSORES_BLOQUEIO && comObstaculo == ativos);

  bool esqFrente = (comObstaculo == 2 && obstaculo[0] && obstaculo[1]);
  bool dirFrente = (comObstaculo == 2 && obstaculo[0] && obstaculo[2]);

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
  } else {
    alertaAtual = maisProximo;
    audioAtual = AUDIOS_SENSORES[maisProximo];
  }

  unsigned long agora = millis();
  unsigned long desdeUltimoAudio = agora - instanteUltimoAudio;

  // Nunca corta o áudio anterior.
  if (desdeUltimoAudio < INTERVALO_MINIMO_AUDIO_MS) {
    return;
  }

  // Alerta novo: avisa na hora. Mesmo alerta: só repete após o intervalo.
  bool alertaMudou = (alertaAtual != ultimoAlerta);

  if (alertaMudou || desdeUltimoAudio >= INTERVALO_REPETICAO_MS) {
    ultimoAlerta = alertaAtual;

    tocarAudio(audioAtual);
  }
}

// ============================================================
// CONTROLE DO PINO XSHUT
// ============================================================

// Mantém o sensor desligado (reset).
void desligarSensor(uint8_t indice) {
  pinMode(PINOS_XSHUT[indice], OUTPUT);
  digitalWrite(PINOS_XSHUT[indice], LOW);
}

// Libera o sensor. O pino é solto (INPUT) para não forçar 5 V
// na entrada de 2,8 V do XSHUT; o pull-up do módulo liga o chip.
void ligarSensor(uint8_t indice) {
  pinMode(PINOS_XSHUT[indice], INPUT);
}

void desligarTodosSensores() {
  for (uint8_t i = 0; i < TOTAL_SENSORES; i++) {
    desligarSensor(i);
  }

  delay(100);
}

// ============================================================
// INICIALIZAÇÃO DOS SENSORES
// Retorna quantos sensores foram inicializados com sucesso.
// ============================================================

uint8_t inicializarSensores() {
  uint8_t ativos = 0;

  for (uint8_t i = 0; i < TOTAL_SENSORES; i++) {
    sensorAtivo[i] = inicializarSensor(i);

    if (sensorAtivo[i]) {
      ativos++;
    }
  }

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

  return ativos;
}

// ============================================================
// INICIALIZA UM SENSOR E DEFINE O SEU ENDEREÇO I2C
// ============================================================

bool inicializarSensor(uint8_t indice) {
  for (uint8_t tentativa = 1; tentativa <= TENTATIVAS_INICIALIZACAO; tentativa++) {

    // Liga apenas este sensor (os demais continuam em reset
    // ou já estão em seus endereços definitivos).
    ligarSensor(indice);
    delay(50);

    sensores[indice].setTimeout(100);

    if (sensores[indice].init()) {
      sensores[indice].setAddress(ENDERECOS[indice]);
      delay(10);

      // Confirma que o sensor realmente responde no novo endereço.
      if (enderecoResponde(ENDERECOS[indice])) {
        sensores[indice].startContinuous();
        return true;
      }

      Serial.print(F("Sensor "));
      Serial.print(NOMES[indice]);
      Serial.println(F(": nao respondeu no novo endereco."));
    } else {
      Serial.print(F("Sensor "));
      Serial.print(NOMES[indice]);
      Serial.print(F(": falha no init (tentativa "));
      Serial.print(tentativa);
      Serial.print(F(" de "));
      Serial.print(TENTATIVAS_INICIALIZACAO);
      Serial.println(F(")."));
    }

    // Reinicia o sensor antes de tentar de novo.
    desligarSensor(indice);
    delay(50);
  }

  // Deixa o sensor desligado para não atrapalhar o barramento.
  desligarSensor(indice);
  return false;
}

// ============================================================
// VERIFICA SE HÁ UM DISPOSITIVO RESPONDENDO NO ENDEREÇO I2C
// ============================================================

bool enderecoResponde(uint8_t endereco) {
  Wire.beginTransmission(endereco);
  return Wire.endTransmission() == 0;
}

// ============================================================
// LEITURA DOS SENSORES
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

// Converte a leitura do VL53L0X para centímetros.
// Retorna 0 em caso de timeout ou leitura fora de alcance.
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
// EXIBE AS DISTÂNCIAS NO MONITOR SERIAL
// ============================================================

void exibirDistancias() {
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
