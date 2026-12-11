---
last_mapped_commit: e8033503cb6613e83a766fa21902fbe9356b9729
last_mapped_at: 2026-12-10
---
<!-- refreshed: 2026-12-10 -->
# Preocupações do Codebase

**Data da análise:** 2026-12-10

Este documento lista dívida técnica, bugs prováveis, riscos de segurança, gargalos, pontos frágeis e lacunas de teste do projeto **Visor de Vida MTG** (firmware ESP32-S3 da Sunton ESP32-8048S043C, tela 800x480 com touch GT911). O firmware principal é `etapas/etapa07a11_visor/`. A pasta `rascunho/` é uma versão antiga e não é mais o alvo de desenvolvimento.

Os itens marcados como **não verificado na placa** são hipóteses a confirmar com hardware. A análise foi feita lendo o código; não houve compilação nem medição de desempenho nesta rodada.

## Dívida Técnica

**`placa.h` duplicado em cinco etapas:**
- Problema: o mesmo arquivo existe em `etapas/etapa03_ola/placa.h`, `etapas/etapa04_touch/placa.h`, `etapas/etapa05_painel/placa.h`, `etapas/etapa06_quatro_paineis/placa.h` e `etapas/etapa07a11_visor/placa.h`. Hoje os cinco têm o mesmo hash (MD5 `f1035fb37a59364aca007468a6fa44d7`), porque o ajuste do touch GT911 foi copiado para todos.
- Arquivos: `etapas/*/placa.h`
- Impacto: qualquer ajuste de hardware (endereço I2C, `pin_int`, faixa de touch, pinos) precisa ser replicado em cinco lugares. Uma cópia esquecida gera comportamento diferente entre etapas, o que é difícil de notar.
- Correção sugerida: manter uma única cópia de `placa.h` (por exemplo em uma pasta `comum/`) e copiá-la apenas no momento de montar cada etapa, ou aceitar a duplicação e criar um teste de consistência simples (comparar hashes) antes de cada commit que toque `placa.h`.

**`rascunho/LifeCounter/` é código obsoleto que ainda está versionado:**
- Problema: `rascunho/LifeCounter/game.cpp`, `game.h`, `ui.cpp`, `ui.h` e `LifeCounter.ino` são uma versão anterior das regras e da interface. `game.cpp` e `game.h` já divergem de `etapas/etapa07a11_visor/`, e `ui.cpp` tem cerca de 790 linhas de diferença.
- Arquivos: `rascunho/LifeCounter/`
- Impacto: quem procurar "a" implementação do contador pode editar o arquivo errado. Correções feitas no visor não chegam ao rascunho, e vice-versa.
- Correção sugerida: remover `rascunho/` do branch principal (o histórico do Git preserva a versão) ou marcá-la de forma explícita como arquivada. O `README.md` já diz que ela foi substituída; a remoção elimina a ambiguidade.

**Pasta `simulador/` depende de LovyanGFX clonada à parte:**
- Problema: `simulador/CMakeLists.txt` espera a biblioteca em `simulador/LovyanGFX/`, que está no `.gitignore`. O build quebra sem o `git clone` manual descrito em `README.md`.
- Arquivos: `simulador/CMakeLists.txt`, `.gitignore`
- Impacto: a primeira compilação no PC exige passos manuais e é fácil errar a versão da biblioteca. O `README.md` testa apenas Fedora, enquanto o uso atual é no Windows.
- Correção sugerida: documentar a versão testada da LovyanGFX (hoje só consta "1.3.1" para a IDE) e indicar que o simulador é Linux-first.

**Configuração de placa repetida em documentação e em comandos:**
- Problema: `FlashSize=16M,PSRAM=opi` aparece em `README.md`, `etapas/etapa03_ola/README.md`, `etapas/etapa07a11_visor/etapa07a11_visor.ino` e em `docs/fonte/diario.py`.
- Impacto: mudança de placa ou de partição exige atualizar vários textos.
- Correção sugerida: concentrar a configuração de build em um só lugar (por exemplo, o `README.md` raiz) e referenciá-la nos demais.

