# VELOZ / 12

Jogo original de corrida e sobrevivência em C++17, inspirado na dinâmica observada no vídeo de Quickdrive: câmera dentro do carro, tráfego, doze pilotos e eliminação por colisão. Não é uma reprodução do jogo original. Gráficos pseudo-3D low-poly desenhados por código com SDL2, sem assets externos. Resolução lógica 960 × 540, janela redimensionável.

![Demo do VELOZ / 12](previews/demo.gif)

Demo completa em vídeo (16 s, 960 × 540): [previews/demo.mp4](previews/demo.mp4). O clipe alterna as quatro câmeras e foi gravado pelo próprio executável, com um piloto automatizado.

## Jogabilidade

Complete seis trechos de estrada de quatro faixas antes que o tempo termine. Desvie de carros, caminhões e outros pilotos. Uma colisão ou saída da pista encerra a tentativa da fase. O jogador pode repetir a fase, mantendo os pontos das anteriores. A posição depende dos adversários ativos à frente. Os 11 rivais têm nome e estilo próprio (cauteloso, agressivo, muralha), usam mudança de faixa, intenção de linha e acompanhamento suave da distância, e podem ser eliminados por colisões. O tráfego sinaliza, troca de faixa e freia quando você se aproxima. Passar rente de um carro sem bater aumenta o combo, pontua e enche o medidor de turbo. Na pista aparecem três itens originais: escudo (absorve uma colisão), turbo extra e redutor (atrasa os rivais por 2,5 s). Rampas permitem saltar sobre o tráfego — pousar sobre um carro elimina. Após uma colisão ou saída de pista, você volta ao último checkpoint com +5 s, até duas vezes; `config/game.csv` com `checkpoints=0` restaura a regra original de eliminação imediata. Cada fase concluída rende medalha (ouro/prata/bronze pelo tempo), salva recordes entre execuções e desbloqueia pinturas. Trechos de areia, cascalho, água, gelo, asfalto quente e maglev alteram velocidade, frenagem e aderência. A campanha termina ao completar a sexta fase, mesmo que o jogador não chegue em primeiro. Não há multiplayer online nesta versão.

| Fase | Ambiente | Distância | Tempo máximo |
|---|---|---:|---:|
| 1 | Costa Dourada | 2.600 m | 110 s |
| 2 | Serra Verde | 3.300 m | 135 s |
| 3 | Rota de Cobre | 3.900 m | 155 s |
| 4 | Metro Neon | 4.500 m | 180 s |
| 5 | Frente Fria (chuva, aderência reduzida) | 4.900 m | 205 s |
| 6 | Última Luz | 5.500 m | 225 s |

### Controles

- W / seta para cima: acelerar
- S / seta para baixo / espaço: frear
- A / D ou setas laterais: direção
- Shift: turbo, alimentado por quase-colisões (combo)
- C: alternar entre cockpit, perseguição, perseguição ampla e baixa
- M: ativar/silenciar o áudio procedural
- V: alternar pintura desbloqueada do carro
- F3: alternar painel de telemetria (tempo de simulação, desenho e nº de carros)
- P: pausar/retomar
- Enter: iniciar, avançar fase, retomar ou repetir
- R: repetir após eliminação
- Esc: sair

## Executar em Linux (Ubuntu/Debian)

Requisitos: SDL2 >= 2.0.18, compilador C++17, CMake >= 3.18. Abra um terminal na pasta extraída:

```sh
sudo apt update
sudo apt install build-essential cmake libsdl2-dev
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
./build/veloz12
```

O repositório distribui o código-fonte; compile localmente usando os comandos acima.

## Compilar no Windows 10/11

Instale Visual Studio 2022 com desenvolvimento desktop em C++, CMake e vcpkg. No PowerShell (ajuste o caminho do vcpkg):

```powershell
$env:VCPKG_ROOT = 'C:\vcpkg'
& "$env:VCPKG_ROOT\vcpkg.exe" install sdl2:x64-windows
cmake -S . -B build -A x64 "-DCMAKE_TOOLCHAIN_FILE=$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake"
cmake --build build --config Release
.\build\Release\veloz12.exe
```

A DLL SDL2.dll deve estar ao lado do executável ou em um diretório no PATH (normalmente o vcpkg/CMake a copia automaticamente). O build para Windows não foi executado no ambiente de criação.

## Testes

```sh
ctest --test-dir build -C Release --output-on-failure
```

`game_rules`: valida transições, aceleração, frenagem, pausa, colisão, saída de pista, limite de tempo, superfícies, distanciamento de rivais e placar. `campaign_six_stages`: piloto automatizado de previsão que percorre a campanha inteira usando o mesmo `Input` e passo de simulação de 120 Hz. Esse teste usa previsão do estado interno; comprova a existência de um percurso para a seed padrão, não a dificuldade para jogadores humanos. `ghost_replay`: valida amostragem, interpolação e persistência da melhor volta em memória. `config_fallback`: valida o parser CSV, a aplicação de overrides e a resistência a arquivos ausentes ou inválidos. `records_medals`: valida limiares de medalha, persistência e atualização do melhor resultado.

`previews/` contém capturas das seis fases renderizadas pelo próprio executável. Para gerar uma captura local, em Linux:

```sh
SDL_VIDEODRIVER=dummy ./build/veloz12 --preview fase.ppm 4
```

Para gravar a demo em vídeo, o modo `--demo` escreve quadros RGB24 na saída padrão (30 fps):

```sh
SDL_VIDEODRIVER=dummy ./build/veloz12 --demo 16 | ffmpeg -f rawvideo -pix_fmt rgb24 -s 960x540 -r 30 -i - -c:v libx264 -pix_fmt yuv420p previews/demo.mp4
```

## Arquitetura

- `src/game.hpp`: regras, seis configurações de fase, zonas de superfície, física simplificada, tráfego, rivais com intenção de linha e distância adaptativa, estados e pontuação.
- `src/main.cpp`: gráficos SDL2, quatro câmeras com transição suave, projeção de estrada, cockpit, retrovisor, minimapa, HUD, menus e loop de simulação.
- `src/ghost.hpp`: gravação a 30 Hz e reprodução da melhor volta, inteiramente em memória.
- `src/audio.hpp`: áudio procedural sintetizado em tempo real (motor, impacto, música e aviso de última volta), sem arquivos externos.
- `src/config.hpp` + `config/*.csv`: ajustes opcionais de fases, física, câmera e checkpoints; valores ausentes ou inválidos mantêm os padrões compilados.
- `src/records.hpp`: medalhas por tempo, recordes persistentes em `~/.veloz12/records.csv` e pinturas desbloqueáveis.
- `src/telemetry.hpp`: instrumentação leve de `step()` e renderização, exibida com F3.
- `src/sdl_compat.hpp`: cabeçalho SDL2 normal quando disponível; fallback ABI mínimo para Linux com runtime sem headers, incluindo áudio.
- `tests/`: testes automatizados de regras, campanha, ghost e configuração.

As sequências aleatórias de tráfego e IA usam seeds fixas por fase, separadas entre si; editar `config/*.csv` altera parâmetros, não a ordem dos sorteios.

Limitações: sem multiplayer, modelos 3D reais ou suporte a gamepad. O áudio depende de um dispositivo SDL2; se não houver, o jogo segue silencioso. A renderização e a simulação foram verificadas em Linux com driver de vídeo virtual, não em sessão gráfica física. O código e o projeto são editáveis; o jogo não depende de conexão de rede para rodar.
