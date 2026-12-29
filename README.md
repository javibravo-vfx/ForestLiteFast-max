<p align="center"><img src="assets/ForestLiteFast.png" width="104" alt="Forest Lite Fast"></p>

# Forest Lite Fast 0.7.0 experimental · 3ds Max 2027

Cerrá Max y actualizá Forest Lite Fast desde Studio Installer. Evitá cargar una segunda copia manual del DLO.

## Geometry y Distribution · 0.7.0

El panel conserva 108 unidades de ancho. Al abrirlo se ven terreno, Geometry y Distribution. Las guías 3D, el pincel y la vista XY siguen disponibles.

1. Elegí el terreno. En Geometry agregá plantas con Add o elegí un objeto con Pick y pulsá el Add de esa fila. Hay hasta 32 entradas. Los símbolos distinguen pastos, árboles y modelos. Los colores de la vista XY se repiten cada cuatro entradas.
2. Seleccioná una entrada para editarla. Weight es relativo. Min y Max scale son multiplicadores. Height y Patch usan metros, con cero para altura automática o sin manchas. Confirmá con Apply to selected. Copy duplica, Mute silencia y Delete elimina. Una fila vacía se reutiliza.
3. Add activa Use list. La lista es independiente de la mezcla clásica y empieza vacía. Desmarcá Use list para volver a Classic plants y Classic models. Cargar un preset vuelve al modo clásico y conserva la lista. La escala de cada fila reemplaza la escala clásica. Density & spacing controla la densidad global. La primera planta activa con peso positivo define la densidad base salvo que marques Items / m2.
4. En Distribution usá More para ver Hex, Noise, Perlin, Voronoi, Islands y Clumps. Back vuelve a las primeras seis recetas. Hex usa filas alternadas con separación Y igual a 0,866 veces X al cargarla. Los cinco mapas filtran candidatos aleatorios en XY de mundo según Size, Angle y Shift X/Y. Las grillas ignoran el mapa procedural. En Placement, Image permite combinar una imagen con la distribución y desplazarla con Shift U/V en porcentaje del terreno. Path, Reference y partículas siguen sus propias posiciones.
5. Para probar la mezcla usá un plano de 20 × 20 m, Pine y Birch con pesos 3 y 1, Items / m2 activado y Density de 0,5. Elegí Islands y variá Size. Para diagnosticar la grilla volvé a Grid y revisá las máscaras activas.

## Grillas · 0.6.2

Con Surface o Image, Grid, Rows y Staggered reducen el preview por filas y columnas regulares en lugar de quitar puntos al azar. El porcentaje y los presupuestos de caras e instancias son topes. Para mantener filas enteras puede mostrarse una cantidad menor. La miniatura XY también usa esta reducción. No cambia el conjunto de posiciones que recibe el render.

Elegir la miniatura Grid, Rows o Staggered activa Align to grid y deja Jitter en cero. El eje X de los modelos sigue Angle. Desactivá Align to grid para recuperar giros aleatorios. Las escenas guardadas mantienen su orientación anterior hasta que actives la casilla o vuelvas a elegir una receta. Las máscaras, splines, filtros, pintura y manchas por especie se respetan y pueden dejar huecos. Para comprobar la grilla sin filtros usá un plano nuevo con Surface, Grid y Preview al 100 %.

## Galería dentro de Patterns · 0.6.1

Las seis miniaturas son botones. Grid, Rows, Staggered, Meadow, Grove y Random aplican las mismas recetas que Load pattern. El borde celeste indica que los controles de distribución coinciden con una receta. El desplegable sigue disponible.

El cuadro inferior muestra la distribución calculada en XY antes de limitar el viewport. Presenta hasta 3000 puntos y el recuento total. Los colores identifican Plant 1 (celeste), Plant 2 (amarillo), Model A (verde) y Model B (rosa). Las miniaturas representan ejemplos independientes del terreno. Para ver el efecto de los patrones usá Surface o Image. Los marcadores en 3D y la pintura se conservan.

## Patrones y guías · 0.6.0

![Seis distribuciones de puntos en un terreno de 12 × 8 metros](assets/patterns.svg)

