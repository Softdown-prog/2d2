# worldgame

Base técnica mínima para um jogo 2D isométrico de estratégia/fantasia. O projeto é C++20, usa CMake como fonte de build e separa infraestrutura genérica (`src/engine`) das regras do jogo (`src/game`).

## Requisitos

- Windows 10 x64 ou Windows 11 x64
- CMake 3.24 ou superior
- MSVC (Visual Studio 2022) recomendado; MinGW-w64/GCC também é suportado quando as dependências forem compatíveis
- Conexão na primeira configuração: CMake baixa SDL3, SDL3_image e nlohmann/json com `FetchContent`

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
- `src/game/`: camada específica do universo do jogo; ainda sem gameplay.
- `tests/`: testes de código independente de SDL.

Assets PNG poderão ser carregados pelo `AssetManager` usando SDL3_image. Os JSONs de animação exportados pela Sprite Tool são lidos por `Animation::fromJsonFile`.

## Mundo em regiões e chunks

O manifesto em `data/world/world.json` define uma grade de 2 metros por tile, quatro regiões de 2.000 × 2.000 tiles (4 × 4 km) e chunks lógicos de 64 × 64 tiles. Juntas, as quatro regiões suportam os 64 km² planejados. Cada região declara seus chunks em `data/world/regions/<id>/region.json`; o runtime só materializa chunks que estão próximos da câmera.

O chunk demonstrativo atual está em `data/world/regions/region_00/chunks/000_000.json`. Ele contém terreno, caminho e objetos decorativos, é desenhado em projeção isométrica e usa uma câmera que acompanha o herói. A renderização descarta sprites fora da tela e ordena o herói e os objetos pela profundidade visual. Os outros três manifestos de região foram criados vazios de propósito: ainda não há conteúdo de mundo para eles.

Use as setas para mover e `M` para alternar a apresentação entre a pé e montado. Feche a janela pelo botão normal do Windows.

## Editor de mapa

O editor fica isolado em `tools/map_editor/`: seu código está em `tools/map_editor/src/`, seus chunks de trabalho ficam em `tools/map_editor/data/regions/<região>/chunks/` e seu executável em `build/tools/map_editor/worldgame_map_editor.exe`. O jogo continua em `build/worldgame.exe` e o editor não altera o mapa demonstrativo carregado pelo jogo.

- `1`, `2`, `3`: selecionam grama, variação de grama e caminho.
- `T`, `R`, `B`, `F`: selecionam árvore, rocha, arbusto e flores.
- `Ctrl` + setas: seleciona o chunk vizinho; `PageUp`/`PageDown`: seleciona região.
- Clique esquerdo pinta o terreno; `Shift` + clique coloca ou substitui o objeto.
- `X` + `Shift` + clique remove o objeto; `Ctrl` + `S` grava o chunk.
- `Esc` fecha o editor.
