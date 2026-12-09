# Saneamento: controle de reservatório de água com PIC18F4550

**Projeto Final - Etapa 1 (E1), revisão após simulação e teste na placa**  
GCET1029 - Sistemas Microcontrolados - UFRB  
Missão 3 da Nova Indústria Brasil  
Autores: Antônio Francisco e Lincoln Meira de Santana  
Professor: Moisés A. Oliveira  
Cruz das Almas, 2026

> Esta revisão registra a arquitetura proposta, o comportamento do firmware e os resultados disponíveis após os testes. A apresentação do projeto documenta a simulação funcional e uma execução parcial na ACEPIC PRO V3. O autor confirmou que o oscilador usado na placa é de 8 MHz. Um ajuste para 20 MHz foi apenas teste.

## 1. Objetivo

Desenvolver um protótipo didático para controlar o nível de um reservatório usando o PIC18F4550. Um potenciômetro representa o sensor de nível e um relé representa o comando da bomba. LEDs, buzzer e uma saída serial informam o estado do sistema. O tema se relaciona à Missão 3 da Nova Indústria Brasil, no eixo de infraestrutura e saneamento. O protótipo ilustra a automação local que pode ajudar a reduzir desperdício por transbordamento e interrupções por falta de água. Não utiliza sensor de nível nem bomba reais.

## 2. Metodologia

O firmware usa registradores do PIC com o compilador XC8. Timer0 fornece um tick nominal de 10 ms. Sua interrupção e as entradas INT0–INT2 atualizam contadores e eventos; o laço principal realiza aquisição, controle da bomba, avaliação de alarmes, LCD quando habilitado e telemetria serial.

Foi utilizado um perfil de firmware para cada placa. A macro `BOARD_ACEPIC` seleciona o pino do relé e o pino RS do LCD. O código-fonte atual está em `firmware/multiplataforma/reservatorio.X/main.c`. O valor de `_XTAL_FREQ` deve ser 8 MHz para refletir a frequência confirmada da ACEPIC; o ajuste de 20 MHz foi somente experimental. Cada HEX deve ser associado ao perfil e à versão de fonte que o gerou antes de nova gravação.

## 3. Descrição do sistema

O ADC de 10 bits lê o potenciômetro em RA0/AN0. O firmware calcula a média de quatro conversões e converte o resultado para porcentagem e altura equivalente de 0 a 200 cm. Em AUTO, a bomba liga em nível ≤25% e desliga em ≥85%. O nível ≥95% força o desligamento em qualquer modo. Em MANUAL, S2 alterna a bomba abaixo de 95%, desde que não exista falha travada.

O sistema sinaliza nível crítico em ≤10%, transbordamento em ≥95% e falha quando a bomba permanece ligada por 5 s sem elevar o nível em pelo menos 2 pontos percentuais. A falha desliga e bloqueia a bomba até o reconhecimento por S3. A saída serial transmite nível, altura, modo, bomba e alarmes. Na configuração ACEPIC atualmente documentada, o LCD fica desabilitado e a serial é a interface de estado usada no computador.

## 4. Especificações e diferenças em relação à proposta

| Item | Proposta E1 original | Firmware e validação disponível |
|---|---|---|
| Clock | Cálculos de exemplo consideravam 20 MHz, a confirmar no kit | O usuário confirmou 8 MHz na placa; 20 MHz foi apenas teste. A fonte deve usar 8 MHz e os HEX correspondentes precisam ser recompilados/confirmados |
| Aquisição | ADC de 10 bits, média de quatro amostras, conversão em % e cm | Mantida no firmware. RA0/AN0, altura de referência de 200 cm |
| Controle AUTO | Liga ≤25%, desliga ≥85%, intervalo mínimo de 5 s entre partidas | Limiares 25%/85% mantidos; não há intervalo mínimo entre partidas |
| Controle MANUAL | S2 comanda a bomba, com corte automático em ≥85% | S2 comanda em MANUAL; o código força corte em ≥95%, não em 85% |
| Troca de modo | S1 alterna AUTO/MANUAL e desliga a bomba na transição | S1 alterna o modo sem desligar a bomba imediatamente |
| Reconhecimento de falha | S3 limpa falha e leva o sistema a MANUAL com bomba desligada | S3 reconhece/silencia e limpa a falha travada, mas não muda o modo. Em AUTO, a bomba pode voltar a ligar no próximo ciclo se o nível exigir |
| Falha da bomba | 30 s sem aumento de 3 pontos percentuais | 5 s sem aumento de 2 pontos percentuais, parâmetros reduzidos para demonstração |
| Alarmes | Crítico ≤10% com liberação em 12%; transbordamento ≥95% com liberação em 93% | Limiares de entrada mantidos; o código não implementa histerese de liberação para esses alarmes |
| Padrões sonoros | Crítico 1 Hz, transbordamento 4 Hz, falha contínua | No `main.c`, crítico 1 bip/s, transbordamento 5 bipes/s e falha contínua, acionados por GPIO em RC1 |
| LCD | LCD usado nas duas plataformas | O LCD funciona no PICSimLab. Na ACEPIC o backlight acendeu, mas nenhum caractere apareceu; a configuração física atual usa `USE_LCD=0` e envia estado pela serial |
| Registro serial | Opcional, 9600 bps | Ativado. O código atual usa USART com BRG16 e gera logs periódicos a cada 300 ms, além de eventos |
| Compilação | XC8 | O projeto informa MPLAB X 6.35 e XC8 3.10. A correspondência de cada HEX aos parâmetros de clock e ao fonte ainda deve ser registrada por build reproduzível |

