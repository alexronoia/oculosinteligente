/*
 * ============================================================
 * PROJETO: ÓCULOS INTELIGENTE (versão v10 - BATERIA DE 4,3 V NO PINO 5V)
 * ============================================================
 * Hardware (igual à v9, exceto a alimentação):
 *   - Arduino Nano
 *   - 3x sensores VL53L0X (GY-530 / V2)
 *   - 1x DFPlayer Mini + cartão microSD + alto-falante/fone
 *   - 1x potenciômetro 10 kΩ linear (volume) em A0
 *   - Bateria de 2 células em SÉRIE: 4,3 V cheia, ligada DIRETO no
 *     pino 5V do Nano (sem regulador e sem step-up)
 *   - Circuito de corte de energia (P-MOSFET + NPN + botão)
 *   - Divisor de tensão para medir a bateria em A1
 *
 * ------------------------------------------------------------
 * ALIMENTAÇÃO E CORTE DE ENERGIA (MUDOU NA v10)
 * ------------------------------------------------------------
 *   Bateria (+) --[chave geral]--+-- Fonte (S) de Q1
 *                                |
 *                               R1 100k
 *                                |
 *                       Gate (G) de Q1 --R2 10k-- Coletor de Q2
 *   Dreno (D) de Q1 --> pino 5V do Nano   (era o VIN na v8/v9)
 *   Botão liga (normalmente aberto): entre S e D de Q1
 *   Q2 (NPN, ex.: BC547 / 2N2222): emissor -> GND,
 *       base -> R3 1k -> D6, e C1 100 uF entre base e GND
 *       (mais R4 100k entre base e GND)
 *   Bateria (-) -> GND comum de todo o circuito
 *   Q1: P-MOSFET de nível lógico (IRLML6401 ou AO3401).
 *
 *  Tensão no gate: com R1 = 100k e R2 = 10k, o Vgs de Q1 fica em
 *  cerca de -3,9 V com a bateria cheia (4,3 V) e -3,5 V em 3,9 V,
 *  suficiente para esses MOSFETs. NÃO troque R2 por 47k (sugestão
 *  da v9, que valia para 8,4 V): com 4,3 V o Vgs cairia para -2,9 V
 *  e o Q1 conduziria mal.
 *
 *  Ligar: aperte o botão por ~3 s. O código põe D6 em HIGH, Q2
 *  liga, Q1 conduz e você pode soltar o botão.
 *  Desligar (bateria crítica): D6 em LOW, Q2 desliga, Q1 corta o 5V.
 *
 * MEDIÇÃO DA BATERIA:
 *   5V (depois de Q1) --R5 100k-- A1 --R6 10k-- GND
 *   + capacitor 100 nF entre A1 e GND.
 *
 * ATENÇÃO:
 *   - Use células com placa de proteção (PCM) ou um BMS 2S. O corte
 *     por software é uma segunda proteção, não a única.
 *   - NUNCA ligue mais de 5,5 V no pino 5V nem nada no pino AREF.
 *   - NÃO conecte o USB com a chave geral ligada: o USB e a bateria
 *     dividem o pino 5V, e o diodo interno do Q1 deixaria o USB
 *     carregar as células sem controle. Para programar ou depurar,
 *     desligue a chave geral.
 *   - Com ~4,3 V o ATmega328P a 16 MHz fica no limite da faixa
 *     garantida (cerca de 3,8 V no mínimo). Por isso o corte crítico
 *     é 3900 mV e a faixa útil de carga é curta. Um step-up para 5 V
 *     aproveitaria toda a carga das células.
 *   - Watchdog: precisa do bootloader novo (Optiboot). Se o seu
 *     Nano é clone com bootloader antigo e ficar reiniciando sem
 *     parar, escolha em Ferramentas > Processador a opção
 *     "ATmega328P (Old Bootloader)" ou regrave o bootloader.
 *   - Ligado só por USB (chave geral desligada), o divisor lê ~4,8 V
 *     (tensão do USB): fica acima dos limites e NÃO desliga.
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
 *   0009 Bateria em nível crítico, desligando
 *   0010 Bateria fraca (NOVO, opcional)
 *   0011 Sensor com falha   (NOVO, opcional)
 *   Se 0010 e 0011 não existirem no cartão, nada toca nesses casos
 *   (o resto funciona normalmente).
 *
 * O QUE MUDOU NA v10:
 *   - Bateria de 4,3 V cheia ligada direto no pino 5V (sem VIN).
 *   - Limites ajustados: crítico 3900 mV, fraco 4050 mV e
 *     "sem bateria" 2500 mV.
 *   - Dreno de Q1 e divisor da bateria agora ficam no pino 5V.
 *
 * O QUE MUDOU NA v9:
 *   CORREÇÕES
 *   - Sensor reiniciado (nova tentativa) agora é reiniciado com o
 *     endereço padrão 0x29. Antes, depois de trocar o endereço, a
 *     biblioteca continuava falando no endereço antigo e a nova
 *     tentativa falhava sempre.
 *   - Sensor que para de responder durante o uso agora é detectado
 *     (antes aparecia como "sem obstáculo" para sempre), desligado
 *     e reiniciado automaticamente a cada 10 s.
 *   - Conversão do ADC usa 1024 (o correto), não 1023.
 *   - Tentativas de recuperação durante o uso fazem 1 tentativa só,
 *     para não deixar o sistema "surdo" por mais de 1 s.
 *   - Se o DFPlayer não existe, o desligamento por bateria não
 *     espera 5 s à toa.
 *   - O watchdog é desativado bem cedo (seção .init3), evitando
 *     reinício em loop após uma reinicialização por watchdog.
 *   MELHORIAS
 *   - Obstáculo só é confirmado após 2 leituras seguidas e só
 *     "libera" 10 cm além do limite (menos alertas falsos e
 *     menos vai-e-vem na borda dos 200 cm).
 *   - Aviso de bateria fraca (0010) antes do corte crítico.
 *   - Aviso de sensor com falha (0011), uma vez por ocorrência.
 *   - Modo de longo alcance opcional dos sensores.
 *   - Protótipos explícitos das funções (compila igual em qualquer
 *     versão da IDE).
 *
 * CÓDIGOS DO LED (D13):
 *   Aceso fixo por 1 s ........ sistema iniciou
 *   1 piscada rápida repetida . nenhum sensor encontrado (tentando)
 *   2 piscadas rápidas ........ DFPlayer sem resposta (sem áudio)
 *   3 piscadas repetidas ...... bateria crítica e o corte não
 *                               desligou: desligue a chave
 *   Pisca curto a cada 2 s .... funcionando (batimento)
 * ============================================================
 */

