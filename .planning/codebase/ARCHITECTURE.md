---
last_mapped_commit: e8033503cb6613e83a766fa21902fbe9356b9729
last_mapped_at: 2026-12-10
---
<!-- refreshed: 2026-12-10 -->
# Arquitetura

**Analysis Date:** 2026-12-10

## Visão Geral do Sistema

```text
┌──────────────────────────────────────────────────────────────────────┐
│                 Sketch Arduino  (etapa07a11_visor.ino)               │
│   setup(): lcd.init, cria sprite 800x480 (PSRAM), new App(...)        │
│   loop():  lcd.getTouch -> app->update(touched, x, y, millis())       │
└───────────────┬───────────────────────────────────┬──────────────────┘
                │ PlatformHooks (present, brilho,   │ LGFX_Sprite canvas
                │ sorteio)                          │
┌───────────────▼──────────────────────────────────▼──────────────────┐
│  Interface: class App   (ui.h / ui.cpp)                              │
│  - Máquina de telas: enum Screen {Menu, Setup, Play, Counters,      │
│    Cmdr, Log} + overlay de confirmação                              │
│  - Tabela de toques: Hit hits_[64] (reconstruída a cada quadro)     │
│  - render() desenha a tela atual com o motor gfx8                   │
└───────┬──────────────────────────────────────────────┬──────────────┘
        │ mtg::Game (regras, sem tela)                 │ desenho 8-bit
┌───────▼──────────────────────────────┐   ┌───────────▼──────────────┐
│  Regras: class Game (game.h/.cpp)    │   │ Motor gfx8 (gfx8.h/.cpp) │
│  State, UNDO (64 fotos), histórico   │   │ primitivas, texto, ícones│
│  (200 linhas), turnos, comandante    │   │ fontes fonte8/fonte_grande│
└──────────────────────────────────────┘   └───────────┬──────────────┘
                                                        │ portaPreencher()
                                           ┌────────────▼─────────────┐
                                           │ ui.cpp -> fillRect no     │
                                           │ sprite (LovyanGFX)        │
                                           └────────────┬─────────────┘
                                                        │ present() -> pushSprite
                                           ┌────────────▼─────────────┐
                                           │ Tela: placa (GT911 + LCD) │
                                           │ ou janela SDL (simulador) │
                                           └──────────────────────────┘
```

A seleção "placa ou simulador" acontece em um único lugar, `etapas/etapa07a11_visor/placa.h`
(símbolo `LGFX_SDL`, definido só pelo `simulador/CMakeLists.txt`).

## Padrão Geral

**Visão geral:** programa embarcado monolítico de um único processo, com separação em três camadas
(regras, interface e plataforma). Não há sistema operacional de tarefas, rede, armazenamento ou
concorrência: tudo roda no `loop()` do Arduino, em uma thread só.

**Características principais:**
- A regra de negócio (`mtg::Game`, em `etapas/etapa07a11_visor/game.h` e `game.cpp`) não inclui nada de
  tela, Arduino ou LovyanGFX. Ela usa apenas `<stdint.h>`, `<stdio.h>` e `<string.h>`, e por isso pode ser
  compilada e testada no PC.
- A interface (`App`, em `ui.h` e `ui.cpp`) é a única classe que conhece as telas, os toques e a ordem dos
  botões. Ela recebe as regras por composição (`mtg::Game game_;`).
- O toque é tratado por "tabela de acertos" (*hit table*): a cada quadro, `render()` zera `hitCount_` e cada
  botão desenhado registra um retângulo com a ação associada (`addHit`, `addHitL`, `addPanelHit`). Quando o
  dedo encosta, `hitAt()` procura o último retângulo que contém o ponto, e `perform()` executa a ação.
- O desenho é feito em uma "tela lógica" de 400x240 pixels (cada pixel vira 2x2 na tela de 800x480),
  com um único buffer (sprite) que é copiado de uma vez para o display (`present()`), evitando piscar.
- Toda a dependência de hardware fica em um ponto de injeção: a struct `PlatformHooks` (em `ui.h`), que recebe
  três funções do `.ino`: `present`, `setBrightness` e `randomN`. O motor gráfico tem apenas uma ponte
  para a tela, `portaPreencher()` (declarada em `plataforma.h`, implementada em `ui.cpp`).

## Camadas