## 5. Elementos de interface com o operador

| Elemento | PICGenios / PICSimLab | ACEPIC PRO V3 e estado observado |
|---|---|---|
| Potenciômetro | RA0/AN0 | RA0/AN0, usado como nível simulado |
| Relé | RC0 | RA3, com DIP1-10 ligado |
| Buzzer | RC1 | RC1 |
| LED da bomba / alarme | RB4 / RB5 | RB4 / RB5 |
| S1, S2, S3 | RB0/INT0, RB1/INT1, RB2/INT2 | O material de teste identifica B1 em RB0; o uso de S2/S3 não foi demonstrado na placa |
| LCD | RD0–RD7, EN=RE1, RS=RE2 | RS=RE0 conforme o mapa usado no código, mas o LCD físico não exibiu caracteres |
| Estado do sistema | LCD e serial | Terminal serial no PC, 9600 bps |

## 6. Sinais e configuração de hardware

| Recurso | Pino(s) | Configuração/observação |
|---|---|---|
| Entrada de nível | RA0/AN0 | ADC de 10 bits; `ADCON1=0x0E`; `ADCON2=0x92` (4 TAD e Fosc/32) |
| Relé | RC0 na PICGenios; RA3 na ACEPIC | Pino escolhido pelo perfil da placa; na ACEPIC, DIP1-10 ligado |
| Buzzer e LEDs | RC1; RB4/RB5 | Saídas digitais |
| Botões | RB0–RB2 / INT0–INT2 | Detecção de borda e debounce nominal de 50 ms |
| LCD | RD0–RD7; RE1; RE2 ou RE0 | LCD habilitado apenas no perfil que define `USE_LCD=1`; perfil ACEPIC atual o desativa |
| Timer0 | Interno | 16 bits, prescaler 1:8; com 8 MHz, 2500 contagens por 10 ms e preload `0xF63C` |
| USART | RC6/TX, RC7/RX | 9600 bps nominal, BRG16=1; RX não é usado no controle |

O projeto define `_XTAL_FREQ` no fonte, portanto o clock real e o valor compilado precisam coincidir. Para 8 MHz, o UART calcula divisor 207, resultando em aproximadamente 9615 bps. As configurações dos DIP switches e dos pinos devem ser conferidas no manual da placa antes de cada gravação.

## 7. Operação e resultados dos testes

### Simulação no PICSimLab

A apresentação registra a simulação na PICGenios como funcional. O roteiro cobre nível intermediário, limiares de acionamento, alarmes crítico e de transbordamento, falha após 5 s sem subida, reconhecimento por S3 e troca AUTO/MANUAL. As capturas mostram o LCD com nível e estado da bomba nos exemplos de 34% e 99%.

### Placa ACEPIC PRO V3

A placa executou o firmware e enviou telemetria serial ao PC pelo adaptador FT232/AN1310ui. Os registros exibidos incluem nível, bomba, modo e alarmes, com mudanças de estado durante o teste. Para o FT232 enumerar a porta COM, a apresentação indica DIP1-6, DIP1-8 e DIP1-9 ligados. A gravação seguiu o procedimento do bootloader: Bootloader Mode + RST, Erase, Write, Verify e Run.

O resultado é parcial. O backlight do LCD acendeu, mas o display não mostrou caracteres; a causa não foi isolada. A apresentação também registra texto serial truncado. A hipótese anotada é que algumas strings ficaram na região `0x7E82–0x7FFF`, reservada ao bootloader e não gravada pelo processo usado. Isso requer confirmação no mapa de memória/linker e no fluxo de gravação. O uso de S2/S3 na placa também não aparece validado.

## 8. Limitações e próximos passos

O potenciômetro não simula a elevação do nível quando a bomba liga, o relé opera sem carga e o reservatório de 200 cm é hipotético. A simulação não substitui a verificação do oscilador, da pinagem e do comportamento elétrico na placa. Na ACEPIC, o LCD não foi validado e a telemetria serial apresentou truncamento. A correspondência entre `reservatorio_sim.hex`, `reservatorio_acepic.hex`, `reservatorio_serial_acepic.hex`, `teste_bancada.hex` e suas fontes deve ser documentada; `reservatorio_acepic.hex` e `teste_bancada.hex` têm conteúdo binário idêntico no conjunto recebido.

Próximos passos: fixar 8 MHz na configuração de produção; compilar o perfil ACEPIC e o perfil PICGenios a partir do mesmo fonte; registrar os comandos de compilação e hashes dos HEX; corrigir a localização das strings para evitar a área do bootloader; testar o LCD, S2 e S3 na placa; e anexar vídeos da simulação e da ACEPIC. Esses registros servirão de base ao relatório técnico final.
