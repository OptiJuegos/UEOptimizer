# UEOptimizer

Optimizador nativo de juegos Unreal Engine 3, 4 y 5, con interfaz Qt Widgets
y backend compartido de lectura, vista previa, escritura y restauracion de INI.
La version RmlUi/Win32/GDI fue retirada del workspace. La biblioteca hermana
`../RmlUi` es independiente y no es necesaria para compilar esta aplicacion.

## Compilar

Ejecutar `build-qt.bat` (o `compilar.bat`) para intentar una compilacion x86
de 32 bits en `build-qt-release-x86/OptiUE.exe`. Se necesitan MinGW32
y **Qt5 Widgets + Concurrent de 32 bits**. Si Qt x86 esta en otra carpeta,
configurar `UEOPT_QT_ROOT` con su ruta antes de ejecutar el BAT. El BAT
comprueba el compilador, la arquitectura de las DLL Qt y el EXE generado;
no sustituye bibliotecas x64 por x86 ni genera un EXE falso.

Para conservar la compilacion x64 de desarrollo, ejecutar
`build-qt.bat --x64`, que usa `build-qt-release-x64`. El programa utiliza
`optiue.png` como icono de la ventana y `optiue.ico` incrustado en el EXE.
Qt tambien integra con `embedded.qrc` el fondo, logo, icono, fuentes Inter,
estilos, traducciones y reglas de deteccion; no se distribuyen sueltos.
El codigo propio se compila en Release con `-O2` y MinGW enlaza el EXE
con `-static`. Esto no convierte Qt compartido en estatico: sus DLL
todavia pueden requerir `libwinpthread-1.dll` y otros runtimes MinGW.
Solo las DLL dinamicas de Qt, sus dependencias y el plugin
`platforms/qwindows.dll` tienen que mantenerse como archivos externos.
Tambien se puede configurar CMake desde la raiz o desde `src/qt`; mas
detalles en `src/qt/README.md`.

Para una distribucion alternativa con Qt5 estatico x86 se mantiene separado
`build-qt-static.bat`, que genera `build-qt-static-release-x86/OptiUE.exe`
cuando las bibliotecas estaticas de Qt 5.15.16 estan instaladas en
`build-deps/qt5-static-5.15.16/install`. La compilacion dinamica anterior
no se sobrescribe. La variante estatica x86 verificada ocupa unos 35 MB
y solo importa DLL del sistema Windows. Qt5 Core/Gui/Widgets/Concurrent,
el plugin qwindows, PNG, FreeType, HarfBuzz, pthread, double-conversion,
md4c y zstd se enlazan sin DLL externas. Las tres pruebas Qt (graficos,
interfaz completa y navegacion) pasan incluso sin MinGW en PATH.
El enlazado estatico de Qt obliga a cumplir la licencia Qt LGPL/GPL
aplicable, incluyendo avisos, codigo fuente y medios de reenlace cuando
corresponda; este build local no es automaticamente un paquete listo para
redistribuir legalmente.
La misma compilacion produce ademas una copia portatil optimizada y sin
simbolos de depuracion en `dist/OptiUE-portable-x86/OptiUE.exe`, sin copiar
ninguna DLL ni recursos de interfaz externos. El empaquetador comprueba
la arquitectura, las importaciones y la seccion de recursos antes de
publicar la copia. No modifica el EXE original de compilacion.

Los textos de la interfaz se editan en `ui/strings/es.json` (UTF-8) y se
integran en el ejecutable durante la compilacion. El programa no
escribe INI al abrir una configuracion: solamente aplica elecciones explicitas
y conserva respaldos para restaurar los originales.

UE3 permite editar MaxDrawDistanceScale desde 0.75x hasta 2.00x, en saltos
de 0.05x. Los valores inferiores ya existentes en los INI (por ejemplo 0.700)
siguen siendo legibles y no se cambian automaticamente. Tambien admite
bAllowDetailShadows, bAllowTranslucency,
bAllowParticleShadows, CompositeDynamicLights, AdvancedDepthOfField,
bAllowPostProcessing y FilteredDistortion como interruptores opcionales
conservar/aplicar/restaurar. Solo aparecen si ya existen con booleanos
validos en [SystemSettings]. Los presets no cambian estas siete claves.
Por seguridad, bDrawDynamicPrimitives no se ofrece como ajuste y su valor
original se deja intacto aunque se modifiquen otras opciones.
Pruebas con un INI real se ejecutan exclusivamente sobre una copia temporal.

El analisis automatico de configuraciones tambien inspecciona estructuras
anidadas de instalacion (por ejemplo, contenedor de datos/proyecto/Config),
sin depender del nombre comercial del juego ni de una lista especifica de
titulos. Detecta archivos UE3 `*SystemSettings.ini` y `*Engine.ini`, y las
ubicaciones `Saved/Config` de UE4/UE5; prioriza los INI especificos frente
a `Default*`. Las busquedas son superficiales, tienen limites y no modifican
los INI. Elegir manualmente una carpeta ya detectada sigue teniendo prioridad.
En UE4/UE5 se reconocen los subdirectorios de `Saved/Config` sin exigir un
nombre de plataforma fijo (por ejemplo, `PC` ademas de `WindowsNoEditor`).
La seleccion manual directa tambien acepta carpetas con los INI reconocidos.
La lectura y escritura de Engine.ini y GameUserSettings.ini usan la misma
carpeta de destino; los archivos Default* no se eligen como destinos.

Generar un PE32 **no demuestra compatibilidad con Windows XP**. El objetivo
XP requiere Qt 5.6.3 x86 y un toolchain compatible; Qt 5.15 x86 es solo una
compilacion para Windows modernos.