**Regras de jogo (domínio):**
- Propósito: vida, veneno, energia, dano de comandante, eliminação, turnos, histórico e UNDO.
- Localização: `etapas/etapa07a11_visor/game.h`, `etapas/etapa07a11_visor/game.cpp`
- Contém: `namespace mtg`, constantes (`POISON_LETHAL = 10`, `CMDR_LETHAL = 21`, `MAX_UNDO = 64`,
  `MAX_LOG = 200`, `COALESCE_MS = 3000`), `struct State`, `class Game`.
- Depende de: somente bibliotecas padrão de C (`stdint`, `stdio`, `string`).
- Usada por: `App` (campo `game_`), apenas.

**Interface (apresentação e controle):**
- Propósito: desenhar as telas (Menu, Setup, Play, Counters, Cmdr, Log e a confirmação), receber toques e
  traduzi-los em chamadas a `mtg::Game`.
- Localização: `etapas/etapa07a11_visor/ui.h`, `etapas/etapa07a11_visor/ui.cpp`
- Contém: `enum class Screen`, `enum class Overlay`, `enum Action` (lista de ações de toque), `struct Rect`,
  `struct Hit`, funções `render*()`, `perform()`, `update()`.
- Depende de: `mtg::Game`, motor `gfx8`, `LovyanGFX.hpp` (para o tipo `LGFX_Sprite`).
- Usada por: `etapa07a11_visor.ino`.

**Motor de desenho 8-bit:**
- Propósito: primitivas (retângulos, chanfros, contornos), texto em pixel art, algarismos grandes, ícones,
  botões, painéis girados 180 graus, paleta NES.
- Localização: `etapas/etapa07a11_visor/gfx8.h`, `etapas/etapa07a11_visor/gfx8.cpp`; dados em
  `fonte8.h` e `fonte_grande.h`.
- Contém: macros `ESCALA`, `TELA_W`, `TELA_H`, `RGB565(...)`, constantes `C_*`, `struct Estilo`, funções
  globais `g*` (ex.: `gCaixa`, `gBotao`, `gNumeroGrande`, `gOrigem`).
- Depende de: `plataforma.h` (apenas para a ponte `portaPreencher` e para `PROGMEM`).
- Usada por: `App` (`ui.cpp`).

**Plataforma (adaptação de hardware):**
- Propósito: escolher o display e a entrada de toque; declarar as funções de porta.
- Localização: `etapas/etapa07a11_visor/placa.h` (display e touch), `etapas/etapa07a11_visor/plataforma.h`
  (abstração de `PROGMEM`, `pgm_read_byte` e `portaPreencher`).
- Contém: `static LGFX lcd(800, 480)` no simulador (`LGFX_SDL`); `class LGFX_Placa` na placa (ajustes do
  GT911: endereço 0x5D, sem pino de interrupção, faixa de toque 480x272).
- Depende de: `LGFX_AUTODETECT.hpp` (simulador) ou `lgfx_user/LGFX_ESP32S3_RGB_ESP32-8048S043.h` (placa).

**Simulador no PC:**
- Propósito: rodar o mesmo `.ino` numa janela SDL de 800x480, com o mouse no lugar do dedo.
- Localização: `simulador/main.cpp`, `simulador/arduino_shim.h`, `simulador/CMakeLists.txt`.
- Mecanismo: `main.cpp` faz `#include SKETCH_FILE` (o `.ino` escolhido pelo `-DSKETCH=`), o que torna
  `setup()` e `loop()` visíveis no `main`, e chama `lgfx::Panel_sdl::main(roda_sketch)`. `arduino_shim.h`
  implementa `Serial`, `delay`, `millis` e `random` em C++ comum.
- Depende de: LovyanGFX (clonada em `simulador/LovyanGFX/`, fora do git) e SDL2.

## Fluxo de Dados

### Fluxo principal: um toque até o novo quadro

1. `loop()` consulta o touch: `bool touched = lcd.getTouch(&x, &y);` (`etapas/etapa07a11_visor/etapa07a11_visor.ino`).
2. `App::update(touched, x, y, now)` (`ui.cpp`) chama `game_.tick(now)`, que fecha agrupamentos do histórico
   vencidos (3 s).
3. Se o dedo acabou de encostar, `hitAt(x, y)` procura na tabela `hits_` e `perform(hit, step, now)` executa a
   ação. Botões com `repeat` ou `longPress` têm tratamento próprio (repetição após 450 ms e de 140 ms em 140 ms;
   toque longo de 700 ms, `LONG_PRESS_MS`).
