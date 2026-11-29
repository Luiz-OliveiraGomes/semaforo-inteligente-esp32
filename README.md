# Semáforo inteligente com ESP32

Protótipo acadêmico de um **sistema de semáforo inteligente em vias escolares com fluxo adaptativo**, desenvolvido em **C++ na Arduino IDE**, para a placa **ESP32 Dev Module**.

O firmware controla duas vias de veículos e duas travessias de pedestres. Dois sensores de distância VL53L0X ajustam a duração do verde, e um relógio DS1302 identifica os horários escolares. A comunicação Wi-Fi permite enviar informações para um backend HTTP.

O código foi transcrito do **Apêndice A, páginas 30 a 46, do relatório final de Fundamentos de Circuitos e Sistemas Controlados (FCSC), ECT/UFRN, 2026**. A lógica e a pinagem do protótipo foram preservadas. Trata-se de uma maquete acadêmica, sem validação para controle de trânsito real.

## Funcionalidades

- Alternância entre verde e amarelo das duas vias, mantendo a via oposta no vermelho.
- Solicitações de travessia por botões, com registro por interrupções.
- Travessia de pedestres com os dois semáforos de veículos no vermelho.
- Buzzer de 1 kHz durante o primeiro segundo da travessia solicitada.
- Dois sensores ToF VL53L0X compartilhando o barramento I²C, com endereços individuais configurados por XSHUT.
- Modo escolar com relógio RTC DS1302 e prioridade para pedidos de pedestres.
- Monitoramento pelo Serial Monitor a 115200 baud.
- Envio opcional de estados e leituras por HTTP POST, com intervalo configurado de 500 ms.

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
