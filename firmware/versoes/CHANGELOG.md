# Histórico de Versões — Firmware

**Projeto:** Óculos Inteligente de Navegação Assistiva Baseado em Sistema Especialista Embarcado

**Microcontrolador:** Arduino Nano  
**Sensores:** 3 × VL53L0X  
**Módulo de áudio:** DFPlayer Mini  
**Biblioteca dos sensores:** VL53L0X (Pololu)

---

## 1. Objetivo

Este documento registra a evolução do firmware do projeto Óculos Inteligente, apresentando as funcionalidades implementadas, melhorias, correções e modificações realizadas ao longo das diferentes versões do software embarcado.

O histórico permite acompanhar a evolução técnica do protótipo, garantindo rastreabilidade das alterações e facilitando a manutenção, reprodução e validação do sistema.

## 2. Configuração técnica comum

As versões utilizam como base:

- Arduino Nano.
- Três sensores VL53L0X.
- Sensor frontal, sensor lateral esquerdo e sensor lateral direito.
- Comunicação I²C.
- Biblioteca VL53L0X da Pololu.
- Controle dos sensores pelos pinos XSHUT D3, D4 e D5.
- Endereços I²C configurados: 0x30, 0x31 e 0x32.

A partir da versão 3, foi incorporado o módulo DFPlayer Mini para reprodução das orientações sonoras.

## 3. Histórico de versões

### v1 — Leitura dos sensores e alerta por buzzer

**Principais funcionalidades:**
- Leitura dos três sensores VL53L0X.
- Exibição das distâncias no Monitor Serial.
- Utilização de buzzer conectado ao pino D8.
- Alerta sonoro baseado na distância do obstáculo frontal.
- Variação da frequência e velocidade dos alertas conforme a proximidade do obstáculo.

**Limitação identificada:**
- O sistema interrompe sua execução quando algum sensor não inicializa.

### v2 — Inicialização robusta dos sensores

**Principais melhorias:**
- Organização dos sensores em vetores.
- Tentativa de inicialização individual de cada sensor, com até três tentativas.
- Continuidade do funcionamento mesmo quando algum sensor não inicializa.
- Manutenção da apresentação das distâncias pelo Monitor Serial.

**Modificação:**
- Remoção do buzzer e dos alertas sonoros.

### v3 — Integração do DFPlayer Mini e orientação sonora

**Principais funcionalidades:**
- Integração do módulo DFPlayer Mini.
- Comunicação serial pelos pinos D10 e D11.
- Configuração inicial do volume em nível 20.
- Identificação do lado do obstáculo mais próximo, até 200 cm.
- Reprodução de mensagens sonoras correspondentes às condições detectadas.

**Arquivos de áudio:**
- 0001: Obstáculo frontal.
- 0002: Obstáculo à esquerda.
- 0003: Obstáculo à direita.
- 0004: Sistema iniciado.

### v4 — Identificação de caminho bloqueado

**Principais melhorias:**
- Identificação de obstáculos simultâneos nas três direções.
- Inclusão do áudio 0005: Caminho bloqueado.
- Implementação de intervalo mínimo de três segundos entre os áudios.

### v5 — Detecção combinada entre frente e laterais

**Principais funcionalidades:**
- Identificação de obstáculos combinados entre a região frontal e lateral.
- Inclusão do áudio 0006: Esquerda e frente.
- Inclusão do áudio 0007: Direita e frente.
- Ampliação das possibilidades de orientação sonora.

### v6 — Funcionamento autônomo e recuperação automática

**Principais melhorias:**
- Funcionamento independente do computador.
- Utilização do LED D13 para sinalização de funcionamento.
- Implementação de watchdog.
- Tentativas de recuperação dos sensores e do DFPlayer Mini quando apresentam falhas durante a inicialização.
- Desativação da comunicação pelo Monitor Serial.

**Alimentação descrita:**
- Power bank, alimentação pelo VIN (7,4 V ou 9 V) ou quatro pilhas AA.