4. A ação altera o estado: por exemplo, `A_LIFE` chama `game_.change(jogador, Counter::Life, delta, now)`;
   `A_TOP_UNDO` chama `game_.undo()`; `A_TOP_FIRST` chama `hooks_.randomN` e `game_.startTurns()`.
5. Se `dirty_` estiver marcado (ou houver animação em curso, `animating()`), `render(now)` zera `hitCount_`,
   desenha a tela atual com `gfx8`, redesenha o overlay de confirmação se houver, e chama `hooks_.present()`,
   que executa `canvas.pushSprite(0, 0)`.

### Fluxo secundário: inicialização

1. `setup()` abre `Serial`, chama `lcd.init()`, cria `canvas` com 16 bits por pixel e PSRAM (768 KB).
2. Cria `App` com os três ganchos (`present`, `setBrightness`, `randomN`) e chama `app->begin()`, que define
   `g_alvo` (o sprite) e aplica o brilho inicial (`BRIGHT[3] = 255`).

**Gerenciamento de estado:**
- Estado de partida: `mtg::State` dentro de `Game` (`s_`). Vida, veneno, energia e dano de comandante de cada
  jogador, mais turno, primeiro jogador e rodada.
- Estado de interface: campos de `App` (`screen_`, `overlay_`, `locked_`, `counterKind_`, `cmdTarget_`,
  `cmdFrom_`, `cmdDmg_`, `logPage_`, `brightIdx_`, `firstPick_`, `turnsOn_`, `setupLife_`) e estado do toque
  (`down_`, `held_`, `holding_`, `nextRepeat_`, `longArmed_`, `longAt_`).
- UNDO: `Game::pushUndo()` guarda uma cópia de `State` (mais o total de linhas do histórico) em um anel de
  `MAX_UNDO = 64` posições (`undo_`, `undoHead_`, `undoCount_`) antes de cada ação que altera o jogo.
  `Game::undo()` restaura a foto mais recente.
- Histórico: anel de texto `log_[MAX_LOG][LOG_LEN]` (200 linhas de 60 caracteres). Toques seguidos no mesmo
  contador do mesmo jogador dentro de 3 s são agrupados em uma linha (`Pending`, `flush()`).

## Pontos de Entrada

**Sketch da placa / simulador:**
- Localização: `etapas/etapa07a11_visor/etapa07a11_visor.ino` (função `setup()` e `loop()`).
- Dispara: reset da placa ou início do `roda_sketch` no simulador.
- Responsabilidades: criar o sprite, criar `App`, repassar o toque a cada volta do laço. Não contém regra de jogo.

**Simulador:**
- Localização: `simulador/main.cpp` (`int main`).
- Dispara: execução do binário `build/simulador` gerado pelo CMake.
- Responsabilidades: incluir o `.ino` escolhido e chamar `setup()` e `loop()` no ciclo da janela SDL.

**Etapas de aprendizado (entradas independentes):**
- `etapas/etapa03_ola/etapa03_ola.ino`, `etapas/etapa04_touch/etapa04_touch.ino`,
  `etapas/etapa05_painel/etapa05_painel.ino`, `etapas/etapa06_quatro_paineis/etapa06_quatro_paineis.ino`.
- Cada uma é um sketch completo e autônomo, com o seu próprio `placa.h`. Não compartilham código com o visor
  final, exceto a ideia. Não são usadas como dependência pelo programa final.

## Abstrações Principais

**`mtg::Game`:**
- Propósito: modelo completo de uma partida (1 a 4 jogadores, Commander ou Standard).
- Exemplos: `etapas/etapa07a11_visor/game.h`, `etapas/etapa07a11_visor/game.cpp`.
- Padrão: classe com estado privado, métodos de ação que sempre registram histórico e UNDO, e consultas
  `const` (`state()`, `outReason()`, `winner()`, `logLine()`).

**`App`:**
- Propósito: controlador e visão ao mesmo tempo. Cada tela tem um par `render<Tela>()` (desenho) e um
  conjunto de `Action` tratado em `perform()`.
- Exemplos: `etapas/etapa07a11_visor/ui.h`, `etapas/etapa07a11_visor/ui.cpp`.
- Padrão: máquina de estados por `enum class Screen`; ações de toque como enum plano (`enum Action`) mapeado
  em um `switch`.

