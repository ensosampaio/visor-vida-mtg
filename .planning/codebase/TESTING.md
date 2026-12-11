---
last_mapped_commit: e8033503cb6613e83a766fa21902fbe9356b9729
last_mapped_at: 2026-12-10
---
# Padrões de teste

**Data da análise:** 2026-12-10

## Resumo

- **Não há framework de testes automatizados** no repositório: nenhum arquivo `*test*`, `*spec*`, pasta `tests/`, `CMakeLists` com `enable_testing()`, `pytest`, `unittest`, `gtest` ou `catch2`.
- O teste real acontece em **duas camadas**, ambas manuais ou semi-manuais:
  1. **Simulador no PC** (`simulador/`): compila o mesmo `.ino` para uma janela de 800x480 e o mouse faz o papel do dedo.
  2. **Placa de verdade** (Sunton ESP32-8048S043C): teste feito pelo autor em 10/12/2026, documentado em `README.md` (raiz) e em `etapas/etapa07a11_visor/README.md`.
- Não há cobertura de código medida nem meta de cobertura.

## Framework de teste

**Runner:** nenhum.

**Biblioteca de asserção:** nenhuma.

**Configuração:** não existe arquivo de configuração de teste.

**Comandos de execução (os únicos que existem):**

```bash
# Compilar e rodar o simulador de uma etapa (no Fedora, a partir de simulador/)
cmake -B build -DSKETCH=../etapas/etapa07a11_visor/etapa07a11_visor.ino
cmake --build build -j
./build/simulador

# Trocar de etapa: mude só o caminho do -DSKETCH (refaça o cmake -B)
cmake -B build -DSKETCH=../etapas/etapa04_touch/etapa04_touch.ino

# Gravar na placa (arduino-cli, no PC Windows)
arduino-cli compile --fqbn "esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi" -u -p COM3 etapas/etapa07a11_visor

# Testar a API do Playgroup (só leituras; pede a chave na hora)
bash docs/playgroup/testar_api.sh
```

Não há comando de "rodar todos os testes".

## Onde estão os testes

**Não há arquivo de teste.** A verificação de cada etapa é feita pelo próprio programa:

| Etapa | Como se verifica | Referência |
|---|---|---|
| 3 — Olá | Texto na tela e linha no `Serial` | `etapas/etapa03_ola/README.md` |
| 4 — Touch | Ponto desenhado no toque, coordenadas no `Serial` | `etapas/etapa04_touch/etapa04_touch.ino` |
| 5 a 6 — Painéis | Painéis desenhados e toque dentro de cada um | `etapas/etapa05_painel/README.md`, `etapas/etapa06_quatro_paineis/README.md` |
| 7 a 11 — Visor completo | Roteiro manual por tela (menu, configuração, turno, veneno, comandante, histórico) | `etapas/etapa07a11_visor/README.md` |

**Padrão de nome:** não se aplica (não há arquivo de teste). Se criar testes, use `test_<modulo>.cpp` ao lado do código de `etapas/etapa07a11_visor/` ou em uma pasta `tests/` na raiz, sem misturar com os sketches (o `CMakeLists.txt` do simulador faz `GLOB` de `*.cpp` na pasta do sketch, então um teste dentro dessa pasta entraria no firmware).

## Estrutura de um teste (quando for necessário)

Não existe padrão a seguir. A forma mais simples compatível com o projeto é um programa C++ de linha de comando que inclui só `game.h` e `game.cpp`, que não dependem de Arduino nem de tela (`game.h` inclui apenas `<stdint.h>`; `game.cpp` inclui `<stdio.h>` e `<string.h>`). Exemplo de como seria, sem framework:

```cpp
// tests/test_game.cpp (proposta; não existe ainda)
#include "../etapas/etapa07a11_visor/game.h"
#include <cstdio>

static int falhas = 0;
#define CHECA(cond) do { if (!(cond)) { std::printf("FALHOU %s:%d: %s\n", __FILE__, __LINE__, #cond); falhas++; } } while (0)

int main() {
  mtg::Game g;
  g.newGame(mtg::Format::Commander, 4, 40);
  g.change(0, mtg::Counter::Life, -5, 0);
  CHECA(g.state().p[0].life == 35);
  g.flush();
  CHECA(g.logCount() >= 2);            // "NEW GAME" + "P1 LIFE -5 = 35"
  g.change(1, mtg::Counter::Poison, 10, 0);
  g.flush();
  CHECA(g.isOut(1));                   // 10 de veneno elimina
  return falhas ? 1 : 0;
}
```

Compilação no PC (sem CMake, sem Arduino): `g++ -std=c++17 -Wall -Wextra tests/test_game.cpp etapas/etapa07a11_visor/game.cpp -o test_game`.

Isso é uma sugestão. Hoje o projeto não tem nenhum teste desse tipo.

## Mocking

**Framework:** nenhum.

**Como o código se prepara para simulação (existe, e é o mecanismo real):**
- **Hardware por ponteiro de função:** `PlatformHooks` (`etapas/etapa07a11_visor/ui.h`) recebe `present`, `setBrightness` e `randomN`. O `.ino` fornece as versões reais (`etapa07a11_visor.ino`: `present()`, `setBrightness()`, `randomN()`). Um teste pode fornecer funções falsas para `randomN` e verificar o sorteio do FIRST sem hardware.
- **Shim do Arduino:** `simulador/arduino_shim.h` troca `Serial`, `delay`, `millis` e `random` por versões de PC. O sketch não muda.
- **Troca de tela em um único arquivo:** `etapas/etapa07a11_visor/placa.h` escolhe `LGFX` do simulador (`LGFX_SDL`, janela 800x480) ou da placa. Não espalhe essa escolha pelo código.
- **Relógio como parâmetro:** as regras recebem `uint32_t now` em vez de chamar `millis()` (`Game::change`, `Game::tick`, `Game::applyCommander`). Passe o tempo explicitamente para testar o agrupamento de 3 s (`COALESCE_MS`) e o "desfazer".

