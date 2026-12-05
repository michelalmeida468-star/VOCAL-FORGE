# VocalForge (VST3 / AU / Standalone)

Processador de voz inspirado no conceito "Voice & Master Processor": um knob **Turbo**, corpo/presença,
de-esser, saturação, gate, EQ de 6 bandas, compressor + limiter, largura estéreo, VU meters analógicos,
presets, tela **Avançado** (curva de EQ + dinâmica) e **Magic Audio** (análise automática da sua voz).

## Como compilar
Requisitos: CMake 3.22+, Git e um compilador C++17 (Visual Studio 2022 no Windows, Xcode no macOS, GCC/Clang no Linux).

    cmake -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release

O JUCE 8.0.4 é baixado automaticamente. O VST3 é copiado para a pasta de plugins do sistema
(`COPY_PLUGIN_AFTER_BUILD`). Abra sua DAW e rescaneie os plugins.

## Antes de distribuir
- Troque `COMPANY_NAME`, `PLUGIN_MANUFACTURER_CODE`, `PLUGIN_CODE` no `CMakeLists.txt` e o nome/logo em `PluginEditor.cpp`.
- Use sua própria marca: não reutilize nome, logo ou arte do plugin original.
- Licenciamento (ativação por Machine Code), checkout e instalador não estão incluídos.
- JUCE tem licença própria (AGPL/comercial): confira antes de vender.

## Estrutura
- `Source/PluginProcessor.*`: DSP (filtros, gate, de-esser, saturação, compressor, limiter, M/S), presets e Magic Audio.
- `Source/PluginEditor.*`: interface (knobs, VU, abas, curva de EQ).

## Compilar no GitHub (sem instalar nada)
1. Crie um repositório no GitHub e envie esta pasta (incluindo `.github/`).
2. Abra a aba **Actions**, escolha **Build VocalForge** e clique em **Run workflow** (ou faça um push).
3. Ao terminar (~10 a 15 min), baixe os arquivos em **Artifacts**: `VocalForge-Windows` e `VocalForge-macOS`.
4. Copie `VocalForge.vst3` para `C:\Program Files\Common Files\VST3` (Windows) ou `~/Library/Audio/Plug-Ins/VST3` (Mac).
   No Mac sem assinatura, o sistema pode bloquear o plugin na primeira vez: libere em Ajustes > Privacidade e Seguranca.

## Se a pasta .github nao subir no GitHub
Pastas que comecam com ponto ficam ocultas e o upload pelo navegador costuma ignora-las.
No repositorio: **Add file > Create new file**, digite no nome `.github/workflows/build.yml`
(as barras criam as pastas) e cole o conteudo do arquivo `build.yml` da raiz do projeto. Depois **Commit changes**.
