# Controle de reservatório de água com PIC18F4550

Projeto final da disciplina GCET1029 - Sistemas Microcontrolados (UFRB). O protótipo usa um potenciômetro para simular o nível, um relé como comando da bomba e LEDs, buzzer e serial para informar o estado.

## Estrutura

```text
docs/
  E1_Proposta_Atualizada.md       proposta revista após simulação e placa
  referencias/                   PDFs de entrada e versão anterior da apresentação
firmware/
  v1/ e v2/                       fontes/HEX anteriores, preservados
  multiplataforma/
    reservatorio.X/               projeto MPLAB X, fonte e HEX recebidos
    historico/                    fonte de teste a 20 MHz e build/dist anteriores
evidencias/
  simulacao/                      reservar para vídeo/capturas do PICSimLab
  acepic/                         reservar para vídeo/capturas da placa
output/pdf/
  Apresentacao_Final.pdf          apresentação final atualizada
tools/
  build_presentation.py           fonte para regenerar o PDF
```

## Firmware atual

O fonte principal está em [main.c](firmware/multiplataforma/reservatorio.X/main.c). Ele seleciona o mapeamento da PICGenios ou da ACEPIC por `BOARD_ACEPIC`. A frequência real da ACEPIC é 8 MHz; a edição para 20 MHz foi apenas teste e foi preservada em `firmware/multiplataforma/historico/main_20MHz_teste.c`.

O perfil ACEPIC usa relé em RA3, RS do LCD em RE0 e deixa o LCD desativado (`USE_LCD=0`), com estado enviado pela serial. O perfil PICGenios usa o relé em RC0 e RS do LCD em RE2. Os arquivos HEX recebidos estão em `firmware/multiplataforma/reservatorio.X/hex_validados/`.

## Estado dos testes

- **PICSimLab:** a apresentação registra como aprovados os testes de limiar da bomba, alarmes, falha, S3 e troca de modo; as capturas mostram o LCD em 34% e 99%.
- **ACEPIC PRO V3:** há registro de execução e telemetria serial pelo FT232/AN1310ui. O LCD físico acende o backlight, mas não mostra caracteres. O material também registra texto serial truncado e não demonstra o uso de S2/S3 na placa.
- **Clock e HEX:** o `main.c` foi corrigido para 8 MHz conforme a informação confirmada. Os HEX e artefatos de build recebidos não foram recompilados após essa correção. `reservatorio_acepic.hex` e `teste_bancada.hex` são binariamente idênticos; confirme a origem de cada HEX e gere builds reproduzíveis antes de nova gravação.
- **Relatório:** os resultados de medição e comparação entre simulação e placa devem entrar no relatório técnico final.

## Documentos e evidências

Consulte a [proposta E1 atualizada](docs/E1_Proposta_Atualizada.md) e a [apresentação final](output/pdf/Apresentacao_Final.pdf). O script `tools/build_presentation.py` regenera o PDF a partir da apresentação anterior e das capturas preservadas. Os materiais PDF de entrada estão em `docs/referencias/`. Coloque vídeos e capturas adicionais nas pastas `evidencias/simulacao/` e `evidencias/acepic/`.
