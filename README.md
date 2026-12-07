# Óculos Inteligente de Navegação Assistiva

**Projeto:** Óculos Inteligente de Navegação Assistiva Baseado em Sistema Especialista Embarcado para Apoio à Mobilidade de Pessoas com Deficiência Visual

**Instituição executora:** Escola Técnica Estadual Governador Eduardo Campos — Espaço CRIA  
**Município:** São Bento do Una — Pernambuco, Brasil  
**Edital:** FACEPE nº 19/2026 — Programa de Apoio aos Espaços CRIA  
**Processo FACEPE:** ARC-0578-1.03/26  
**Coordenador geral:** Alex Rodrigues de Oliveira Noia  
**Professor auxiliar:** Dilermando Pereira Torres Neto  
**Repositório:** `alexronoia/oculosinteligente`

---

## 1. Sobre o projeto

Este repositório reúne o desenvolvimento de um protótipo de tecnologia assistiva vestível destinado a apoiar a percepção de obstáculos e a orientação espacial de pessoas com deficiência visual.

A solução integra sensores de distância, um microcontrolador e um sistema especialista embarcado baseado em regras. As informações captadas do ambiente são processadas pelo microcontrolador; em seguida, as regras de decisão selecionam uma orientação, que é comunicada ao usuário por meio de mensagens sonoras.

O projeto é desenvolvido no Espaço CRIA da Escola Técnica Estadual Governador Eduardo Campos, em São Bento do Una (PE), no âmbito do Edital FACEPE nº 19/2026.

> **Aviso importante:** este repositório documenta um protótipo experimental em desenvolvimento. O dispositivo não deve ser considerado equipamento de segurança certificado nem substituto da bengala longa, do cão-guia, de treinamento de orientação e mobilidade ou de outros recursos e serviços especializados. Os testes devem ocorrer em ambientes controlados e com supervisão adequada.

## 2. Objetivo geral

Desenvolver um protótipo funcional de óculos inteligente assistivo baseado em sistema especialista embarcado para apoio à mobilidade de pessoas com deficiência visual.

### Objetivos específicos

- Capacitar estudantes em programação de sistemas embarcados.
- Desenvolver competências em eletrônica aplicada.
- Aplicar conceitos de sistemas especialistas baseados em regras.
- Implementar percepção espacial com três sensores de distância.
- Desenvolver um algoritmo de tomada de decisão para navegação assistida.
- Implementar orientação por voz.
- Validar o protótipo em ambientes controlados.
- Produzir documentação técnica e material didático que apoiem a compreensão e a possível replicação educacional do projeto.

## 3. Como o sistema funciona

A arquitetura prevista possui três regiões de sensoriamento:

- **Frontal:** identifica obstáculos à frente do usuário.
- **Lateral esquerda:** identifica obstáculos na região esquerda.
- **Lateral direita:** identifica obstáculos na região direita.

O Arduino Nano recebe e processa as leituras dos sensores. O sistema especialista compara as condições detectadas com uma base de regras previamente definida e seleciona uma resposta. O módulo DFPlayer Mini reproduz o arquivo de áudio correspondente por meio de alto-falante.

### Fluxo funcional

```text
AMBIENTE
   │
   ├── Sensor VL53L0X esquerdo
   ├── Sensor VL53L0X frontal
   └── Sensor VL53L0X direito
             │
             ▼
        ARDUINO NANO
             │
             ▼
    AQUISIÇÃO E TRATAMENTO
       DAS DISTÂNCIAS
             │
             ▼
     SISTEMA ESPECIALISTA
       (regras e inferência)
             │
             ▼
      DECISÃO DIRECIONAL
             │
             ▼
        DFPLAYER MINI
             │
             ▼
       ALTO-FALANTE
             │
             ▼
       ORIENTAÇÃO SONORA
```

### Exemplos de regras previstas

As regras abaixo representam a lógica conceitual descrita na proposta. Os limiares de distância, prioridades e tratamento de situações simultâneas devem ser documentados junto à versão efetivamente implementada do firmware.

| Condição identificada | Resposta prevista |
|---|---|
| Frente livre | Seguir em frente |
| Obstáculo frontal e lado esquerdo livre | Recomendar esquerda |
| Obstáculo frontal e lado direito livre | Recomendar direita |
| Esquerda e direita bloqueadas | Recomendar parada |
| Obstáculo próximo | Emitir alerta sonoro |

As decisões finais devem respeitar as regras efetivamente aprovadas e registradas nos testes. O sistema fornece orientações de apoio; não realiza navegação autônoma.

## 4. Componentes e tecnologias

### Hardware previsto

| Componente | Função |
|---|---|
| Arduino Nano | Processamento e controle do sistema embarcado |
| 3 sensores VL53L0X | Medição de distância nas regiões frontal, esquerda e direita |
| Pinos XSHUT | Controle de inicialização dos sensores e configuração do barramento, conforme a implementação |
| DFPlayer Mini | Reprodução dos arquivos de áudio |
| Alto-falante de 3 W | Emissão das orientações sonoras |
| Estrutura vestível | Fixação dos sensores e componentes no protótipo |
| Circuito de alimentação | Fornecimento de energia aos módulos |

