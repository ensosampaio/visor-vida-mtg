---
last_mapped_commit: e8033503cb6613e83a766fa21902fbe9356b9729
last_mapped_at: 2026-12-10
---
# Integrações Externas

**Data da análise:** 2026-12-10

## APIs e Serviços Externos

**Playgroup.gg (API pública v1) - integração planejada, ainda não implementada no firmware:**
- Serviço: Playgroup.gg, plataforma de partidas de MTG com histórico de partidas, playgroups e ELO
- Uso atual: somente estudo e teste manual. O script `docs/playgroup/testar_api.sh` faz apenas requisições `GET` (sem envio de dados à conta) e a análise está em `docs/playgroup/ESTUDO_API_PLAYGROUP.md`
- Endereço base: `https://playgroup.gg/api/public/v1` (variável `PLAYGROUP_BASE` no script)
- Especificação pública: `https://playgroup.gg/.well-known/openapi.yaml` (citada em `docs/playgroup/ESTUDO_API_PLAYGROUP.md`)
- Cliente HTTP: `curl` no script de teste; nenhum cliente HTTP no firmware ainda (não há `WiFi.h`, `HTTPClient.h` ou similares em `etapas/` nem `rascunho/`)
- Autenticação: cabeçalho `Authorization: Bearer <chave>`, chave gerada nas configurações da conta do Playgroup; o script pede a chave com `read -s` e não a grava
- Cabeçalho de identificação: `User-Agent: VisorVidaMTG/0.1 (+https://github.com/ensosampaio/visor-vida-mtg)` (definido em `docs/playgroup/testar_api.sh`)
- Endpoints estudados (`docs/playgroup/ESTUDO_API_PLAYGROUP.md`):
  - `GET /me`, `GET /users/{id}/playgroups` - identificação do dono da chave e escolha do playgroup
  - `GET /playgroups/{id}/games?limit=5` - achar a partida em andamento (`ended_at` vazio)
  - `GET /playgroups/{id}/games/{game_id}`, `GET /playgroups/{id}/members`
  - `GET /decks/{id}`, `GET /decks/{id}/elo_history`, `GET /commanders/by_name/{nome}`, `GET /commanders/{id}/turn_damage` - dados de comandante e arte para o painel
  - `POST /games/{game_id}/events/batch` - envio de eventos (dano, veneno, turno). Estudado, não testado; exige que a chave pertença a um participante da partida (senão `403`)
- Limites: resposta `429` com cabeçalho `Retry-After` (de acordo com o estudo)
- Playgroup Live (`POST /live_sessions`): descartado no estudo (mesa virtual online, não serve ao jogo de mesa)

**Outros serviços:**
- Não detectados. Não há SDKs de nuvem, de analytics, de pagamento ou de mensageria no repositório.

## Armazenamento de Dados

**Bancos de dados:**
- Não aplicável. Não há banco de dados no projeto.

**Armazenamento de arquivos:**
- Apenas sistema de arquivos local (repositório Git) para código, PDFs e imagens
- Armazenamento planejado na placa: memória não volátil ESP32 (NVS) para a senha do Wi-Fi e a chave da API, conforme `docs/playgroup/ESTUDO_API_PLAYGROUP.md` (linha 65) e `docs/fonte/diario.py` (linha 361). Ainda não implementado.
- Cartão SD: não utilizado (mencionado como limitação no `simulador/README.md`)

**Memória da placa:**
- PSRAM (OPI, 8 MB): usada pelo sprite de tela de 800x480x2 bytes (768 KB) em `etapas/etapa07a11_visor/etapa07a11_visor.ino` (`canvas.setPsram(true)`)
- Estado da partida (vida, veneno, histórico) é mantido só em RAM, em `etapas/etapa07a11_visor/game.h` e `game.cpp`. Não há persistência entre desligamentos (próximo passo previsto em `README.md`: "salvar a partida ao desligar")

**Caching:**
- Não aplicável