**`Hit` / tabela de acertos:**
- Propósito: ligar a posição do toque à ação, já levando em conta painéis girados 180 graus.
- Exemplos: `addHit`, `addHitL` (converte pixels 8-bit para reais, multiplicando por `ESCALA`), `addPanelHit`
  (inverte o retângulo quando `rotated` é verdadeiro).
- Padrão: a tabela é reconstruída a cada quadro. Quem for desenhado por último tem prioridade no `hitAt()`.

**`Estilo`:**
- Propósito: esquema de cores de um componente (borda, fundo, textura).
- Exemplos: `EST_JOGADOR`, `EST_TURNO` (em `ui.cpp`), `EST_BTN_*` (em `gfx8.cpp`).
- Padrão: `const Estilo` globais, passados por referência às funções `gCaixa` e `gBotao`.

**`PlatformHooks`:**
- Propósito: injeção de dependência de hardware (funções C puras, sem herança).
- Exemplos: `etapas/etapa07a11_visor/ui.h`, montada em `etapa07a11_visor.ino`.
- Padrão: struct com ponteiros de função, usada no lugar de interfaces virtuais.

## Restrições Arquiteturais

- **Threading:** uma única thread. Tudo acontece no `loop()` (na placa) ou no laço de `Panel_sdl` (no PC).
  O `delay(10)` no fim do `loop()` limita a aproximadamente 100 quadros de entrada por segundo.
- **Estado global:** vários módulos mantêm estado em nível de arquivo:
  - `etapas/etapa07a11_visor/etapa07a11_visor.ino`: `canvas` e `app` (ponteiro criado com `new` e nunca liberado).
  - `etapas/etapa07a11_visor/ui.cpp`: `g_alvo` (sprite-alvo do desenho), `BRIGHT`, `NOME_P`, estilos `EST_*`, e
    `static bool wasAnimating` dentro de `App::update()`.
  - `etapas/etapa07a11_visor/gfx8.cpp`: estilos `EST_*` e `COR_JOGADOR`, além de `T_escuro` (escurecimento) e a
    origem/rotação atual (`gOrigem`).
  - `etapas/etapa07a11_visor/placa.h`: `lcd` (um objeto global por inclusão; ver a seção de problemas).
- **Dependências circulares:** não há. A cadeia de inclusão é `.ino` -> `placa.h`, `ui.h` -> `game.h`;
  `ui.cpp` -> `gfx8.h` -> `plataforma.h`; `gfx8.cpp` -> `fonte8.h`, `fonte_grande.h` -> `plataforma.h`.
- **Limites fixos:** `Hit hits_[64]` (botões por quadro), `MAX_UNDO = 64`, `MAX_LOG = 200`, `LOG_LEN = 60`,
  `int8_t` para os parâmetros `a` e `b` dos toques (limitado a -128..127), valores de vida limitados a
  ±999 em `Game::change`.
- **Memória:** o sprite de 800x480x2 bytes (768 KB) exige PSRAM. O `setPsram(true)` do `setup()` existe por
  esse motivo, e o menu da IDE precisa de `PSRAM = OPI PSRAM`.
- **Tela lógica fixa:** o layout é calculado para 400x240 em `ui.cpp` (constantes escritas à mão, como
  `addHitL(...)`). Mudar a resolução exige rever todos os `layoutPanels`, `renderPanel` e `addHitL`.
- **Ponto de entrada compartilhado:** `simulador/main.cpp` inclui o `.ino` diretamente. Por isso o `.ino` não
  pode conter declarações que colidam com `main.cpp` ou `arduino_shim.h`.

## Anti-Padrões e Pontos de Atenção

### `#include` do `placa.h` com objeto global `lcd`

**O que acontece:** `placa.h` define `static LGFX lcd` (simulador) ou `static LGFX_Placa lcd` (placa) no escopo do
arquivo. Ele é incluído pelo `.ino`, que o usa no `setup()`, e não por `ui.cpp`.
**Por que é problemático:** a escolha entre placa e simulador é feita por uma macro (`LGFX_SDL`) e um objeto
global. Trocar de placa exige recompilar, e não há como ter os dois no mesmo binário.
**Fazer assim:** manter a regra de injeção já usada: a interface só recebe `LGFX_Sprite&` e `PlatformHooks`.
Qualquer código novo que precise da tela deve passar por `PlatformHooks` (exemplo: `present`) e não incluir
`placa.h` em `ui.cpp`.

