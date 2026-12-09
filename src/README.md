# Organizacion del codigo

La aplicacion usa C++17, RmlUi y el backend software Win32/GDI. Los modulos se
agrupan por responsabilidad, sin cambiar la API publica ni el formato de los INI.

```text
src/
  main.cpp                 Entrada, inicializacion y listener RmlUi
  app/AppState.h           Estado compartido de la aplicacion y el renderer
  app/Win32Window.cpp      Mensajes Win32, ventana y layout del viewport
  cli/scan_main.cpp        Entrada de UEOptimizerScan
  common/FlatJson.cpp      Parser JSON plano compartido por catalogos
  engine/                  Deteccion de Unreal Engine y consulta DXGI de VRAM
  game/                    Exploracion de juegos y biblioteca persistente
    ue3/                   Descubrimiento de INI UE3 en Config y My Games
    modern/                Descubrimiento de INI UE4/UE5 en Saved/Config
  settings/                Parser, generador de CVars, lectura y respaldo de INI
    ue3/                   Parser, transformaciones, perfiles y backups UE3
    storage/               Escritura atomica y respaldos de Engine.ini
    modern/                Opciones graficas de UE4/UE5, opt-in por CVar
  input/                   Sliders, estado de arrastre y puente del mouse Win32
  render/                  Regiones sucias, presentacion software y scroll GDI
  ui/                      Markup RmlUi, registro de clics y sliders avanzados
    ue3/                   Panel, sliders y flujos de aplicar/restaurar UE3
    modern/                Flujos de UE4/UE5 y panel de efectos desactivables
```

Los encabezados entre modulos se incluyen desde la raiz `src`, por ejemplo
`#include "game/GameScanner.h"`. CMake agrega esa raiz a cada ejecutable de la
aplicacion y a las pruebas. Cada `.cpp` puede incluir su propio `.h` por nombre.

La carpeta `ui/` contiene los constructores `UE3ChoicesMarkup()`,
`QualityMarkup()`, `TweaksMarkup()` y `GameLibraryMarkup()`; y el helper `EscapeMarkup()` para
insertar texto dinamico de forma segura. Su salida debe conservar identificadores, orden y clases
RCSS, que son consumidos por los paneles y listeners. El estado `App` esta
en `app/AppState.h`. Los mensajes Win32 y clics RmlUi estan separados.