## Autenticação e Identidade

**Provedor de autenticação:**
- Não há autenticação de usuário no visor
- Autenticação com a API do Playgroup: chave de API pessoal (Bearer), descrita acima
- Implementação atual: nenhuma no firmware; apenas no script `docs/playgroup/testar_api.sh`

## Hardware e Periféricos (integrações com a placa)

Estas são integrações de hardware, não de serviços, mas definem a comunicação do firmware com o mundo externo:

**Tela e touch:**
- Painel RGB 800x480 e controlador GT911 (touch capacitivo, I2C) via LovyanGFX, configurados em `lgfx_user/LGFX_ESP32S3_RGB_ESP32-8048S043.h`
- Ajustes próprios em `etapas/*/placa.h` (e em `etapas/etapa07a11_visor/placa.h`):
  - endereço I2C do GT911: `0x5D` (a configuração padrão procura em `0x14`)
  - `pin_int = -1` (sem interrupção; o toque é lido a cada ciclo de `loop()`)
  - faixa de coordenadas do touch: `x_max = 479`, `y_max = 271` (o GT911 desta placa conta em 480x272)
- Brilho da tela: `lcd.setBrightness()` (função `setBrightness` injetada via `PlatformHooks` em `etapas/etapa07a11_visor/etapa07a11_visor.ino`)

**Comunicação serial (USB):**
- Monitor Serial a 115200 baud (`Serial.begin(115200)` em `etapas/etapa07a11_visor/etapa07a11_visor.ino`)
- Chip USB-serial CH340 da placa (driver WCH necessário no Windows)
- No simulador, `Serial` vai para o terminal padrão (`simulador/arduino_shim.h`)

**Entrada no simulador:**
- Mouse do PC (SDL2) faz o papel do dedo no touch, via `LGFX_SDL` (`simulador/CMakeLists.txt`)

**Wi-Fi e Bluetooth:**
- A placa tem Wi-Fi 2,4 GHz e Bluetooth 5 (confirmado conforme `docs/fonte/diario.py`), mas nenhum código do projeto usa essas interfaces hoje. Não há `#include <WiFi.h>` nem `BLE` no código.

## CI/CD e Implantação

**Hospedagem:**
- Não aplicável. O firmware é gravado diretamente na placa via USB.
- Repositório Git no GitHub: `https://github.com/ensosampaio/visor-vida-mtg` (citado em `docs/playgroup/testar_api.sh` e `docs/playgroup/ESTUDO_API_PLAYGROUP.md`)

**Pipeline de CI:**
- Não detectado. Não há `.github/workflows/`, `.gitlab-ci.yml` ou equivalente no repositório.

**Gravação:**
- Manual: Arduino IDE 2 ou `arduino-cli compile ... -u -p COMx` (ver `README.md`)

## Configuração de Ambiente

**Variáveis de ambiente necessárias:**
- `PLAYGROUP_KEY` (opcional) - chave da API do Playgroup para `docs/playgroup/testar_api.sh`; se ausente, o script pede a chave no terminal
- `PLAYGROUP_BASE` (opcional) - sobrescreve o endereço base da API em `docs/playgroup/testar_api.sh`

**Onde os segredos ficam:**
- Chave da API do Playgroup: pedida na hora pelo script; as respostas ficam em `docs/playgroup/respostas/` (ignorado pelo Git, ver `.gitignore`)
- Planejado para a placa: NVS da ESP32, nunca no código-fonte (`docs/playgroup/ESTUDO_API_PLAYGROUP.md`)
- Arquivos de credenciais: nenhum detectado no repositório

## Webhooks e Callbacks

**Entrada:**
- Nenhum. A placa não expõe servidor HTTP no código atual.

**Saída:**
- Nenhum no código atual. Envio de eventos ao Playgroup (`POST /games/{id}/events/batch`) é apenas planejado.

---

*Análise de integrações: 2026-12-10*