**Sem testes automatizados para as regras:**
- Problema: `etapas/etapa07a11_visor/game.cpp` é C++ puro (sem dependência de Arduino nem de tela), mas não existe nenhum teste para ele. A regra de eliminação, o agrupamento do histórico, o UNDO e a rodada do turno são validados apenas manualmente.
- Arquivos: `etapas/etapa07a11_visor/game.cpp`, `etapas/etapa07a11_visor/game.h`
- Impacto: os bugs listados em "Bugs Conhecidos" passaram despercebidos. Mudanças futuras (como a persistência da etapa 12) podem quebrar as regras sem aviso.
- Correção sugerida: criar testes unitários (por exemplo, um executável de teste no `simulador/CMakeLists.txt`) para `mtg::Game`, cobrindo `change`, `flush`, `undo`, `passTurn`, `applyCommander` e `outReason`.

## Bugs Conhecidos e Prováveis

**UNDO corrompe as linhas mais antigas do histórico quando o buffer está cheio:**
- Sintoma: depois de um UNDO com 200 ou mais linhas no histórico, a linha mais antiga exibida mostra o texto de um evento mais recente. O número `#n` continua correto, mas o texto não.
- Arquivos: `etapas/etapa07a11_visor/game.cpp` (`Game::undo`, `Game::addLog`, `Game::logLine`), `etapas/etapa07a11_visor/game.h` (`log_`, `MAX_LOG`).
- Causa: o `undo()` volta `logTotal_` para o valor guardado no snapshot, mas o buffer circular de 200 posições já foi sobrescrito pelas linhas escritas depois desse snapshot. A linha de índice `L-200` ocupa a mesma posição que `L`, que foi gravada depois.
- Gatilho: partida com mais de 200 linhas no histórico, seguida de UNDO.
- Solução: guardar no snapshot apenas o número de linhas necessárias, ou não restaurar `logTotal_` (registrar "UNDO" como evento novo). A alternativa mais simples é gravar uma linha `UNDO` e manter o histórico crescendo.
- Gravidade: baixa, porque afeta só a linha mais antiga exibida e só depois de muitas ações.

**Turno pode ser atribuído a jogador eliminado:**
- Sintoma: um jogador eliminado pode ficar com o turno. Nenhum painel mostra "YOUR TURN" até o próximo PASS TURN.
- Arquivos: `etapas/etapa07a11_visor/ui.cpp` (`App::renderPanel`, o toque longo de `A_SET_TURN`), `etapas/etapa07a11_visor/game.cpp` (`Game::setTurn`).
- Causa: a área de toque longo do meio do painel é adicionada mesmo quando o painel está eliminado (`out`), e `Game::setTurn` não verifica `isOut(p)`.
- Solução: não adicionar o toque longo quando `out` for verdadeiro, e recusar `setTurn` para jogador eliminado em `game.cpp`.
- Gravidade: baixa.

**Comandante próprio em partida de 1 jogador:**
- Sintoma: em Commander com 1 jogador, o botão de comandante ainda aparece e permite aplicar dano do jogador a si mesmo.
- Arquivos: `etapas/etapa07a11_visor/ui.cpp` (`App::perform`, `A_ICON_CMDR`; `App::renderPlay`).
- Causa: o ícone de comandante é desenhado sempre, mesmo com `numPlayers() == 1`.
- Solução: ocultar `iconButton(149, ...)` quando houver um jogador só, ou tratar explicitamente.
- Gravidade: baixa.

**Dano negativo e vida com quatro algarismos:**
- Sintoma: a vida pode chegar a `-999` (`Game::change` limita em `±999`). `ui.cpp` usa `tresDig` apenas para `life >= 100` ou `life <= -10`, então `-100` a `-999` (quatro caracteres) pode sobrepor a borda do painel.
- Arquivos: `etapas/etapa07a11_visor/ui.cpp` (`App::renderPanel`, cálculo de `tresDig` e `k`), `etapas/etapa07a11_visor/fonte_grande.h`.
- Solução: ajustar a escala de `k` para vida com quatro caracteres ou limitar a vida a `-99` na exibição.
- Gravidade: baixa; cosmético, mas só depende de uma situação rara.

**Sorteio do FIRST pode não ser aleatório:**
- Sintoma: o sorteio pode sempre dar o mesmo resultado.
- Arquivos: `etapas/etapa07a11_visor/etapa07a11_visor.ino` (`randomN` chama `random(n)`).
- Causa: não há `randomSeed()` no `setup()`. Em Arduino clássico, `random()` sem semente repete a mesma sequência. Não foi possível confirmar o comportamento da versão do core ESP32 usada (esp32 4.0.0, citado no `README.md`).
- Verificação: **não verificado na placa**. Testar ligando a placa várias vezes e anotando o primeiro sorteado.
- Solução caso confirme: chamar `randomSeed(esp_random())` ou similar em `setup()`.