1. Elegí un Terrain y una planta, por ejemplo Lawn. Usá Placement en Surface o Image. Abrí Paint & guides y activá Markers only para ver dirección y posición mediante pequeñas pirámides. Size controla el radio en metros. El render conserva sus modelos. Preview % y los límites de viewport siguen vigentes.
2. En Patterns, Load pattern aplica una receta editable. Even grid, Orchard rows y Staggered usan Step X/Y en metros en lugar de Density. Angle gira la grilla y Jitter desplaza aleatoriamente las posiciones. Rows conserva mejor la alineación transversal. Meadow patches, Loose grove y Uniform random usan Density. Las recetas conservan las áreas y la pintura.
3. En Areas & terrain elegí splines cerradas con Include y Exclude. Se proyectan en XY y admiten varios contornos en la misma forma. Los contornos anidados alternan interior y exterior. X quita el vínculo. Los contornos abiertos se ignoran. Slope min/max filtran la inclinación en grados respecto del plano horizontal. Filter world Z habilita alturas mínima y máxima en metros.
4. En Species patches cada fuente tiene su escala de manchas independiente en metros. Cero desactiva su máscara. Las manchas eliminan candidatos, de modo que la mezcla final puede diferir de los pesos de origen.
5. Para pintar desde cero activá Only painted areas. Seleccioná solo el Forest en Modify y pulsá Paint. Arrastrá para agregar, Ctrl para borrar y clic derecho para terminar. El círculo celeste o naranja muestra el radio. Sin Only painted areas empezás con cobertura completa y podés borrar o restaurar. Clear quita todas las pinceladas. El script de interacción está integrado en el DLO. El terreno debe admitir intersección de rayos. Probá primero en un plano pequeño.

Las áreas y pinceladas se guardan en coordenadas XY de mundo, no siguen una deformación. La pintura filtra posiciones existentes, no crea puntos donde la densidad o la máscara los excluyen. Máximo de 10.000 muestras de pincel. La grilla toma la superficie superior por celda y admite hasta 4 millones de celdas candidatas y 80 millones de pruebas de triángulo. Si supera esos límites aumentá Step X/Y. Path, Reference y Particle Flow conservan sus posiciones propias. La interacción en Max y los renders requieren comprobación en Windows.

## Placement · 0.5.0

Los paneles usan 108 unidades de diálogo. Max decide el número de columnas según el ancho del Command Panel y la escala de Windows. El plugin no cambia la disposición global de Max.

Elegí primero las plantas o modelos. El selector Placement cambia el origen de los puntos y mantiene la mezcla por pesos. Para los modos guiados, Preview al 100 % sirve para ver toda la secuencia hasta el límite de geometría.

| Modo | Entrada y uso |
|---|---|
| Surface | Modo original. Elegí Terrain. Density, Clusters y Gap regulan candidatos y separación. |
| Image | Elegí Terrain y Load density image. PNG, BMP, JPEG o TIFF en gris. Se ajusta al rectángulo XY del terreno en coordenadas de mundo. Blanco conserva los candidatos, negro los elimina, gris expresa probabilidad. Threshold descarta tonos inferiores en la escala 0–1. Repeat aplica repetición en ambos ejes y Angle rota el mapa en grados. Invert invierte el sentido. |
| Path | En Guide elegí una forma con una o más splines. Step es la separación por longitud recorrida. Start desplaza el inicio y Side desplaza lateralmente en XY. Las unidades son metros. La curva se aproxima con 24 pasos por segmento. |
| Reference | Guide puede ser un helper con hijos directos. Se usa el pivote de cada hijo o el del nodo si está solo. |
| Particle Flow | En Guide elegí el emisor PF Source que exponga IParticleObjectExt. Toma posiciones al tiempo actual. Cada partícula usa su ID de nacimiento para conservar su variante cuando se reordena. |

Path y Reference pueden orientar el eje X al rumbo de la guía en planta con Align to guide. Desactivado, el giro es aleatorio. Yaw suma una rotación en grados en los tres modos guiados. Estos modos usan posiciones 3D sin proyectar al terreno y omiten los controles de densidad, agrupamiento y separación mínima de superficie. El tope es un millón de puntos.

La máscara se lee mediante WIC, hasta 64 megapíxeles, sin canal alfa ni UV. Se guarda la ruta, no los píxeles. Si no se puede leer no se generan instancias. Para reemplazar un archivo con el mismo nombre alterná Surface e Image o iniciá un nuevo render. La lectura inicial es síncrona. Conservá los archivos en una ruta accesible a los nodos de render. En Particle Flow, la orientación y la escala de las partículas no se transfieren. No se comprobó el resultado en una sesión interactiva de Max.