### v7 — Controle de volume e alertas laterais combinados

**Principais funcionalidades:**
- Inclusão de potenciômetro conectado à entrada analógica A0.
- Controle de volume entre os níveis 3 e 30.
- Inclusão do áudio 0008: Esquerda e direita bloqueadas simultaneamente.
- Ampliação das possibilidades de sinalização de obstáculos.

### v8 — Monitoramento e proteção da bateria

**Principais melhorias:**
- Monitoramento da tensão da bateria pela entrada analógica A1.
- Controle da alimentação pelo pino D6.
- Implementação de desligamento por nível crítico de bateria.
- Inclusão do áudio 0009: Aviso de bateria em nível crítico.

**Alimentação descrita:**
- Duas células em série, com tensão de até 8,4 V, conectadas ao VIN.

### v9 — Recuperação dos sensores e alertas de bateria

**Principais melhorias:**
- Identificação de sensores que deixam de responder.
- Tentativas de reinicialização dos sensores com falha.
- Confirmação de obstáculos por meio de duas leituras consecutivas.
- Inclusão do áudio 0010: Bateria fraca.
- Inclusão do áudio 0011: Sensor com falha.
- Correções na leitura da bateria e na robustez do sistema.

### v10 — Adaptação da alimentação para 4,3 V

**Principais modificações:**
- Manutenção da lógica de funcionamento da versão 9.
- Adaptação do circuito para alimentação de 4,3 V diretamente no pino 5V do Arduino Nano.
- Ajuste dos limites de monitoramento da bateria.

**Parâmetros descritos:**
- Aviso de bateria fraca abaixo de 4,05 V.
- Desligamento abaixo de 3,90 V.

**Observação de segurança:**
A tensão aplicada ao pino 5V deve ser rigorosamente verificada antes da energização do Arduino Nano.

### v11 — Gerenciamento inteligente de alertas

**Principais melhorias:**
- Evolução da lógica de alertas da versão 10.
- Implementação de gerenciamento de prioridades na função `gerenciarAlerta`.
- Redução de mensagens sonoras repetitivas.
- Emissão de alertas considerando a aproximação dos obstáculos.
- Redução de alertas laterais repetitivos em corredores.

**Intervalos de repetição descritos:**
- Obstáculos: 60 segundos.
- Caminho bloqueado: 15 segundos.

**Objetivo da evolução:**
Melhorar a experiência de utilização, reduzindo alertas desnecessários e priorizando informações relevantes para a orientação assistiva.

---

## 4. Resumo da evolução funcional

| Versão | Evolução principal |
|---|---|
| v1 | Leitura dos sensores e buzzer |
| v2 | Inicialização robusta |
| v3 | Orientação por áudio |
| v4 | Caminho bloqueado |
| v5 | Detecção combinada |
| v6 | Funcionamento autônomo |
| v7 | Controle de volume |
| v8 | Monitoramento da bateria |
| v9 | Recuperação de falhas |
| v10 | Adaptação da alimentação |
| v11 | Gerenciamento inteligente de alertas |

## 5. Registro de alterações futuras

Novas modificações deverão ser registradas seguindo o padrão:

### v12 — [Nome da funcionalidade]

**Data:** DD/MM/AAAA

**Principais funcionalidades:**
- Descrever as funcionalidades adicionadas.

**Correções:**
- Descrever os problemas corrigidos.

**Melhorias:**
- Descrever os ajustes realizados.

**Arquivos modificados:**
- Identificar os arquivos alterados.

**Testes realizados:**
- Registrar os procedimentos e resultados obtidos.

**Responsável:**
- Nome do desenvolvedor.

---

*Este histórico deve ser atualizado sempre que uma nova versão do firmware for desenvolvida, corrigida ou modificada. As características descritas correspondem ao documento geral de versões do projeto e devem ser confrontadas com os respectivos códigos-fonte antes de serem tratadas como implementação validada.*