### Ponte de desenho por ponteiro global

**O que acontece:** `ui.cpp` define `static lgfx::LovyanGFX* g_alvo` e a função `portaPreencher()` a usa. O
`App::begin()` e o `App::render()` atualizam `g_alvo`.
**Por que é problemático:** o motor `gfx8` depende de um estado global mutável. Se `render()` for chamado antes de
`begin()`, o ponteiro é nulo.
**Fazer assim:** manter a ordem `begin()` antes de `update()`, como o `.ino` faz. Ao criar outro alvo de desenho,
atualizar `g_alvo` dentro de `render()`, como já acontece.

### Limite silencioso da tabela de toques

**O que acontece:** `addHit` ignora os novos botões quando `hitCount_` chega a 64 (`ui.cpp`, função `addHit`).
**Por que é problemático:** um botão novo que passe do limite nunca responde ao toque, sem nenhum aviso.
**Fazer assim:** ao adicionar botões à tela de jogo, contar o total de `addHit`/`addHitL`/`addPanelHit`.
Se a contagem passar de 64, aumentar `hits_` em `ui.h`.

### Ações de toque com parâmetros em `int8_t`

**O que acontece:** `struct Hit` guarda `a` e `b` como `int8_t` (`ui.h`). Os índices de jogador cabem nesse
intervalo, mas valores de passo ou de identificação fora de -128..127 seriam truncados.
**Fazer assim:** manter os índices pequenos (jogador 0..3, passo +1/-1 ou +5/-5, como em `A_LIFE` e
`A_COUNTER`). Para valores maiores, usar `int16_t`.

### Fotos de UNDO completas

**O que acontece:** cada ação gravada em `Game::pushUndo()` copia o `State` inteiro (4 jogadores, com
`cmdr[4]` de cada um). São 64 fotos armazenadas.
**Por que é problemático:** a memória cresce com `MAX_UNDO * sizeof(State)` mesmo quando a partida é pequena.
Hoje isso é aceitável dentro da RAM/PSRAM, mas precisa ser medido antes de aumentar `MAX_UNDO`.
**Fazer assim:** ao mexer em `State`, lembrar que ele é copiado inteiro para cada ação.

### Código do rascunho descartado

**O que acontece:** `rascunho/LifeCounter/` contém uma primeira versão de `game.cpp`, `game.h`, `ui.cpp`,
`ui.h` e `LifeCounter.ino`, semelhante à atual, mas com nomes e desenho diferentes.
**Por que é problemático:** é fácil copiar código dele por engano. Ele não é compilado pelo simulador.
**Fazer assim:** tomar como referência apenas `etapas/etapa07a11_visor/`.

## Tratamento de Erros

**Estratégia:** erros graves param o programa de forma visível na tela; erros de regra são silenciosos e
protegidos por limites.

**Padrões:**
- Falta de memória no sprite: `setup()` pinta a tela de vermelho, escreve no `Serial` e entra em
  `while (true) delay(1000);` (`etapa07a11_visor.ino`).
- Regras protegidas por validação: `Game::newGame` limita jogadores entre 1 e 4 (`MAX_PLAYERS`); `change` ignora
  delta zero e limita valores (`after < 0` vira 0 para veneno e energia; limite de ±999 para todos).
- Operações inválidas são ignoradas: `Game::undo()` sem fotos não faz nada; `perform()` não mostra erro.
- Pré-condições de tela: `App::perform()` corrige o índice do comandante quando o número de jogadores muda
  (`A_ICON_CMDR`).

## Preocupações Transversais

**Registro de eventos (histórico):** `Game::addLog()` grava linhas no histórico de partida, visível na tela
LOG (`App::renderLog()`). Não há log de depuração em arquivo. O `Serial` só é usado para erro de memória e na
configuração do simulador.

**Validação de entrada:** feita nos limites do domínio (`mtg::Game`) e pelo `hitAt()`, que só entrega toques
dentro de um botão registrado.

**Autenticação:** não aplicável. O dispositivo não tem rede nem conta de usuário.

**Armazenamento:** nenhum. A partida não é salva ao desligar; é o próximo passo listado em `README.md`.

**Tema visual:** paleta NES fixa em `etapas/etapa07a11_visor/gfx8.h` (constantes `C_*`). Não há imagens
externas: todo o visual é desenhado com retângulos.

---

*Architecture analysis: 2026-12-10*
