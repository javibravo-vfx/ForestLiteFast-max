# Forest Lite Fast 0.3.1 experimental · 3ds Max 2027
**0.3.1 · Prueba de redimensionado.** Con Plants.ms, renderizá a 3 × 3 m y cambiá Width y Length de FLF_Soil a 10 × 10 m, luego a 2 × 2 m y de vuelta a 3 × 3 m. Reencuadrá sin cambiar el frame. Compará V-Ray y Arnold con Density en 1 y LOD apagado. Se esperan 1395, 15500, 620 y 1395 matas. Las pruebas automáticas cubren el cálculo de geometría, la integración en los motores requiere una sesión de Max.


## Pasto y árboles internos

Con Max cerrado, quitá la versión anterior de ForestLiteFast.dlo y colocá la nueva en la misma carpeta de plugins. En una escena vacía, ejecutá **Plants.ms** desde Scripting > Run Script. Crea un césped de 3 × 3 m, suelo y una paleta Multi/Sub de seis materiales físicos. En una escena existente, seleccioná un Forest y ejecutá Plants.ms para asignar la paleta. El script no instala nada. El plugin genera las plantas sin el script y admite materiales propios.

En Modify > Plant source elegí Golf, Lawn, Park, Wild, Meadow, Dry, Roadside, Wetland, Pine, Oak o Birch. Son modelos procedurales de prueba. Para árboles usá otro Forest sobre un plano de 30 × 30 m o mayor. En superficies pequeñas la cantidad puede redondearse a cero. Cada objeto genera dos variantes del mismo preset. Usá objetos Forest separados para combinar especies sobre el mismo terreno. Models A/B vuelve a la distribución de modelos propios y habilita los biomas anteriores.

- Density en 1 usa la densidad del preset. El césped usa 155 matas por m² de 32 hojas cada una en detalle alto. El límite de un millón se aplica a las matas.
- Height en metros antes de la escala aleatoria, Width en milímetros, 0 usa el preset. Bend es un factor de curvatura y Dry controla el porcentaje seco, con -1 automático. Width, Bend y Dry solo afectan el pasto.
- Preview controla una muestra de hasta 300.000 triángulos y 50.000 plantas. Para comprobar el render empezá en la demo y bajá Preview al 10 %. El render debe seguir mostrando todas las matas.
- Para LOD, elegí una cámara en LOD camera y fijá LOD meters, por ejemplo 8. A mayor distancia usa menos hojas y polígonos. Cero lo desactiva. La transición es abrupta y puede verse en animación. Usá el Forest sin transformar, en el origen.
- Esta beta usa colores físicos planos sin mapas ni translucencia calibrada. Los árboles son bocetos geométricos. Las hojas son superficies abiertas. Probá el sombreado de doble cara del motor. No se probó en una sesión interactiva de Max ni en V-Ray. La ruta de malla única tiene el límite indicado abajo.


Prototipo en C++20. El motor se compiló y probó en Linux. La carga en Max, la interfaz, el script de escena y el render requieren validación en Windows. No incluye binarios ni SDK propietarios.

## Compilar en Windows x64

1. Instalá Visual Studio 2022 con desarrollo de escritorio C++, v143, Windows SDK y CMake 3.21 o superior. Usá el SDK de 3ds Max 2027.
2. Ejecutá build-2027.cmd. Si pide la carpeta maxsdk, indicá la que contiene include y lib. Queda un registro en build.log. El proceso no modifica Max.
3. Con Max cerrado, copiá build2027/Release/ForestLiteFast.dlo a una carpeta de plugins configurada en Max 2027. Para desinstalar, retiralo con Max cerrado. Trabajá en escenas de prueba.