#include <Wire.h>
#include <VL53L0X.h>
#include <SoftwareSerial.h>
#include <DFRobotDFPlayerMini.h>
#include <avr/wdt.h>

// Desativa o watchdog logo na partida, antes do setup(). Sem isso,
// uma reinicialização causada pelo watchdog pode deixá-lo ativo com
// tempo curto e reiniciar a placa em loop.
void desativarWatchdogCedo(void) __attribute__((naked, used, section(".init3")));
void desativarWatchdogCedo(void) {
  MCUSR = 0;
  wdt_disable();
}

// ============================================================
// PROTÓTIPOS
// ============================================================

void piscarLed(uint8_t vezes);
void batimento();
uint16_t lerPotenciometro();
uint8_t adcParaVolume(uint16_t adc);
void lerVolumeInicial();
void atualizarVolume();
uint16_t lerBateriaMv();
void desligarPorBateria();
void verificarBateria();
void verificarBateriaNaPartida();
bool inicializarDFPlayer();
void tocarAudio(uint8_t numero);
bool gerenciarAlerta(int8_t id, uint8_t audio, uint8_t prioridade,
                     unsigned long repeticaoMs);
void tentarRecuperarFalhas();
void verificarAlertas();
void desligarSensor(uint8_t indice);
void ligarSensor(uint8_t indice);
void desligarTodosSensores();
void desativarSensor(uint8_t indice);
uint8_t inicializarSensores();
bool inicializarSensor(uint8_t indice, uint8_t tentativas);
void configurarAlcance(uint8_t indice);
bool enderecoResponde(uint8_t endereco);
void lerSensores();
uint16_t lerDistanciaCentimetros(uint8_t indice);
void exibirDistancias();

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

// Tentativas na partida; durante o uso é feita 1 só (não travar).
const uint8_t TENTATIVAS_INICIALIZACAO = 3;
const uint16_t DISTANCIA_MAXIMA_MM = 2000;
const unsigned long INTERVALO_EXIBICAO_MS = 200;

