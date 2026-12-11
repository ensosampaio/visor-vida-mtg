---
last_mapped_commit: e8033503cb6613e83a766fa21902fbe9356b9729
last_mapped_at: 2026-12-10
---
# Convenções de código

**Data da análise:** 2026-12-10

Este projeto tem três partes com convenções próprias:

- **Firmware (C++ / Arduino)** em `etapas/` (principal: `etapas/etapa07a11_visor/`) e o rascunho antigo em `rascunho/LifeCounter/` (substituído, não seguir como referência).
- **Simulador no PC** em `simulador/` (`main.cpp`, `arduino_shim.h`, `CMakeLists.txt`).
- **Scripts de apoio** em Python (`docs/fonte/diario.py`, `docs/arte/gerar_gabaritos.py`) e Bash (`docs/playgroup/testar_api.sh`).

Não há formatador nem linter configurado (nenhum `.clang-format`, `.clang-tidy`, `.editorconfig`, `pyproject.toml` ou `.eslintrc` no repositório). A consistência vem da prática do autor, não de ferramenta.

## Idioma

- **Comentários, mensagens do `Serial`, textos da tela e documentação: português do Brasil.** Ex.: `// dedo acabou de encostar` (`etapas/etapa07a11_visor/ui.cpp`), `"ERRO: sem memoria. Confira PSRAM = OPI PSRAM no menu Ferramentas."` (`etapas/etapa07a11_visor/etapa07a11_visor.ino`).
- **Identificadores: inglês** para classes, métodos, variáveis e enums (`Game`, `App`, `newGame`, `applyCommander`, `Counter::Poison`, `Screen::Setup`).
- **Exceção:** nomes de estilos e ações de interface usam termos em português ou mistura: `EST_JOGADOR`, `EST_TURNO`, `gCaixa`, `gBotao`, `renderSetup`, `portaPreencher`, `hitAt`. Siga o padrão do arquivo que você está editando em vez de "traduzir" nomes existentes.
- Textos que aparecem na tela do visor são em **inglês** (`"LIFE"`, `"POISON"`, `"GOES FIRST"`, `"RESUME GAME"`), porque é a linguagem de jogo de Magic. Mensagens de depuração no `Serial` podem ser em português.

## Nomenclatura

**Arquivos:**
- Sketch principal com o mesmo nome da pasta: `etapas/etapa07a11_visor/etapa07a11_visor.ino`. Cada etapa segue `etapaNN_descricao/etapaNN_descricao.ino` (ex.: `etapas/etapa04_touch/etapa04_touch.ino`).
- Arquivos de código em `snake_case` ou minúsculas simples: `game.h`, `game.cpp`, `ui.h`, `ui.cpp`, `gfx8.h`, `plataforma.h`, `placa.h`, `fonte_grande.h`.
- Pares `.h` / `.cpp` com o mesmo nome base (`game.h` + `game.cpp`, `ui.h` + `ui.cpp`, `gfx8.h` + `gfx8.cpp`).
- Arquivos gerados por ferramenta levam um comentário no topo: `fonte8.h` ("Gerada automaticamente"). Não edite à mão; regere.
- Pastas: `snake_case` com prefixo numérico nas etapas (`etapa03_ola`, `etapa07a11_visor`).

**Tipos e classes:** `PascalCase`: `Game`, `App`, `Player`, `State`, `Rect`, `Hit`, `Estilo`, `PlatformHooks`, `LGFX_Placa`, `SerialDoPC`.

**Funções e métodos:** `camelCase` (`newGame`, `applyCommander`, `recentDelta`, `renderPlay`, `addPanelHit`). Funções livres do motor de desenho usam prefixo `g` (`gRet`, `gCaixa`, `gBotao`, `gTexto`, `gNumero`, `gOrigem`). Funções de renderização de tela usam `render` + nome da tela (`renderMenu`, `renderCounters`).

