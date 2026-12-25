# Dragon String One (by Dragon)

Instrumento VST3 de cuerdas por síntesis, hecho con JUCE y C++17.

## Requisitos (Windows x64)
- Visual Studio 2026 con la carga de trabajo **Desarrollo para el escritorio con C++**
- CMake 4.2 o superior
- Git e internet (la primera vez se descarga JUCE)

Sin internet: descarga JUCE 8.0.14 desde https://github.com/juce-framework/JUCE/releases y colócalo en `DragonStringOne/JUCE/` (debe existir `JUCE/CMakeLists.txt`).

## Compilar desde la terminal
Abre "Developer PowerShell for VS 2026" dentro de la carpeta del proyecto. Usa una ruta corta, por ejemplo `C:\Dev\DragonStringOne`.

    cmake -S . -B build -G "Visual Studio 18 2026" -A x64
    cmake --build build --config Release

El primer comando configura y genera la solución; el segundo compila.

## Compilar desde Visual Studio
1. Ejecuta el primer comando de arriba.
2. Abre el archivo de solución (`.slnx` o `.sln`) que aparece en `build`.
3. Elige **Release** y **x64**, y compila el destino `DragonStringOne_VST3`.

## Dónde queda el plugin
    build\DragonStringOne_artefacts\Release\VST3\DragonStringOne.vst3

## Instalar
Copia la carpeta `DragonStringOne.vst3` completa en `C:\Program Files\Common Files\VST3\` (pide permisos de administrador).

Instalador opcional: instala Inno Setup 6, abre `Installer\DragonStringOne.iss` y pulsa Compile. El `.exe` queda en `Installer\Output`.

## Compilar sin Visual Studio (GitHub)
Sube el contenido de esta carpeta (incluida `.github`) a un repositorio. En **Actions**, ejecuta "Compilar VST3 para Windows" y descarga el VST3 y el instalador desde los artefactos.

## FL Studio
1. Options > Manage plugins > **Find installed plugins**.
2. Marca DragonStringOne como favorito.
3. En el Channel rack: **+** > DragonStringOne.

## Comprobación
- Suena al hacer clic en el teclado, con un controlador MIDI y desde el Piano roll.
- Cada perilla cambia el sonido; doble clic la devuelve a su valor inicial.
- Las flechas y el menú cambian entre los 20 presets.
- Clic derecho en una perilla desde el menú de FL Studio (Browse parameters) permite automatizarla.
- Guarda el proyecto, ciérralo y ábrelo: los valores se conservan.

## Controles
- **Guardar / Abrir**: presets propios en XML. La carpeta `Presets` trae los 20 de fábrica.
- **Afinación**: ±100 cents. La rueda de tono cubre ±2 semitonos; CC1 añade vibrato; el pedal de sustain funciona.
- Cada preset define además cuatro parámetros sin perilla (Conjunto, Ruido de arco, Capa de octava, Cuerpo de violín), automatizables desde el host.

## Prueba de audio (opcional)
    cmake -S . -B build -DDRAGON_TESTS=ON
    cmake --build build --config Release --target DragonTest

Ejecuta el `DragonTest.exe` generado dentro de `build`.
