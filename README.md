# worldgame

Base técnica mínima para um jogo de estratégia/fantasia em 2D top-down, com visão reta de cima (90°). O projeto é C++20, usa CMake como fonte de build e separa infraestrutura genérica (`src/engine`) das regras do jogo (`src/game`).

## Requisitos

- Windows 10 x64 ou Windows 11 x64
- CMake 3.24 ou superior
- MSVC (Visual Studio 2022) recomendado; MinGW-w64/GCC também é suportado quando as dependências forem compatíveis
- Conexão na primeira configuração: CMake baixa SDL3, SDL3_image, Lua 5.4 e nlohmann/json com `FetchContent`

Python não é necessário para executar o jogo. A Sprite Tool é uma ferramenta externa de produção de assets.

## Build

No PowerShell, a partir desta pasta:

```powershell
cmake -S . -B build
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
```

Para Release:

```powershell
cmake --build build --config Release
```

Em geradores de configuração única (por exemplo, Ninja), omita `--config Debug`.

## Organização

- `config/game.json`: título e opções da janela.
- `assets/`: imagens, áudio e demais recursos do jogo; os sprites de `hero_01` seguem a árvore de direções preparada.
- `data/`: dados de jogo, animações e localização.
- `src/engine/`: janela, renderização, input, relógio, assets, configuração e animação.
- `src/game/`: camada específica do universo do jogo e ponte para regras em Lua.
- `tests/`: testes de código independente de SDL.

Assets PNG poderão ser carregados pelo `AssetManager` usando SDL3_image. Os JSONs de animação exportados pela Sprite Tool são lidos por `Animation::fromJsonFile`.

## Mundo em regiões e chunks

O manifesto em `data/world/world.json` define uma grade de 2 metros por tile, quatro regiões de 2.000 × 2.000 tiles (4 × 4 km) e chunks lógicos de 64 × 64 tiles. Juntas, as quatro regiões suportam os 64 km² planejados. Cada região declara seus chunks em `data/world/regions/<id>/region.json`; o runtime só materializa chunks que estão próximos da câmera.

O chunk demonstrativo atual está em `data/world/regions/region_00/chunks/000_000.json`. Ele contém terreno, caminho e objetos decorativos, é desenhado em visão 2D top-down reta, diretamente de cima (90°), e usa uma câmera que acompanha o herói. A renderização descarta sprites fora da tela e ordena o herói e os objetos pela profundidade visual. Os outros três manifestos de região foram criados vazios de propósito: ainda não há conteúdo de mundo para eles.

Use as setas para mover nas oito direções, `Shift` para correr e `M` para alternar a apresentação entre a pé e montado. `Q` e `E` afastam/aproximam a câmera. A câmera recebe coordenadas lógicas do mapa e aplica uma visão 2D top-down reta, diretamente de cima (90°), configurada em 32×32 pixels por tile no `world.json`; ela também possui a conversão inversa tela→mundo, preparada para picking. Ao parar, o herói mantém a última direção. Enquanto os assets são experimentais, uma direção diagonal sem animação própria usa a cardinal mais próxima; quando o PNG/JSON diagonal for adicionado, ele será usado automaticamente. Feche a janela pelo botão normal do Windows.

## Regras em Lua

`data/scripts/hero_01.lua` contém os atributos iniciais do herói: HP, mana, ataque, defesa, poder mágico e defesa mágica. Na abertura, o jogo inicializa Lua, carrega esse script e valida seus valores antes de abrir a cena. A ponte C++ fica em `src/game/scripting/ScriptRuntime.*` e não inclui combate, consumo de mana, magias ou interface nesta etapa; ela é somente a base para esses sistemas.

## Fundação de RPG

`src/game/rpg/Rpg.*` é a camada de domínio independente de renderização, física, UI e rede. `Character` agrega progressão (nível, experiência, vocação, sexo e unlocks), atributos base/efetivos, recursos, skills, condições, equipamento, outfit, carteira, contêineres e propriedade opcional de pet. Skills são identificadas por string (`sword`, `magic`, `mining`, `fishing` etc.) e progridem sem depender do nível global.