**O que mockar (quando houver teste):**
- `randomN` (resultado do FIRST).
- `now` (tempo) para testar agrupamento de histórico e toque longo.
- `present` e `setBrightness` (não têm efeito no teste de regra).

**O que NÃO mockar:**
- `mtg::Game`. É a regra inteira e não tem dependência externa; teste com a classe real.
- O motor de desenho (`gfx8`) em testes de regra. O visual só é verificado no simulador ou na placa.

## Dados de teste (fixtures)

- **Não há fixtures.** Os estados de jogo são criados pelo próprio código: `newGame(Format::Commander, 4, 40)` ou `Format::Standard` com 2 jogadores e 20 de vida (`ui.cpp`, `App::perform`).
- Os números de vida iniciais válidos estão em `ui.cpp` (`lifes[] = {20, 30, 40}` em `renderSetup`) e no botão STANDARD (20 de vida, 2 jogadores).
- **Dados da API do Playgroup:** as respostas ficam em `docs/playgroup/respostas/`, gerada pelo `testar_api.sh`, e estão no `.gitignore`. Não usar essas respostas como fixture versionada, porque contêm dados da conta.

## Cobertura

**Requisito:** nenhum. Não há ferramenta de cobertura configurada (`gcov`, `lcov`, `gcovr`).

**Como medir (se for preciso):** compile `game.cpp` com `--coverage` e um teste host, como no exemplo acima. Não é possível medir cobertura do firmware no ESP32 com a configuração atual.

## Tipos de teste

**Unitários:** nenhum automatizado. O candidato natural é `game.cpp`/`game.h` (regra pura, sem tela). Regras que mais se beneficiariam:
- eliminação por vida ≤ 0, por 10 de veneno e por 21 de dano de comandante (`Game::outReason`);
- agrupamento de histórico em 3 s (`Game::change`, `Game::flush`);
- `undo()` restaurando estado e linhas de histórico (`Game::pushUndo`, `Game::undo`);
- `passTurn()` pulando eliminados e subindo a rodada (`Game::passTurn`);
- limite de 4 jogadores e de 999 de vida/contador (`newGame`, `change`).

**Integração:** a integração entre `App` e `Game` (toques → regras → desenho) é testada **só no simulador**, rodando o `.ino` completo. Não há harness de integração separado.

**Simulação:** o simulador roda o `loop()` de verdade (`simulador/main.cpp`: `setup()` uma vez, `loop()` até a janela fechar). Serve para ver a tela e clicar com o mouse.

**Hardware (placa):** o teste final. Itens que **só** a placa confirma (conforme `etapas/etapa07a11_visor/README.md` e `README.md` da raiz):
- resposta do touch GT911 (endereço `0x5D`, sem pino de interrupção, faixa 480x272 — ver `etapas/etapa07a11_visor/placa.h`);
- cores e brilho da tela real;
- memória PSRAM para o sprite de 800x480x2 bytes (768 KB) — falha no `createSprite` trava com tela vermelha.

**E2E:** não usado.

## Teste manual: roteiro usado

O autor testou no simulador e na placa (10/12/2026). O roteiro, conforme `docs/fonte/diario.py`, cobre:
- 1 a 4 jogadores;
- LOCK (trava contra toques);
- FIRST (sorteio de quem começa);
- RESET com confirmação;
- veneno e energia;
- dano de comandante;
- histórico (LOG, NEWER/OLDER, CLEAR LOG).

Ao testar um toque novo, verifique: (1) o toque cai no botão certo (`hitAt`), (2) a regra muda o valor esperado, (3) a linha de histórico aparece e (4) UNDO a desfaz.

## Toques automáticos no simulador: não encontrados

`docs/fonte/diario.py` (linhas 137 e 144) diz que as etapas foram "testadas no simulador com toques automáticos". **Não há script, arquivo ou flag de toque automático no repositório rastreado**: `simulador/main.cpp`, `simulador/arduino_shim.h`, `simulador/CMakeLists.txt` e `simulador/README.md` não têm nenhum mecanismo desse tipo, e `git ls-files` não lista nada parecido. Também não há nada não rastreado em `simulador/` (`git status --ignored` mostra só o ZIP não relacionado).

Se os toques automáticos existem em outro lugar (outra máquina, arquivo não commitado, ou ferramenta externa como `xdotool`), o caminho deve ser documentado aqui e, idealmente, commitado em `simulador/`. Sem isso, o teste automatizado não é reprodutível.

## Como adicionar um teste novo (roteiro)

1. Para regra de jogo: adicione o caso em um teste host (ver exemplo acima) e rode com `g++ -std=c++17`.
2. Para tela ou toque: rode o simulador da etapa com `cmake --build build -j && ./build/simulador`, faça o toque com o mouse e confira o `Serial` no terminal.
3. Para hardware: grave na placa com `arduino-cli compile ... -u -p COM3` e registre o resultado no `README.md` da etapa.

## Pontos de atenção

- **`game.cpp` é testável, mas nenhum teste existe.** Qualquer mudança em `Game` (turno, UNDO, histórico) hoje depende de conferência manual.
- **`placa.h` não pode ser testado no PC.** Mudanças de touch, endereço I2C ou tamanho de tela só se confirmam na placa.
- **Compilação no simulador não prova o comportamento na placa**: o próprio `simulador/README.md` avisa que cores, posição e velocidade podem diferir.

---

*Análise de testes: 2026-12-10*