// Tempo entre novas tentativas de sensores que falharam (ms).
const unsigned long INTERVALO_RETENTATIVA_MS = 10000;

// Leituras seguidas com timeout (sensor mudo) para dar o sensor como
// falho. Cada timeout dura ~100 ms.
const uint8_t FALHAS_PARA_DESATIVAR = 5;

// true = sensores em modo de longo alcance (alcança 2 m com mais
// facilidade, porém mais sensível a luz forte e menos preciso).
// Teste na rua antes de adotar.
const bool MODO_LONGO_ALCANCE = false;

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

// Divisor: 5V --R_SUPERIOR-- A1 --R_INFERIOR-- GND.
const uint32_t R_SUPERIOR_OHM = 100000UL;
const uint32_t R_INFERIOR_OHM = 10000UL;
const uint32_t FATOR_DIVISOR = (R_SUPERIOR_OHM + R_INFERIOR_OHM) / R_INFERIOR_OHM;

// Referência interna do ATmega328P (~1,1 V; varia de 1,0 a 1,2 V
// entre chips). Para precisão: meça a bateria com um multímetro,
// compare com o valor do código (DEBUG_SERIAL) e ajuste este número
// proporcionalmente.
const uint16_t REF_INTERNA_MV = 1100;

// Tensão do pack considerada CRÍTICA (medida no pino 5V). Não use
// menos que ~3800: abaixo disso o ATmega328P a 16 MHz sai da faixa
// garantida pelo fabricante.
const uint16_t LIMITE_CRITICO_MV = 3900;

// Abaixo disto, a leitura não é de bateria (divisor sem tensão) e o
// corte NÃO é acionado.
const uint16_t LIMITE_SEM_BATERIA_MV = 2500;

// Aviso de bateria fraca (poucos minutos antes do corte).
const bool AVISAR_BATERIA_FRACA = true;
const uint16_t LIMITE_FRACO_MV = 4050;
const unsigned long INTERVALO_AVISO_FRACO_MS = 120000UL;  // repete a cada 2 min

// Leitura a cada 1 s; precisa de 5 leituras seguidas para agir
// (evita agir por queda momentânea quando o áudio toca).
const unsigned long INTERVALO_BATERIA_MS = 1000;
const uint8_t CONFIRMACOES_BATERIA = 5;

// Tempo de espera para o áudio 0009 terminar antes de cortar a
// energia. Ajuste conforme a duração do seu arquivo.
const unsigned long TEMPO_AUDIO_BATERIA_MS = 5000;

// O aviso crítico toca com pelo menos este volume.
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
const uint8_t AUDIO_BATERIA_CRITICA = 9;
const uint8_t AUDIO_BATERIA_FRACA   = 10;  // NOVO
const uint8_t AUDIO_SENSOR_FALHA    = 11;  // NOVO

// true = avisa por áudio quando algum sensor está fora do ar.
const bool AVISAR_FALHA_SENSOR = true;

const uint8_t AUDIOS_SENSORES[TOTAL_SENSORES] = {
  AUDIO_FRONTAL, AUDIO_ESQUERDO, AUDIO_DIREITO
};

const int8_t ALERTA_BLOQUEIO   = TOTAL_SENSORES;
const int8_t ALERTA_ESQ_FRENTE = TOTAL_SENSORES + 1;
const int8_t ALERTA_DIR_FRENTE = TOTAL_SENSORES + 2;
const int8_t ALERTA_ESQ_DIR    = TOTAL_SENSORES + 3;

const uint8_t MIN_SENSORES_BLOQUEIO = 3;
const uint16_t DISTANCIA_ALERTA_CM = 200;

// Obstáculo só vale após N leituras seguidas dentro do limite, e só
// deixa de valer quando passa de limite + histerese.
const uint8_t CONFIRMACOES_OBSTACULO = 2;
const uint16_t HISTERESE_ALERTA_CM = 10;

const unsigned long INTERVALO_MINIMO_AUDIO_MS = 1500;
const unsigned long INTERVALO_REPETICAO_MS = 1500;

