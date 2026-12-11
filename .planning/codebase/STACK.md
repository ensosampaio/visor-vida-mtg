---
last_mapped_commit: e8033503cb6613e83a766fa21902fbe9356b9729
last_mapped_at: 2026-12-10
---
# Stack Tecnológica

**Data da análise:** 2026-12-10

## Linguagens

**Principal:**
- C++ (estilo Arduino, C++17 no simulador) - firmware do visor em `etapas/etapa03_ola/`, `etapas/etapa04_touch/`, `etapas/etapa05_painel/`, `etapas/etapa06_quatro_paineis/`, `etapas/etapa07a11_visor/` (`*.ino`, `*.cpp`, `*.h`) e na versão de rascunho em `rascunho/LifeCounter/`
- C++17 - simulador de PC em `simulador/main.cpp`, `simulador/arduino_shim.h` (definido em `simulador/CMakeLists.txt` com `CMAKE_CXX_STANDARD 17`)

**Secundária:**
- Python 3 - geração do PDF do diário em `docs/fonte/diario.py` (usa reportlab) e geração de gabaritos de arte em `docs/arte/gerar_gabaritos.py` (usa Pillow)
- Bash - script de teste da API do Playgroup em `docs/playgroup/testar_api.sh` (usa `curl` e `python3`)
- Markdown - documentação de etapas (`etapas/*/README.md`), `README.md`, `simulador/README.md`, `docs/playgroup/ESTUDO_API_PLAYGROUP.md`, `docs/arte/BRIEFING_ARTE.md`

## Runtime

**Firmware (placa):**
- ESP32-S3 (Sunton ESP32-8048S043C): 16 MB de flash, 8 MB de PSRAM (ativada como `PSRAM=opi`), tela RGB 800x480, touch capacitivo GT911
- Núcleo Arduino-ESP32 (Espressif) 4.0.0 - verificado em 2026-12-10
- Ferramenta de build: arduino-cli 1.6 (ou Arduino IDE 2)
- FQBN: `esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi`
- Ponte USB-serial da placa: CH340 (driver WCH `CH341SER.EXE` necessário no Windows); porta de monitor serial a 115200 baud, conforme `etapas/etapa03_ola/README.md`

**Simulador (PC):**
- Linux (Fedora citado em `simulador/README.md`; Ubuntu/Debian também indicados)
- SDL2 (`find_package(SDL2 REQUIRED)` em `simulador/CMakeLists.txt`; pacote `sdl2-compat-devel` no Fedora)
- Compilador C++ com suporte a C++17 (`gcc-c++` ou `build-essential`) e CMake >= 3.10

**Scripts Python:**
- Python 3 (o `README.md` e `docs/fonte/diario.py` usam `python3`)

**Gerenciador de pacotes:**
- Biblioteca Arduino: via `arduino-cli lib install LovyanGFX` ou pelo Gerenciador de Bibliotecas da IDE (LovyanGFX 1.3.1 verificada)
- Biblioteca do simulador: clone do Git (`git clone --depth 1 https://github.com/lovyan03/LovyanGFX.git`) dentro de `simulador/LovyanGFX/` (pasta ignorada pelo Git, ver `.gitignore`)
- Python: `pip install reportlab` (diário) e `pip install pillow` (gabaritos)
- Lockfile: Não aplicável (não há gerenciador de dependências versionado no repositório; versões ficam documentadas apenas no `README.md`)

## Frameworks

**Gráfico / interface:**
- LovyanGFX 1.3.1 - biblioteca gráfica para tela, sprites, fontes e touch. Usada em todo o firmware (`#include <LovyanGFX.hpp>`) e no simulador (`LGFX_SDL`, `LGFX_USE_V1`).
  - Configuração da placa: `lgfx_user/LGFX_ESP32S3_RGB_ESP32-8048S043.h` (incluída em `etapas/*/placa.h` e `rascunho/LifeCounter/LifeCounter.ino`)
  - Modo simulador: `LGFX_AUTODETECT.hpp` e a classe `LGFX(800, 480)` em `etapas/*/placa.h`
- Motor de desenho 8-bit próprio: `etapas/etapa07a11_visor/gfx8.h` e `gfx8.cpp`, com fontes em `fonte8.h` e `fonte_grande.h` (dados em PROGMEM)