**Variáveis locais e parâmetros:** `camelCase` (`numPlayers`, `wasOut`, `logPage_`).

**Membros privados de classe:** sufixo `_` (`s_`, `undoHead_`, `canvas_`, `hooks_`, `down_`, `pending_`). Vale para membros de `App`, `Game` e `Pending`.

**Variáveis globais e estáticas de módulo:**
- Prefixo `g_` quando global de arquivo (`g_alvo` em `etapas/etapa07a11_visor/ui.cpp`).
- `static` local para estado de quadro (`static bool wasAnimating` dentro de `App::update`).
- Objetos de hardware e de sketch: nome curto em minúsculas (`lcd`, `canvas`, `app`).

**Constantes:**
- `constexpr` dentro de namespace para regras do jogo, em `UPPER_SNAKE`: `MAX_PLAYERS`, `POISON_LETHAL`, `CMDR_LETHAL`, `COALESCE_MS` (`etapas/etapa07a11_visor/game.h`).
- `const` de escopo de arquivo para cores e tempos de interface, também `UPPER_SNAKE`: `LONG_PRESS_MS`, `BRIGHT[]`, `NOME_P[]` (`ui.cpp`).
- Macros `#define` para constantes de tela e motor de desenho: `ESCALA`, `TELA_W`, `TELA_H`, `SEM_TEXTURA` (`gfx8.h`). Em código novo, prefira `constexpr` (como em `game.h`).
- Cores: `C_` + nome (`C_OURO`, `C_VERMELHO`). Cor RGB565 gerada pela macro `RGB565(r, g, b)`.
- Estilos de componente: `EST_` + nome (`EST_BTN_VERDE`, `EST_TOPO_ATIVO`).

**Enums:**
- `enum class` com valores `PascalCase`: `Format::Commander`, `Counter::Life`, `OutReason::Poison`, `Screen::Menu`.
- Enum "simples" de ação da interface: valores `A_` + `SCREAMING_CASE` (`A_MENU_CMDR`, `A_LIFE`, `A_CONFIRM_YES`). Ao criar nova ação, adicione o `A_` no enum `Action` de `ui.h` e o `case` correspondente em `App::perform()`.
- Enums de ícone e alinhamento (`ICO_COROA`, `ESQ`, `CENTRO`, `DIR`) seguem `UPPER_SNAKE` sem `class`.

**Namespace:** o domínio está em `namespace mtg` (`game.h`, `game.cpp`). A interface (`ui.cpp`) faz `using namespace mtg;`. O código novo de regra de jogo deve entrar em `mtg`.

## Estilo de código

**Formatação (observada, não automatizada):**
- Indentação de **2 espaços** em `.ino`, `game.h`, `game.cpp`, `gfx8.h`, `ui.cpp`, `ui.h` e `simulador/*.h`. `simulador/main.cpp` também usa 2 espaços.
- Chaves no mesmo linha do `if`/`for`/`switch` (K&R simplificado). Corpos de uma linha sem chaves são comuns: `if (player >= s_.numPlayers || delta == 0) return;`.
- Vários comandos curtos na mesma linha quando formam um bloco lógico:
  ```cpp
  s_ = State{};
  s_.format = f;
  ```
  e `case` de uma linha só em `switch` de ações (`ui.cpp`, `App::perform`): `case A_MENU_STD: game_.newGame(...); locked_ = false; firstPick_ = -1; screen_ = Screen::Play; break;`.
- Limite de linha: não há regra fixa, mas as linhas costumam passar de 100 colunas em `ui.cpp` e `game.cpp`. Quebre com alinhamento manual quando a lista for longa (ex.: chamadas de `gCaixa`/`addHitL` com argumentos alinhados).
- Lista de enum e inicializadores de tabela alinhados à mão com espaços (ex.: `EST_TURNO` em `ui.cpp`). Mantenha o alinhamento ao editar.