// Prioridade dos alertas: quanto maior, mais importante. Um alerta de
// maior prioridade substitui um de menor prioridade que esteja no ar, e
// mensagens de diagnóstico/informação nunca falam sobre um obstáculo
// que já esteja sendo anunciado.
const uint8_t PRIORIDADE_INFO        = 0;  // inicialização do sistema
const uint8_t PRIORIDADE_DIAGNOSTICO = 1;  // bateria fraca, sensor com falha
const uint8_t PRIORIDADE_OBSTACULO   = 2;  // obstáculo (qualquer combinação)
const uint8_t PRIORIDADE_CRITICO     = 3;  // caminho bloqueado
const uint8_t PRIORIDADE_SISTEMA     = 4;  // bateria crítica (desligamento)

// IDs de alertas que não vêm dos sensores (os IDs de sensor são 0..2;
// bloqueio e combinações usam ALERTA_BLOQUEIO/ALERTA_* já definidos).
const int8_t ALERTA_ID_BATERIA_FRACA = -2;
const int8_t ALERTA_ID_SENSOR_FALHA  = -3;
const int8_t ALERTA_ID_INICIADO      = -4;

// Repetição enquanto a situação permanece ativa. Zero = não repete por
// conta própria; a repetição fica a cargo do temporizador de cada classe.
const unsigned long REPETICAO_OBSTACULO_MS   = 60000UL;  // 1 minuto
const unsigned long REPETICAO_CRITICO_MS     = 15000UL;  // 15 segundos

// ============================================================
// ESTADO
// ============================================================

VL53L0X sensores[TOTAL_SENSORES];
bool sensorAtivo[TOTAL_SENSORES] = { false, false, false };
uint16_t distanciaCm[TOTAL_SENSORES] = { 0, 0, 0 };
uint8_t falhasLeitura[TOTAL_SENSORES] = { 0, 0, 0 };
uint8_t contObstaculo[TOTAL_SENSORES] = { 0, 0, 0 };
bool obstaculoConfirmado[TOTAL_SENSORES] = { false, false, false };

SoftwareSerial serialDF(PINO_DF_RX, PINO_DF_TX);
DFRobotDFPlayerMini dfPlayer;
bool dfPlayerAtivo = false;

// Estado do gerenciador centralizado de alertas sonoros.
struct GerenciadorDeAlertas {
  int8_t id = -1;              // -1 = nenhuma situação de áudio ativa
  uint8_t prioridade = 0;      // prioridade do alerta no ar
  unsigned long instanteUltimoAudio = 0;
  unsigned long instanteUltimaRepeticao = 0;
};

GerenciadorDeAlertas alerta;
unsigned long instanteUltimaRetentativa = 0;
bool falhaSensorAvisada = false;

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

  // O ADC de 10 bits devolve Vin * 1024 / Vref.
  return (uint16_t)((adc * REF_INTERNA_MV * FATOR_DIVISOR) / 1024UL);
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

  // Espera o áudio terminar (alimentando o watchdog). Sem DFPlayer
  // não há o que esperar.
  unsigned long espera = dfPlayerAtivo ? TEMPO_AUDIO_BATERIA_MS : 300UL;
  unsigned long inicio = millis();

  while (millis() - inicio < espera) {
    wdt_reset();
    delay(50);
  }

  // Desliga os sensores e solta a trava: Q1 corta a energia.
  desligarTodosSensores();
  digitalWrite(PINO_ENERGIA, LOW);

  // Se chegou aqui ainda ligado (botão preso, USB conectado ou falha
  // no circuito de corte), fica parado piscando 3 vezes.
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
  static uint8_t fracasSeguidas = 0;
  static unsigned long instanteUltimoAvisoFraco = 0;
  static bool jaAvisouFraca = false;

  unsigned long agora = millis();

  if (agora - ultimaLeitura < INTERVALO_BATERIA_MS) {
    return;
  }

  ultimaLeitura = agora;

  uint16_t mv = lerBateriaMv();

  LOG(F("Bateria: "));
  LOG(mv);
  LOGLN(F(" mV"));

  // Crítica: desliga.
  if (mv >= LIMITE_SEM_BATERIA_MV && mv < LIMITE_CRITICO_MV) {
    criticasSeguidas++;

    if (criticasSeguidas >= CONFIRMACOES_BATERIA) {
      desligarPorBateria();
    }
  } else {
    criticasSeguidas = 0;
  }

  // Fraca (entre crítica e limite de aviso): avisa de tempos em
  // tempos, sem atrapalhar alertas de obstáculo.
  if (AVISAR_BATERIA_FRACA && mv >= LIMITE_CRITICO_MV && mv < LIMITE_FRACO_MV) {
    if (fracasSeguidas < CONFIRMACOES_BATERIA) {
      fracasSeguidas++;
    }

    bool podeAvisar = (fracasSeguidas >= CONFIRMACOES_BATERIA) && dfPlayerAtivo;

    if (podeAvisar &&
        (!jaAvisouFraca || agora - instanteUltimoAvisoFraco >= INTERVALO_AVISO_FRACO_MS)) {
      jaAvisouFraca = true;
      instanteUltimoAvisoFraco = agora;
      gerenciarAlerta(ALERTA_ID_BATERIA_FRACA, AUDIO_BATERIA_FRACA,
                      PRIORIDADE_DIAGNOSTICO, 0);
    }
  } else {
    fracasSeguidas = 0;
    jaAvisouFraca = false;  // permite avisar novamente na próxima ocorrência fraca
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

  // Lê o potenciômetro antes de iniciar o DFPlayer, para que o
  // áudio de início já toque no volume escolhido.
  lerVolumeInicial();

  inicializarDFPlayer();

  // Se a bateria já está crítica, avisa e desliga.
  verificarBateriaNaPartida();

  desligarTodosSensores();
  uint8_t ativos = inicializarSensores();

  // Sem sensores: avisa uma vez, não trava. Pisca o LED e tenta de
  // novo até achar. (Continua vigiando a bateria.)
  if (ativos == 0 && AVISAR_FALHA_SENSOR) {
    falhaSensorAvisada = true;
    gerenciarAlerta(ALERTA_ID_SENSOR_FALHA, AUDIO_SENSOR_FALHA,
                    PRIORIDADE_DIAGNOSTICO, 0);
  }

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
  alerta.instanteUltimoAudio = millis();

  LOG(F(">> Audio "));
  LOGLN(numero);

  if (dfPlayerAtivo) {
    dfPlayer.playMp3Folder(numero);
  }
}