El rollout **About** muestra la versión instalada y los accesos al repositorio y a la última versión publicada. Para instalarla, cerrá Max y usá Studio Installer.

## Distribución y mezclas

En Load preset elegí Forest (pino y roble), Jungle (roble y abedul como aproximación) o Arid (pasto seco y de banquina). La lista vuelve a Choose. Cada receta escribe valores editables. Reset mix vuelve a modelos externos y distribución uniforme. Se conservan el terreno, los vínculos A/B, el seed y los límites de vista. Las escenas con biomas antiguos mantienen el filtro anterior hasta aplicar una receta o Reset mix.

Elegí hasta dos plantas en Plant source. Para mezclarlas con geometría propia, activá Mix models with plants y elegí Model A y B. Con ambas plantas en Off se usan solo los modelos externos. Los cuatro pesos son relativos. Un cero excluye esa fuente. Se usa el material del Forest y se conservan los IDs de cara, sin importar los materiales de los nodos.

Ejemplo para un césped irregular: Lawn con peso 7 y Wild con peso 3, Clusters 45 %, Patch size 2 m y Min gap 0,035 m. Density multiplica la tasa de la primera planta activa o, con Use items per m2, fija candidatos por m². Sin plantas se usa siempre candidatos por m². Los filtros de manchas y separación XY eliminan puntos después del muestreo. Para estratos con densidades independientes usá más de un Forest.

Viewport & LOD controla Preview %, Faces (x1000) e Items (x1000). Valores iniciales para objetos nuevos: 50 %, 1500 y 100. Máximos: 100 %, 20000 y 1000. También se limitan los vértices al doble del presupuesto de caras. Los topes de preview no cambian la malla de render. Una vista pesada puede consumir mucha memoria. Para Lawn en 10 × 10 m probá 100 %, 3000 y 100.

## Pasto y árboles internos

En una escena vacía, ejecutá **Plants.ms** desde Scripting > Run Script. Crea un césped de 3 × 3 m, suelo y una paleta Multi/Sub de seis materiales físicos. En una escena existente, seleccioná un Forest y ejecutá Plants.ms para asignar la paleta. El script no instala nada. El plugin genera las plantas sin el script y admite materiales propios.

En Modify > Plant source elegí Golf, Lawn, Park, Wild, Meadow, Dry, Roadside, Wetland, Pine, Oak o Birch. Son modelos procedurales de prueba. Para árboles usá otro Forest sobre un plano de 30 × 30 m o mayor. En superficies pequeñas la cantidad puede redondearse a cero. Cada planta tiene dos variantes.

- Density en 1 usa la densidad del preset. El césped usa 155 matas por m² de 32 hojas cada una en detalle alto. El límite de un millón se aplica a las matas.
- Height en metros antes de la escala aleatoria, Width en milímetros, 0 usa el preset. Bend es un factor de curvatura y Dry controla el porcentaje seco, con -1 automático. Width, Bend y Dry solo afectan el pasto.
- Para comprobar el render empezá en la demo y bajá Preview al 10 %. El render debe seguir mostrando todas las matas.
- Para LOD, elegí una cámara en LOD camera y fijá LOD meters, por ejemplo 8. A mayor distancia usa menos hojas y polígonos. Cero lo desactiva. La transición es abrupta y puede verse en animación. Usá el Forest sin transformar, en el origen.
- Esta beta usa colores físicos planos sin mapas ni translucencia calibrada. Los árboles son bocetos geométricos. Las hojas son superficies abiertas. Probá el sombreado de doble cara del motor. No se probó en una sesión interactiva de Max ni en V-Ray. La ruta de malla única tiene el límite indicado abajo.


Prototipo en C++20. El motor se compiló y probó en Linux. La carga en Max, la interfaz, el script de escena y el render requieren validación en Windows. No incluye binarios ni SDK propietarios.

## Compilar en Windows x64

1. Instalá Visual Studio 2022 con desarrollo de escritorio C++, v143, Windows SDK y CMake 3.21 o superior. Usá el SDK de 3ds Max 2027.
2. Ejecutá build-2027.cmd. Si pide la carpeta maxsdk, indicá la que contiene include y lib. Queda un registro en build.log. El proceso no modifica Max.
3. Con Max cerrado, copiá build2027/Release/ForestLiteFast.dlo a una carpeta de plugins configurada en Max 2027. Para desinstalar, retiralo con Max cerrado. Trabajá en escenas de prueba.