## Riscos de Segurança

**Chave da API do Playgroup em planejamento (etapa 13):**
- Risco: a chave dá acesso à conta do usuário, inclusive para enviar eventos em partidas. Se for gravada no código, no Git ou em logs, fica exposta.
- Arquivos: `docs/playgroup/ESTUDO_API_PLAYGROUP.md` (seções 8 e 9), `docs/fonte/diario.py`.
- Situação atual: o plano prevê guardar a chave na NVS (memória interna), nunca no código. O script `docs/playgroup/testar_api.sh` pede a chave com `read -s` e não grava nada em disco. A pasta `docs/playgroup/respostas/` está no `.gitignore`, o que evita que os JSON de resposta (com nomes e dados da conta) vão para o GitHub.
- Pontos de atenção no script:
  - A chave é passada ao `curl` como argumento de linha de comando (`-H "Authorization: Bearer ..."`), então pode aparecer brevemente na lista de processos do sistema. O risco é baixo em uma máquina pessoal.
  - Se a variável `PLAYGROUP_KEY` for exportada no shell, a chave pode ficar no histórico do shell. O script aceita essa variável como alternativa ao prompt.
  - O script depende de `python3`. No Windows, `python3` pode ser o alias da Microsoft Store (`C:/Users/Enso/AppData/Local/Microsoft/WindowsApps/python3`), que não executa código real. Confirmar com `python3 --version` antes de rodar.
- Recomendações:
  - Ao implementar a etapa 13.3, usar a NVS com criptografia habilitada se o ESP-IDF permitir, e oferecer o botão "apagar chave" previsto.
  - Não imprimir a chave em log serial (`Serial.println`) nem em mensagens de erro HTTP.
  - Para HTTPS na placa, usar o certificado raiz do domínio com `WiFiClientSecure`. Evitar `setInsecure()`, que aceita qualquer certificado e permitiria interceptar a chave.

**Senha do Wi-Fi ainda não existe no código, mas está prevista:**
- Risco: a etapa 13.3 vai guardar a senha da rede doméstica na placa. Se a configuração for feita por um portal sem autenticação, qualquer dispositivo na rede do visor pode ler ou trocar as credenciais.
- Recomendações: proteger o portal de configuração com senha, e nunca escrever credenciais em arquivos versionados (`.gitignore` deve cobrir qualquer arquivo de configuração gerado).

**Ausência de `.gitignore` para segredos locais no firmware:**
- Situação: o `.gitignore` atual cobre `simulador/build/`, `simulador/LovyanGFX/`, `docs/playgroup/respostas/` e arquivos de editor. Não há regra para arquivos de configuração de Wi-Fi ou de chave que possam ser criados na pasta do projeto durante testes.
- Recomendação: adicionar regras como `*secrets*.h` e `config_local.h` antes de começar a etapa 13.

## Gargalos de Desempenho

**Redesenho completo do quadro a cada atualização:**
- Problema: `App::render` redesenha toda a tela 800x480 no sprite (`canvas`) e depois chama `present()` (`canvas.pushSprite`), que copia cerca de 768 KB para o display. Isso acontece a cada toque e, durante animações (FIRST, variação de vida que some em 3 s), a cada 120 ms.
- Arquivos: `etapas/etapa07a11_visor/ui.cpp` (`App::update`, `App::render`, `animating`), `etapas/etapa07a11_visor/etapa07a11_visor.ino` (`present`).
- Causa provável: o motor `gfx8` pinta por retângulos (`portaPreencher`), e cada glifo de texto gera vários `fillRect`. O fundo estrelado (`gFundoEstrelado`) é desenhado a cada quadro.
- Impacto potencial: latência percebida no toque e taxa de quadros baixa durante o sorteio. **Não medido na placa.**
- Caminho de melhoria: medir o tempo de `render` e de `pushSprite` com `millis()` antes de otimizar. Se for o gargalo, redesenhar só a faixa do painel alterado (`dirty` por região) ou cachear o fundo estrelado em um sprite separado.

