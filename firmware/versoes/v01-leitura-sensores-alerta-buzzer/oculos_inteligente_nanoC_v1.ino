/*
 * ============================================================
 * PROJETO: ÓCULOS INTELIGENTE
 * ============================================================
 * Hardware:
 *   - Arduino Nano
 *   - 3x sensores de distância VL53L0X
 *   - 1x buzzer
 *
 * Biblioteca:
 *   - VL53L0X (Pololu)
 *
 * Sensores:
 *   - Frontal  -> I2C 0x30
 *   - Esquerdo -> I2C 0x31
 *   - Direito  -> I2C 0x32
 *
 * Funcionamento:
 *   - Os três VL53L0X compartilham o barramento I2C.
 *   - Os pinos XSHUT são usados para inicializar cada sensor
 *     individualmente e atribuir um endereço I2C diferente.
 *   - O buzzer utiliza a distância do sensor frontal.
 *   - Quanto menor a distância, mais rápido e mais agudo é o bip.
 * ============================================================
 */

#include <Wire.h>
#include <VL53L0X.h>

// ============================================================
// OBJETOS DOS SENSORES
// ============================================================

VL53L0X sensorFrontal;
VL53L0X sensorEsquerdo;
VL53L0X sensorDireito;

// ============================================================
// PINOS
// ============================================================

const uint8_t PINO_XSHUT_FRONTAL  = 3;
const uint8_t PINO_XSHUT_ESQUERDO = 4;
const uint8_t PINO_XSHUT_DIREITO  = 5;

const uint8_t PINO_BUZZER = 8;

// ============================================================
// ENDEREÇOS I2C
// ============================================================

const uint8_t ENDERECO_FRONTAL  = 0x30;
const uint8_t ENDERECO_ESQUERDO = 0x31;
const uint8_t ENDERECO_DIREITO  = 0x32;

// ============================================================
// DISTÂNCIAS DOS SENSORES
// Unidade: centímetros
// Valor 0 = leitura inválida/timeout
// ============================================================

uint16_t distanciaFrontal  = 0;
uint16_t distanciaEsquerda = 0;
uint16_t distanciaDireita  = 0;

// ============================================================
// CONFIGURAÇÃO DO BUZZER
// ============================================================

unsigned long ultimoEventoBuzzer = 0;

bool buzzerLigado = false;

unsigned long duracaoBip = 100;
unsigned long intervaloBip = 1000;

uint16_t frequenciaBuzzer = 1000;

// ============================================================
// SETUP
// ============================================================

void setup() {
  Serial.begin(115200);
  Wire.begin();

  configurarPinos();

  if (!inicializarSensores()) {
    Serial.println();
    Serial.println("ERRO: nao foi possivel inicializar todos os VL53L0X.");

    // Mantém o sistema parado caso algum sensor falhe.
    while (true) {
      noTone(PINO_BUZZER);
      delay(1000);
    }
  }

  Serial.println();
  Serial.println("================================");
  Serial.println("  OCULOS INTELIGENTE INICIADO");
  Serial.println("================================");
}

// ============================================================
// LOOP PRINCIPAL
// ============================================================

void loop() {
  lerSensores();
  exibirDistancias();

  // O sensor frontal controla o buzzer.
  atualizarBuzzer(distanciaFrontal);
}

// ============================================================
// CONFIGURAÇÃO DOS PINOS
// ============================================================

void configurarPinos() {
  pinMode(PINO_XSHUT_FRONTAL, OUTPUT);
  pinMode(PINO_XSHUT_ESQUERDO, OUTPUT);
  pinMode(PINO_XSHUT_DIREITO, OUTPUT);

  pinMode(PINO_BUZZER, OUTPUT);

  // Desliga todos os sensores antes de atribuir
  // os endereços I2C individualmente.
  digitalWrite(PINO_XSHUT_FRONTAL, LOW);
  digitalWrite(PINO_XSHUT_ESQUERDO, LOW);
  digitalWrite(PINO_XSHUT_DIREITO, LOW);

  noTone(PINO_BUZZER);

  delay(100);
}

// ============================================================
// INICIALIZAÇÃO DOS SENSORES
// ============================================================

bool inicializarSensores() {
  // ----------------------------------------------------------
  // SENSOR FRONTAL
  // ----------------------------------------------------------

  digitalWrite(PINO_XSHUT_FRONTAL, HIGH);
  delay(50);

  if (!inicializarSensor(
        sensorFrontal,
        ENDERECO_FRONTAL,
        "FRONTAL")) {
    return false;
  }

  // ----------------------------------------------------------
  // SENSOR ESQUERDO
  // ----------------------------------------------------------

  digitalWrite(PINO_XSHUT_ESQUERDO, HIGH);
  delay(50);

  if (!inicializarSensor(
        sensorEsquerdo,
        ENDERECO_ESQUERDO,
        "ESQUERDO")) {
    return false;
  }

  // ----------------------------------------------------------
  // SENSOR DIREITO
  // ----------------------------------------------------------

  digitalWrite(PINO_XSHUT_DIREITO, HIGH);
  delay(50);

  if (!inicializarSensor(
        sensorDireito,
        ENDERECO_DIREITO,
        "DIREITO")) {
    return false;
  }

  // ----------------------------------------------------------
  // CONFIGURAÇÃO CONCLUÍDA
  // ----------------------------------------------------------

  Serial.println();
  Serial.println("Sensores configurados:");
  Serial.println("  Frontal  = 0x30");
  Serial.println("  Esquerdo = 0x31");
  Serial.println("  Direito  = 0x32");

  return true;
}