**Linter e formatador:** nenhum configurado. Se adotar um, use `clang-format` com base de 2 espaços e `ColumnLimit` acima de 100, para não reformatar todo o código de uma vez.

**Cabeçalho de arquivo:** todo arquivo começa com comentário de uma linha no formato `// nome.h — descrição curta`, seguido de parágrafo explicando o papel. Exemplos: `// game.h — regras e estado do jogo (sem nada de tela).` e `// arduino_shim.h — imita, no PC, ...`. O `.ino` principal tem bloco `// ====...` com o mapa dos arquivos da pasta.

**Guardas de inclusão:** `#pragma once` em todos os `.h` (não usar `#ifndef`).

**Ordem de `#include`:** bibliotecas da plataforma (`<LovyanGFX.hpp>`, `<Arduino.h>` quando couber) primeiro, depois cabeçalhos locais entre aspas (`"game.h"`, `"placa.h"`). Exemplo em `etapas/etapa07a11_visor/ui.cpp`: `"ui.h"`, `"gfx8.h"`, depois `<stdio.h>`, `<string.h>`, `<algorithm>`.

**Compilação condicional:** a diferença entre placa e simulador fica **só** no `placa.h` (ou em `plataforma.h`), usando `#if defined(LGFX_SDL)` e `#ifdef ARDUINO`. Não espalhe `#ifdef` pelo código de regra ou de interface. Ver `etapas/etapa07a11_visor/placa.h`.

## Padrões de projeto usados

**Separação regra / interface:** `mtg::Game` (`game.h`, `game.cpp`) não inclui nada de tela. `App` (`ui.h`, `ui.cpp`) chama `Game` e desenha. Mantenha essa regra: nenhuma função de `game.cpp` deve chamar `lcd`, `canvas` ou `portaPreencher`.

**Dependência de hardware por ponteiro de função:** `PlatformHooks` em `ui.h` recebe `present`, `setBrightness` e `randomN`. O `.ino` fornece as versões reais. Use esse mecanismo para nova função que dependa da placa, em vez de chamar a API de hardware diretamente em `ui.cpp`.

**Estado de tela como enum:** `App` mantém `Screen screen_` e `Overlay overlay_` (`ui.h`). Um toque muda o estado; `render()` desenha conforme o estado.

**Ações por toque (hit-test):** cada área clicável é registrada com `addHitL`, `addHit` ou `addPanelHit` durante a renderização, e `hitAt()` procura o toque entre os registros (o último desenhado tem prioridade). Ao criar um botão:
```cpp
gBotao(x, by, bw, bh, EST_BTN_VERDE, "RESUME GAME");
addHitL(x, by, bw, bh, A_MENU_RESUME);
```
O texto do rótulo fica em inglês. Coordenadas de `addHitL` são em "pixels 8-bit" (400x240); o método converte para pixels reais (800x480).

**Desenho em quadro único:** tudo é pintado no `LGFX_Sprite canvas` e copiado de uma vez com `present()`. Não desenhe direto em `lcd` dentro da interface.

**Painéis invertidos:** para os jogadores de cima, use `addPanelHit(..., rotated=true, ...)` e `gOrigem(..., true)`. Não reimplemente a inversão de coordenadas.

**Histórico e UNDO:** toda alteração de estado de jogo chama `pushUndo()` antes de mudar (`game.cpp`). Novo tipo de evento deve registrar linha com `addLog()` e aparecer no histórico. Texto de linha do histórico é limitado a `LOG_LEN` caracteres.

**Ponteiro cru para objeto único:** a `App` é criada com `new App(...)` no `setup()` (`etapa07a11_visor.ino`) e nunca é liberada, porque o programa roda para sempre. Não replique esse padrão para objetos temporários.

## Tratamento de erros

