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

## Cena de validação

O executável carrega o tile `assets/terrain/grass/object_035.png` e as animações existentes de `hero_01` em `assets/characters/hero_01`. Use as setas para mover e `M` para alternar a apresentação entre a pé e montado. Feche a janela pelo botão normal do Windows.