`TweakSliderModel` transforma fracciones del puntero en valores y estado
pendiente para los doce sliders, sin acceder a la ventana ni renderizar.
`TweakSliderModel` tambien produce las etiquetas y progresos de la ruta
rapida de arrastre. `UE3SliderViewModel` calcula las etiquetas y progresos de
los nueve sliders UE3, incluido el limite global `MaxLODSize`, sin leer ni
escribir archivos INI.
`engine/VideoMemory` consulta DXGI dinamicamente y calcula una sugerencia
conservadora de VRAM; no aplica automaticamente configuraciones a los juegos.
`engine/EngineDetector` decide la clasificacion final a partir de evidencias
de `engine/EnginePeScanner` (PE, imports y secciones) y
`engine/EngineInstallScanner` (carpetas, paquetes y metadatos de version).
`engine/EngineDetectionRules` carga `ui/engine-detection.json`, separado
del catalogo de traducciones `ui/strings/es.json`. Las firmas, nombres,
rutas, extensiones y descripciones se validan al iniciar. Los pesos de
firmas, imports, paquetes y version, los umbrales de clasificacion y el
campo `MajorVersion` se definen en C++; el catalogo no los configura.
Los limites de puntuacion impiden que una carpeta sin paquetes por si
sola sea una confirmacion de UE3.
Las referencias genericas de EXE no pueden habilitar ajustes de UE4/UE5
sin paquetes reales, ni justificar por si solas la lectura de Build.version.
La deteccion falla de forma segura si el JSON falta o esta mal formado;
la aplicacion y el CLI informan del problema antes de analizar juegos.
Las nuevas reglas se prueban en `tests/engine_detector_test.cpp`, incluso
el cambio efectivo de una firma y el rechazo de rutas con `../`.
El parser PE, sus limites de lectura y las condiciones para aceptar o
rechazar evidencias contradictorias siguen siendo codigo de confianza.
El diagnostico diferencia
firmas fuertes, UE probable, indicios, casos no confirmados y EXE PE no valido.
No encontrar firmas NO demuestra que el juego no usa Unreal. Nunca ejecuta
ni modifica el EXE. Un PE invalido no se clasifica por paquetes cercanos.
La referencia generica `/Script/Engine` por si sola tampoco habilita los
ajustes: necesita otras pruebas, como paquetes reales o una firma de version.
El panel de ajustes graficos permanece bloqueado hasta identificar un EXE PE
valido con evidencia Unreal (incluidas instalaciones UE4/UE5 ambiguas con PAK).
Los EXE desconocidos, invalidos o con firmas contradictorias muestran un
diagnostico en Inicio y no se agregan a la biblioteca ni abren ajustes.
La comprobacion se repite al seleccionar, reescanear o recuperar un juego
guardado. La excepcion de pruebas de render solo se activa con el modo de
benchmark explicito, no en una ejecucion normal.
`game/GameScanner` coordina la inspeccion del ejecutable, los nombres del
juego y la evidencia de paquetes. `game/GameConfigDiscovery` comparte la
lectura INI, la deduplicacion y la puntuacion de nombres. La busqueda de
UE3 en `Config` y `Documents/My Games` esta en `game/ue3/UE3ConfigDiscovery`;
las rutas compartidas por UE4 y UE5 (instalacion, `Saved/Config`, LocalAppData
y seleccion manual) estan en `game/modern/ModernConfigDiscovery`.
Ambos conservan limites de recorrido y omiten enlaces simbolicos al enumerar.
El test `game_scanner_discovery_test.cpp` valida lectura de claves,
deduplicacion, seleccion de carpetas manuales y coincidencias UE3/LocalAppData
con archivos temporales, sin modificar instalaciones.
Los launchers cuyo nombre coincide con una carpeta de contenido empaquetado,
como HelloNeighbor.exe y HelloNeighbor/Content/Paks, detectan tambien esa
instalacion. Si existe Engine/Build/Build.version, su MajorVersion identifica
UE4/UE5 solo junto a evidencia de paquetes; el EXE Shipping conserva la
inspeccion de firmas directas. Hay fixtures de ambas rutas en tests.
`ui/MemoryControlsModel` genera los estados y mensajes de los 25 botones de
memoria, vegetacion y antialiasing. El acceso a DXGI sigue separado.
`ui/TweakSliderModel` conserva las rutas de refresco normal y arrastre rapido
sin involucrar al renderizador.
`ui/TweakControlsModel` prepara los mensajes y estados de efectos graficos,
antialiasing y PSO y detecta cambios de Tweaks pendientes, sin escribir INIs.
`r.LightShaftQuality` (Rayos de luz) se lee desde [SystemSettings] y solo
se escribe al cambiar su interruptor (0 apagado, 1 activado). Al revertirlo
se conserva el valor inicial; vista previa, backup y restauracion incluidos.
`ui/TweakActions` implementa las transiciones de opciones memory- y clicks
de Tweaks (incluyendo Mantener, TSR y PSO) sin conocer `App`, RmlUi ni Win32.
`ui/ClickBindings` centraliza los IDs estaticos y el registro de listeners
RmlUi (memoria, UE3, calidad, PSO y extras). Los botones de juegos guardados
se registran en `RefreshGames`, ya que ese markup se regenera dinamicamente.
`ui/MainClickListener` gestiona los clics RmlUi, dialogos y confirmaciones,
conservando el registro de controles de `ui/ClickBindings` y de juegos
guardados en `RefreshGames`.
`ui/UiElementUpdates` centraliza los cambios de texto, estilo y campos sin
invalidaciones innecesarias. `ui/UE3Panel` detecta los valores disponibles y
actualiza el panel y los sliders especificos de UE3; no escribe ningun INI.
Las tarjetas Ultra optimizado, Equilibrado y Calidad usan en UE3 una tabla de
valores propios de [SystemSettings], exclusivamente para claves detectadas
y validas. Se preparan como cambios pendientes sin escribir al seleccionar
el perfil; Aplicar confirma y crea el respaldo UE3 habitual. Calidad puede
elevar ResX/ResY a la resolucion actual del monitor si ambas claves existen y
el juego usa una resolucion inferior; Ultra y Equilibrado las conservan. Ningun
perfil cambia Fullscreen, DynamicLights ni MaxLODSize global.
Los diez efectos graficos adicionales UE3 (blur radial, MLAA, TAA,
translucencia separada, decals no agrupados, frondas, dispersion de materiales,
reflejos y sombras dominantes) son siempre manuales: Conservar por defecto,
visibles solo cuando su clave booleana existe en [SystemSettings].
No se crean claves ausentes ni se editan [SystemSettingsBucket*].
`ui/DisplayPanel`, `ui/ProfilePanel` y `ui/TweaksPanel` gestionan el estado
visual de pantalla, perfiles y ajustes avanzados. `ui/SettingsFileActions`
contiene los dialogos de guardado para pantalla, calidad, tweaks y archivos
de preset; `ui/SettingsWorkflows` despacha Aplicar, restauracion y vista previa
segun el motor detectado. Las operaciones UE3 viven en
`ui/ue3/UE3SettingsWorkflows` y las de UE4/UE5 en
`ui/modern/ModernSettingsWorkflows`, manteniendo confirmaciones y respaldos.
`main.cpp` concentra el inicio de la aplicacion, la carga de recursos y el
bucle de mensajes Win32; el despacho de clics queda en `ui/MainClickListener`.
`ui/GameNavigation` controla la biblioteca visible, seleccion y escaneo de
juegos, paginas y carpetas manuales, conservando la verificacion de ejecutables
antes de mostrar Ajustes. No inicia el juego seleccionado.
La portada `screen-overview` contiene la bienvenida y, debajo, `games-list`
(`Mis juegos`) con `games-add`; no existe barra lateral ni pagina Juegos aparte.
Al elegir un ejecutable Unreal reconocido se muestra `screen-config`, con
`back-home` arriba a la izquierda para volver a Inicio. El panel `preview-panel`
conserva `preview-settings` y `preview-changes` para comparar los cambios en
los INI antes de aplicar, sin escribir en el juego. `game-panel` se mantiene
en la portada, oculto salvo que se seleccione un EXE no reconocido. El dock de
aplicacion y restauracion solo aparece en `screen-config`. `main-wallpaper`
usa el mismo `background.png` fijo y escalado proporcional sobre toda la ventana.
`tests/home_navigation_contract_test.cpp` comprueba el contrato de IDs, la
jerarquia de pantallas y la ausencia de barra lateral sin ejecutar RmlUi.
La seccion `graphic-effects-panel` contiene cuatro grupos con sus controles
originales y los bloques generados por `GraphicsEffectsMarkup(group)`.
`TweakSliderMarkup(index)` reutiliza los sliders 1, 3 y 4 en esa seccion;
el indice 2 (anisotropia) permanece en Ajustes avanzados. Los listeners y
modelos siguen usando los mismos IDs independientemente del panel.