// Gerenciador centralizado de alertas sonoros.
// Decide se um alerta deve tocar, repetir, ser adiado ou preemptado por
// outro de maior prioridade, sem bloquear o loop e sem repetir mensagens
// desnecessariamente.
bool gerenciarAlerta(int8_t id, uint8_t audio, uint8_t prioridade,
                     unsigned long repeticaoMs) {
  unsigned long agora = millis();

  // Espaçamento mínimo entre quaisquer dois áudios (evita rajada).
  if (agora - alerta.instanteUltimoAudio < INTERVALO_MINIMO_AUDIO_MS) {
    return false;
  }

  // Solicitacao de encerramento: id == -1 significa "nenhuma situacao de
  // audio ativa". IDs negativos (-2, -3, -4) sao alertas validos
  // (bateria fraca, falha de sensor, iniciado) e NAO devem ser confundidos
  // com o pedido de encerramento.
  if (id == -1) {
    if (alerta.id >= 0) {
      alerta.id = -1;
      alerta.prioridade = 0;
    }
    return false;
  }

  // Mesmo alerta ainda ativo: só repete se o intervalo de repetição passou.
  if (alerta.id == id) {
    if (repeticaoMs == 0 ||
        agora - alerta.instanteUltimaRepeticao < repeticaoMs) {
      return false;
    }
    alerta.instanteUltimaRepeticao = agora;
    alerta.instanteUltimoAudio = agora;
    tocarAudio(audio);
    return true;
  }

  // Alerta diferente: toca se não houver alerta ativo ou se a nova
  // prioridade for maior ou igual (atualiza o cenário ou preempta).
  if (alerta.id < 0 || prioridade >= alerta.prioridade) {
    alerta.id = id;
    alerta.prioridade = prioridade;
    alerta.instanteUltimoAudio = agora;
    alerta.instanteUltimaRepeticao = agora;
    tocarAudio(audio);
    return true;
  }

  // Prioridade menor que o alerta no ar: não interrompe o alerta importante.
  return false;
}

// ============================================================
// RECUPERAÇÃO AUTOMÁTICA (sem computador para ver os erros)
// - Sensor desativado: tenta de novo a cada 10 s (1 tentativa).
// - DFPlayer que falhou: tenta de novo a cada 10 s.
// - Se algum sensor continua fora, avisa por áudio uma vez.
// ============================================================

