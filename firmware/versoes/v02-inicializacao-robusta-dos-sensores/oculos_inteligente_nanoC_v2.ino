/*
 * ============================================================
 * PROJETO: ÓCULOS INTELIGENTE
 * ============================================================
 * Hardware:
 *   - Arduino Nano
 *   - 3x sensores de distância VL53L0X (módulo GY-530 / V2)
 *
 * Biblioteca:
 *   - VL53L0X (Pololu)
 *
 * Ligações (todos os sensores):
 *   VCC -> 5V | GND -> GND | SCL -> A5 | SDA -> A4
 *
 * XSHUT:
 *   - Frontal  -> D3 -> endereço I2C 0x30
 *   - Esquerdo -> D4 -> endereço I2C 0x31
 *   - Direito  -> D5 -> endereço I2C 0x32
 *
 * Funcionamento:
 *   - Os três sensores compartilham o barramento I2C.
 *   - Todos nascem no endereço 0x29. Por isso são ligados um de
 *     cada vez (pino XSHUT) e recebem um endereço próprio.
 *   - O XSHUT do módulo trabalha em 2,8 V. Para ligar o sensor,
 *     o pino é SOLTO (INPUT) e o pull-up do módulo sobe o sinal.
 *     Para desligar, o pino é puxado para LOW (OUTPUT).
 *   - Se algum sensor falhar, o sistema continua com os demais
 *     e informa no Monitor Serial qual falhou.
 * ============================================================
 */

#include <Wire.h>
#include <VL53L0X.h>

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
// ESTADO
// ============================================================

VL53L0X sensores[TOTAL_SENSORES];

bool sensorAtivo[TOTAL_SENSORES] = { false, false, false };

// Distância em centímetros. Valor 0 = leitura inválida,
// timeout ou fora de alcance.
uint16_t distanciaCm[TOTAL_SENSORES] = { 0, 0, 0 };

// ============================================================
// SETUP
// ============================================================

void setup() {
  Serial.begin(115200);
  Wire.begin();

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
}

// ============================================================
// LOOP PRINCIPAL
// ============================================================

void loop() {
  lerSensores();
  exibirDistancias();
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
