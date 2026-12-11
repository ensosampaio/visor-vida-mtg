---
last_mapped_commit: e8033503cb6613e83a766fa21902fbe9356b9729
last_mapped_at: 2026-12-10
---
# Estrutura do Código

**Analysis Date:** 2026-12-10

## Layout de Diretórios

```
visor-vida-mtg/                      # raiz do repositório Git
├── etapas/                          # firmware em etapas (aprendizado + versão final)
│   ├── etapa03_ola/                 # Etapa 3: acender a tela e escrever texto
│   ├── etapa04_touch/               # Etapa 4: toque na tela
│   ├── etapa05_painel/              # Etapa 5: um painel de jogador
│   ├── etapa06_quatro_paineis/      # Etapa 6: quatro painéis, dois girados 180°
│   └── etapa07a11_visor/            # Etapas 7 a 11: o visor completo (versão final)
├── simulador/                       # roda os .ino no PC (SDL2 + LovyanGFX)
├── rascunho/LifeCounter/            # primeiro rascunho, obsoleto (não compilado)
├── docs/                            # documentação, arte, estudos e diário
│   ├── arte/                        # briefing e gabaritos de arte (PNG, PDF, script)
│   ├── fonte/                       # script do diário e imagens dele
│   └── playgroup/                   # estudo da API do Playgroup.gg e script de teste
├── Diario_do_Projeto.pdf            # diário do projeto (gerado por docs/fonte/diario.py)
├── README.md                        # apresentação, hardware, instruções de gravação
├── .gitattributes                   # marca PDF e imagens como binários
├── .gitignore                       # ignora simulador/build, simulador/LovyanGFX, respostas da API
└── .planning/codebase/              # documentos de mapeamento (este arquivo e os irmãos)
```

Arquivos não rastreados pelo Git (por exemplo, `Visor_Vida_MTG_Assets_16bit_e_8bit.zip` na raiz) não fazem
parte do código e não devem ser usados como referência.

## Propósito dos Diretórios

**`etapas/`:**
- Propósito: o projeto contado em etapas. Cada subpasta é um sketch independente do Arduino, com `README.md`
  (guia), `placa.h` e um ou mais arquivos `.ino`, além de prints do simulador.
- Contém: arquivos `.ino`, `.h`, `.cpp`, `.md` e `.png`.
- Chaves: `etapas/etapa07a11_visor/` é a versão final e a única que deve ser editada para novas funções.
  As etapas 03 a 06 são de aprendizado e não devem ser alteradas para incluir código novo do visor.

**`etapas/etapa07a11_visor/`:**
- Propósito: o programa completo do contador.
- Contém: `etapa07a11_visor.ino` (entrada), `game.h`/`game.cpp` (regras), `ui.h`/`ui.cpp` (interface),
  `gfx8.h`/`gfx8.cpp` (motor 8-bit), `fonte8.h` e `fonte_grande.h` (fontes em pixel art), `placa.h` e
  `plataforma.h` (plataforma), além de `README.md` e prints `07_*.png` a `11_*.png`.
- Chaves: `game.*` não pode incluir nada de tela; `ui.*` é a única parte que chama `gfx8` e `LovyanGFX`.

**`simulador/`:**
- Propósito: compilar e rodar qualquer `etapas/*/*.ino` numa janela de 800x480 no PC (Linux).
- Contém: `CMakeLists.txt`, `main.cpp`, `arduino_shim.h`, `README.md`.
- Gerado e ignorado pelo Git: `simulador/build/`, `simulador/LovyanGFX/` (clonada com `git clone`).

**`rascunho/LifeCounter/`:**
- Propósito: arquivo histórico do primeiro rascunho. O `README.md` da raiz diz que ele foi substituído por
  `etapas/etapa07a11_visor/`.
- Contém: `LifeCounter.ino`, `game.cpp`, `game.h`, `ui.cpp`, `ui.h`.
- Não editar. Não é compilado pelo simulador.

**`docs/`:**
- Propósito: material de apoio que não é código de firmware.
- `docs/arte/`: `BRIEFING_ARTE.md`, `Briefing_Arte.pdf`, gabaritos PNG e `gerar_gabaritos.py`. Os gabaritos são
  referência visual do tema.
- `docs/fonte/`: `diario.py` (gera `Diario_do_Projeto.pdf`) e as imagens que ele usa (`b.jpg`, `c.jpg`,
  `etapa03_simulador.png`, `visor_jogo.png`).
- `docs/playgroup/`: `ESTUDO_API_PLAYGROUP.md` (estudo da API), `Estudo_API_Playgroup.pdf` e `testar_api.sh`
  (script de teste da chave). A pasta `docs/playgroup/respostas/` é ignorada pelo Git.

