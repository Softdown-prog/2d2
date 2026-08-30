# Editor de mapas

Esta ferramenta SDL3 é separada do executável do jogo.

- Código: `src/MapEditor.cpp`
- Dados de trabalho: `data/regions/<região>/chunks/<coluna>_<linha>.json`
- Executável gerado: `../../build/tools/map_editor/worldgame_map_editor.exe`

O editor compartilha o motor e a biblioteca de assets do projeto, porém salva apenas sua área de trabalho. Ele não modifica `data/world/regions/region_00/chunks/000_000.json`, usado pelo jogo. `region_00/chunks/000_000.json` é o chunk inicial do editor; os demais são criados vazios quando selecionados.

O catálogo de terreno é montado automaticamente a partir dos metadados `.json` em `assets/terrain/`. A paleta aceita apenas famílias de superfícies contínuas: `grass_base_*`, `dirt_base_*`, `path_tile_*` e `grass_dirt_transition_*`. Arquivos `object_*` continuam disponíveis como assets do projeto, mas não entram na paleta de terreno, pois podem ter transparência e não formam uma superfície contínua.

Os tiles de superfície são escalados a partir de `tile.top_width` e `tile.top_height` para caber no diamante lógico 34×18 do grid. Isso mantém a grade existente e evita sobreposição dos assets 64×32.

Controles: a paleta à direita seleciona terreno por categoria e miniatura; `1`, `2` e `3` mantêm os pincéis legados; `T`, `R`, `B` e `F` selecionam objetos; clique esquerdo pinta; `Shift` + clique posiciona/remove objetos; `Ctrl` + setas troca o chunk; `PageUp`/`PageDown` troca a região; `Ctrl` + `S` salva; `Ctrl` + `P` publica; `Esc` fecha. Ao trocar de chunk com alterações pendentes, o editor salva o chunk atual antes de abrir o próximo.

## Publicação para o jogo

`Ctrl` + `P` salva o chunk de trabalho, copia-o para `data/world/regions/<região>/chunks/editor_<coluna>_<linha>.json` e registra o descritor de 64×64 tiles na região do runtime. Os assets usados pelo chunk são adicionados ao `data/world/world.json` apenas se ainda não existirem. O editor bloqueia a publicação quando o chunk selecionado sobrepõe qualquer chunk já registrado no jogo; assim o mapa demonstrativo não é sobrescrito por engano.