- **Entrada inválida em regra:** ignorar silenciosamente com `return` ou **limitar** o valor (clamp). Exemplos em `game.cpp`: `if (player >= s_.numPlayers || delta == 0) return;` e `if (after > 999) after = 999;`.
- **Valores fora do intervalo na interface:** ajustados, não rejeitados (ex.: `if (cmdTarget_ >= n) cmdTarget_ = n > 1 ? 1 : 0;` em `ui.cpp`).
- **Falha de memória no setup:** imprimir no `Serial` e travar com a tela vermelha, como em `etapa07a11_visor.ino`:
  ```cpp
  if (!canvas.createSprite(lcd.width(), lcd.height())) {
    Serial.println("ERRO: sem memoria. ...");
    lcd.fillScreen(TFT_RED);
    while (true) delay(1000);
  }
  ```
- **Retorno booleano para operação que pode não ocorrer:** `Game::undo()` retorna `bool`; `Game::hitAt()` retorna ponteiro ou `nullptr`. Verifique o retorno antes de usar.
- **Sem exceções:** o código não usa `try`/`catch` nem `throw`. O firmware para Arduino não deve ser compilado com exceções.
- **Sem alocação dinâmica na regra:** `Game` usa arrays fixos (`undo_[MAX_UNDO]`, `log_[MAX_LOG][LOG_LEN]`). Mantenha assim: o ESP32 tem memória limitada e o `Game` precisa de tamanho previsível.

## Logging

- **Framework:** `Serial` (`Serial.begin(115200)` no `setup()`). No simulador, `Serial` é o `SerialDoPC` de `simulador/arduino_shim.h`, que escreve no terminal.
- **Quando usar:** mensagens de erro de inicialização e de diagnóstico de hardware (ex.: `Serial.println(texto)` do toque em `etapas/etapa04_touch/etapa04_touch.ino`).
- **Não usar `Serial` no caminho de desenho por quadro:** `ui.cpp` e `game.cpp` não imprimem a cada volta do `loop()`. O histórico do jogo é o log de regra, guardado em `Game::log_`, e aparece na tela (tela LOG).
- `printf`, `snprintf` e `strncpy` são usados para formatar texto de histórico em buffers fixos (`char buf[LOG_LEN]`).

## Comentários

**Quando comentar:**
- Cada arquivo de cabeçalho explica o papel e, quando houver, a restrição de hardware.
- Constantes com unidade ou motivo: `constexpr uint32_t COALESCE_MS = 3000; // toques seguidos em até 3 s viram 1 linha no histórico`.
- Trechos de correção de hardware, com o motivo e o que foi testado. Ex.: `etapas/etapa07a11_visor/placa.h` explica o endereço I2C `0x5D`, a falta do pino de interrupção e a faixa de 480x272 do GT911. **Mantenha esse padrão**: registre o "porquê" de ajuste de placa e a data do teste quando for relevante.
- Regras do jogo que não são óbvias (ex.: "veneno não fica negativo", "21 de um mesmo comandante elimina").

**Quando não comentar:** não repita o que o código diz (`// incrementa i`).

**Estilo:** frases curtas em português, `//` (não `/* */`), e traço longo `—` nos cabeçalhos. Não há Doxygen nem JSDoc.

**Separadores:** blocos grandes separados por linha de traços, por exemplo `// ---------------------------------------------------------------- toques` em `ui.cpp`. Use o mesmo estilo para dividir seções de um arquivo longo.

## Projeto de funções