**Testes:**
- Não detectado. Não há framework de testes automatizados; a verificação é feita no simulador (`simulador/`) e na placa física (ver `README.md`, seção "Status").

**Build/Dev:**
- arduino-cli 1.6 - compilação e gravação (`arduino-cli compile --fqbn ... -u -p COMx`), conforme `README.md`
- Arduino IDE 2 - alternativa de compilação e gravação (`etapas/etapa03_ola/README.md`)
- CMake (>= 3.10) - build do simulador em `simulador/CMakeLists.txt`
- Shim de compatibilidade Arduino para PC: `simulador/arduino_shim.h` (imita `Serial`, `delay`, `millis`, `random`)
- `simulador/main.cpp` - ponto de entrada do simulador; inclui o `.ino` escolhido via `SKETCH_FILE`

## Dependências Principais

**Críticas:**
- `LovyanGFX` 1.3.1 - único driver de tela e touch; sem ela o firmware não compila (`etapas/*/*.ino`, `etapas/*/placa.h`)
- `esp32` (Espressif Arduino core) 4.0.0 - núcleo da placa ESP32-S3; define `Arduino.h`, `Serial`, `delay`, `millis`, `random`, `PROGMEM`
- `SDL2` - janela e eventos do simulador de PC (`simulador/CMakeLists.txt`, `LGFX_SDL`)

**Infraestrutura:**
- `reportlab` - gera `Diario_do_Projeto.pdf` a partir de `docs/fonte/diario.py` (fontes padrão Helvetica/Courier, sem embutir)
- `Pillow` (PIL) - gera imagens de gabaritos de cartas em `docs/arte/gerar_gabaritos.py`
- `curl` e `python3` - usados por `docs/playgroup/testar_api.sh` para chamadas GET à API do Playgroup

## Configuração

**Ambiente:**
- Não há arquivo `.env` no repositório; a chave da API do Playgroup é pedida na hora pelo script `docs/playgroup/testar_api.sh` (variável `PLAYGROUP_KEY` opcional) e não é gravada
- Variável de base da API configurável: `PLAYGROUP_BASE` (padrão `https://playgroup.gg/api/public/v1`) em `docs/playgroup/testar_api.sh`
- Diretório de respostas da API: `docs/playgroup/respostas/` (ignorado pelo Git, ver `.gitignore`)

**Build:**
- `simulador/CMakeLists.txt` - configuração de build do simulador (variáveis de cache `LOVYANGFX_DIR`, `SKETCH`)
- `etapas/*/placa.h` - seleção entre placa e simulador via `#if defined(LGFX_SDL)` e ajustes do touch GT911 (`i2c_addr = 0x5D`, `pin_int = -1`, faixa `480x272`)
- `etapas/etapa07a11_visor/placa.h` - idem, versão final do visor
- `.gitattributes` - marca `*.pdf`, `*.png`, `*.jpg`, `*.zip` como `binary`
- `.gitignore` - exclui `simulador/build/`, `simulador/LovyanGFX/`, `docs/playgroup/respostas/` e `Claude outputs/`
- Configuração de placa do arduino-cli: `arduino-cli config init` com URL adicional `https://espressif.github.io/arduino-esp32/package_esp32_index.json` (ver `README.md`)
- Configuração de flash/PSRAM: `FlashSize=16M`, `PSRAM=opi` (ver `etapas/etapa07a11_visor/etapa07a11_visor.ino`, linha 13)

## Requisitos de Plataforma

**Desenvolvimento:**
- Windows (verificado: arduino-cli via `winget install --id ArduinoSA.CLI -e`, porta COM3) ou Linux (Fedora, Ubuntu/Debian)
- Driver CH340 instalado no Windows para a placa aparecer como porta COM
- Para o simulador: CMake, compilador C++17, SDL2, clone da LovyanGFX
- Para os scripts: Python 3 com reportlab e/ou pillow; curl e bash

**Produção:**
- Placa Sunton ESP32-8048S043C alimentada por USB-C de dados (`README.md`)
- Sem deploy em servidor: o firmware é gravado diretamente na placa
- Bateria e case ainda não implementados (próximos passos em `README.md`)

---

*Análise de stack: 2026-12-10*