## Notas historicas de la interfaz retirada

Las secciones siguientes documentan el antiguo frontend RmlUi. No describen
la compilacion ni la interfaz Qt actual; se conservan como referencia tecnica.

La interfaz usa Inter Regular/Bold de la distribucion oficial de Inter 4.1
(licencia SIL OFL, incluida en INTER-LICENSE.txt) y el logo local de
OptiProjects. Los recursos de fuente se copian al directorio build.

La pantalla de archivos tiene desplazamiento vertical con la rueda del
raton, AvPag/RePag, Inicio y Fin. El area desplazable se ajusta al cambiar
el tamano de la ventana; la barra lateral y la cabecera permanecen fijas.

## Rendimiento de la interfaz

El backend Win32/GDI usa renderizado de software. En pantallas grandes,
repintar cada pixel por cada movimiento del raton era costoso. Ahora el
programa reutiliza el framebuffer y limita el dibujo a las regiones
invalidas de Windows mediante ClearRegion(). El movimiento del raton solo
invalida los botones cuyo estado hover cambia; los temporizadores animados
tienen un intervalo minimo de 16ms.

El scroll mueve los pixeles ya calculados con ScrollRegion() sobre el
framebuffer y ScrollWindowEx() sobre Win32, cuando el cuadro anterior ya
esta completo. Solo se rasterizan las franjas nuevas y la barra de scroll.
WM_PAINT procesa cada rectangulo de la region invalidada por separado para
evitar convertir franjas disjuntas en un repintado completo. Las geometrias
compiladas tienen limites calculados para omitir rapidamente elementos
fuera del area a dibujar. Si hay pintura pendiente o desplazamiento
demasiado grande, se utiliza el renderizado completo seguro del viewport.

Medicion de referencia en ventana maximizada: con 240 mensajes de movimiento
espaciados 10ms, la CPU del proceso paso de aproximadamente 99.8% a 0.8%
de un nucleo (Windows, mismo equipo y escenario de prueba). La mejora se
refiere al movimiento del cursor, no a la primera carga o a cada operacion
de pantalla completa. El renderizador sigue siendo por software.

Referencia adicional de scroll en 1936x1056: 90 mensajes de rueda con
24ms de separacion, alternando direccion. El backend anterior consumia
aprox. 97.9% de un nucleo; la primera implementacion de cache de scroll
consumio aprox. 16.6% en la misma prueba. Con descarte adicional de
geometrias, una prueba de 80 eventos en ventana 1850x975 midio 14.1%
de un nucleo (escenario diferente, no directamente comparable).

El rasterizador de mascaras ahora implementa directamente las operaciones
Set y SetInverse, omitiendo las pasadas intermedias por clip_scratch_.
Para clips rectangulares compuestos de dos triangulos validos tambien
calcula el area cubierta y aplica Set, SetInverse e Intersect por filas,
sin calcular coordenadas baricentricas para cada pixel. El camino general
se conserva para formas no rectangulares. Para diagnostico se puede
desactivar solo la ruta rectangular iniciando UEOptimizer con la variable
de entorno UEOPT_DISABLE_RECT_MASK_FAST=1.

El ejecutable UEOptimizerRasterizerTests comprueba el framebuffer de 60
escenarios de recorte y desplazamiento. Para comparar ambas rutas:
  set UEOPT_DISABLE_RECT_MASK_FAST=1
  build\UEOptimizerRasterizerTests.exe
  set UEOPT_DISABLE_RECT_MASK_FAST=
  build\UEOptimizerRasterizerTests.exe
Los valores frame_hash deben coincidir. En una prueba aislada de 300
operaciones de mascara en 320x200, el tiempo paso de 198370 a 7165
microsegundos. Es una prueba de mascaras, no una medida de CPU total de
la aplicacion.

Para mascaras no rectangulares y triangulos de color uniforme sin textura,
el rasterizador omite la interpolacion baricentrica por pixel: solo calcula
la cobertura y aplica el color. Texto, texturas y gradientes conservan el
camino original. La ruta se puede comparar con
UEOPT_DISABLE_COVERAGE_FAST=1 (solo diagnostico del software renderer).
UEOptimizerRasterizerTests.exe imprime nonrect_coverage_hash y
nonrect_mask_600_iterations_us. El hash debe coincidir entre las rutas.
Cinco ejecuciones locales de 600 iteraciones dieron medianas aproximadas
de 554ms (referencia) y 363ms (optimizacion): 34% menos tiempo en ese
escenario sintetico, no un aumento garantizado de FPS ni del rendimiento
general de UEOptimizer.

La salida GDI utiliza ahora una superficie CreateDIBSection persistente,
con copias por filas de la region invalida del framebuffer y BitBlt solo
de ese rectangulo. Esto evita enviar el framebuffer entero mediante
StretchDIBits para actualizar una franja pequena. Se conserva
StretchDIBits como fallback si no se puede crear la superficie, o mediante
la variable de entorno UEOPT_DISABLE_DIB_BLIT_FAST=1. Ambos metodos han
pasado la comprobacion bit a bit contra el framebuffer en
UEOptimizerRasterizerTests.exe: present_pixel_mismatches=0.

En una prueba de 200 repintados parciales de 300x41 pixeles, el metodo
DIB persistente midio aproximadamente 1748 microsegundos frente a 3530
microsegundos del metodo anterior. Con UEOptimizer real a 1850x975, scroll
de 80 eventos y 35ms de separacion, se midieron:
  StretchDIBits: 22,87% y 23,81% de un nucleo
  DIB + BitBlt: 14,96% y 9,04% de un nucleo