[Requisitos de Autodesk](https://help.autodesk.com/cloudhelp/2027/ENU/MAXDEV-Developer/files/about_the_3ds_max_sdk/sdk_requirements.html)

## Probar

En una escena vacía ejecutá tests/demo.ms desde Scripting > Run Script. Crea un plano de 10 × 10 m, dos modelos de referencia por fuera y un Forest en el origen. No cambia el renderer ni lanza el render. Deberías ver 100 modelos. La mezcla 3 a 1 es probabilística. En Modify, bajá Preview a 10 y verificá que queden 10 modelos. Renderizá el plano desde arriba con V-Ray CPU y luego GPU. Deben verse los mismos 100 objetos completos en ambos renders independientemente de Preview. Comprobá también guardar, reabrir, cambiar Seed y volver a 42.

Para armarlo a mano, elegí Create > Geometry > Lite Fast > Forest Lite Fast y hacé clic. Dejá el objeto en el origen con transformación identidad. Elegí Terrain y al menos un modelo convertible a TriObject, con pivote en la base y escala reseteada. Usá geometría sencilla y un material en Forest. Density expresa unidades por m² de superficie 3D. La escala es un factor uniforme y la rotación aleatoria se aplica sobre Z. Con la misma topología estática, aumentar la densidad conserva los puntos anteriores. La animación que modifica áreas o triangulación puede redistribuirlos.

## Diagnóstico de render

Con el depurador de Visual Studio adjunto a 3dsmax.exe, buscá Forest Lite Fast en Output durante el render. “multiple meshes requested” indica que el host pidió mallas por separado. Se reutilizan las mallas de origen con matrices individuales. Esto por sí solo no demuestra que V-Ray comparta memoria. “single mesh requested” indica que se pidió una malla combinada. Esta ruta de compatibilidad omite UV y normales explícitas . El presupuesto es de 8 millones de unidades, contando el mayor entre vértices y caras por instancia. Si las plantas internas exceden el presupuesto, reduce el detalle de parte de las plantas. Si todavía no caben todas, reduce la cantidad de forma determinista. Con modelos externos solo limita la cantidad y un modelo individual que no entre puede quedar fuera. Si aparecen marcadores en el render, el motor está leyendo la malla de viewport. No usar para producción.

Antes de escalar, comparar tiempos de traducción y RAM de Max y VRAM con 100, 1.000 y 10.000 objetos iguales. No hay integración específica de Chaos ni soporte verificado de proxies. Sin transferencia automática de materiales de origen, alineación a normales, caché entre frames ni motion blur. El límite de distribución es 1 millón y el de preview es configurable. Sin distribución aparece un marcador en el origen. El bounding box de preview puede recortar objetos de los bordes.

## Motor portátil

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build
    ctest --test-dir build --output-on-failure
    ./build/check_forest

benchmark.txt registra la mediana de 11 ejecuciones en Linux x64 con GCC 14.2, Release, 20.000 triángulos y tres pesos. Incluye tabla de áreas y generación con hasta ocho hilos. Los bytes corresponden al vector de instancias, sin memoria temporal, geometría, Max ni render. Las pruebas incluyen pesos nulos, relación de áreas, conversión de unidades, semilla, prefijo al limitar cantidad y comparación exacta entre uno y varios hilos.

## Próximos módulos propuestos

1. LOD según tamaño en píxeles, con variantes por especie y pivote común. Para planos animados, precalcular el mayor tamaño por instancia en el rango con handles y fijar el nivel durante la toma. Validar continuidad en sombras y reflejos.
2. Generación externa de variantes. Evaluar [EZ-Tree](https://github.com/dgreenheck/ez-tree) mediante GLB, comprobar materiales, ejes, escala y derechos de texturas. Identificar especie, semilla, altura adulta, radio de copa y variantes LOD. Conservar selección manual de meshes.
3. Crecimiento por splines con control animable de distancia recorrida, atracción a superficie, nacimiento de ramas y hojas por edad local. Cachear ramificaciones para poder saltar de frame sin alterar el resultado.
4. Heightfield opcional en metros con importación de alturas, erosión hidráulica y térmica, y máscaras de humedad, flujo, sedimento y pendiente. Compartir las máscaras con los biomas y permitir usar una malla existente sin calcular terreno.