**Laço principal com `delay(10)`:**
- Problema: `etapa07a11_visor.ino` (`loop()`) lê o touch e depois espera 10 ms. Com o GT911 sem interrupção (`pin_int = -1` em `placa.h`), o touch é lido por consulta a cada volta, e a resolução temporal do toque depende desse atraso.
- Impacto: toques rápidos (menos de 10 ms) não são registrados separadamente. Para contagem de vida isso raramente importa, mas toques de duplo clique no LOCK ou em +/- podem se perder.
- Caminho de melhoria: reduzir o atraso ou ler o touch em intervalo fixo por `millis()`. Verificar o custo de I2C antes.

**Histórico com 200 linhas em RAM:**
- Situação: `Game::log_` ocupa `MAX_LOG * LOG_LEN` = 200 × 60 bytes = 12 KB (valor já documentado em `etapas/etapa07a11_visor/README.md`). Não é um gargalo hoje, mas a etapa 12 (persistência) precisará decidir se o histórico também vai para a flash.

## Áreas Frágeis

**`Game` e `App` têm estado espalhado e acoplado:**
- Arquivos: `etapas/etapa07a11_visor/ui.h` (campos `firstPick_`, `locked_`, `cmdTarget_`, `cmdFrom_`, `cmdDmg_`, `logPage_`, `overlay_`, `screen_`), `etapas/etapa07a11_visor/ui.cpp` (`App::perform`).
- Por que é frágil: `App::perform` altera `Game` e o próprio estado da tela em uma só função grande (`switch` com mais de 40 casos). Por exemplo, `A_CONFIRM_YES` para RESET chama `game_.restart()` e zera `locked_` e `firstPick_`, mas não está claro se outros campos devem ser zerados ao mesmo tempo.
- Cuidado ao modificar: ao acrescentar uma ação, verificar se o `Hit` tem `a` e `b` dentro do intervalo de `int8_t` (-128 a 127).
- Segurança da mudança: testar o fluxo completo no simulador (menu → partida → RESET → menu) depois de qualquer alteração em `perform`.

**Variáveis `static` dentro de funções:**
- Arquivos: `etapas/etapa07a11_visor/ui.cpp` (`App::update`, variável `wasAnimating`), `etapas/etapa07a11_visor/gfx8.cpp` (`T_ox`, `T_oy`, `T_w`, `T_h`, `T_gira`, `T_escuro`).
- Por que é frágil: o estado de transformação do motor de desenho (`gOrigem`) é global. Se uma função for chamada entre `gOrigem(...)` e `gOrigemReset()` sem reset, o desenho seguinte sai girado ou deslocado. `renderPanel` e `passButton` chamam `gOrigemReset()` no fim, mas um `return` antecipado no futuro quebraria isso.
- Seguro para modificar: sempre emparelhar `gOrigem` com `gOrigemReset`.

**Limite de 64 áreas de toque por quadro:**
- Arquivos: `etapas/etapa07a11_visor/ui.h` (`Hit hits_[64]`), `etapas/etapa07a11_visor/ui.cpp` (`App::addHit`).
- Por que é frágil: `addHit` descarta silenciosamente qualquer área além de 64. Hoje a tela de partida usa cerca de 25 áreas, então não há problema. Acrescentar elementos (por exemplo, tela PLAYGROUP da etapa 13) pode perder toques sem aviso.
- Recomendação: aumentar o limite ou registrar um contador de descartes durante o desenvolvimento.

**Dependência de ordem de inclusão de fontes:**
- Arquivos: `etapas/etapa07a11_visor/fonte8.h`, `etapas/etapa07a11_visor/fonte_grande.h`, `etapas/etapa07a11_visor/gfx8.cpp`.
- Por que é frágil: as fontes são arrays `const` em cabeçalhos e só `gfx8.cpp` os inclui. Se outro arquivo incluir `fonte8.h`, o build gera uma cópia da tabela por arquivo, aumentando o uso de flash.

**Cópias de `placa.h` e configuração do touch:**
- Arquivo: `etapas/etapa07a11_visor/placa.h`.
- Por que é frágil: o construtor de `LGFX_Placa` depende de a biblioteca LovyanGFX manter a configuração da placa `LGFX_ESP32S3_RGB_ESP32-8048S043.h`. Uma atualização da biblioteca pode mudar a configuração padrão e ignorar os ajustes (`i2c_addr`, `pin_int`, faixa do touch).
- Cuidado: após atualizar a LovyanGFX, testar o touch na placa antes de considerar a versão aprovada.

## Limites de Escala