`settings/IniDocument` implementa el modelo de lineas y secciones, lectura
de claves y actualizacion selectiva en memoria. Preserva comentarios, BOM,
CRLF/LF, valores ajenos y claves duplicadas. `settings/EngineIniWriter`
traduce las opciones graficas seleccionadas y los ajustes avanzados a CVars.
Los perfiles completos seleccionan las seis claves principales, mientras que
los switches y el slider seleccionan sus claves individualmente. La deteccion
de valores en `[SystemSettings]` y secciones alternativas esta en
`settings/AdvancedTweakReader`, que solo procesa el contenido de memoria.
`settings/OptimizerSettings` mantiene las operaciones de
configuracion de Engine.ini. `settings/OptimizerPreset` implementa
la serializacion y validacion de presets, y `settings/AdvancedTweaksValidation`
valida opciones avanzadas antes de aplicar o previsualizar.
`settings/EngineIniStorage`
centraliza backups, atributos de solo lectura y restauracion exacta, en
`settings/storage/EngineIniStorage.cpp`. La lectura protegida y la escritura
atomica compartida con presets estan en `settings/storage/AtomicFile.cpp`.
Ninguno de estos modulos escribe Engine.ini
durante una vista previa.
`settings/DisplayIniDocument` conserva el parser y las transformaciones
de GameUserSettings.ini y ScalabilityGroups en memoria.
`settings/DisplaySettings` selecciona las rutas, valida los controles y
coordina lectura, preview y aplicacion. `settings/DisplayIniStorage` conserva
la lectura protegida, escritura atomica, respaldos y restauracion.
`settings/UE3IniDocument` contiene los helpers de parsing y transformacion
de texto INI para UE3, incluidos limites TEXTUREGROUP. `UE3PresetControls`
calcula los cambios pendientes de perfiles, resolucion y switches sin escribir
archivos. `UE3SettingsTransform` valida y transforma los INI UE3 y consulta los limites de textura originales de un backup, sin escribir; la E/S y los backups permanecen en `UE3Settings`.
`ui/SettingsActions` traslada los clics de perfiles graficos, los siete
grupos Scalability y las opciones de pantalla, FPS y RHI a transiciones
testeables; el listener mantiene las confirmaciones y mensajes RmlUi.
`input/SliderInput` contiene el hit testing geometrico de tracks, valores de
resolucion de pantalla, porcentaje de resolucion y selecciones de los cinco
sliders UE3, incluido MaxLODSize logaritmico. Mouse capture, RmlUi, feedback,
renderizado parcial GDI y cambios de archivos quedan en sus respectivos modulos.
`input/MouseDragState` representa un solo arrastre a la vez (UE3, Tweaks,
resolucion interna, resolucion de pantalla o scrollbar). Los eventos y la
captura Win32 quedan en `input/MouseUi` y no modifican el
renderizado retained/dirty-region.
`input/ScrollInput` calcula el area sensible del scrollbar, el scroll acotado,
las distancias de rueda/paginacion y cuando un scroll permite reutilizar
pixeles. No aplica efectos RmlUi, modifica buffers ni invalida regiones GDI.
`input/MouseInputController` contiene el ciclo de down/move/up/capture-lost.
Usa callbacks sin allocations para que los detalles de hit testing, RmlUi,
Win32 capture e invalidaciones dirty-region sigan en los adaptadores de
`input/MouseUi`. El arrastre continuo no crea objetos en el heap.
`render/DirtyRegions` calcula rectangulos de elementos y hover, limites del
scrollbar, bandas expuestas y clipping del hover que no debe pintarse dos
veces. No conoce Win32, App, RmlUi ni GDI. `render/RenderInvalidation`
adapta estos rectangulos a Win32 y gestiona invalidaciones y hover.
`render/SoftwarePaint` maneja el framebuffer retenido, la secuencia
Clear/Render/Present y los temporizadores de repintado.
`render/ViewportScroll` gestiona el desplazamiento, reutilizacion de pixeles
del fondo fijo y zonas sucias del viewport, sin cambiar la captura del mouse.
`app/BenchmarkMessages` contiene los mensajes privados WM_APP+52..57 usados
por pruebas de frame, scroll y sliders. No procesa mensajes de produccion.
`app/Win32Window` maneja WM_PAINT, WM_SIZE, teclado y rueda, delegando los
arrastres a MouseUi y los repintados a SoftwarePaint; conserva el orden de
`PaintRegions` antes de `BeginPaint` para la presentacion de regiones sucias.

La carpeta `UEOptimizer/ui/` del proyecto es distinta: contiene los recursos
`main.rml`, `main.rcss`, imagenes y fuentes que CMake copia junto al ejecutable.
No mover esos recursos dentro de `src/ui/`.
