# Visor de Vida MTG

Contador de vida para **Magic: The Gathering** (Commander e Standard, 1 a 4 jogadores) numa placa
**ESP32-S3 com tela touch de 4,3" (800×480)**, programada na IDE do Arduino.

![Visor no simulador](etapas/etapa07a11_visor/08_jogo.png)

## Funções

- Vida em números grandes, com + e − (segurar repete); os painéis de cima ficam girados 180° para quem está do outro lado da mesa.
- Marcadores de veneno e energia, dano de comandante (21 de um mesmo comandante elimina) e eliminação automática.
- Barra superior: histórico (LOG), trava contra toques (LOCK), desfazer (UNDO), sorteio de quem começa (FIRST), RESET e MENU.

## Hardware

| Item | Detalhes |
|---|---|
| Placa | Sunton **ESP32-8048S043C** — ESP32-S3, 16 MB de flash, 8 MB de PSRAM, tela IPS 4,3" 800×480, touch capacitivo GT911 |
| Cabo | USB-C **de dados** |

## Estrutura

| Pasta | Conteúdo |
|---|---|
| `etapas/` | O projeto construído em etapas, cada uma com código comentado, guia (`README.md`) e print. A versão completa é `etapas/etapa07a11_visor/`. |
| `simulador/` | Roda os programas das etapas numa janela 800×480 no PC (Linux), com o mouse fazendo o papel do dedo. |
| `docs/fonte/` | Script que gera o diário do projeto (`Diario_do_Projeto.pdf`). |
| `rascunho/` | Primeiro rascunho do firmware (substituído por `etapas/etapa07a11_visor/`). |

## Rodar no simulador (Fedora)

```bash
sudo dnf install gcc-c++ make cmake git sdl2-compat-devel
cd simulador
git clone --depth 1 https://github.com/lovyan03/LovyanGFX.git
cmake -B build -DSKETCH=../etapas/etapa07a11_visor/etapa07a11_visor.ino
cmake --build build -j
./build/simulador
```

## Gravar na placa

Arduino IDE 2 + pacote **esp32** (Espressif) + biblioteca **LovyanGFX**. Em *Ferramentas*:
Placa **ESP32S3 Dev Module**, Flash Size **16MB**, PSRAM **OPI PSRAM**. Detalhes em `etapas/etapa03_ola/README.md`.

O chip USB da placa é um **CH340**: no Windows ele precisa de driver (sem ele, o Gerenciador de Dispositivos
mostra "USB Serial" com erro 28 e não aparece porta COM). O instalador `CH341SER.EXE` está no site da WCH, fabricante do chip.

### Pelo terminal (arduino-cli), como no PC Windows

```powershell
winget install --id ArduinoSA.CLI -e
arduino-cli config init
arduino-cli config add board_manager.additional_urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
arduino-cli core update-index
arduino-cli core install esp32:esp32
arduino-cli lib install LovyanGFX
arduino-cli board list          # descobre a porta (no PC Windows: COM3)

# compilar e gravar uma etapa (troque a pasta e a porta)
arduino-cli compile --fqbn "esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi" -u -p COM3 etapas/etapa07a11_visor
```

Testado com esp32 4.0.0 e LovyanGFX 1.3.1.

### Ajustes do touch nesta placa

A configuração pronta da LovyanGFX acende a tela, mas o touch não respondia. O `placa.h` de cada etapa
corrige três pontos do chip do touch (GT911), descobertos testando a placa:

| Problema | Ajuste |
|---|---|
| O GT911 responde no endereço I2C **0x5D** | `i2c_addr = 0x5D` |
| O aviso de toque não chega ao GPIO18, e a biblioteca só lia o touch quando esse pino avisava | `pin_int = -1` (lê sempre) |
| O GT911 conta posições em **480×272**, e não 800×480: os toques se juntavam no canto superior esquerdo | `x_max = 479`, `y_max = 271`, e `setTouch()` de novo para recalcular a escala |

## Atualizar a pasta local

As mudanças são enviadas direto para este repositório. Para trazer a versão mais recente para o computador:

```bash
cd ~/Desktop/"Projeto Arduíno"
git pull
```

## Status

Etapas 3 a 11 testadas no simulador e **na placa de verdade** (10/12/2026): tela, touch e o visor completo,
com turno e PASS TURN, funcionando, e os botões respondendo bem ao dedo.
Próximos passos: salvar a partida ao desligar, bateria e case, e integração com o [Playgroup.gg](https://playgroup.gg).
O andamento completo está em `Diario_do_Projeto.pdf`.
