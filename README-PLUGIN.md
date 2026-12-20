# Ghost Mix — plugin VST3 pro FL Studio

Campo de descrição em português + 7 knobs (Colada, Gravezão, Brilho, Reverb,
Sibilância, Punch, Saída). Você escreve *"voz colada, gravezão, pouco reverb,
tira a sibilância"*, aperta **Aplicar** e os knobs se montam sozinhos.
Depois ajusta na mão se quiser. Visual branco/preto/dourado da Ghost.

## O que já foi compilado e testado de verdade

Neste Linux (g++ 13.3, CMake 3.28):

- ✅ `Source/GhostDSP.h` — núcleo DSP completo em C++ puro: highpass,
  de-esser dinâmico, EQ por intenção (shelf grave/agudo, presença),
  compressor linkado, saturação de punch, reverb Schroeder, limiter -1 dB.
- ✅ `Source/IntentParser.h` — descrição em pt-BR → posição dos knobs,
  com graduação pouco/muito e aviso de autotune.
- ✅ `tests/test_dsp.cpp` — compilado e rodado: voz sintética, duas
  descrições opostas, RMS/pico medidos, pico sempre abaixo do teto.
  Rodar de novo: `g++ -O2 -std=c++17 -o /tmp/test_dsp tests/test_dsp.cpp && /tmp/test_dsp`

## O que NÃO foi compilado aqui (e por quê)

- ❌ O `.vst3` pra Windows. Neste ambiente **não há mingw** (cross-compiler
  pra Windows), nem JUCE/VST3 SDK instalados — e mesmo com mingw, compilar
  plugin JUCE com interface gráfica pra Windows a partir do Linux não é um
  caminho suportado/confiável. Fingir um `.vst3` sem testar no FL seria
  entregar arquivo que pode nem abrir.
- O wrapper JUCE (`PluginProcessor.*`, `PluginEditor.h`, `CMakeLists.txt`)
  está completo e segue a API padrão do JUCE 8, mas **só compila no build
  do Windows** — pode precisar de um ajuste fino ou outro na primeira
  compilação. Isso é normal e rápido de corrigir com o erro na mão.

## Como compilar no Windows (uma vez só)

Pré-requisitos gratuitos: **Visual Studio 2022** (ou Build Tools, com
"Desenvolvimento para desktop com C++"), **CMake** e **Git**.

```bat
cd ghost-mix-descricao\plugin
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

A primeira configuração baixa o JUCE sozinha (internet só no build).
O plugin sai em:

```
build\GhostMix_artefacts\Release\VST3\Ghost Mix.vst3
```

Instalar: copiar a pasta `Ghost Mix.vst3` pra
`C:\Program Files\Common Files\VST3\`, abrir o FL → Options → Manage
plugins → **Find installed plugins**. Ele aparece como **Ghost Mix** nos
efeitos do mixer.

**Alternativa sem compilar no teu PC:** subir esta pasta num repositório
GitHub e usar um workflow do GitHub Actions com runner Windows
(`windows-latest`) rodando os mesmos dois comandos de CMake — o `.vst3`
sai como artefato pra baixar. É o caminho que eu recomendo se tu não
quiser instalar Visual Studio.

Licença: JUCE tem nível gratuito pra uso pessoal/pequeno (e opção GPL).
Pra uso teu na Ghost, sem custo. Se um dia for vender o plugin, aí sim
precisa olhar a licença comercial do JUCE.

## Plugin próprio × preset do FL (.fst/Patcher) — comparação honesta

| | A) Plugin VST3 próprio | B) Preset .fst / Patcher gerado por código |
|---|---|---|
| Formato | Aberto (VST3), documentado | `.fst` é **binário proprietário** da Image-Line, **sem documentação pública**; só engenharia reversa parcial da comunidade |
| Gerar aqui | Código completo entregue; binário exige build Windows | **Inviável gerar com confiança**: o estado interno de cada plugin nativo (Patcher, Parametric EQ 2, Reeverb...) tem layout próprio, muda por versão do FL, e não temos FL aqui pra validar — arquivo errado = FL recusa ou trava |
| Campo de descrição | ✅ é o coração do plugin | ❌ preset é estático; no máximo knobs macro nomeados |
| Esforço teu | Compilar 1x (ou baixar do CI) e copiar pra pasta VST3 | Montar na mão no Patcher seguindo a receita (~15 min, uma vez) e salvar o preset você mesmo |
| Risco | Primeiro build pode pedir ajuste fino | Receita manual: risco zero. Arquivo gerado às cegas: risco alto |

**Recomendação:** rota A como produto final (é o "Playhead nosso" de
verdade, com descrição), e enquanto o build não sai, a receita Patcher
(`../patcher-receita.md`) te dá 80% do resultado hoje, só com plugin
nativo, sem instalar nada.
