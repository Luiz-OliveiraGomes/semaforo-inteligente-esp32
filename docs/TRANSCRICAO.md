# Origem e ajustes da publicação

O firmware foi recuperado das páginas 30 a 46 do Apêndice A do relatório final FCSC (2026), intitulado **Construção de sistema de semáforo inteligente em vias escolares com fluxo adaptativo**.

## Ajustes realizados

1. Código reunido em um sketch `.ino`, na pasta de mesmo nome, para abertura na Arduino IDE com placa ESP32 Dev Module.
2. Quebras de página e de linhas do PDF recompostas, preservando instruções, comentários, pinagem e parâmetros.
3. Nome e senha de Wi-Fi e endereço do backend removidos do sketch público. A configuração pessoal fica em `config.h`, ignorado pelo Git; `config.example.h` permite abrir e compilar sem credenciais.
4. Conexão e envio ignorados quando os respectivos campos estão vazios. Assim, a configuração de exemplo não faz tentativas de acesso à rede nem envia dados ao serviço original.
5. Declaração explícita de `iniciarTravessia(EstadoSemaforo)` incluída depois do enum, evitando depender da geração automática de protótipos para um tipo definido no sketch.

## Comportamentos do relatório mantidos

- A máquina de estados mantém cinco estados e não implementa um intervalo independente de todos os sinais vermelhos entre as fases.
- Há leituras de sensores e requisições HTTP síncronas. O controle usa `millis()`, mas o programa completo não é estritamente não bloqueante; o intervalo de 500 ms é uma condição para tentativa de envio, não uma garantia de frequência em condições de rede lenta.
- As interrupções registram pedidos diretamente. O tratamento adicional por leitura contém um intervalo de 250 ms, mas não elimina sozinho os efeitos de repiques capturados pelas interrupções.
- A leitura retorna 100 cm se o sensor não tiver iniciado ou se `RangeStatus` for 4, conservando o comportamento de fallback original.
- O campo JSON chamado `filaMetros` recebe a distância em centímetros sem conversão.
- O firmware conserva `setInsecure()` no cliente HTTPS do protótipo. Não há chaves, certificados privados ou senhas reais neste repositório.
- A flag `rtcOk` e o ajuste pela hora da compilação seguem o código do relatório; não equivalem a uma detecção completa de falhas físicas do RTC.

Esses pontos estão documentados para diferenciar a publicação do código acadêmico de um redesenvolvimento do controlador.

O PDF completo não foi incluído porque contém configuração de rede pessoal. A publicação mantém os nomes dos autores e do orientador indicados na capa do trabalho.