- **Tamanho:** funções de render e `perform()` são longas (um `switch` com dezenas de casos), e isso é aceito. Regras pequenas (ex.: `Game::isOut`, `Game::alivePlayers`) ficam em uma ou poucas linhas. Não crie funções só para agrupar uma linha.
- **Parâmetros:** tipos pequenos por valor (`uint8_t player`, `int16_t delta`, `uint32_t now`). Objetos grandes por referência (`const State&`, `LGFX_Sprite&`).
- **Tempo:** sempre passar `now` (milissegundos) como parâmetro em vez de chamar `millis()` dentro da regra. Isso mantém `Game` testável no PC sem o hardware.
- **Métodos `const`:** marque métodos que só leem estado (`Game::state() const`, `Game::outReason(...) const`).
- **Tipos de inteiro:** `int16_t` para vida, veneno e dano; `uint8_t` para índice de jogador; `uint32_t` para tempo. Respeite os tipos de `game.h` ao adicionar campo, porque `State` é copiado para o UNDO.
- **Valores de retorno:** `int` com `-1` para "nenhum" (`winner()`, `turnPlayer()`), `nullptr` para "não achou" (`hitAt()`), `bool` para sucesso (`undo()`).

## Organização de módulos

- **Cabeçalho (`.h`):** declara classe, enum, constante. Não contém implementação, exceto funções `inline` muito pequenas (`Game::restart()`, `Game::started()`) e `static` de uso local.
- **Implementação (`.cpp`):** cada `.cpp` tem seu `.h` de mesmo nome, incluído no topo.
- **Sem arquivos "barril" (index.h):** cada módulo é incluído diretamente.
- **Variáveis globais:** `static` no arquivo (escopo interno). Evite variável global exportada.
- **Entrada do programa:** `setup()` e `loop()` no `.ino`. O `loop()` deve continuar curto: lê o toque, repassa para `app->update(...)` e espera `delay(10)`.

**Onde colocar código novo:**
- Regra de jogo (contadores, turno, eliminação) → `etapas/etapa07a11_visor/game.h` e `game.cpp`.
- Tela, botão, toque → `etapas/etapa07a11_visor/ui.h` e `ui.cpp`.
- Desenho primitivo (caixa, texto, ícone) → `gfx8.h` / `gfx8.cpp`.
- Diferença de hardware → `placa.h` (não em outro lugar).

## Convenções do simulador e dos scripts

**C++ do simulador (`simulador/`):** mesmo estilo do firmware (2 espaços, comentários em português, `#pragma once`). `arduino_shim.h` imita apenas as funções do Arduino que os sketches usam: `Serial`, `delay`, `millis` e `random`. Não adicione funções de Arduino ao shim sem uso real em um sketch.

**CMake:** variáveis em `UPPER_SNAKE` com `set(... CACHE ...)` (ex.: `SKETCH`, `LOVYANGFX_DIR`). Mensagens de erro em português (`message(FATAL_ERROR "Sketch não encontrado: ...")`).

**Python (`docs/fonte/diario.py`, `docs/arte/gerar_gabaritos.py`):**
- Funções e variáveis em `snake_case` (`def caixa`, `def on_page`, `def fonte`) e constantes em `UPPER_SNAKE` (`LINHA`, `OUT`).
- Strings e textos de saída em português; `print` simples para confirmar (`print("ok", OUT)`).
- Sem type hints nem docstrings.
- Dados do diário ficam em listas de tuplas literais no próprio arquivo.

**Bash (`docs/playgroup/testar_api.sh`):**
- Começa com `#!/usr/bin/env bash` e `set -euo pipefail`.
- Cabeçalho de comentários com uso, requisitos e aviso de segurança.
- Funções auxiliares com `local` e nomes em minúsculas (`get`, `py`).
- Variáveis de ambiente opcionais com valor padrão: `BASE="${PLAYGROUP_BASE:-...}"`.
- Nunca grave chave, token ou resposta com dados da conta no repositório. O script grava em `docs/playgroup/respostas/` (ignorada pelo `.gitignore`).

## Segredos e dados pessoais

- Não coloque chave de API, token ou senha em `.ino`, `.h`, `.py` ou `.sh`. O `testar_api.sh` lê a chave com `read -s` ou da variável `PLAYGROUP_KEY`.
- Não commitar `docs/playgroup/respostas/` (já está em `.gitignore`).

---

*Análise de convenções: 2026-12-10*