Os serviços genéricos `ItemSystem`, `InventorySystem`, `EquipmentSystem`, `ConditionSystem`, `SpellSystem`, `CombatSystem`, `EconomySystem`, `PetSystem` e `ChatSystem` não codificam itens ou magias individuais. Item, spell e condition são definições/dados com requisitos, cargas, durabilidade, modificadores e gancho Lua opcional. Todos os inventários — mochila, baú, depot, banco, chão, loja NPC e trade — usam o mesmo `Container`, mudando somente seu tipo e limites.

O contrato `IRpgAuthority` separa uma mutação autoritativa de uma requisição de cliente. O protótipo usa `LocalRpgAuthority`; em multiplayer, o servidor deve possuir os `Character` e executar os serviços, enquanto o cliente envia somente intenções. XP, gold, inventário, charges, dano, cura e cooldown nunca devem ser aceitos como estado final vindo do cliente.

## Física cinemática

`src/engine/physics/PhysicsWorld.*` fornece a fundação de física top-down: corpos com posição, velocidade e AABB; colisores estáticos; resolução por eixo, permitindo deslizamento; e integração em passo fixo de 60 Hz no herói. `TileMap` lê opcionalmente `collision: { "offset": [x, y], "size": [width, height] }` de um asset de objeto em `data/world/world.json` e registra esses colliders quando o chunk entra no streaming. O mapa atual ainda não declara colisores, portanto árvores, rochas e terreno continuam atravessáveis até que seus dados de mundo definam explicitamente as áreas sólidas.

## Efeitos visuais 2D

`src/engine/graphics/VisualEffects.*` concentra os estados visuais reutilizáveis de uma entidade: flash vermelho de dano, congelamento azul, veneno pulsante, invisibilidade, brilho mágico, movimento de água, pulso de lava, distorção mágica e outline de seleção. O estado é independente do backend gráfico e é transportado por `WorldSprite`; assets do mundo também podem declarar `visual_effects` no `world.json`, por exemplo:

```json
"visual_effects": { "water_motion": 1.0 }
```

No backend SDL atual, `Renderer` aplica esses efeitos com modulação de cor/alpha, passagens de halo/outline e deslocamento temporal. No mesmo ponto de extensão existem overlays de noite e névoa. O herói controlado recebe somente o outline dourado por padrão; não há combate, estados ou clima automáticos ainda. A interface foi deliberadamente separada da lógica para uma futura implementação com SDL GPU/shaders programáveis, sem mudar scripts ou dados do mundo.

## Tiles de terreno

Os tiles-base ativos agora usam as famílias contínuas `grass_base_*`, `dirt_base_*`, `path_tile_*` e `grass_dirt_transition_*`, todas com arte quadrada 64×64 e superfície 2D top-down reta, vista diretamente de cima. Os antigos `object_*` foram mantidos como assets legados, mas não são mais usados pelo mundo nem aceitos pela paleta de terreno, pois possuem transparência/padding e deixam lacunas quando aplicados como chão.

## Editor de mapa

O editor fica isolado em `tools/map_editor/`: seu código está em `tools/map_editor/src/`, seus chunks de trabalho ficam em `tools/map_editor/data/regions/<região>/chunks/` e seu executável em `build/tools/map_editor/worldgame_map_editor.exe`. O jogo continua em `build/worldgame.exe` e o editor não altera o mapa demonstrativo carregado pelo jogo.

- `1`, `2`, `3`: selecionam grama, variação de grama e caminho.
- `T`, `R`, `B`, `F`: selecionam árvore, rocha, arbusto e flores.
- `Ctrl` + setas: seleciona o chunk vizinho; `PageUp`/`PageDown`: seleciona região.
- A paleta à direita seleciona tiles de grama, terra, caminho e transição com o mouse.
- `Ctrl` + `P`: publica explicitamente o chunk atual para os dados do jogo; a publicação bloqueia sobreposição com chunks runtime existentes.
- Clique esquerdo pinta o terreno; `Shift` + clique coloca ou substitui o objeto.
- `X` + `Shift` + clique remove o objeto; `Ctrl` + `S` grava o chunk.
- `Esc` fecha o editor.
