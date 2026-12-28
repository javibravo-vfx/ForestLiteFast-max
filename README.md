# Forest Lite Fast 0.1.0 alpha · 3ds Max 2027

Prototipo en C++20. El motor se compiló y probó en Linux. El módulo de Max, la interfaz, el script de escena y el render requieren validación en Windows. No incluye binarios ni SDK propietarios.

## Compilar en Windows x64

1. Instalá Visual Studio 2022 con desarrollo de escritorio C++, v143, Windows SDK y CMake 3.21 o superior. Usá el SDK de 3ds Max 2027.
2. Ejecutá build-2027.cmd. Si pide la carpeta maxsdk, indicá la que contiene include y lib. Queda un registro en build.log. El proceso no modifica Max.
3. Con Max cerrado, copiá build2027/Release/ForestLiteFast.dlo a una carpeta de plugins configurada en Max 2027. Para desinstalar, retiralo con Max cerrado. Trabajá en escenas de prueba.

[Requisitos de Autodesk](https://help.autodesk.com/cloudhelp/2027/ENU/MAXDEV-Developer/files/about_the_3ds_max_sdk/sdk_requirements.html)

## Probar

En una escena vacía ejecutá tests/demo.ms desde Scripting > Run Script. Crea un plano de 10 × 10 m, dos modelos de referencia por fuera y un Forest en el origen. No cambia el renderer ni lanza el render. Deberías ver 100 marcadores triangulares. La mezcla 3 a 1 es probabilística. En Modify, bajá Preview a 10 y verificá que queden 10 marcadores. Renderizá el plano desde arriba con V-Ray CPU y luego GPU. Deben verse los mismos 100 objetos completos en ambos renders independientemente de Preview. Comprobá también guardar, reabrir, cambiar Seed y volver a 42.

Para armarlo a mano, elegí Create > Geometry > Lite Fast > Forest Lite Fast y hacé clic. Dejá el objeto en el origen con transformación identidad. Elegí Terrain y al menos un modelo convertible a TriObject, con pivote en la base y escala reseteada. Usá geometría sencilla y un material en Forest. Density expresa unidades por m² de superficie 3D. La escala es un factor uniforme y la rotación aleatoria se aplica sobre Z. Con la misma topología estática, aumentar la densidad conserva los puntos anteriores. La animación que modifica áreas o triangulación puede redistribuirlos.

## Diagnóstico de render

Con el depurador de Visual Studio adjunto a 3dsmax.exe, buscá Forest Lite Fast en Output durante el render. “multiple meshes requested” indica que el host pidió mallas por separado. Se reutilizan las mallas de origen con matrices individuales. Esto por sí solo no demuestra que V-Ray comparta memoria. “single mesh requested” indica que se pidió una malla combinada. Esta ruta de compatibilidad omite UV y normales explícitas y devuelve una malla vacía si supera 2 millones de vértices o caras. Si aparecen marcadores en el render, el motor está leyendo la malla de viewport. No usar para producción.

Antes de escalar, comparar tiempos de traducción y RAM de Max y VRAM con 100, 1.000 y 10.000 objetos iguales. No hay integración específica de Chaos ni soporte verificado de proxies. Sin transferencia automática de materiales de origen, alineación a normales, caché entre frames ni motion blur. El límite de distribución es 1 millón y el de preview 50.000. Sin distribución aparece un marcador en el origen. El bounding box de preview puede recortar objetos de los bordes.

## Motor portátil

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build
    ctest --test-dir build --output-on-failure
    ./build/check_forest

benchmark.txt registra la mediana de 11 ejecuciones en Linux x64 con GCC 14.2, Release, 20.000 triángulos y tres pesos. Incluye tabla de áreas y generación con hasta ocho hilos. Los bytes corresponden al vector de instancias, sin memoria temporal, geometría, Max ni render. Las pruebas incluyen pesos nulos, relación de áreas, conversión de unidades, semilla, prefijo al limitar cantidad y comparación exacta entre uno y varios hilos.
