/*
 * ============================================================
 * PROJETO: ÓCULOS INTELIGENTE (versão v8 - BATERIA 2S COM CORTE)
 * ============================================================
 * Hardware:
 *   - Arduino Nano
 *   - 3x sensores VL53L0X (GY-530 / V2)
 *   - 1x DFPlayer Mini + cartão microSD + alto-falante/fone
 *   - 1x potenciômetro 10 kΩ linear (volume) em A0
 *   - 2x células recarregáveis Li-ion de 4,2 V (cheias), em SÉRIE
 *     = 8,4 V cheias / 7,4 V nominal / 6,0 V descarregadas
 *   - Circuito de corte de energia (P-MOSFET + NPN + botão)
 *   - Divisor de tensão para medir a bateria em A1
 *
 * ------------------------------------------------------------
 * ALIMENTAÇÃO E CORTE DE ENERGIA (NOVO NA v8)
 * ------------------------------------------------------------
 *  As duas células ficam em série e alimentam o pino VIN do Nano
 *  através de um interruptor eletrônico (Q1). O próprio Nano
 *  segura Q1 ligado pelo pino D6 e o solta para desligar tudo.
 *
 *   Bateria (+) --[chave geral]--+-- Fonte (S) de Q1
 *                                |
 *                               R1 100k
 *                                |
 *                       Gate (G) de Q1 --R2 10k-- Coletor de Q2
 *   Dreno (D) de Q1 --> VIN do Nano
 *   Botão liga (normalmente aberto): entre S e D de Q1
 *   Q2 (NPN, ex.: BC547 / 2N2222): emissor -> GND,
 *       base -> R3 1k -> D6, e C1 100 uF entre base e GND
 *       (mais R4 100k entre base e GND)
 *   Bateria (-) -> GND comum de todo o circuito
 *   Q1: P-MOSFET de nível lógico, ex.: IRLML6401 ou AO3401
 *       (confira a pinagem G/S/D no datasheet do seu modelo).
 *
 *  Como funciona:
 *   - Ligar: aperte o botão por ~3 s. O Nano recebe energia, o
 *     código põe D6 em HIGH, Q2 liga, o gate de Q1 vai a ~0 V e Q1
 *     conduz. Pode soltar o botão.
 *   - Desligar (bateria crítica): o código põe D6 em LOW, Q2 desliga,
 *     R1 puxa o gate para o positivo e Q1 corta VIN. O Nano apaga.
 *   - O capacitor C1 segura D6 "ligado" por alguns segundos caso o
 *     Nano reinicie (watchdog), para não perder a energia no reset.
 *
 * MEDIÇÃO DA BATERIA:
 *   VIN (depois de Q1) --R5 100k-- A1 --R6 10k-- GND
 *   + capacitor 100 nF entre A1 e GND.
 *   Com 8,4 V a tensão em A1 é ~0,76 V (referência interna 1,1 V).
 *   O divisor fica depois de Q1, então não gasta bateria desligado.
 *
 * ATENÇÃO:
 *   - Use células com placa de proteção (PCM) ou um BMS 2S. O corte
 *     por software é uma segunda proteção, não a única.
 *   - Carregue as duas células com carregador adequado (2S com
 *     balanceamento, ou cada célula separada).
 *   - NUNCA ligue mais de 12 V no VIN nem nada no pino AREF.
 *   - Teste o circuito de corte antes com fonte regulável/multímetro.
 *   - Ligado só por USB (no PC), o divisor lê ~0 V: o código entende
 *     "sem bateria" e NÃO desliga. Para testes, mantenha o USB e
 *     pode deixar MONITORAR_BATERIA = true.
 *
 * Ligações dos sensores (todos):
 *   VCC -> 5V | GND -> GND | SCL -> A5 | SDA -> A4
 * XSHUT: Frontal -> D3 (0x30) | Esquerdo -> D4 (0x31) | Direito -> D5 (0x32)
 *
 * Ligações do DFPlayer Mini:
 *   VCC -> 5V | GND -> GND
 *   TX  -> D10 | RX -> D11 (resistor 1 kΩ)
 *   SPK_1 / SPK_2 -> alto-falante
 *   Capacitor 470 uF - 1000 uF entre 5V e GND perto do DFPlayer.
 *
 * Potenciômetro (volume):
 *   Lateral -> GND | Central -> A0 | Lateral -> 5V
 *
 * Resumo dos pinos do Nano:
 *   D3/D4/D5 XSHUT | D6 trava de energia | D10/D11 DFPlayer
 *   D13 LED | A0 volume | A1 bateria | A4/A5 I2C
 *
 * SD (FAT32), pasta /MP3:
 *   0001 Obstáculo à frente | 0002 à esquerda | 0003 à direita
 *   0004 Sistema iniciado   | 0005 Caminho bloqueado
 *   0006 Esquerda e frente  | 0007 Direita e frente
 *   0008 Esquerda e direita
 *   0009 Bateria em nível crítico, desligando (NOVO)
 *
 * O QUE MUDOU NESTA VERSÃO (v8):
 *   - Mede a tensão das duas células a cada 1 s (A1).
 *   - Abaixo de LIMITE_CRITICO_MV por 5 leituras seguidas: toca o
 *     áudio 0009, espera terminar e corta a energia (D6 em LOW).
 *   - Se a bateria já estiver crítica ao ligar, avisa e desliga.
 *
 * CÓDIGOS DO LED (D13):
 *   Aceso fixo por 1 s ........ sistema iniciou
 *   1 piscada rápida repetida . nenhum sensor encontrado (tentando)
 *   2 piscadas rápidas ........ DFPlayer sem resposta (sem áudio)
 *   3 piscadas repetidas ...... bateria crítica e o corte não
 *                               desligou (botão preso ou falha no
 *                               circuito de corte): desligue a chave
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
const uint8_t VOLUME_MINIMO = 3;
const uint8_t VOLUME_MAXIMO = 30;

// Troque para true se girar para a direita diminuir o volume.
const bool VOLUME_INVERTIDO = false;

// Com que frequência o potenciômetro é lido (ms).
const unsigned long INTERVALO_POT_MS = 100;

// Zona morta (ADC 0-1023) para o volume não "tremer".
const uint16_t HISTERESE_ADC = 12;

// ============================================================
// BATERIA E CORTE DE ENERGIA
// ============================================================

// D6 segura o interruptor eletrônico (Q1) ligado.
const uint8_t PINO_ENERGIA = 6;

// A1 lê a bateria pelo divisor de tensão.
const uint8_t PINO_BATERIA = A1;

// false = ignora a bateria (útil para testes sem o circuito de corte).
const bool MONITORAR_BATERIA = true;

// Divisor: VIN --R_SUPERIOR-- A1 --R_INFERIOR-- GND.
const uint32_t R_SUPERIOR_OHM = 100000UL;
const uint32_t R_INFERIOR_OHM = 10000UL;

// Referência interna do ATmega328P (~1,1 V; varia de 1,0 a 1,2 V
// entre chips). Para precisão: meça a bateria com um multímetro,
// compare com o valor do código (DEBUG_SERIAL) e ajuste este número
// proporcionalmente.
const uint16_t REF_INTERNA_MV = 1100;

// Tensão das duas células em série considerada CRÍTICA.
// 6400 mV = 3,2 V por célula (margem acima de 3,0 V).
// O regulador do Nano precisa de ~6,2 V ou mais no VIN, então não
// use um valor menor que ~6000.
const uint16_t LIMITE_CRITICO_MV = 6400;

// Abaixo disto, entende-se que não há bateria no VIN (ex.: alimentado
// só pelo USB) e o corte NÃO é acionado.
const uint16_t LIMITE_SEM_BATERIA_MV = 3000;

// Leitura a cada 1 s; precisa de 5 leituras críticas seguidas para
// desligar (evita desligar por queda momentânea quando o áudio toca).
const unsigned long INTERVALO_BATERIA_MS = 1000;
const uint8_t CONFIRMACOES_BATERIA = 5;

// Tempo de espera para o áudio 0009 terminar antes de cortar a
// energia. Ajuste conforme a duração do seu arquivo.
const unsigned long TEMPO_AUDIO_BATERIA_MS = 5000;

// O aviso crítico toca com pelo menos este volume, mesmo que o
// potenciômetro esteja baixo.
const uint8_t VOLUME_AVISO_BATERIA = 20;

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
const uint8_t AUDIO_ESQ_DIR    = 8;
const uint8_t AUDIO_BATERIA_CRITICA = 9;  // NOVO

const uint8_t AUDIOS_SENSORES[TOTAL_SENSORES] = {
  AUDIO_FRONTAL, AUDIO_ESQUERDO, AUDIO_DIREITO
};

const int8_t ALERTA_BLOQUEIO   = TOTAL_SENSORES;
const int8_t ALERTA_ESQ_FRENTE = TOTAL_SENSORES + 1;
const int8_t ALERTA_DIR_FRENTE = TOTAL_SENSORES + 2;
const int8_t ALERTA_ESQ_DIR    = TOTAL_SENSORES + 3;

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
uint16_t adcFiltrado = 0;
uint16_t adcUltimoAplicado = 0;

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
// Usa a referência padrão (5 V), pois o potenciômetro é ligado
// entre 5V e GND.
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

// Atualiza o volume em tempo real (lê a cada INTERVALO_POT_MS).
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
// BATERIA E CORTE DE ENERGIA
// ============================================================

// Lê a tensão da bateria em mV (média de 8 amostras).
// Usa a referência interna de 1,1 V e depois volta para a padrão,
// porque o potenciômetro precisa da referência de 5 V.
uint16_t lerBateriaMv() {
  analogReference(INTERNAL);
  delay(5);
  analogRead(PINO_BATERIA);  // descarta a primeira leitura

  uint32_t soma = 0;

  for (uint8_t i = 0; i < 8; i++) {
    soma += analogRead(PINO_BATERIA);
    delay(2);
  }

  analogReference(DEFAULT);
  delay(5);
  analogRead(PINO_POT);  // descarta a primeira leitura após trocar

  uint32_t adc = soma / 8;

  // Relação do divisor (11 para 100k + 10k).
  uint32_t fator = (R_SUPERIOR_OHM + R_INFERIOR_OHM) / R_INFERIOR_OHM;

  return (uint16_t)((adc * REF_INTERNA_MV * fator) / 1023UL);
}

// Toca o aviso, espera terminar e corta a energia. Não retorna.
void desligarPorBateria() {
  LOGLN(F("BATERIA CRITICA: desligando."));

  if (dfPlayerAtivo) {
    uint8_t volumeAviso = (volumeAtual > VOLUME_AVISO_BATERIA)
                            ? volumeAtual
                            : VOLUME_AVISO_BATERIA;
    dfPlayer.volume(volumeAviso);
  }

  tocarAudio(AUDIO_BATERIA_CRITICA);

  // Espera o áudio terminar (alimentando o watchdog).
  unsigned long inicio = millis();

  while (millis() - inicio < TEMPO_AUDIO_BATERIA_MS) {
    wdt_reset();
    delay(50);
  }

  // Desliga os sensores e solta a trava: Q1 corta a energia.
  desligarTodosSensores();
  digitalWrite(PINO_ENERGIA, LOW);

  // Se chegou aqui ainda ligado (botão preso, USB conectado ou falha
  // no circuito de corte), fica parado piscando 3 vezes, sem consumir
  // com sensores nem áudio.
  while (true) {
    piscarLed(3);
    delay(1000);
    wdt_reset();
  }
}

// Confere a bateria a cada INTERVALO_BATERIA_MS.
void verificarBateria() {
  if (!MONITORAR_BATERIA) {
    return;
  }

  static unsigned long ultimaLeitura = 0;
  static uint8_t criticasSeguidas = 0;

  unsigned long agora = millis();

  if (agora - ultimaLeitura < INTERVALO_BATERIA_MS) {
    return;
  }

  ultimaLeitura = agora;

  uint16_t mv = lerBateriaMv();

  LOG(F("Bateria: "));
  LOG(mv);
  LOGLN(F(" mV"));

  if (mv >= LIMITE_SEM_BATERIA_MV && mv < LIMITE_CRITICO_MV) {
    criticasSeguidas++;

    if (criticasSeguidas >= CONFIRMACOES_BATERIA) {
      desligarPorBateria();
    }
  } else {
    criticasSeguidas = 0;
  }
}

// Confere a bateria uma vez ao ligar. Se já estiver crítica,
// avisa e desliga, protegendo as células.
void verificarBateriaNaPartida() {
  if (!MONITORAR_BATERIA) {
    return;
  }

  uint16_t mv = lerBateriaMv();

  LOG(F("Bateria na partida: "));
  LOG(mv);
  LOGLN(F(" mV"));

  if (mv >= LIMITE_SEM_BATERIA_MV && mv < LIMITE_CRITICO_MV) {
    desligarPorBateria();
  }
}

// ============================================================
// SETUP
// ============================================================

void setup() {
  // Garante que o watchdog de uma reinicialização anterior não
  // fique reiniciando em loop durante o setup.
  wdt_disable();

  // PRIMEIRA COISA: trava a energia ligada (soltar o botão é seguro).
  pinMode(PINO_ENERGIA, OUTPUT);
  digitalWrite(PINO_ENERGIA, HIGH);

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

  // Se a bateria já está crítica, avisa e desliga.
  verificarBateriaNaPartida();

  desligarTodosSensores();
  uint8_t ativos = inicializarSensores();

  // Sem sensores: não trava. Pisca o LED e tenta de novo até achar.
  // (Continua vigiando a bateria para não esgotar as células.)
  while (ativos == 0) {
    LOGLN(F("ERRO: nenhum VL53L0X inicializado. Tentando de novo..."));
    piscarLed(1);
    delay(1500);
    verificarBateria();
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
  wdt_enable(WDTO_8S);
}

// ============================================================
// LOOP
// ============================================================

void loop() {
  wdt_reset();

  verificarBateria();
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
  bool esqDir    = (comObstaculo == 2 && obstaculo[1] && obstaculo[2]);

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
