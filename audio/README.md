# Sistema de Áudio – Óculos Inteligente

Este diretório contém os arquivos de áudio utilizados pelo sistema de orientação assistiva do projeto Óculos Inteligente de Navegação Assistiva Baseado em Sistema Especialista Embarcado.

Os arquivos são reproduzidos pelo módulo DFPlayer Mini, responsável pela emissão de mensagens sonoras que comunicam ao usuário as orientações geradas pelo sistema especialista.

## Organização dos arquivos

- `dfplayer/MP3/`: contém os arquivos de áudio em formato MP3, organizados conforme o padrão de reprodução do DFPlayer Mini.
- `README.md`: documentação e identificação das mensagens sonoras.

## Identificação das mensagens

| Arquivo | Mensagem | Finalidade |
|---|---|---|
| 0001.mp3 | Caminho livre | Indicar condição livre à frente |
| 0002.mp3 | Obstáculo à frente | Alertar sobre obstáculo frontal |
| 0003.mp3 | Atenção à esquerda | Orientar sobre obstáculo na região esquerda |
| 0004.mp3 | Atenção à direita | Orientar sobre obstáculo na região direita |
| 0005.mp3 | Pare | Comunicar condição de parada |

*As mensagens acima são exemplos de organização. A tabela deverá ser atualizada conforme os áudios efetivamente gravados e as regras implementadas no sistema especialista.*

## Integração com o hardware

Os arquivos são armazenados em um cartão microSD conectado ao DFPlayer Mini. O Arduino Nano realiza a comunicação com o módulo e solicita a reprodução do áudio correspondente à decisão produzida pelo sistema especialista.

## Padrão de nomenclatura

Os arquivos devem utilizar numeração sequencial de quatro dígitos, com extensão `.mp3`, respeitando a identificação utilizada pelo firmware.

Exemplo: `0001.mp3`, `0002.mp3`, `0003.mp3`.

## Observações

A correspondência entre os arquivos de áudio e as regras de decisão deve permanecer sincronizada com o código-fonte do firmware, garantindo que cada orientação reproduzida corresponda à condição identificada pelos sensores.
