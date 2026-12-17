# StemSplitAI 0.1 — prototipo VST3
Código fuente experimental, basado en el diseño aprobado (implementación simplificada), no compilado ni probado en Ableton. No incluye binarios ni pesos de IA. El plugin deja pasar el audio de la pista sin modificarlo y separa archivos fuera de tiempo real con un proceso Demucs externo. No captura clips directamente de Ableton. La interfaz muestra la forma de onda cuando JUCE reconoce el formato y un estado de trabajo, no porcentaje exacto.

## Compilar
Instalar Git, CMake 3.22+ y Visual Studio con C++ (Windows) o Xcode (macOS). Desde la carpeta del proyecto:

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target StemSplitAI_VST3
```

CMake descargará JUCE. Para Mac universal, configurar con `-DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"`. También se incluye un workflow GitHub Actions; subir el contenido de esta carpeta a un repositorio propio y ejecutar Build VST3. El resultado esperado es `build/StemSplitAI_artefacts/Release/VST3/StemSplitAI.vst3`. Copiar el paquete completo a `C:\Program Files\Common Files\VST3` o `~/Library/Audio/Plug-Ins/VST3` y activar VST3 en preferencias de Ableton Live. Puede requerir firma/notarización en macOS para distribuir.

## Motor local
Instalar Python 3.11 y FFmpeg. Crear un entorno virtual:

Windows: `py -3.11 -m venv .venv` y `.venv\Scripts\python.exe -m pip install "torch==2.5.1" "torchaudio==2.5.1" "demucs==4.0.1"`

Mac: `python3.11 -m venv .venv` y `.venv/bin/python -m pip install "torch==2.5.1" "torchaudio==2.5.1" "demucs==4.0.1"`

Para CUDA instalar las versiones compatibles de torch y torchaudio siguiendo https://pytorch.org/get-started/previous-versions/ antes de instalar Demucs. El comando Demucs usa su selección de dispositivo predeterminada (CUDA si está disponible, CPU en otros casos). No se ha implementado MPS automático. La primera separación descarga los pesos htdemucs; después puede funcionar sin Internet si están en caché. Probar primero en terminal: `python -m demucs -n htdemucs --two-stems vocals ruta.wav` (usar el Python del entorno). 

## Uso
1. Abrir StemSplitAI en pista de audio. Pulsar MOTOR y elegir el ejecutable Python del entorno virtual (no la carpeta).
2. CARPETA: elegir carpeta de resultados. CARGAR AUDIO: elegir canción o arrastrar un archivo desde el explorador. WAV recomendado.
3. SEPARAR TODO genera vocals.wav, drums.wav, bass.wav y other.wav. VOZ / INSTRUMENTAL genera vocals.wav y no_vocals.wav. Los archivos quedan en CARPETA/StemSplit-nombre-cancion/htdemucs/nombre-cancion. Cada ejecución crea una subcarpeta nueva para evitar sobrescrituras.
4. ABRIR WAV abre la carpeta; arrastrar los WAV a pistas de Ableton. Si hay fallo, revisar stemsplit-log.txt en la subcarpeta de cada ejecución.

## Límites y siguientes pasos
No hay reproducción previa, cancelación, progreso porcentual ni instalador autónomo. El cierre del plugin durante un trabajo puede esperar a que finalice. Probar compatibilidad, estabilidad, calidad y rendimiento con distintas canciones y hardware antes de distribuir. Verificar licencias de JUCE, Demucs, PyTorch y pesos; este proyecto no incluye dependencias ni autoriza su redistribución. JUCE: https://github.com/juce-framework/JUCE ; Demucs: https://github.com/facebookresearch/demucs .