Los resultados son locales y pueden cambiar con el equipo y la actividad
del escritorio. Ejecutar tests\benchmark_rmlui_scroll.ps1 y repetir con
-Reverse para comparar ambos metodos en el mismo ejecutable. Las capturas
de escritorio pueden contener otras ventanas; la prueba exacta de
pixels se hace con UEOptimizerRasterizerTests.exe.

## Uso

Seleccionar un ejecutable de juego desde la ventana principal. La app analiza
directorios de instalacion y busca en LOCALAPPDATA hasta dos niveles de
carpetas, comparando los nombres internos del proyecto y del titulo comercial.
Asi reconoce, por ejemplo, las configuraciones de GTA San Andreas Definitive
Edition dentro de LOCALAPPDATA/Rockstar Games.
Tambien se puede arrastrar el EXE del juego a UEOptimizer.exe o pasar su ruta
como primer argumento al iniciarlo.
Busca Engine.ini, GameUserSettings.ini, Scalability.ini y variantes Default.
Presenta rutas, origen y claves graficas reconocidas.
Si un juego usa un nombre de carpeta que no puede asociarse al ejecutable,
el boton "Elegir carpeta INI" permite seleccionar su carpeta de configuracion
de forma manual, sin modificarla.

El resultado es heuristico: los INI no estan necesariamente junto al ejecutable
y la version exacta de Unreal Engine no se identifica.

## Perfiles y cambios

En "Archivos y ajustes" hay tres perfiles: Ultra optimizado, Equilibrado y
Calidad. Los switches permiten configurar sombras, motion blur, bloom,
oclusion ambiental y reflejos SSR. La resolucion interna se ajusta entre
50% y 100% en pasos de 5%, con los botones + y - o arrastrando la barra.

Los tres perfiles integrados cambian tanto las opciones de Engine.ini como
los siete grupos sg.* en GameUserSettings.ini. Ultra optimizado fija todos
los grupos en 0 (incluidos texturas, efectos y vegetacion), ajusta
r.ScreenPercentage y sg.ResolutionQuality al 65% y reduce la resolucion de
salida a 1280x720 en 16:9 cuando el juego tiene una resolucion superior.
Respeta formatos 4:3 y 16:10 y evita aumentar una salida ya reducida.
En modo sin bordes selecciona pantalla completa para permitir la resolucion
menor. Equilibrado y Calidad restauran la resolucion detectada al seleccionar
el juego y aplican niveles sg.* de 1 y 3, con escalas de 85% y 100%.
La interfaz muestra todos los cambios antes de guardarlos con Aplicar.

Los controles adicionales de UE4/UE5 permiten desactivar nubes volumetricas,
activar SSS a media resolucion, ajustar distancia de sombras direccionales,
calidad FXAA y resolucion del campo de distancia global. Todos empiezan en
Conservar: sus valores detectados no se reescriben hasta elegir una opcion.
Las opciones pueden ser ignoradas por versiones del motor o juegos que no las
admiten. Ver cambios tambien muestra un diagnostico solo lectura de Engine.ini:
claves duplicadas por seccion, CVars sin '=', barras invertidas sospechosas,
valores no numericos y valores fuera del rango editable de UEOptimizer.
Ninguna advertencia corrige o elimina automaticamente entradas del archivo.

El panel **Efectos graficos** agrupa los controles visuales existentes en
Postprocesamiento, Iluminacion y sombras, Ambiente y Experimentales. Los
controles de perfil (sombras, bloom, motion blur, AO y reflejos), el metodo
de antialiasing y los sliders visuales conservan sus IDs y su escritura
selectiva aunque ahora aparezcan juntos. Los controles de VRAM, streaming,
vegetacion y PSO permanecen en sus paneles tecnicos.

Para revisar el layout real del panel sin tocar un juego, ejecutar
el siguiente comando desde la raiz del proyecto:

```powershell
powershell -ExecutionPolicy Bypass -File tests\smoke_graphics_layout.ps1 -BuildDir .\build-graphics-layout-20261114-x86 -UseUE5Fixture -Group 3 -WindowWidth 940 -WindowHeight 740
```

El modo de captura simula la generacion
UE5 solo para la ventana de benchmark; no modifica la deteccion normal ni
escribe configuraciones. La captura PNG queda dentro del directorio de build.

## Pantalla y resolucion

El nuevo panel de video permite elegir resoluciones habituales (1024x768,
1280x720, 1366x768, 1600x900, 1920x1080 y 2560x1440) o introducir
resoluciones personalizadas de 640x480 a 7680x4320. Incluye pantalla
completa (0), sin bordes (1) y ventana (2), interruptores de VSync y
resolucion dinamica, limites FPS habituales o personalizados entre 0 y 500
(0 = sin limite).

La resolucion de salida y el modo de ventana son independientes de la escala
interna r.ScreenPercentage. Los ajustes de pantalla se escriben expresamente
con "Guardar ajustes de pantalla" en Saved/Config/.../GameUserSettings.ini,
seccion [/Script/Engine.GameUserSettings] o la clase de configuracion propia
si el juego ya usa una. Si el INI contiene varias clases `GameUserSettings`
(por ejemplo `HeliosGameUserSettings`, `TarGameUserSettings` y la clase base),
UEOptimizer sincroniza `ResolutionSizeX/Y` en **todas las secciones existentes**.
Tambien actualiza los campos existentes `LastUserConfirmedResolutionSizeX/Y`,
`DesiredScreenWidth/Height` y `LastUserConfirmedDesiredScreenWidth/Height`;
agrega los valores base que falten en cada clase. No cambia los valores
`LastRecommendedScreenWidth/Height` del benchmark, ni los campos de resolucion
de secciones ajenas a `GameUserSettings`. Para detectar la resolucion inicial,
prefiere los primeros valores validos del INI. Se preservan otras opciones,
secciones y comentarios,
con copia inicial GameUserSettings.ini.ueoptimizer.bak que no se reemplaza
en aplicaciones sucesivas. "Restaurar pantalla" devuelve el original incluso
tras reiniciar UEOptimizer. Si el archivo no existia, se guarda un marcador
de ausencia y la restauracion quita el INI que se habia creado.
La restauracion conserva tambien una copia del estado previo a restaurar
con el nombre GameUserSettings.ini.ueoptimizer.before-restore-*.bak.

