# Controle de reservatório de água com PIC18F4550

Projeto final de Sistemas Microcontrolados (UFRB): protótipo didático de monitoramento de nível e acionamento de bomba, com PIC18F4550. O potenciômetro simula o sensor de nível; LEDs, buzzer, relé e comunicação serial representam as saídas do sistema.

## Documentos e demonstrações

- [Proposta E1 atualizada](docs/finais/proposta_e1_final.md) — proposta e diferenças entre o planejado e o firmware implementado.
- [Relatório técnico final](docs/finais/relatorio_tecnico_final.pdf)
- [Apresentação final](docs/finais/apresentacao_final.pdf)
- [Vídeo da simulação no PICSimLab](evidencias/simulacao/video_simulacao.mp4)
- `evidencias/acepic/` — diretório para vídeo e fotos da execução na placa ACEPIC, quando adicionados.
- `docs/referencias/` — enunciado e documentos originais usados como referência.

## Firmware

- [Fonte principal](firmware/multiplataforma/reservatorio.X/main.c) — firmware MPLAB X/XC8 com seleção de placa por configuração.
- [HEX disponíveis](firmware/multiplataforma/reservatorio.X/hex_validados/) — arquivos para simulação e perfis de placa; confirme o perfil e a versão de origem antes de gravar.
- `firmware/v1/` e `firmware/v2/` — versões anteriores preservadas para consulta.
- `firmware/multiplataforma/historico/` — fontes e artefatos históricos, incluindo um teste a 20 MHz.

O clock confirmado para a ACEPIC é **8 MHz**. A versão a 20 MHz foi apenas um teste. O código-fonte atual deve ser considerado a referência; os HEX/artefatos recebidos não foram recompilados após a confirmação do clock, portanto sua correspondência com o fonte atual não está garantida.

## Organização

```text
docs/
  finais/       proposta E1, relatório técnico e apresentação final
  referencias/  enunciado e documentos de referência
evidencias/
  simulacao/    vídeo do PICSimLab
  acepic/       registros da placa ACEPIC
firmware/      fonte atual, HEX e versões anteriores
```