A montagem definitiva, os pinos utilizados, o circuito de alimentação e as ligações devem ser registrados nos diagramas disponibilizados em [`hardware/`](hardware/).

### Software e bibliotecas

O ambiente de desenvolvimento previsto é a **Arduino IDE**, com programação embarcada em C/C++.

Bibliotecas e recursos indicados no plano de testes:

- `Wire` — comunicação I²C.
- Biblioteca compatível com o sensor `VL53L0X`.
- `DFRobotDFPlayerMini` — comunicação com o DFPlayer Mini.
- `SoftwareSerial` — comunicação serial por software, quando utilizada.
- Monitor Serial da Arduino IDE — depuração e acompanhamento das leituras.

**Atenção:** a biblioteca específica do VL53L0X e suas versões devem ser registradas no código e na documentação de cada firmware. Não presuma compatibilidade entre bibliotecas diferentes sem validar a implementação.

## 5. Escopo e limites desta versão

### Incluído no escopo

- Aquisição de distâncias com sensores VL53L0X.
- Comunicação I²C e controle dos sensores.
- Processamento embarcado no Arduino Nano.
- Sistema especialista baseado em regras.
- Decisão direcional a partir das regiões monitoradas.
- Reprodução de mensagens de orientação por áudio.
- Integração entre hardware e software.
- Testes de funcionalidade, desempenho, estabilidade e validação em ambiente controlado.
- Documentação técnica, eletrônica e mecânica do protótipo.

### Fora do escopo desta versão

- Reconhecimento de objetos por câmera.
- Aprendizado de máquina (Machine Learning).
- TinyML ou inteligência artificial embarcada baseada em modelos treinados.
- Navegação autônoma.
- Substituição de dispositivos assistivos convencionais.

O termo **sistema especialista** é utilizado para descrever a tomada de decisão simbólica baseada em regras previamente definidas. Não se deve descrever esta versão como um sistema de visão computacional ou de aprendizado de máquina.

## 6. Organização do repositório

```text
oculosinteligente/
├── README.md
├── .gitignore
├── firmware/
│   ├── fase1-percepcao-frontal/
│   ├── fase2-percepcao-multissensorial/
│   ├── sistema-especialista/
│   └── integracao-audio/
├── hardware/
│   ├── esquemas-eletronicos/
│   └── lista-de-componentes/
├── modelagem-3d/
│   ├── arquivos-cad/
│   └── arquivos-stl/
├── documentacao/
│   ├── arquitetura/
│   ├── manuais/
│   └── relatorios/
├── testes-validacao/
│   ├── casos-de-teste/
│   ├── resultados/
│   ├── evidencias/
│   │   ├── fotografias/
│   │   ├── monitor-serial/
│   │   └── videos/
│   └── melhorias/
└── divulgacao/
    ├── apresentacoes/
    └── imagens/
```

### Orientação para publicação dos arquivos

- `firmware/`: códigos-fonte, separados por fase e funcionalidade. Cada versão deve indicar placa, bibliotecas e ligações necessárias.
- `hardware/`: diagramas elétricos, pinagem, lista de componentes e revisões do circuito.
- `modelagem-3d/`: arquivos CAD editáveis e arquivos STL destinados à impressão.
- `documentacao/`: arquitetura, instruções técnicas, manuais e relatórios.
- `testes-validacao/`: plano de testes, fichas, resultados, medições, falhas, correções e evidências.
- `divulgacao/`: materiais de apresentação institucional e científica autorizados para publicação.

Não publique senhas, tokens, credenciais, dados pessoais de participantes ou documentos administrativos que contenham informações pessoais ou bancárias.

## 7. Plano de desenvolvimento

O planejamento de desenvolvimento organiza as atividades de agosto a dezembro de 2026:

| Período | Etapa | Principais atividades e entregas |
|---|---|---|
| Agosto | Integração e nivelamento técnico | Formação da equipe, estudo do protótipo existente, configuração do ambiente e documentação inicial |
| Setembro | Percepção espacial | Integração dos três sensores, comunicação I²C, estrutura física e calibração |
| Outubro | Sistema especialista | Base de conhecimento, regras e motor de inferência |
| Novembro | Integração de áudio e validação | DFPlayer Mini, comandos de voz, testes integrados e ajustes de desempenho |
| Dezembro | Documentação e divulgação | Revisão do código, manuais, relatório final e apresentação pública |

O cronograma acima corresponde ao plano de desenvolvimento. O status real de cada atividade deve ser atualizado com registros e evidências, sem marcar entregas como concluídas antes de sua verificação.

## 8. Equipe e áreas de atuação

**Coordenação geral**
- Alex Rodrigues de Oliveira Noia — coordenação técnica e acompanhamento do projeto.

**Professor auxiliar**
- Dilermando Pereira Torres Neto — apoio à montagem eletrônica, integração dos componentes, testes e orientação dos estudantes.