Los presets .ueopt corresponden a los efectos graficos de Engine.ini; los
ajustes de pantalla se guardan por separado. Algunos juegos fuerzan
resoluciones o FPS desde su propia configuracion y pueden sobrescribir
GameUserSettings.ini. Probar siempre con el juego cerrado.
Los presets integrados (los tres botones del panel) si abarcan pantalla y
grupos de calidad; los archivos exportados .ueopt siguen guardando solamente
el subconjunto grafico de Engine.ini.

## Calidad avanzada: grupos de escalabilidad

En Archivos y ajustes se incluyen siete opciones adicionales del motor
Unreal Engine: distancia de dibujado, antialiasing, posprocesado, sombras,
texturas, efectos y vegetacion. Cada grupo usa [ScalabilityGroups] en
GameUserSettings.ini y sus claves sg.ViewDistanceQuality,
sg.AntiAliasingQuality, sg.PostProcessQuality, sg.ShadowQuality,
sg.TextureQuality, sg.EffectsQuality y sg.FoliageQuality.

Cada categoria puede dejarse en Mantener (ninguna modificacion de esa clave)
o establecerse en 0=Baja, 1=Media, 2=Alta, 3=Epica y 4=Cine, si el juego
admite el nivel. Hay perfiles rapidos Bajo consumo, Equilibrado y Alta
calidad para establecer los siete grupos al mismo tiempo. El boton
Guardar calidad grafica guarda solo estos grupos, respetando las opciones
de resolucion y FPS y conservando las demas claves desconocidas, comentarios
y saltos de linea. Si se pulsa guardar con todos los grupos en Mantener,
no se escribe nada.

La restauracion de GameUserSettings.ini devuelve el archivo completo al
respaldo original, por lo que tambien revierte resolucion, VSync, FPS y
calidad avanzada. El respaldo original se comparte con los ajustes de
pantalla para evitar respaldos contradictorios. Algunos juegos implementan
una clase propia de ajustes o restablecen los niveles al arrancar.

## Tweaks avanzados

El apartado de registro y rendimiento ofrece niveles de logging [Core.Log]
y cinco modificaciones verificadas de [SystemSettings]. Cada tweak tiene
la opcion Mantener para no tocar la clave correspondiente. Guardar crea o
reutiliza el respaldo original de Engine.ini compartido con los perfiles
graficos; Restaurar Engine.ini devuelve todo ese archivo al estado previo.
No hay generador de argumentos de inicio.

Al guardar un perfil o tweak, UEOptimizer activa el atributo solo lectura
en Engine.ini para reducir sobrescrituras externas. Una modificacion
posterior desde UEOptimizer quita temporalmente el atributo para escribir
y lo vuelve a activar. Un marcador Engine.ini.ueoptimizer.attributes
registra si el archivo original ya era de solo lectura, y Restaurar recupera
tambien el atributo que tenia antes de usar el optimizador. Algunos juegos
pueden sustituir o recrear los INI a pesar de esta proteccion; puede ser
necesario quitar solo lectura para permitir que el juego guarde opciones
propias. Consultar DOCS/ADVANCED_TWEAKS.md para limites de compatibilidad.

### Streaming de texturas (Extras, UE4/UE5)

Entre las optimizaciones adicionales del listado *Ultimate Engine Tweaks*,
UEOptimizer presenta tres comandos documentados por Epic: `r.Streaming.LimitPoolSizeToVRAM`,
`r.Streaming.UsePerTextureBias` y `r.Streaming.DefragDynamicBounds`.
Cada comando ofrece **Conservar**, **Desactivar (0)** y **Activar (1)**. El
estado inicial se obtiene de la seccion `[SystemSettings]` de `Engine.ini`;
si no existe la clave se conserva su ausencia. Solo se escriben los valores
que el usuario seleccione explicitamente. Los cambios aparecen en **Ver
cambios**, se aplican con **Aplicar** y pueden deshacerse restaurando el
respaldo de Engine.ini. Estas opciones no forman parte de los presets
integrados; la compatibilidad y el efecto real dependen del motor y del juego.

No se copian automaticamente los comandos para Nanite, Lumen, MegaLights,
DirectStorage, aceleracion de GPU o subprocesos: pueden depender de funciones
no incluidas en el juego, estar eliminados o provocar inestabilidad. Tampoco
se desactiva la recopilacion de fallos ni se silencian los logs por defecto.

La auditoria tecnica del listado completo de Ultimate Engine Tweaks de
P40L0, incluyendo PSO, streaming, prioridades de CVars, RHI, Lumen/Nanite,
riesgos y un protocolo de benchmark, esta en
`DOCS/UET_HEAVY_AUDIT_2026-11-03.md`.

## Inicio y biblioteca de Juegos