## Localizações-Chave

**Pontos de entrada:**
- `etapas/etapa07a11_visor/etapa07a11_visor.ino`: `setup()` e `loop()` do programa final.
- `simulador/main.cpp`: `main()` do simulador; inclui o `.ino` escolhido.

**Configuração:**
- `etapas/etapa07a11_visor/placa.h`: escolha entre placa e simulador (`LGFX_SDL`) e ajustes do touch GT911.
  O mesmo arquivo (idêntico) está em todas as etapas, inclusive em `etapa03_ola`, `etapa04_touch`,
  `etapa05_painel` e `etapa06_quatro_paineis`.
- `simulador/CMakeLists.txt`: caminho da LovyanGFX (`LOVYANGFX_DIR`) e do sketch (`SKETCH`).
- `.gitignore` e `.gitattributes` na raiz.

**Regras de jogo (lógica pura):**
- `etapas/etapa07a11_visor/game.h`: constantes de regra (`POISON_LETHAL`, `CMDR_LETHAL`, `MAX_UNDO`, `MAX_LOG`),
  `struct State`, `class Game`.
- `etapas/etapa07a11_visor/game.cpp`: implementação (`newGame`, `change`, `applyCommander`, `passTurn`,
  `undo`, `addLog`, `outReason`, `winner`).

**Interface:**
- `etapas/etapa07a11_visor/ui.h`: `class App`, `enum Screen`, `enum Action`, `struct Hit`, `struct PlatformHooks`.
- `etapas/etapa07a11_visor/ui.cpp`: `App::update()` (ciclo de toque), `App::perform()` (ações),
  `App::render()` (despacho), `renderMenu()`, `renderSetup()`, `renderPlay()`, `renderPanel()`,
  `renderCounters()`, `renderCmdr()`, `renderLog()`, `renderConfirm()`, `layoutPanels()`, `topBar()`.

**Desenho:**
- `etapas/etapa07a11_visor/gfx8.h`: paleta `C_*`, `struct Estilo`, funções `g*` públicas.
- `etapas/etapa07a11_visor/gfx8.cpp`: implementação dos estilos, texto, caixas, botões, ícones, fundo estrelado.
- `etapas/etapa07a11_visor/fonte8.h`: `FONTE8[64][8]`, fonte 5x7 em negrito.
- `etapas/etapa07a11_visor/fonte_grande.h`: `FONTE_GRANDE[12][10]`, algarismos 8x10 (0-9, `-`, `+`).

**Testes:**
- Não há pasta de testes automatizados. A verificação é feita no simulador (`simulador/`) e na placa.
  Os prints de verificação ficam nas pastas das etapas (ex.: `etapas/etapa07a11_visor/08_jogo.png`).

## Convenções de Nomenclatura

**Arquivos:**
- Pastas das etapas: `etapaNN_assunto` com dois dígitos (`etapa03_ola`, `etapa06_quatro_paineis`). Exceção
  documentada: `etapa07a11_visor`, que agrupa as etapas 7 a 11.
- Sketch principal: o mesmo nome da pasta (`etapa04_touch/etapa04_touch.ino`). O simulador depende disso
  para achar o arquivo.
- Cabeçalhos e fontes: minúsculas, sem acento (`fonte_grande.h`, `gfx8.cpp`, `placa.h`).
- Prints do README: `NN_tela.png` na ordem da etapa (`07_menu.png`, `08_jogo.png`, `11_historico.png`).
- Documentos de projeto: maiúsculas (`README.md`, `ESTUDO_API_PLAYGROUP.md`, `BRIEFING_ARTE.md`).

**Diretórios:**
- Minúsculas, com `_` como separador (`quatro_paineis`, `etapa07a11_visor`). Exceção: `rascunho/LifeCounter/`
  e `docs/playgroup/`, que mantêm o nome original.

**Código C++:**
- Tipos e classes: `PascalCase` (`Game`, `App`, `State`, `Estilo`, `Hit`, `Rect`, `PlatformHooks`).
- Namespace de regras: `mtg`.
- Funções de desenho do motor `gfx8`: prefixo `g` (`gCaixa`, `gBotao`, `gNumeroGrande`, `gOrigem`).
- Constantes de cor: prefixo `C_` (`C_OURO`, `C_VERMELHO`), definidas por `RGB565(...)`.
- Estilos: prefixo `EST_` (`EST_JOGADOR`, `EST_BTN_AZUL`, `EST_TURNO`).
- Constantes de regra e de layout: `MAIUSCULAS` (`POISON_LETHAL`, `MAX_UNDO`, `LONG_PRESS_MS`).
- Ações de toque: prefixo `A_` no `enum Action` (`A_LIFE`, `A_TOP_UNDO`, `A_CMD_APPLY`).
- Membros privados de classe: sufixo `_` (`s_`, `game_`, `hits_`, `screen_`).
- Funções de tela da interface: `render` + nome da tela (`renderMenu`, `renderCmdr`).
- Identificadores e comentários: em português (`etapa07a11_visor`, `renderPanel`, `addHitL`); os nomes de
  funções da biblioteca (`fillRect`, `getTouch`, `pushSprite`) ficam em inglês.