**Frentes de trabalho dos estudantes bolsistas**
- Programação embarcada e sistema especialista.
- Eletrônica embarcada, sensores e montagem.
- Modelagem 3D, estrutura e ergonomia.
- Testes, documentação, validação e divulgação.

Os nomes dos estudantes e a correspondência com cada frente devem ser publicados após conferência da relação oficial vigente, evitando divergências entre versões dos planos de trabalho.

## 9. Testes e validação

A validação é incremental e contempla testes unitários, de integração, funcionais, de desempenho e de validação do protótipo.

Entre os itens previstos estão:

- Inicialização do Arduino Nano.
- Identificação dos dispositivos no barramento I²C.
- Leitura dos sensores VL53L0X.
- Controle dos pinos XSHUT.
- Inicialização e reprodução de áudio pelo DFPlayer Mini.
- Aplicação das regras do sistema especialista.
- Leitura independente dos três sensores.
- Correspondência entre decisão e mensagem sonora.
- Tempo de resposta entre detecção e início do áudio.
- Estabilidade, autonomia e teste vestível.

### Cenários de validação previstos

- Caminho livre.
- Obstáculo frontal.
- Lado esquerdo livre.
- Lado direito livre.
- Obstáculos nas três direções.
- Obstáculo na altura do sensor.

O plano preliminar também recomenda registrar repetições, medições, taxa de acerto, falhas, reinicializações, tempo de funcionamento e consumo de energia. Os números de repetições e critérios de aprovação devem ser tratados como parâmetros do protocolo de teste e não como resultados já alcançados.

**Segurança:** os testes de validação devem ser realizados em condições controladas. Qualquer atividade com participantes exige planejamento, supervisão, consentimento e cuidados institucionais adequados. Não conduza testes de deslocamento em vias públicas com base apenas nas orientações do protótipo.

## 10. Como contribuir com o projeto

A equipe deve utilizar o GitHub para registrar alterações e manter histórico técnico.

Fluxo recomendado:

1. Abra uma *Issue* descrevendo a tarefa, correção ou melhoria.
2. Crie uma branch específica para a atividade.
3. Faça alterações pequenas e identificáveis.
4. Registre no commit o que foi modificado.
5. Abra um *Pull Request* para revisão.
6. Vincule a alteração à Issue correspondente.
7. Atualize a documentação e os registros de teste quando a alteração modificar o comportamento do sistema.

### Padrão sugerido para mensagens de commit

```text
feat: adiciona leitura do sensor lateral esquerdo
fix: corrige inicialização do barramento I2C
docs: atualiza arquitetura do sistema
test: registra validação do sensor frontal
refactor: reorganiza regras do sistema especialista
```

Não envie código diretamente à branch `main` sem revisão, especialmente quando a alteração afetar leitura de sensores, alimentação, decisões direcionais ou mensagens de alerta.

## 11. Histórico de versões

As versões do firmware e da documentação devem ser identificadas por tags do Git, por exemplo:

- `v0.1.0` — estrutura inicial do firmware.
- `v0.2.0` — leitura multissensorial.
- `v0.3.0` — sistema especialista.
- `v0.4.0` — integração de áudio.
- `v1.0.0` — versão integrada submetida à validação final.

Os exemplos acima são uma convenção sugerida, não indicam que essas versões já tenham sido implementadas ou aprovadas.

## 12. Reconhecimento institucional e apoio

Projeto desenvolvido no âmbito do **Programa de Apoio aos Espaços CRIA**, Edital FACEPE nº 19/2026, com execução na Escola Técnica Estadual Governador Eduardo Campos — Espaço CRIA, em São Bento do Una, Pernambuco.

Toda publicação técnica ou científica decorrente do apoio deverá fazer referência expressa à **Fundação de Amparo à Ciência e Tecnologia do Estado de Pernambuco (FACEPE)**, observando as obrigações estabelecidas no Termo de Outorga.

**Processo FACEPE:** ARC-0578-1.03/26.

## 13. Licenciamento e uso

A licença do código, dos esquemas eletrônicos, dos modelos 3D e dos materiais documentais deverá ser definida e autorizada pela instituição e pelos responsáveis pelo projeto antes de conceder permissões amplas de reutilização, modificação ou redistribuição.

Até essa definição, a disponibilização pública do repositório não deve ser interpretada como concessão automática de uma licença aberta sobre todos os seus conteúdos.

---

## 14. Contato e informações

**Instituição:** Escola Técnica Estadual Governador Eduardo Campos  
**Ambiente de desenvolvimento:** Espaço CRIA  
**Município:** São Bento do Una — PE, Brasil  
**Coordenador:** Alex Rodrigues de Oliveira Noia  
**Currículo Lattes:** https://lattes.cnpq.br/5432375175179975

---

*Documento de apresentação do repositório. As informações sobre arquitetura, funcionalidades e resultados devem ser atualizadas à medida que o protótipo evoluir e os testes forem executados.*