El menu lateral tiene Inicio, Juegos y Ajustes. Inicio presenta una portada,
accesos a la biblioteca y un contador de juegos guardados. Juegos registra
los ejecutables seleccionados, conserva sus rutas y, cuando corresponde,
la carpeta INI elegida manualmente. Los iconos se extraen del ejecutable
y se guardan como PNG. El catalogo se guarda entre sesiones en
%LOCALAPPDATA%/UEOptimizer/games.txt y los iconos en la subcarpeta icons.
Al pulsar un juego se vuelve a analizar su ruta y se abren sus ajustes.
Una entrada muestra Optimizado cuando algun ajuste se guardo desde
UEOptimizer; agregar un EXE solamente no implica que este optimizado.

Referencias del motor:
- https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/Engine/GameFramework/UGameUserSettings
- https://dev.epicgames.com/documentation/en-us/unreal-engine/unreal-engine-console-variables-reference
- https://dev.epicgames.com/documentation/unreal-engine/scalability-reference-for-unreal-engine

"Guardar preset" crea un archivo .ueopt reutilizable en otros juegos.
"Cargar preset" recupera sus valores sin modificar ningun INI.
"Aplicar al juego" muestra una confirmacion. Los perfiles integrados
seleccionan las seis claves r.ShadowQuality, r.MotionBlurQuality,
r.BloomQuality, r.AmbientOcclusionLevels, r.SSR.Quality y
r.ScreenPercentage de [SystemSettings]. Los switches y el control de
resolucion seleccionan solo su clave; las restantes mantienen su valor o
su ausencia en Engine.ini.

La primera aplicacion con cambios crea Engine.ini.ueoptimizer.bak en la misma carpeta.
Ese respaldo original no se reemplaza al aplicar otros perfiles.
"Restaurar respaldo" recupera la copia original incluso despues de reiniciar
la aplicacion. Si Engine.ini no existia, se registra esa situacion para
eliminar el archivo nuevo al restaurar.
Se conservan otras secciones, comentarios y saltos de linea existentes.
La escritura se realiza mediante un temporal del mismo directorio.

Si el juego no tiene Engine.ini pero si otro INI en Saved/Config,
el optimizador puede crear un Engine.ini ahi. Nunca altera Default*.ini.
Cierra el juego antes de aplicar: algunas versiones de Unreal Engine y
configuraciones particulares ignoran ciertas CVars o sobrescriben los
archivos cuando se inicia el juego.

## Verificacion

### Repintado retenido del renderizador software

RmlUi conserva el arbol de elementos y la geometria compilada; el backend
Win32/GDI tambien conserva el framebuffer completo entre repintados.
Con el nuevo camino de presentacion retenida, cuando Windows envia WM_PAINT
para volver a mostrar una region **sin cambios pendientes de la interfaz**,
UEOptimizer presenta directamente los pixeles guardados. No ejecuta otra vez
`Context::Render()` ni borra las regiones. La presentacion respeta los
rectangulos invalidados y mantiene las optimizaciones previas de
`ScrollRegion` y regiones sucias.

Las acciones que cambian la escena (sliders, botones, cambio de pagina,
scroll y redimensionamiento) siguen actualizando y rasterizando las
regiones afectadas; no se reutilizan pixeles potencialmente desactualizados.
Esto retiene superficies terminadas para repintados de exposicion, **no es
todavia una cache independiente de cada panel o widget**.

Para comparar con el comportamiento anterior:
`powershell -ExecutionPolicy Bypass -File tests\benchmark_rmlui_retained.ps1 -Capture`.
Usar `-Reverse` para invertir el orden y `-Exposures 300` para repetir
mas repintados de exposicion. El script informa costo de CPU, cantidad de
repintados reutilizados, tiempos de layout/rasterizacion/GDI y una firma
del framebuffer que debe coincidir exactamente entre las dos versiones.
`UEOPT_DISABLE_RETAINED_PRESENT=1` vuelve a la ruta de repintado completo
al iniciar. Para verificar cambios de sliders:
`powershell -ExecutionPolicy Bypass -File tests\benchmark_rmlui_slider.ps1 -CompareRetainedPresent -Capture`.

### Reduccion de CPU al arrastrar sliders

Durante arrastres rapidos, los sliders numericos actualizan unicamente
su pista y cabecera en vez de invalidar toda la fila en cada valor nuevo.
Al pasar de Conservar a Aplicar, se invalida una vez la fila completa
para reflejar el estado del boton. Los estados de tweaks/pantalla se
repintan solo cuando cambia su contenido.

Ademas, mientras se arrastra un slider, las actualizaciones solicitadas
por el temporizador de animaciones de RmlUi no fuerzan un repintado total
del framebuffer; los cambios del puntero siguen invalidando las regiones
afectadas y el temporizador normal se reanuda al soltar el mouse. No se
limita el valor final ni la cadencia de las entradas de mouse.

Para comparar rendimiento real sobre los sliders y comprobar las capturas:
`powershell -ExecutionPolicy Bypass -File tests\benchmark_rmlui_slider.ps1 -Slider tweak-pso -CompareSliderCpu -Rapid -Capture`.
Tambien se admiten `-Slider tweak-distance` y `-Slider resolution`.
La ruta de referencia se recupera con
`UEOPT_DISABLE_SLIDER_DIRTY_FAST=1` y
`UEOPT_DISABLE_DRAG_TIMER_PAUSE=1`.

### Identificacion de Unreal Engine por ejecutable