void tentarRecuperarFalhas() {
  unsigned long agora = millis();

  if (agora - instanteUltimaRetentativa < INTERVALO_RETENTATIVA_MS) {
    return;
  }

  instanteUltimaRetentativa = agora;

  // Só tenta se estiver tudo parado (sem alerta de audio ativo).
  if (alerta.id != -1) {
    return;
  }

  // Sensores desativados.
  bool todosAtivos = true;

  for (uint8_t i = 0; i < TOTAL_SENSORES; i++) {
    if (!sensorAtivo[i]) {
      LOG(F("Retentando sensor "));
      LOGLN(NOMES[i]);
      sensorAtivo[i] = inicializarSensor(i, 1);

      if (!sensorAtivo[i]) {
        todosAtivos = false;
      }
    }
  }

  // DFPlayer.
  bool dfRecuperado = false;

  if (!dfPlayerAtivo) {
    LOGLN(F("Retentando DFPlayer..."));
    if (inicializarDFPlayer()) {
      dfRecuperado = true;
      gerenciarAlerta(ALERTA_ID_INICIADO, AUDIO_INICIADO, PRIORIDADE_INFO, 0);
    }
  }

  // Aviso de falha de sensor (uma vez por ocorrência).
  if (todosAtivos) {
    falhaSensorAvisada = false;
  } else if (AVISAR_FALHA_SENSOR && dfPlayerAtivo && !dfRecuperado && !falhaSensorAvisada) {
    falhaSensorAvisada = true;
    gerenciarAlerta(ALERTA_ID_SENSOR_FALHA, AUDIO_SENSOR_FALHA,
                    PRIORIDADE_DIAGNOSTICO, 0);
  }
}

// ============================================================
// LÓGICA DE ALERTAS
// ============================================================

