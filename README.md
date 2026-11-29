# Semáforo inteligente com ESP32

**Controle adaptativo de tráfego e prioridade para pedestres em vias escolares.**

Projeto acadêmico desenvolvido em **C++ na Arduino IDE**, para a placa **ESP32 Dev Module**, na disciplina de Fundamentos de Circuitos e Sistemas Controlados da **ECT/UFRN**.

[Conheça o sistema](#como-o-sistema-funciona) · [Veja a simulação](#simulação-no-wokwi) · [Abra na Arduino IDE](#abrir-na-arduino-ide) · [Conheça a equipe](#equipe-e-contexto-acadêmico)

<p align="center">
  <img src="docs/imagens/maquete.jpg" alt="Foto da maquete construída pela equipe, com cruzamento, escola, faixas de pedestres e semáforos" width="520">
</p>

<p align="center"><em>Maquete construída pela equipe — Figura 5 do relatório, página 23.</em></p>

## A proposta

Próximo a uma escola, a demanda de veículos e pedestres muda ao longo do dia. Este protótipo explora uma forma de adaptar a duração do sinal verde a leituras de distância e de antecipar o atendimento de pedidos de travessia nos horários escolares.

O ESP32 controla duas vias e duas travessias. Os sensores **VL53L0X** fornecem as distâncias, o relógio **DS1302** identifica os períodos programados e as botoeiras registram os pedidos dos pedestres. O envio opcional por Wi-Fi permite acompanhar informações em um painel web.

O código está em [`SemaforoInteligenteESP32.ino`](SemaforoInteligenteESP32/SemaforoInteligenteESP32.ino), transcrito do **Apêndice A, páginas 30 a 46, do relatório final FCSC (2026)**. A lógica e a pinagem foram preservadas, com as adaptações da publicação descritas em [Transcrição e ajustes](docs/TRANSCRICAO.md). Trata-se de uma maquete acadêmica, sem validação para controle de trânsito real.

## Como o sistema funciona

| Parte do sistema | Papel no protótipo |
| --- | --- |
| **ESP32** | Executa a máquina de estados e aciona os sinais. |
| **Dois sensores ToF VL53L0X** | Medem distâncias e permitem alterar o tempo de verde de cada via. |
| **RTC DS1302** | Informa o horário para o modo escolar. |
| **Botões de pedestres** | Registram solicitações de travessia por interrupções. |
| **LEDs e buzzer** | Representam os semáforos de veículos e pedestres e o aviso sonoro. |
| **Wi-Fi e HTTP POST** | Enviam leituras e estados para um backend, quando configurado. |

![Diagrama de blocos com sensores e relógio ligados ao ESP32 e saídas para sinais, buzzer e sistema IoT](docs/imagens/diagrama-blocos.png)

*Arquitetura apresentada no relatório — Figura 4, página 16. O firmware publicado envia telemetria; o recebimento de comandos remotos aparece como possibilidade futura no código.*

O funcionamento alterna o verde entre as duas vias, passa pelo amarelo e atende solicitações de pedestres com os dois sinais de veículos no vermelho. A travessia dura cinco segundos, com buzzer de 1 kHz no primeiro segundo. No modo escolar, pedidos podem antecipar o encerramento do verde após o tempo mínimo configurado.

## Simulação no Wokwi

Antes da montagem física, a equipe utilizou uma simulação para analisar a alternância dos sinais, os pedidos de pedestres, o buzzer e a lógica temporal.

![Circuito da simulação no Wokwi com ESP32, LEDs, botões, sensores ultrassônicos, buzzer e módulo RTC](docs/imagens/simulacao-wokwi.png)

*Simulação apresentada no relatório — Figura 6, página 24.*

Na imagem do Wokwi, os sensores de distância são **ultrassônicos**, usados como substitutos para a análise da lógica, e o módulo RTC exibido é um **DS1307**. O firmware deste repositório corresponde à montagem física descrita no apêndice: **VL53L0X e DS1302**. Portanto, a imagem documenta a etapa de simulação e não é um esquema de ligação diretamente intercambiável com este sketch. O projeto executável do Wokwi não acompanha os arquivos.

## Monitoramento remoto

O relatório apresenta um painel para acompanhar os sinais, leituras das vias e pedidos de pedestres, além de indicar ausência de comunicação do módulo.

<p align="center">
  <img src="docs/imagens/painel-monitoramento.png" alt="Interface de monitoramento com estados das duas vias, solicitação de pedestres e aviso de ausência de resposta do módulo" width="740">
</p>

*Interface do projeto — Figura 1, página 12 do relatório.*

Este repositório contém o **firmware do ESP32**. O backend e a interface web exibidos acima são apresentados como parte do contexto do trabalho e não estão incluídos. A captura registra uma tela do relatório; não é uma consulta ao estado atual de um dispositivo.

## Sensores e travessia

As figuras a seguir ilustram os conceitos utilizados no trabalho. A foto da maquete e a captura da simulação estão nas seções anteriores.

<details>
<summary><strong>Ver a ilustração dos sensores de distância</strong></summary>

![Ilustração do relatório comparando a posição do sensor de distância em situações de menor e maior ocupação da via](docs/imagens/sensor-tof.png)

*Figura 2, página 14 do relatório. No código, a leitura é uma distância em centímetros: valores menores que 10 cm acrescentam tempo ao verde. Ela não representa uma contagem exata de veículos nem uma fila calibrada em metros.*

</details>

<details>
<summary><strong>Ver a ilustração da solicitação de travessia</strong></summary>

![Ilustração da solicitação pelo botão, da liberação do sinal de pedestres e do aviso sonoro](docs/imagens/travessia-pedestres.png)

*Figura 3, página 16 do relatório. O botão registra o pedido, e a máquina de estados aguarda a transição da fase de veículos antes de liberar a travessia solicitada.*

</details>

Todas as seis imagens foram extraídas do próprio relatório, sem gerar novas figuras. A atribuição indicada nele é **“Elaborado pelos autores (2026)”**. Os arquivos originais e a correspondência com figuras e páginas estão em [`docs/imagens/`](docs/imagens/) e no [registro de origem](docs/imagens/origem.json).

## Abrir na Arduino IDE

1. Baixe o repositório por **Code → Download ZIP** e extraia os arquivos.
2. Abra `SemaforoInteligenteESP32/SemaforoInteligenteESP32.ino` na Arduino IDE. Mantenha o arquivo dentro da pasta de mesmo nome.
3. No Gerenciador de Placas, instale **esp32 by Espressif Systems** e selecione **ESP32 Dev Module**, correspondente à placa do relatório. A configuração de compilação deste repositório usa o core **3.3.0**.
4. No Gerenciador de Bibliotecas, instale **Adafruit_VL53L0X** (1.2.5) e **Rtc by Makuna** (2.5.0), aceitando as dependências solicitadas. `ThreeWire.h` e `RtcDS1302.h` fazem parte da biblioteca Rtc by Makuna. `Wire`, `WiFi`, `HTTPClient` e `WiFiClientSecure` são fornecidas pelo core ESP32.
5. Selecione a porta da placa, clique em **Verificar** e depois em **Carregar**.
6. Abra o **Monitor Serial** a **115200 baud** para acompanhar sensores, relógio e estados.

Referências oficiais: [instalação do ESP32 na Arduino IDE](https://docs.espressif.com/projects/arduino-esp32/en/latest/installing.html), [Adafruit VL53L0X](https://github.com/adafruit/Adafruit_VL53L0X) e [Rtc by Makuna](https://github.com/Makuna/Rtc).

## Configurar Wi-Fi e envio de dados

O projeto abre e compila com a configuração de exemplo. Sem credenciais, o controle local continua funcionando e não há envio de telemetria.

Para usar a rede, copie `config.example.h` para **`config.h`**, na mesma pasta do `.ino`, e preencha:

```cpp
const char* SSID_WIFI = "NOME_DA_SUA_REDE";
const char* SENHA_WIFI = "SUA_SENHA";
const char* URL_API = "https://seu-backend.example/api/transito/atualizar";
```

O arquivo `config.h` é ignorado pelo Git. Deixe `URL_API` vazio para manter apenas a conexão Wi-Fi, sem enviar dados. O backend e a interface web mencionados no relatório não fazem parte deste repositório.

O caminho HTTPS do código original usa `client.setInsecure()`: há criptografia, mas o certificado do servidor não é verificado. Esse comportamento foi preservado para documentar o protótipo; a configuração de uma autoridade certificadora é uma melhoria futura.

## Ligações do protótipo

| Componente / sinal | GPIO do ESP32 |
| --- | --- |
| Veículos C1: verde / amarelo / vermelho | 27 / 26 / 25 |
| Veículos C2: verde / amarelo / vermelho | 13 / 12 / 14 |
| Pedestres P1: verde / vermelho | 33 / 32 |
| Pedestres P2: verde / vermelho | 15 / 2 |
| Botão P1 / botão P2 | 4 / 5 |
| Buzzer | 23 |
| I²C dos sensores: SDA / SCL | 21 / 22 |
| XSHUT do VL53L0X da via 1 / via 2 | 18 / 19 |
| RTC DS1302: CLK / DAT / RST | 16 / 17 / 3 |

Os botões usam `INPUT_PULLUP`: o acionamento liga o GPIO ao GND. Os sensores e o RTC estão indicados no relatório com alimentação em 3,3 V e terra comum. Os LEDs precisam de resistores limitadores adequados à montagem.

O RTC utiliza **GPIO 3 (RX0)**, compartilhado com a UART de programação, e o circuito também usa pinos de configuração de boot do ESP32. Caso a montagem interfira na gravação ou inicialização, confira essas conexões; a pinagem foi mantida como no relatório e não deve ser trocada apenas no código, sem alterar a montagem.

## Lógica de funcionamento

```mermaid
flowchart LR
    A[C1 verde / C2 vermelho] --> B[C1 amarelo / C2 vermelho]
    B -->|Sem pedido| C[C1 vermelho / C2 verde]
    B -->|Com pedido| P[Ambas as vias vermelhas / travessia solicitada]
    P -->|Após C1| C
    C --> D[C1 vermelho / C2 amarelo]
    D -->|Sem pedido| A
    D -->|Com pedido| P
    P -->|Após C2| A
```

O estado seguinte à travessia depende da via que estava aberta antes dela. Somente os grupos de pedestres que possuem pedidos registrados recebem verde.

### Tempos e distâncias

| Parâmetro | Valor no código |
| --- | --- |
| Verde básico dos veículos | 5 s |
| Acréscimo quando a distância medida é menor que 10 cm | 10 s |
| Redução do verde no modo escolar | 1 s |
| Amarelo | 2 s |
| Travessia de pedestres | 5 s |
| Verde mínimo antes de atender antecipadamente um pedido no modo escolar | 3 s |
| Buzzer durante a travessia | Primeiro segundo, a 1 kHz |
| Intervalo de tratamento de debounce por leitura | 250 ms |

O modo escolar do código é ativo das **06:30 às 06:59**, das **11:30 às 11:59** e das **17:00 às 17:30**, incluindo todos os segundos do minuto 17:30. Não há filtro de dia da semana. O RTC é ajustado para a data/hora da compilação quando sua leitura é inválida ou anterior à compilação.

As variáveis `filaC1` e `filaC2` representam **distâncias em centímetros**, não uma contagem exata de veículos nem o comprimento calibrado de uma fila. O controle verifica cada distância separadamente e alterna entre as vias; não escolhe diretamente a maior das duas filas.

### Formato do envio para o backend

```json
{
  "via1": { "filaMetros": 8, "estado": 1 },
  "via2": { "filaMetros": 100, "estado": 3 },
  "pedestresAguardando": false
}
```

Estados enviados: **1 = verde, 2 = amarelo, 3 = vermelho**. O nome `filaMetros` foi mantido por compatibilidade com o relatório, mas o valor enviado pelo firmware está em **centímetros**. O esquema de unidades precisa ser combinado com o backend antes de qualquer conversão.

## Organização dos arquivos

```text
SemaforoInteligenteESP32/
  SemaforoInteligenteESP32.ino   # Firmware para ESP32, aberto na Arduino IDE
  config.example.h             # Configuração pública sem credenciais
docs/
  TRANSCRICAO.md               # Origem, ajustes e limitações preservadas
  imagens/                     # Figuras originais extraídas do relatório
.github/workflows/
  compile.yml                  # Compilação para ESP32 no GitHub Actions
```

## Verificação

O fluxo de compilação usa Arduino CLI, core `esp32:esp32@3.3.0`, Adafruit_VL53L0X 1.2.5 e Rtc by Makuna 2.5.0. O resultado de cada compilação fica na aba **Actions**. Compilar não substitui testar o circuito, os sensores e o comportamento temporal no ESP32 físico.

## Equipe e contexto acadêmico

Projeto apresentado à disciplina **Fundamentos de Circuitos e Sistemas Controlados**, do Bacharelado em Ciências e Tecnologia da **ECT/UFRN**, em 2026.

Autores, conforme o relatório:

- Gabriela de Oliveira Honorato;
- Kimberly Souza;
- Liandra Kelly Patriota Campelo;
- Lucas Lacerda de Castro Ribeiro;
- [Luiz Felipe de Oliveira Gomes](https://github.com/Luiz-OliveiraGomes);
- Mayara Fernanda Neri dos Santos.

Orientação: **Alexandre Magnus Fernandes Guimarães**.

A publicação foi organizada por Luiz Felipe e mantém a autoria coletiva. Nenhuma licença de redistribuição adicional foi atribuída em nome dos demais autores.