Al seleccionar un juego, el panel **Mis juegos** indica Unreal Engine 3,
Unreal Engine 4, Unreal Engine 5, UE4/UE5 sin version exacta, o Desconocido,
y muestra las evidencias de la deteccion. La etiqueta tambien se ve en
Ajustes. Se valida la cabecera DOS/PE, la arquitectura PE32/PE32+,
las secciones COFF y la tabla de DLL importadas. Se buscan cadenas ASCII
y UTF-16LE en **secciones validas** (.rdata, .data, .rsrc, etc.) con
un presupuesto maximo de 40 MiB de lectura. No se confian firmas
aisladas de un overlay o datos agregados fuera de secciones del EXE.
Una rama explicita como ++UE4+Release-4.27 se expone como Build.
En el analisis normal tambien se comprueban carpetas proximas
CookedPC/CookedPCConsole con .upk y Content/Paks con .pak o .utoc/.ucas.
Nunca se ejecuta el juego.

El numero de fuerza de evidencia 0-100 es una puntuacion heuristica,
**no una probabilidad estadistica**. Los formatos .pak y .uasset pueden
pertenecer a UE4 o UE5, por lo que se conserva el resultado ambiguo.
Las cadenas embebidas pueden proceder de motores modificados, modding
o herramientas: varias firmas incompatibles producen Desconocido.
La deteccion no aplica cambios a los archivos del juego ni habilita
automaticamente ajustes de una generacion en otra.

Para analizar desde consola:
`build-slider-bench\UEOptimizerScan.exe "C:\ruta\Juego.exe"`.
Para inspeccionar **exclusivamente el EXE**, sin usar carpetas ni INI:
`build-slider-bench\UEOptimizerScan.exe "C:\ruta\Juego.exe" --exe-only`.
Esta variante imprime arquitectura, secciones, DLL importadas, build
explicita cuando exista y las firmas que motivaron el resultado. Puede
devolver Desconocido si el motor no conserva identificadores en su
binario, aunque el juego si sea Unreal.

### Fondo de la interfaz (RmlUi / renderizador GDI)

`ui/background.png` se carga como una sola imagen fija detras de **toda**
la interfaz (sidebar, cabecera, contenido y barra inferior). Se escala en
modo `cover` utilizando las dimensiones completas del cliente Win32 y
mantiene la proporcion original 960x540. No se vuelve a decodificar durante
el scroll. Cuando el recurso esta disponible, los paneles principales usan
un fondo oscuro semitransparente para dejar ver la misma imagen debajo sin
perder contraste; sin PNG mantienen sus colores solidos originales.

El renderizador software conserva el framebuffer y repinta solo las
regiones invalidas por cambios de sliders. El wallpaper opaco se escala
una sola vez por tamaño de ventana y conserva los pixeles resultantes en
una cache; no requiere GPU ni un filtro de desenfoque adicional.

En scroll, la ruta rapida mueve los pixeles del contenido en el framebuffer,
conserva por pixel la contribucion del fondo y corrige su color para que el
wallpaper siga fijo. Solo rasteriza las franjas nuevas, la barra de scroll y
los controles con hover. Si hay pintura pendiente, desplazamiento grande o
no se puede aprovechar la cache, vuelve al repintado seguro del viewport.
La cache escalada y la contribucion por pixel consumen RAM adicional a
cambio de evitar el repintado completo de RmlUi en cada evento de rueda.

Benchmark local en 1850x975, 80 eventos de rueda espaciados 35ms: con fondo
plano se midieron 16.55% de un nucleo; con wallpaper y repintado completo,
96.54%; con el scroll reutilizado y fondo fijo, 24.77%. En otras ejecuciones
las cifras variaron; son mediciones orientativas del escenario, no garantias
de consumo en cada equipo. Para comparar el mismo wallpaper con y sin cache,
usar `tests/benchmark_rmlui_scroll.ps1 -CompareWallpaperScroll`.
`UEOPT_DISABLE_WALLPAPER_BLIT_CACHE=1` desactiva el camino de cache para
diagnostico (mayor coste de CPU al desplazar).
`UEOPT_DISABLE_WALLPAPER=1` permite comparar o recuperar el fondo plano
y la reutilizacion rapida de pixeles de scroll. Si falta el PNG, el
fondo plano se usa automaticamente.

### Compatibilidad UE3 (ejemplo: Outlast)

Al detectar Unreal Engine 3, Ajustes muestra un panel especifico y oculta
los controles de UE4/UE5 para no aplicar accidentalmente CVars incompatibles.
El scanner busca INI con prefijo propio del juego en `Documents/My Games`
comparando nombres del ejecutable/carpeta. La carpeta Documentos se resuelve
por la ruta conocida de Windows (incluyendo redireccion a OneDrive), con
respaldo en USERPROFILE/Documents. Para juegos distribuidos con un sufijo
de optimizacion o modificacion, como `Outlast Opti V2` con `OLGame.exe`,
tambien se reconoce el nombre comercial `Outlast` sin confundirlo con
`Outlast 2` ni `Outlast Trials`. Si no hay coincidencia, sigue disponible
elegir manualmente `Outlast/OLGame/Config` desde Juegos.