[Requisitos de Autodesk](https://help.autodesk.com/cloudhelp/2027/ENU/MAXDEV-Developer/files/about_the_3ds_max_sdk/sdk_requirements.html)

## Probar

En una escena vacía ejecutá tests/demo.ms desde Scripting > Run Script. Crea un plano de 10 × 10 m, dos modelos de referencia por fuera y un Forest en el origen. No cambia el renderer ni lanza el render. Deberías ver 100 marcadores triangulares. La mezcla 3 a 1 es probabilística. En Modify, bajá Preview a 10 y verificá que queden 10 marcadores. Renderizá el plano desde arriba con V-Ray CPU y luego GPU. Deben verse los mismos 100 objetos completos en ambos renders independientemente de Preview. Comprobá también guardar, reabrir, cambiar Seed y volver a 42.

Para armarlo a mano, elegí Create > Geometry > Lite Fast > Forest Lite Fast y hacé clic. Dejá el objeto en el origen con transformación identidad. Elegí Terrain y al menos un modelo convertible a TriObject, con pivote en la base y escala reseteada. Usá geometría sencilla y un material en Forest. Density expresa unidades por m² de superficie 3D. La escala es un factor uniforme y la rotación aleatoria se aplica sobre Z. Con la misma topología estática, aumentar la densidad conserva los puntos anteriores. La animación que modifica áreas o triangulación puede redistribuirlos.

## Diagnóstico de render

Con el depurador de Visual Studio adjunto a 3dsmax.exe, buscá Forest Lite Fast en Output durante el render. “multiple meshes requested” indica que el host pidió mallas por separado. Se reutilizan las mallas de origen con matrices individuales. Esto por sí solo no demuestra que V-Ray comparta memoria. “single mesh requested” indica que se pidió una malla combinada. Esta ruta de compatibilidad omite UV y normales explícitas . El presupuesto es de 8 millones de unidades, contando el mayor entre vértices y caras por instancia. Si las plantas internas exceden el presupuesto, reduce el detalle de parte de las plantas. Si todavía no caben todas, reduce la cantidad de forma determinista. Con modelos externos solo limita la cantidad y un modelo individual que no entre puede quedar fuera. Si aparecen marcadores en el render, el motor está leyendo la malla de viewport. No usar para producción.

Antes de escalar, comparar tiempos de traducción y RAM de Max y VRAM con 100, 1.000 y 10.000 objetos iguales. No hay integración específica de Chaos ni soporte verificado de proxies. Sin transferencia automática de materiales de origen, alineación a normales, caché entre frames ni motion blur. El límite de distribución es 1 millón y el de preview 50.000. Sin distribución aparece un marcador en el origen. El bounding box de preview puede recortar objetos de los bordes.

## Motor portátil

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build
    ctest --test-dir build --output-on-failure
    ./build/check_forest

benchmark.txt registra la mediana de 11 ejecuciones en Linux x64 con GCC 14.2, Release, 20.000 triángulos y tres pesos. Incluye tabla de áreas y generación con hasta ocho hilos. Los bytes corresponden al vector de instancias, sin memoria temporal, geometría, Max ni render. Las pruebas incluyen pesos nulos, relación de áreas, conversión de unidades, semilla, prefijo al limitar cantidad y comparación exacta entre uno y varios hilos.

## Biomes experimentales

En un plano de 100 × 100 m, elegí A como vegetación alta y B como baja. Usá objetos con el pivote en la base, eje vertical Z y Reset XForm. El modo Custom conserva la escala original y la densidad por m². En Forest, Jungle y Arid, poné Density en 1 para empezar y Preview en 100. Density multiplica la cantidad de candidatos antes de filtrar claros y separación. Los límites de escala multiplican las alturas de esta tabla.

| Ambiente | Altura A | Altura B | Distancia mínima XY | Tamaño de manchas |
|---|---:|---:|---:|---:|
| Forest | 16 m | 2,5 m | 2,4 m | 19 m |
| Jungle | 24 m | 4 m | 1,25 m | 11 m |
| Arid | 2,1 m | 0,55 m | 1,7 m | 8 m |

Valores de dirección artística. Usá tus propios modelos. Las mallas planas mantienen la escala original. El filtro separa pivotes en planta y puede permitir solapamientos de copas. El millón de candidatos se limita antes de filtrar. La prueba demo usa Custom y modelos simples para validar el render.

## Próximos módulos propuestos

1. LOD según tamaño en píxeles, con variantes por especie y pivote común. Para planos animados, precalcular el mayor tamaño por instancia en el rango con handles y fijar el nivel durante la toma. Validar continuidad en sombras y reflejos.
2. Generación externa de variantes. Evaluar [EZ-Tree](https://github.com/dgreenheck/ez-tree) mediante GLB, comprobar materiales, ejes, escala y derechos de texturas. Identificar especie, semilla, altura adulta, radio de copa y variantes LOD. Conservar selección manual de meshes.
3. Crecimiento por splines con control animable de distancia recorrida, atracción a superficie, nacimiento de ramas y hojas por edad local. Cachear ramificaciones para poder saltar de frame sin alterar el resultado.
4. Heightfield opcional en metros con importación de alturas, erosión hidráulica y térmica, y máscaras de humedad, flujo, sedimento y pendiente. Compartir las máscaras con los biomas y permitir usar una malla existente sin calcular terreno.