- Macros de plataforma: `LGFX_SDL`, `ARDUINO`, `PROGMEM`.

## Onde Colocar Código Novo

**Nova regra do jogo (ex.: contador de dano novo, nova condição de derrota):**
- Declarar em `etapas/etapa07a11_visor/game.h` (constante, campo de `State` ou método de `Game`).
- Implementar em `etapas/etapa07a11_visor/game.cpp`.
- Não incluir `ui.h`, `gfx8.h` nem `LovyanGFX.hpp` nesse arquivo. Toda mudança precisa passar pelo `State`,
  para que o UNDO continue funcionando (o `pushUndo()` copia só o `State`).

**Nova tela ou novo estado de tela:**
- Adicionar o valor em `enum class Screen` (`ui.h`).
- Criar `renderNovaTela()` em `ui.cpp`, declarar em `ui.h` na seção "desenho".
- Incluir o caso no `switch` de `App::render()` (`ui.cpp`).
- Criar as ações de toque como novos valores de `enum Action` (`ui.h`) e os casos correspondentes em
  `App::perform()` (`ui.cpp`).
- Usar `addHitL(...)` para botões em coordenadas de 400x240 (converte para pixels reais) ou `addHit(...)` para
  coordenadas reais de 800x480.

**Novo componente visual (botão, caixa, ícone):**
- Função genérica no motor: `etapas/etapa07a11_visor/gfx8.cpp`, declarada em `gfx8.h`, com prefixo `g`.
- Cores: usar as constantes `C_*` de `gfx8.h`. Estilos novos vão para o bloco de estilos de `gfx8.cpp`
  (`const Estilo EST_...`) com `extern` em `gfx8.h`, ou para `ui.cpp` se só valerem para uma tela (como `EST_TURNO`).
- Fontes e glifos: `fonte8.h` ou `fonte_grande.h` (o formato está no comentário do arquivo).

**Nova função de hardware (ex.: brilho, salvamento, bateria):**
- Adicionar um campo em `struct PlatformHooks` (`ui.h`), implementar a função em `etapa07a11_visor.ino`
  e passar o ponteiro no construtor de `App`.
- Se for hardware específico, a configuração fica em `etapas/etapa07a11_visor/placa.h`.

**Novo sketch de etapa de aprendizado:**
- Criar `etapas/etapaNN_nome/etapaNN_nome.ino`, copiar `placa.h` da etapa anterior (é idêntico), escrever o
  `README.md` da etapa e salvar os prints.
- Para o simulador rodar a nova etapa, use `cmake -B build -DSKETCH=../etapas/etapaNN_nome/etapaNN_nome.ino`.
  Os `.cpp` da pasta entram na compilação sozinhos.

**Testes:**
- Não há estrutura de teste no repositório. Para lógica de regra, a forma mais simples é criar um programa de PC
  que inclua `game.h` e `game.cpp` (como faz a separação das regras). Não existe pasta dedicada.

**Utilitários:**
- Funções de cor e desenho genéricas: `gfx8.cpp`.
- Funções de tempo, número aleatório e serial do PC: `simulador/arduino_shim.h` (só no simulador).

## Diretórios Especiais

**`simulador/build/`:**
- Propósito: saída do CMake e binário `simulador`.
- Gerado: sim (pelo `cmake -B build`).
- Commitado: não (ignorado pelo `.gitignore`).

**`simulador/LovyanGFX/`:**
- Propósito: biblioteca gráfica clonada para compilar o simulador.
- Gerado: sim (pelo `git clone --depth 1`).
- Commitado: não (ignorado pelo `.gitignore`).

**`docs/playgroup/respostas/`:**
- Propósito: respostas da API do Playgroup, com dados da conta.
- Gerado: sim (pelo `testar_api.sh`).
- Commitado: não (ignorado pelo `.gitignore`).

**`etapas/*/` (prints `.png`):**
- Propósito: capturas do simulador ou da placa, usadas no README.
- Gerado: não (são capturas manuais).
- Commitado: sim, e marcados como binários por `.gitattributes`.

**`.planning/`:**
- Propósito: documentos de planejamento e de mapeamento do código gerados pelo GSD.
- Commitado: decidido pelo fluxo do GSD (não há regra no `.gitignore`).

---

*Structure analysis: 2026-12-10*