En Outlast se lee `OLSystemSettings.ini` en `[SystemSettings]`: sombras
dinamicas, motion blur, bloom, oclusion ambiental, FXAA, rayos de luz,
`ScreenPercentage`, `MaxAnisotropy`, `DepthOfField`, `Distortion`,
`ResX` y `ResY`, ademas de `DynamicLights`, `bAllowHighQualityMaterials`,
`SpeedTreeLeaves`, `StaticDecals` y `ParticleLODBias`. Tambien se reconocen
las claves opcionales `LensFlares`, `FogVolumes`, `DynamicDecals` y
`LightEnvironmentShadows` (interruptores), ademas de `DetailMode` (0-2),
`MaxDrawDistanceScale` (0.25x-2.00x), `MaxShadowResolution` y
`MaxWholeSceneDominantShadowResolution` (32-4096 px), mediante sliders.
Las resoluciones de sombras se seleccionan en potencias de dos, mientras
que la distancia de dibujado se selecciona en pasos de 0.05 y admite leer
valores originales con tres decimales, sin truncarlos a enteros. Ninguno
de estos ajustes se agrega a archivos que no lo tengan en `[SystemSettings]`
con un valor reconocido; no se examinan los Buckets como valores base.
Reducir `DetailMode` o la distancia de dibujado puede ocultar objetos,
provocar pop-in o perjudicar la jugabilidad; aumentar demasiado las
resoluciones de sombras puede costar rendimiento. Estas opciones nunca se
aplican automaticamente por un preset. Los ajustes booleanos (luces, materiales, Depth of Field,
Motion Blur, etc.) se muestran como interruptores deslizantes que leen su
estado inicial `True`/`False` directamente del INI. Al volver a su estado
original, se descarta el cambio pendiente. Cada interruptor muestra una
descripcion de su efecto (por ejemplo, follaje de arboles para SpeedTreeLeaves
y marcas/decoraciones fijas para StaticDecals), no el texto `Valor del INI`.
La posicion del interruptor sigue reflejando el estado del archivo;
solo cuando se modifica aparece el estado pendiente. Si una clave no figura
en `[SystemSettings]`, su control no aparece, aunque exista en otra seccion.
La calidad de particulas tiene un slider de LOD
0 (mayor detalle) a 3 (menor detalle): no existe una opcion global
`HighQualityParticles` verificada en Outlast; el efecto de este sesgo
depende de los LOD que tenga cada emisor. Deshabilitar luces dinamicas
puede alterar considerablemente las escenas del juego.
Solo se muestran opciones que realmente figuren en `[SystemSettings]` del
INI seleccionado. No se consideran las claves que aparecen exclusivamente
en `[SystemSettingsBucket*]`; las opciones ausentes se ocultan, incluyendo
sus controles completos. `ResX` y `ResY` requieren que ambas claves existan;
el slider avanzado `MaxLODSize` requiere grupos de texturas compatibles.
Al ejecutar Ver cambios o Aplicar se comprueba nuevamente el archivo y se
descartan selecciones de claves que hayan desaparecido desde la deteccion,
sin escribir opciones inexistentes ni impedir guardar otros cambios validos.
La resolucion interna se controla con slider de 50-100%;
el filtrado anisotropico con pasos 1x/2x/4x/8x/16x; y la resolucion de
salida con un slider de resoluciones habituales, escribiendo siempre
`ResX` y `ResY` juntos. En UE3, la interfaz ahora divide **Pantalla y
resolucion** de **Opciones graficas**; la primera tarjeta incluye un slider
de salida con ocho posiciones habituales (640x480 hasta 2560x1440), sin
botones de resoluciones individuales, y entrada personalizada
de 640x480 a 7680x4320. La **resolucion interna (ScreenPercentage)** de
50-100% se encuentra en este mismo apartado, junto a **Pantalla completa** cuando
existe `Fullscreen=True/False` en `[SystemSettings]`. Esta ultima opcion
no se crea si esta ausente o solo aparece en un perfil Bucket. La tarjeta
grafica subdivide efectos e iluminacion, calidad de renderizado, detalles
y vegetacion, efectos adicionales, sombras y distancia de dibujado.
Todas las opciones se guardan al pulsar **Aplicar** con la misma
vista previa y el respaldo original del INI.
Cada slider se inicia en el valor actual del INI,
sin boton `Mantener`; si no se toca, no genera modificaciones. Los otros
ajustes no alteran las secciones `[SystemSettingsBucket1..5]`:
`Ver cambios` muestra las modificaciones sin escribir, `Aplicar` pide
confirmacion y conserva el contenido original en
`OLSystemSettings.ini.ueoptimizer.ue3.bak`; `Restaurar respaldo` recupera
los bytes originales.

El apartado **Muy avanzado** expone un slider `MaxLODSize` global de 64 a
16384 px. Detecta enteros arbitrarios existentes (no solo potencias de 2):
si hay valores diferentes, muestra el menor, mayor y numero total de grupos.
Se aplica un **tope** a TODAS las entradas `TEXTUREGROUP_*` del archivo,
incluyendo `[SystemSettings]`, `SystemSettingsBucket*`, Screenshot y
MobileTextureBias: cada `MaxLODSize` se reduce como maximo al tope elegido,
pero nunca se aumenta un valor inferior. Si un `MinLODSize` superara el
nuevo maximo, se reduce tambien hasta ese maximo para mantener los limites
coherentes. En Outlast son 198 grupos, muchos con un minimo original mayor
de 64. La vista previa indica cuantas entradas se modifican y cuantos
minimos se ajustan, y el respaldo permite restaurar todos los bytes.
**Riesgo muy elevado en 64 px:** tambien se limitan UI, lightmaps,
render targets, cinematicas y perfiles de calidad, con posibles texturas
borrosas y errores visuales. No garantiza mejores FPS y no equivale a
reducir la resolucion interna. El resto de las claves se preserva.

No se cambia `OLEngine.ini` ni se escriben claves de UE4/UE5 en archivos
UE3. Se rechaza la edicion de INI incompatibles, de solo lectura, con claves
ausentes o enlaces simbolicos. Deteccion y vista previa son solo lectura.
Algunos juegos UE3 pueden ignorar estas claves.

### Controles de VRAM, streaming y vegetacion

En **Ajustes > Memoria y calidad**, los controles son opt-in y conservan
el INI original al elegir Mantener. Incluyen:

- `r.Streaming.PoolSize`: 256, 512, 1024, 2048 o 4096 MB.
  Puede reducir la memoria dedicada a texturas, pero tambien causar
  texturas borrosas y reemplazos mas frecuentes.
- `r.Streaming.MipBias`: 0, 1 o 2. Aumentar el sesgo puede ahorrar
  memoria y perder nitidez; no modifica todos los tipos de textura.
- `grass.DensityScale` y `foliage.DensityScale`: 0/50/75/100%.
  Su efecto depende de que los recursos del juego permitan escalado
  por densidad.

El selector `r.AntiAliasingMethod` ahora se encuentra en **Efectos graficos >
Postprocesamiento**: 0 (apagado), 1 (FXAA), 2 (TAA) y 4 (TSR, solo UE5
detectado). Cambiar el metodo puede producir resultados distintos o ser
ignorado segun el renderer.

Los controles se habilitan solo para UE4/UE5 con deteccion compatible
(incluido UE4/UE5 sin version precisa para opciones compartidas).
TSR se habilita exclusivamente si se detecto UE5. UE3 y motores no
identificados tienen estos controles bloqueados, sin aplicar escrituras.
La compatibilidad por generacion no garantiza soporte en todos los juegos.
Los ajustes existentes fuera de este panel se conservan salvo selecciones
explicitas del usuario.

La opcion **Sugerido** consulta por DXGI la VRAM *dedicada* informada
por los adaptadores. Calcula un presupuesto conservador de hasta un
tercio, redondeado hacia abajo a las opciones disponibles. Puede no
reflejar VRAM utilizable, GPUs integradas, compartida o que adaptador
usara el juego; no es un autotuner. Sin informacion utilizable, la
sugerencia queda deshabilitada.

**Vista previa de archivos INI** compara, sin alterar archivos o
respaldos, la transformacion prevista en Engine.ini y
GameUserSettings.ini. Al pulsar Aplicar se muestra un extracto de
los cambios y una confirmacion antes de escribir. Los respaldos,
proteccion de Engine.ini e idempotencia existentes siguen activos.
Las pruebas de backend verifican valores, rangos, comentarios,
vista previa, restauracion exacta y codificacion.
Para probar las firmas con ejecutables PE sinteticos y sin juegos reales:
`build-slider-bench\UEOptimizerEngineDetectorTests.exe`.
Si el ejecutable principal esta abierto, compilar en una carpeta
independiente y agregar `-BuildDir .\build-slider-bench` al benchmark.

Ejecutar build\UEOptimizerSettingsTests.exe para comprobar persistencia
de presets, respaldos, restauracion exacta de bytes, creacion de Engine.ini,
codificacion UTF-8 con BOM, CRLF, comentarios y validacion de rango.
Ejecutar build\UEOptimizerDisplayTests.exe para comprobar cambios de
GameUserSettings.ini, VSync, modos, FPS, persistencia y restauracion.
El script tests\scanner.ps1 valida la deteccion de archivos de juegos.

Para medir el renderizador de software al mover un slider real, ejecutar
`powershell -ExecutionPolicy Bypass -File tests\benchmark_rmlui_slider.ps1 -Capture`
desde la carpeta UEOptimizer. El script arrastra el control de resolucion
interna con eventos Win32, mide CPU por movimiento, y separa el tiempo
de Context::Update (layout), Context::Render (rasterizado), limpieza y
presentacion GDI. Tambien registra cantidad de repintados y regiones,
y guarda las capturas
slider-clip-cache.png y slider-clip-reference.png en build. El modo de
prueba no agrega el ejecutable utilizado a la biblioteca de juegos.
Para comparar en orden inverso, agregar `-Reverse`.
Durante el arrastre del slider de resolucion interna, el indicador
esta dentro de la barra de progreso: RmlUi actualiza solo el ancho de
esa barra y el numero, evitando un segundo cambio de estilo para el thumb.

El rasterizador detecta los atlas A8 de fuentes en formato premultiplicado
(RGBA con los cuatro canales iguales) y aplica una tabla de tintado de
256 valores reutilizable para geometria con color uniforme. Los atlas RGBA
de color, texturas ordinarias y vertices con colores diferentes conservan
el camino de interpolacion normal. Para comparar esta optimizacion con
el camino de referencia, ejecutar
`powershell -ExecutionPolicy Bypass -File tests\benchmark_rmlui_slider.ps1 -CompareGlyphTint -Capture`.
La variable `UEOPT_DISABLE_GLYPH_TINT_LUT=1` desactiva solamente esta
ruta al iniciar el programa. `UEOptimizerRasterizerTests.exe` imprime
los tiempos `glyph_coverage_500_iterations_us` y las firmas
`glyph_coverage_hash` y `glyph_variations_hash` para comprobar
fidelidad con la ruta de referencia. Con `-Capture`, el benchmark guarda
tambien `slider-client-cache.png` y `slider-client-reference.png`, y
comprueba `CLIENT_CAPTURE_IDENTICAL` sobre el area cliente (sin incluir
pixeles del escritorio visibles en los bordes externos de la ventana).

Las optimizaciones de mascara admiten desactivar selectivamente sus rutas
con `UEOPT_DISABLE_CLIP_GEOMETRY_CACHE=1` y
`UEOPT_DISABLE_RECT_MASK_SINGLE_PASS=1`. El programa las utiliza
solo si las variables estan definidas al iniciar; por defecto emplea
la ruta optimizada. Ejecutar build\UEOptimizerRasterizerTests.exe para
comparar cobertura y presentacion GDI.

La utilidad UEOptimizerScan.exe permite probar la deteccion desde la consola.
