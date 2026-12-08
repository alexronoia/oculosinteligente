# v2 — Inicialização robusta dos sensores

**Projeto:** Óculos Inteligente de Navegação Assistiva

Organiza os sensores em vetores e tenta inicializar cada um individualmente, permitindo que o sistema continue com os sensores que iniciarem.

## Funcionalidades registradas

- Organização dos sensores em vetores.
- Até três tentativas de inicialização por sensor.
- Continua funcionando com os sensores que inicializarem.
- Apresenta os dados somente no Monitor Serial; não possui buzzer nem voz.

## Como utilizar esta versão

1. Abra o sketch da v2 na Arduino IDE.
2. Confira as ligações dos sensores e os pinos XSHUT definidos no código.
3. Instale a biblioteca VL53L0X da Pololu; selecione Arduino Nano e a porta correta.
4. Compile e grave o firmware.
5. Abra o Monitor Serial e verifique quais sensores inicializaram e as distâncias informadas.
6. Observe se os sensores funcionais continuam fornecendo leituras quando outro não inicializa.

## Observações e cuidados

Alimentação não informada no documento geral. Não há buzzer nem DFPlayer Mini.

## Configuração comum dos sensores

O documento geral informa a seguinte configuração para as versões:

| Elemento | Configuração documentada |
|---|---|
| Microcontrolador | Arduino Nano |
| Sensores | 3 × VL53L0X |
| Posições | Frontal, esquerda e direita |
| Biblioteca | VL53L0X da Pololu |
| Pinos XSHUT | D3, D4 e D5 |
| Endereços I²C | 0x30, 0x31 e 0x32 |

Confirme no código-fonte qual sensor corresponde a cada pino/endereço. Não presuma a ordem sem verificar a implementação.

## Requisitos gerais para compilar

- Arduino IDE.
- Placa Arduino Nano selecionada.
- Porta serial correspondente selecionada.
- Biblioteca VL53L0X da Pololu.
- Bibliotecas adicionais exigidas pelo código específico (por exemplo, biblioteca do DFPlayer Mini nas versões com áudio).

## Procedimento geral

1. Leia este README e confira os requisitos específicos da versão.
2. Abra o arquivo `.ino` correspondente a esta pasta.
3. Confira bibliotecas, placa, porta e ligações no código e no esquema elétrico.
4. Compile o firmware antes de gravá-lo.
5. Grave o firmware no Arduino Nano.
6. Execute testes em bancada ou ambiente controlado.
7. Registre resultados, falhas, medições e evidências na pasta de testes do repositório.

## Limites desta documentação

Este README foi elaborado a partir do documento geral de versões do projeto. Ele descreve as funcionalidades ali registradas, mas não substitui o código-fonte, o esquema elétrico nem o plano de testes. Quando um pino, limiar, biblioteca adicional, formato de áudio ou procedimento não estiver especificado na fonte, consulte os arquivos efetivamente utilizados naquela versão antes de montar ou energizar o circuito.