**Partida limitada pela RAM e pela memória de jogo:**
- Limite atual: 4 jogadores (`MAX_PLAYERS` em `game.h`), 64 ações de UNDO (`MAX_UNDO`), 200 linhas de histórico (`MAX_LOG`), vida entre -999 e 999 (`Game::change`).
- Por que importa: a etapa 13.7 prevê extras como ficha do comandante e ELO, que podem exigir mais memória. A PSRAM da placa tem 8 MB, mas o sprite de tela já usa 768 KB, e o JSON da API está previsto para a mesma memória.

**Persistência de partida (etapa 12) em flash:**
- Situação: hoje o estado inteiro vive na RAM. Ao desligar, a partida se perde (documentado em `etapas/etapa07a11_visor/README.md`, seção "O que ainda falta").
- Risco de escala: gravar na flash a cada toque desgasta a memória, porque a flash tem número limitado de ciclos de escrita. Gravar apenas ao fim de cada turno ou em intervalo fixo reduz isso.
- Recomendação: usar NVS (com o nível de desgaste controlado) e gravar em lote, não a cada `change()`.

## Dependências em Risco

**LovyanGFX como única camada de hardware:**
- Risco: todo o desenho e o touch passam pela LovyanGFX. A versão testada é 1.3.1 (`README.md`), mas o simulador clona a branch principal (`simulador/README.md`, `simulador/CMakeLists.txt`). Versões diferentes podem gerar comportamentos distintos entre simulador e placa.
- Mitigação: fixar a versão (tag ou commit) no `git clone` do simulador e registrar a versão do core ESP32 (`esp32 4.0.0`) em um arquivo versionado.

**Core ESP32 do Arduino (esp32 4.0.0):**
- Risco: a etapa 13 depende de `WiFiClientSecure` e de bibliotecas de JSON e de portal de Wi-Fi (ArduinoJson, WiFiManager ou similar). Essas bibliotecas podem ter quebras entre versões maiores do core.
- Mitigação: fixar as versões no `arduino-cli` (`arduino-cli lib install ArduinoJson@x.y.z`) quando a etapa 13 começar.

**API do Playgroup.gg sem contrato estável:**
- Risco: o `docs/playgroup/ESTUDO_API_PLAYGROUP.md` marca vários pontos como **[testar]** (nomes dos eventos, ordem dos assentos, partida em andamento). A API é pública, mas não há garantia de estabilidade. Mudanças de campo quebram o visor sem aviso.
- Mitigação: o script `testar_api.sh` deve ser rodado antes da etapa 13.4 e salvar as respostas; o parser da placa deve ignorar campos desconhecidos e tratar campos ausentes.

## Cobertura de Testes

**Nenhum teste automatizado:**
- Não existe pasta de testes nem executável de teste em nenhum lugar do repositório. O simulador (`simulador/`) serve para inspeção visual manual.
- Prioridade: **alta**, porque as regras de `game.cpp` são exatamente o que seria mais barato testar.

**Fluxos sem verificação na placa:**
- Situação: o `README.md` de `etapas/etapa07a11_visor/` diz "falta rodar na placa de verdade". Isso vale para o visor completo. O touch foi validado na etapa 4 e corrigido em `placa.h`, mas a interface completa, o brilho (`setBrightness`) e o sorteio (`randomN`) não foram confirmados no hardware.
- Prioridade: **alta** antes da etapa 12.

**Sem teste de regressão visual:**
- O simulador gera capturas (`etapas/etapa07a11_visor/*.png`), mas elas são feitas manualmente e não são comparadas automaticamente. Alterações em `gfx8.cpp` podem deslocar elementos sem que ninguém perceba.
- Prioridade: média.

## Lacunas de Documentação

**Documentação mista e em dois idiomas de origem:**
- Situação: os documentos do projeto estão em português brasileiro, mas os comentários em `etapas/etapa07a11_visor/ui.cpp` e `game.h` estão em português, e o `ui.h` alterna entre português e termos técnicos em inglês (`Screen`, `Overlay`, `Hit`). Isso é consistente, mas exige atenção ao acrescentar código.

**`.planning/` ainda não existia no repositório:**
- Situação: esta pasta foi criada pelo mapeamento. Antes deste documento não havia registro de decisões de arquitetura fora do `docs/fonte/diario.py` (que gera o `Diario_do_Projeto.pdf`).

---

*Análise de preocupações: 2026-12-10*