// ============================================================
// CONFIGURA UM SENSOR VL53L0X
// ============================================================

bool inicializarSensor(
    VL53L0X &sensor,
    uint8_t endereco,
    const char *nome) {

  if (!sensor.init()) {
    Serial.print("ERRO no sensor ");
    Serial.println(nome);
    return false;
  }

  // Define um endereço I2C exclusivo para este sensor.
  sensor.setAddress(endereco);

  // Tempo máximo de espera de uma leitura.
  sensor.setTimeout(100);

  // Inicia o modo de leitura contínua.
  sensor.startContinuous();

  Serial.print("Sensor ");
  Serial.print(nome);
  Serial.print(" inicializado em 0x");

  if (endereco < 0x10) {
    Serial.print("0");
  }

  Serial.println(endereco, HEX);

  return true;
}

// ============================================================
// LEITURA DOS SENSORES
// ============================================================

void lerSensores() {
  distanciaFrontal =
      lerDistanciaCentimetros(sensorFrontal);

  distanciaEsquerda =
      lerDistanciaCentimetros(sensorEsquerdo);

  distanciaDireita =
      lerDistanciaCentimetros(sensorDireito);
}

// ============================================================
// CONVERTE A LEITURA DO VL53L0X PARA CENTÍMETROS
// ============================================================

uint16_t lerDistanciaCentimetros(VL53L0X &sensor) {
  uint16_t distanciaMilimetros =
      sensor.readRangeContinuousMillimeters();

  // Se ocorreu timeout, considera a leitura inválida.
  if (sensor.timeoutOccurred()) {
    return 0;
  }

  return distanciaMilimetros / 10;
}

// ============================================================
// EXIBE AS DISTÂNCIAS NO MONITOR SERIAL
// ============================================================

void exibirDistancias() {
  static unsigned long ultimaExibicao = 0;

  // Atualiza o monitor serial a cada 200 ms.
  if (millis() - ultimaExibicao < 200) {
    return;
  }

  Serial.print("Frontal: ");
  Serial.print(distanciaFrontal);
  Serial.print(" cm | Esquerdo: ");
  Serial.print(distanciaEsquerda);
  Serial.print(" cm | Direito: ");
  Serial.print(distanciaDireita);
  Serial.println(" cm");

  ultimaExibicao = millis();
}

// ============================================================
// CONTROLE DO BUZZER
// ============================================================

void atualizarBuzzer(uint16_t distancia) {
  unsigned long agora = millis();

  // ----------------------------------------------------------
  // DISTÂNCIA INVÁLIDA
  // ----------------------------------------------------------

  if (distancia == 0) {
    desligarBuzzer();
    return;
  }

  // ----------------------------------------------------------
  // MAIS DE 100 CM
  // Buzzer desligado.
  // ----------------------------------------------------------

  if (distancia > 100) {
    desligarBuzzer();
    return;
  }

  // ----------------------------------------------------------
  // DEFINE O PADRÃO DO BUZZER
  // ----------------------------------------------------------

  if (distancia > 60) {
    // 61 a 100 cm
    frequenciaBuzzer = 1000;
    duracaoBip = 80;
    intervaloBip = 800;

  } else if (distancia > 30) {
    // 31 a 60 cm
    frequenciaBuzzer = 1500;
    duracaoBip = 100;
    intervaloBip = 400;

  } else {
    // 0 a 30 cm
    frequenciaBuzzer = 2000;
    duracaoBip = 120;
    intervaloBip = 150;
  }

  // ----------------------------------------------------------
  // CONTROLE SEM delay()
  // ----------------------------------------------------------

  if (!buzzerLigado) {
    // Hora de iniciar um novo bip?
    if (agora - ultimoEventoBuzzer >= intervaloBip) {
      tone(PINO_BUZZER, frequenciaBuzzer);

      buzzerLigado = true;
      ultimoEventoBuzzer = agora;
    }

  } else {
    // Hora de encerrar o bip?
    if (agora - ultimoEventoBuzzer >= duracaoBip) {
      noTone(PINO_BUZZER);

      buzzerLigado = false;
      ultimoEventoBuzzer = agora;
    }
  }
}

// ============================================================
// DESLIGA O BUZZER E RESETA O ESTADO
// ============================================================

void desligarBuzzer() {
  if (buzzerLigado) {
    noTone(PINO_BUZZER);
    buzzerLigado = false;
  }

  // Permite que o próximo bip respeite o intervalo configurado.
  ultimoEventoBuzzer = millis();
}
