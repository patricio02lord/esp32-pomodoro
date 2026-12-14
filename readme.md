# ⏱️ Pomodoro com ESP32-S3

Temporizador de estudo (técnica Pomodoro) feito com um ESP32-S3.
Escolhes o tempo no potenciómetro, inicias com um botão, o LED mostra o estado e o buzzer avisa no fim de cada fase.

## Funcionalidades
- Tempo de foco ajustável de 1 a 60 min (potenciómetro)
- Clique curto: iniciar / pausar / retomar
- Clique longo (1,5 s): reset
- Pausa automática no fim do foco (pausa longa de 4 em 4 sessões)
- Melodias diferentes para início, fim do foco e fim da pausa
- Estado e contagem decrescente no Serial Monitor

## Hardware
| Componente | Ligação |
|---|---|
| ESP32-S3 WROOM (Freenove) | — |
| LED + resistência 220 Ω | GPIO 21 |
| Botão | GPIO 3 (pull-up interno) |
| Potenciómetro 10 kΩ | GPIO 1 (ADC) |
| Buzzer passivo + transístor S8050 + 1 kΩ | GPIO 19 (PWM) |

## Ferramentas
- VS Code + PlatformIO
- Framework Arduino (C++)

## O que aprendi
GPIO, leitura analógica (ADC), PWM para som, anti-ressalto de botões, temporização com `millis()` sem bloquear e máquinas de estados.

---
Projeto 1 da minha saga de 7 projetos com ESP32-S3.