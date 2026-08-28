# Editor de mapas

Esta ferramenta SDL3 é separada do executável do jogo.

- Código: `src/MapEditor.cpp`
- Dados de trabalho: `data/regions/<região>/chunks/<coluna>_<linha>.json`
- Executável gerado: `../../build/tools/map_editor/worldgame_map_editor.exe`

O editor compartilha o motor e a biblioteca de assets do projeto, porém salva apenas sua área de trabalho. Ele não modifica `data/world/regions/region_00/chunks/000_000.json`, usado pelo jogo. `region_00/chunks/000_000.json` é o chunk inicial do editor; os demais são criados vazios quando selecionados.

O catálogo de terreno é montado automaticamente a partir dos metadados `.json` em `assets/terrain/`. As categorias atuais são `terrain/grass`, `terrain/dirt`, `terrain/path` e `terrain/transition`; cada tile precisa declarar `type: "Tile"`, `id`, `category`, `file` e `origin`.

Controles: `1`, `2` e `3` selecionam terreno; `T`, `R`, `B` e `F` selecionam objetos; clique esquerdo pinta; `Shift` + clique posiciona/remove objetos; `Ctrl` + setas troca o chunk; `PageUp`/`PageDown` troca a região; `Ctrl` + `S` salva; `Esc` fecha. Ao trocar de chunk com alterações pendentes, o editor salva o chunk atual antes de abrir o próximo.
