# worldgame

Protótipo técnico de um jogo de estratégia/fantasia em 2D top-down, com visão reta de cima (90°), construído em C++20. O projeto separa a infraestrutura reutilizável em `src/engine` das regras e sistemas do jogo em `src/game`, com mapas em chunks, assets orientados a dados e ferramentas próprias de edição.

> Estado atual: fundações de mundo, câmera, animação, física, scripts Lua, sistemas de RPG e editor de mapas estão implementadas. Combate, UI, rede e conteúdo de jogo completo ainda não fazem parte do protótipo jogável.

## Recursos atuais

- Renderização 2D com SDL3 e carregamento de PNG via SDL3_image.
- Mundo dividido em regiões e chunks, com carregamento dos chunks próximos à câmera.
- Câmera ortográfica top-down com zoom, conversão tela → mundo e descarte de sprites fora da tela.
- Animação direcional do herói a pé ou montado.
- Colisão AABB cinemática, passo fixo de 60 Hz e deslizamento em obstáculos.
- Efeitos visuais reutilizáveis: outline, brilho, invisibilidade, veneno, congelamento, água, lava, noite e névoa.
- Base de RPG independente da renderização: atributos, skills, itens, inventários, equipamento, condições, magias, economia, pets e chat.
- Scripts de gameplay em Lua 5.4, encapsulados por uma ponte C++ pequena.
- Editor de mapas separado, com paleta de terrenos/objetos e publicação explícita de chunks.

## Requisitos

- Windows 10 ou 11 x64.
- CMake 3.24 ou superior.
- Compilador C++20: Visual Studio 2022/MSVC é o caminho recomendado; MinGW-w64 também pode ser usado se as dependências forem compatíveis.
- Conexão com a internet na primeira configuração. O CMake baixa SDL3, SDL3_image, Lua 5.4 e nlohmann/json via `FetchContent`.

## Compilar e testar

No PowerShell, a partir da raiz do repositório:

```powershell
cmake -S . -B build
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
```

Para gerar uma versão de release:

```powershell
cmake --build build --config Release
```

Em geradores de configuração única, como Ninja, omita `--config Debug` e `--config Release`.

## Executar

Após o build Debug no Visual Studio/MSVC:

```powershell
.\build\Debug\worldgame.exe
.\build\tools\map_editor\worldgame_map_editor.exe
```

Os binários recebem automaticamente as DLLs necessárias do SDL no Windows. A janela do jogo é configurada em [`config/game.json`](config/game.json).

### Controles do jogo

| Tecla | Ação |
| --- | --- |
| Setas | Move o herói em oito direções |
| `Shift` | Corre |
| `M` | Alterna entre a pé e montado |
| `Q` / `E` | Diminui / aumenta o zoom |
| `Esc` ou fechar a janela | Encerra o jogo |

## Estrutura do projeto

```text
assets/                 Imagens e metadados JSON de sprites/tiles
config/game.json        Configuração da janela
data/                    Mundo, mapas e scripts de gameplay
src/engine/             Renderização, câmera, input, física, assets e animação
src/game/               Cena do jogo, RPG e runtime de scripts Lua
tests/                  Testes sem dependência da janela SDL
tools/map_editor/        Código e dados de trabalho do editor de mapas
```

`build/` e diretórios que começam com `build` são artefatos gerados localmente e não devem ser versionados.

## Mundo e assets

O manifesto [`data/world/world.json`](data/world/world.json) define tiles de 2 metros, chunks lógicos de 64 × 64 tiles e quatro regiões de 2.000 × 2.000 tiles. Em conjunto, elas cobrem os 64 km² planejados para o mundo. Cada região tem seu próprio manifesto em `data/world/regions/<id>/region.json`.

O mapa de demonstração fica na região `region_00`. Terrenos, objetos decorativos e personagens são especificados por JSON e PNGs no diretório `assets/`. O runtime usa famílias de tiles contínuos para grama, terra, caminhos e transições; os antigos `object_*` permanecem como assets legados.

Os objetos podem declarar colisão e efeitos visuais nos dados do mundo. Exemplo:

```json
{
  "collision": { "offset": [0, 0], "size": [1, 1] },
  "visual_effects": { "water_motion": 1.0 }
}
```

## Gameplay e scripting

O herói inicial é definido em [`data/scripts/hero_01.lua`](data/scripts/hero_01.lua). O `ScriptRuntime` valida e carrega atributos básicos antes de inicializar a cena. Lua é a extensão para conteúdo e regras; SDL e renderização continuam desacoplados dos scripts.

A camada de RPG em `src/game/rpg/` é orientada a dados e não depende de UI, física ou rede. Ela contém os serviços de inventário, equipamento, condições, magias, combate, economia, pets e chat. A interface `IRpgAuthority` deixa explícita a separação entre mutações autoritativas e requisições de cliente: em uma futura versão multiplayer, o servidor deve ser dono do estado final de XP, moeda, inventário, dano, cura e cooldowns.

## Editor de mapas

O executável `worldgame_map_editor` mantém os dados de trabalho em `tools/map_editor/data/`. O editor não altera o mapa carregado pelo jogo até que o usuário publique o chunk explicitamente.

| Tecla / ação | Resultado |
| --- | --- |
| `1`, `2`, `3` | Seleciona grama, variação de grama ou caminho |
| `T`, `R`, `B`, `F` | Seleciona árvore, rocha, arbusto ou flores |
| Clique na paleta | Seleciona um tile de terreno |
| Clique esquerdo | Pinta o terreno |
| `Shift` + clique | Cria ou substitui um objeto |
| `X` + `Shift` + clique | Remove um objeto |
| `Ctrl` + setas | Troca de chunk |
| `PageUp` / `PageDown` | Troca de região |
| `Ctrl` + `S` | Salva o chunk de trabalho |
| `Ctrl` + `P` | Publica o chunk para os dados do jogo |
| `Esc` | Fecha o editor |

## Testes

O alvo `worldgame_tests` valida partes que não precisam de janela gráfica: animação, câmera, efeitos visuais, física, dados do mundo, Lua e os serviços de RPG. Execute-o com:

```powershell
ctest --test-dir build -C Debug --output-on-failure
```

## Próximos passos

O projeto ainda é uma base de protótipo. Os passos naturais são expandir os dados de mundo, definir colisores para os objetos, conectar as regras de RPG à interface e ao combate, e mover as mutações autoritativas para um servidor quando o multiplayer for iniciado.

## Contato para licenciamento

Para consultas sobre licenciamento de materiais de titularidade da Softdown, escreva para **softloady@gmail.com**. As licenças e permissões existentes permanecem inalteradas.