void verificarAlertas() {
  int8_t maisProximo = -1;
  uint16_t menorDistancia = 0xFFFF;

  uint8_t ativos = 0;
  uint8_t comObstaculo = 0;

  for (uint8_t i = 0; i < TOTAL_SENSORES; i++) {
    if (!sensorAtivo[i]) {
      contObstaculo[i] = 0;
      obstaculoConfirmado[i] = false;
      continue;
    }

    ativos++;

    // Quem já está em alerta só "libera" além do limite + histerese.
    uint16_t limite = DISTANCIA_ALERTA_CM;

    if (obstaculoConfirmado[i]) {
      limite += HISTERESE_ALERTA_CM;
    }

    bool perto = (distanciaCm[i] != 0 && distanciaCm[i] <= limite);

    if (perto) {
      if (contObstaculo[i] < CONFIRMACOES_OBSTACULO) {
        contObstaculo[i]++;
      }
    } else {
      contObstaculo[i] = 0;
    }

    obstaculoConfirmado[i] = (contObstaculo[i] >= CONFIRMACOES_OBSTACULO);

    if (obstaculoConfirmado[i]) {
      comObstaculo++;

      if (distanciaCm[i] < menorDistancia) {
        menorDistancia = distanciaCm[i];
        maisProximo = i;
      }
    }
  }

  if (maisProximo < 0) {
    // Nenhum obstáculo confirmado: encerra qualquer alerta sonoro ativo.
    gerenciarAlerta(-1, 0, 0, 0);
    return;
  }

  bool bloqueado = (ativos >= MIN_SENSORES_BLOQUEIO && comObstaculo == ativos);
  bool esqFrente = (comObstaculo == 2 && obstaculoConfirmado[0] && obstaculoConfirmado[1]);
  bool dirFrente = (comObstaculo == 2 && obstaculoConfirmado[0] && obstaculoConfirmado[2]);
  bool esqDir    = (comObstaculo == 2 && obstaculoConfirmado[1] && obstaculoConfirmado[2]);

  int8_t alertaAtual;
  uint8_t audioAtual;
  uint8_t prioridadeAtual;
  unsigned long repeticaoAtual = 0;

  if (bloqueado) {
    alertaAtual = ALERTA_BLOQUEIO;
    audioAtual = AUDIO_BLOQUEIO;
    prioridadeAtual = PRIORIDADE_CRITICO;
    repeticaoAtual = REPETICAO_CRITICO_MS;
  } else if (esqFrente) {
    alertaAtual = ALERTA_ESQ_FRENTE;
    audioAtual = AUDIO_ESQ_FRENTE;
    prioridadeAtual = PRIORIDADE_OBSTACULO;
    repeticaoAtual = REPETICAO_OBSTACULO_MS;
  } else if (dirFrente) {
    alertaAtual = ALERTA_DIR_FRENTE;
    audioAtual = AUDIO_DIR_FRENTE;
    prioridadeAtual = PRIORIDADE_OBSTACULO;
    repeticaoAtual = REPETICAO_OBSTACULO_MS;
  } else if (esqDir) {
    alertaAtual = ALERTA_ESQ_DIR;
    audioAtual = AUDIO_ESQ_DIR;
    prioridadeAtual = PRIORIDADE_OBSTACULO;
    repeticaoAtual = REPETICAO_OBSTACULO_MS;
  } else {
    alertaAtual = maisProximo;
    audioAtual = AUDIOS_SENSORES[maisProximo];
    prioridadeAtual = PRIORIDADE_OBSTACULO;
    repeticaoAtual = REPETICAO_OBSTACULO_MS;
  }

  // Entrega ao gerenciador centralizado, que decide tocar, repetir,
  // adiar ou preemptar com base na prioridade e no estado atual.
  gerenciarAlerta(alertaAtual, audioAtual, prioridadeAtual, repeticaoAtual);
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

// Dá um sensor como fora do ar: desliga o XSHUT para que a
// próxima tentativa o reinicie do zero.
void desativarSensor(uint8_t indice) {
  LOG(F("Sensor "));
  LOG(NOMES[indice]);
  LOGLN(F(" parou de responder: desativado."));

  sensorAtivo[indice] = false;
  distanciaCm[indice] = 0;
  falhasLeitura[indice] = 0;
  contObstaculo[indice] = 0;
  obstaculoConfirmado[indice] = false;
  desligarSensor(indice);
}

// ============================================================
// INICIALIZAÇÃO DOS SENSORES
// ============================================================

uint8_t inicializarSensores() {
  uint8_t ativos = 0;

  for (uint8_t i = 0; i < TOTAL_SENSORES; i++) {
    sensorAtivo[i] = inicializarSensor(i, TENTATIVAS_INICIALIZACAO);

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

// Modo de longo alcance (opcional). Precisa ser aplicado antes do
// startContinuous().
void configurarAlcance(uint8_t indice) {
  if (!MODO_LONGO_ALCANCE) {
    return;
  }

  sensores[indice].setSignalRateLimit(0.1);
  sensores[indice].setVcselPulsePeriod(VL53L0X::VcselPeriodPreRange, 18);
  sensores[indice].setVcselPulsePeriod(VL53L0X::VcselPeriodFinalRange, 14);
}

bool inicializarSensor(uint8_t indice, uint8_t tentativas) {
  for (uint8_t tentativa = 1; tentativa <= tentativas; tentativa++) {
    wdt_reset();

    // Reinicia o chip pelo XSHUT: ele volta ao endereço padrão 0x29.
    desligarSensor(indice);
    delay(10);
    ligarSensor(indice);
    delay(50);

    // Objeto novo = a biblioteca volta a falar no endereço 0x29.
    // (Sem isso, depois de um setAddress() ela continuaria usando
    // o endereço antigo e o init() falharia.)
    sensores[indice] = VL53L0X();
    sensores[indice].setTimeout(100);

    if (sensores[indice].init()) {
      sensores[indice].setAddress(ENDERECOS[indice]);
      delay(10);

      if (enderecoResponde(ENDERECOS[indice])) {
        configurarAlcance(indice);
        sensores[indice].startContinuous();
        falhasLeitura[indice] = 0;
        return true;
      }

      LOG(F("Sensor "));
      LOG(NOMES[indice]);
      LOGLN(F(": não respondeu no novo endereço."));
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

// Devolve a distância em cm (0 = sem leitura / fora de alcance).
// Timeouts seguidos significam sensor mudo: desativa para que a
// recuperação automática o reinicie.
uint16_t lerDistanciaCentimetros(uint8_t indice) {
  uint16_t distanciaMm = sensores[indice].readRangeContinuousMillimeters();

  if (sensores[indice].timeoutOccurred()) {
    falhasLeitura[indice]++;

    if (falhasLeitura[indice] >= FALHAS_PARA_DESATIVAR) {
      desativarSensor(indice);
    }

    return 0;
  }

  falhasLeitura[indice] = 0;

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
