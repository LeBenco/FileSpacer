<a id="using-filespacer"></a>

# Usar FileSpacer

FileSpacer recuerda la posición y el aspecto de cada ventana entre aperturas. Las carpetas vuelven a su lugar y resultan reconocibles, como objetos colocados sobre un escritorio. También ofrece atajos configurables, acciones rápidas y una interfaz despejada y personalizable.

<a id="window-navigation-and-layout"></a>

## Navegación y disposición de las ventanas

<div id="navegación-entre-ventanas"></div>
<div id="window-navigation"></div>
<div id="colocación-de-ventanas"></div>
<div id="window-placement"></div>
<div id="gestión-de-ventanas"></div>
<div id="managing-windows"></div>

**Cada carpeta tiene su propia ventana.** Si ya está abierta, FileSpacer la trae al primer plano. La posición, el tamaño, la vista, la disposición de los iconos y la posición de desplazamiento se conservan incluso al mover o cambiar de nombre la carpeta. Las ventanas sin una posición guardada se colocan limitando la superposición (opción en **Configuración > Ventanas**).

<div id="bloqueo-del-estado-guardado"></div>
<div id="locking-a-saved-layout"></div>

**Se pueden bloquear la posición, el tamaño y la vista actuales de una carpeta para recuperarlos cada vez que se abra.** Los cambios posteriores son temporales. Las posiciones de los iconos siguen guardándose. Se puede **restaurar la disposición bloqueada** sin cerrar la ventana.

**Desbloquear el estado de la ventana** conserva su disposición actual y permite volver a guardar los cambios.

El bloqueo se activa en **Configuración > Ventanas**. Allí también se puede personalizar la visualización del candado situado a la izquierda de la barra de título y activar el clic en ese icono para bloquear o desbloquear el estado de la ventana. El comando también se puede [añadir al menú de la barra de título](#customize-the-title-bar-menu). Desactivar la función elimina todos los bloqueos y oculta el candado.

<img src="images/locked-title.png" alt="Detalle del título de una carpeta con el distintivo de candado." width="280">

Abrir una carpeta o su carpeta superior cierra de forma predeterminada la ventana de origen. **Mantener pulsada Ctrl al abrirla** hace lo contrario, sea cual sea la forma de abrirla. Este comportamiento se configura en **Configuración > Ventanas**. Abrir varias carpetas seleccionadas mantiene abierta la ventana de origen.

El menú junto al título permite cambiar entre carpetas abiertas y cerrar las ventanas de las carpetas superiores. **Ctrl+Mayús+T** vuelve a abrir la última carpeta cerrada con su disposición y selección. La lista de accesos directos de la barra de tareas también incluye carpetas cerradas recientemente y ancladas en Acceso rápido.

<div id="grupos-de-carpetas"></div>

| Atajo | Acción |
| --- | --- |
| Ctrl+N | Abrir la carpeta inicial elegida en Configuración o activar su ventana existente, manteniendo abierta la de origen. |
| Ctrl+W | Cerrar la ventana, también desde el campo de dirección o búsqueda. |
| Retroceso | Abrir la carpeta principal respetando el ajuste para mantener abierta la ventana de origen. |
| Ctrl+Retroceso | Abrir o activar la carpeta principal invirtiendo el ajuste de mantener abierta la ventana de origen. |
| F4, Ctrl+L o Alt+D | Seleccionar la dirección. |
| F3, Ctrl+E o Ctrl+F | Llevar el foco a la búsqueda. |
| F5 o Ctrl+R | Actualizar la carpeta, incluso al escribir en la dirección o la búsqueda. |

En los campos de dirección, búsqueda y cambio de nombre, Retroceso y Ctrl+Retroceso conservan su función de edición de texto. Los archivos de texto siguen pudiendo crearse desde el menú contextual **Nuevo**.

<div id="folder-groups"></div>

**Guardar / abrir un grupo de carpetas**, en el menú del título, permite recuperar varias carpetas juntas con sus disposiciones guardadas.

<div id="drag-and-browse"></div>

**Recorrer carpetas al arrastrar.** Al arrastrar desde una ventana de FileSpacer con el botón izquierdo, detener el puntero sobre una carpeta la abre temporalmente sin cerrar la ventana de origen. Se puede continuar por sus subcarpetas o volver a una ventana anterior y soltar en el fondo o sobre el icono de una carpeta. Para soltar sobre un icono no hace falta esperar a que se abra la carpeta. **Ctrl** copia y **Mayús** mueve los archivos. **Esc** cancela.

Las ventanas que ya estaban abiertas permanecen abiertas. De las abiertas durante el gesto, solo queda la de destino de forma predeterminada. Si se entra en una subcarpeta y luego se vuelve para soltar en su carpeta superior, esta queda abierta y la subcarpeta se cierra. **Configuración > Ventanas** permite elegir la espera de apertura (un segundo de forma predeterminada), o desactivar **Mantener abierta la carpeta de destino al soltar** para cerrar todas las ventanas abiertas durante el gesto.

![Recorrer una subcarpeta al arrastrar y volver a su carpeta superior para soltar el archivo.](images/drag-and-browse.gif)

<a id="folder-contents-and-display"></a>

## Visualización del contenido de las carpetas

FileSpacer extiende la personalización de iconos de carpetas de Windows a los recursos compartidos de red. En la vista de un servidor como `\\servidor`, cada recurso muestra el icono indicado en su archivo `desktop.ini` mediante `IconResource` o mediante `IconFile` e `IconIndex`. Consulta [la documentación de Microsoft sobre la personalización de iconos de carpetas](https://learn.microsoft.com/en-us/windows/win32/shell/how-to-customize-folders-with-desktop-ini).

<div id="visualización-y-disposición"></div>

**Ctrl+rueda del ratón** recorre los tamaños de icono y los modos de vista. El gesto de zoom del panel táctil usa la misma acción cuando Windows lo transmite. **Ctrl+Mayús+1 a 8** selecciona, en orden: iconos muy grandes, grandes, medianos y pequeños, lista, detalles, mosaicos y contenido. El modo se recuerda para la carpeta; el bloqueo del estado guardado mantiene su comportamiento habitual.

<div id="view-and-layout"></div>
<div id="disposición-de-iconos"></div>
<div id="icon-layout"></div>

En **Ver > Colocación**, elegir cómo se colocan los iconos:

- **Automática** coloca los iconos seguidos, sin huecos.
- **En cuadrícula** permite elegir sus posiciones en la cuadrícula y dejar huecos.
- **Libre** permite colocarlos en cualquier posición, como en el escritorio de Windows.

Estas opciones están disponibles con todos los tamaños de iconos. **Lista**, **Detalles** y **Contenido** conservan su disposición ordenada.

**Volver a alinear los iconos** ajusta la disposición actual a la cuadrícula de Windows una sola vez, sin cambiar el modo de colocación ni rellenar los huecos.

En modo **Libre**, mantener **S** durante el arrastre y hasta soltar el botón del ratón para alinear en la cuadrícula solo los iconos arrastrados. Los demás permanecen en su sitio. Soltar **S** antes de colocarlos mantiene la colocación libre. En la vista de iconos, un marco gris indica la posición de destino.

**Espaciado horizontal de los iconos** y **Espaciado vertical de los iconos**, en **Vista**, permiten ajustar el espacio entre los iconos de cada carpeta de forma independiente. Se aplican a todos los tamaños de iconos, pero no a las vistas **Lista**, **Detalles**, **Mosaicos** ni **Contenido**. Se activan en **Configuración > Archivos**, con **Permitir ajustar el espaciado por carpeta**. Con la disposición **Libre**, los iconos ya colocados conservan su posición.

Arrastra el control deslizante para ajustar el espaciado. El **100 %** corresponde al habitual de Windows. La configuración también permite recolocar los iconos mientras se mueve el control y restablecer el espaciado de todas las carpetas.

<div id="details-columns"></div>

En la vista **Detalles**, las columnas pueden ajustarse automáticamente a todo el ancho de la ventana. La función se habilita en **Configuración > Archivos** y se activa o desactiva para cada carpeta desde su menú **Ver**.

![Columnas de la vista Detalles que ocupan todo el ancho y ampliación manual de la columna Nombre.](images/details-columns.gif)

La **actualización continua**, disponible también en la configuración, puede reducir la fluidez al cambiar el tamaño. Por prudencia, se desaconseja activarla con más de unas pocas decenas de archivos.

<div id="opciones-de-visualización"></div>
<div id="view-options"></div>

De forma predeterminada, las carpetas se agrupan antes que los archivos, como en el Explorador de archivos. **Mezclar carpetas y archivos al ordenar**, en **Configuración > Archivos**, los ordena juntos, como en [macOS](https://support.apple.com/en-au/guide/mac-help/mchlp1745/27/mac/27) y [Linux](https://www.gnu.org/s/coreutils/manual/html_node/Sorting-the-output.html). Se aplica a Detalles, Lista e Iconos organizados automáticamente. Las carpetas virtuales y los archivos comprimidos mantienen el orden de Windows.

![Carpetas y archivos en un mismo orden alfabético.](images/mixed-sorting.png)

En la misma configuración, **Mostrar el nombre completo del archivo seleccionado** permite leer el nombre entero en la vista Iconos, aunque sea muy largo. Se aplica cuando hay un solo archivo seleccionado.

![Un nombre de archivo largo seleccionado y visible por completo en la vista de iconos.](images/selected-name.png)

<div id="selección-y-activación"></div>
<div id="selection-and-activation"></div>

De forma predeterminada, hacer clic en el fondo de una ventana inactiva borra su selección, como en el Explorador de archivos. **Mantener la selección al hacer clic en una ventana inactiva**, en **Configuración > Ventanas**, permite activarla sin perder la selección.

<a id="accessibility"></a>

## Accesibilidad

Cuando la barra de herramientas esté visible, pulse **Ctrl+L** para seleccionar la dirección o **Ctrl+F** para ir al cuadro de búsqueda.

Pulse **Ctrl+Mayús+1** para mostrar iconos muy grandes. En la vista de iconos también puede [mostrar el nombre completo de un archivo seleccionado](#view-options).

Un lector de pantalla compatible puede anunciar el nombre del archivo seleccionado y leer la ruta de la carpeta en la barra de direcciones.

<a id="integration"></a>

## Integración

<div id="integración-con-windows"></div>

<a id="windows-integration"></a>

### Integración de FileSpacer con Windows

FileSpacer se puede definir como gestor de archivos predeterminado durante la instalación o en **Configuración > Integración**, con **Establecer como explorador predeterminado**. Cuando FileSpacer es el gestor de archivos predeterminado, su menú contextual de carpetas ofrece la opción **Abrir en el Explorador de archivos de Windows**. Si el Explorador de archivos de Windows sigue siendo el predeterminado, su menú ofrece la opción **Abrir en FileSpacer**.

<div id="customization"></div>

<a id="changing-the-interface"></a>

### Personalización de la interfaz

<div id="personalizar-el-menú-de-la-barra-de-título"></div>
<div id="customize-the-title-bar-menu"></div>

El **menú de la barra de título** se personaliza en **Configuración > Interfaz > Elementos de la interfaz**. Los comandos se añaden y reorganizan arrastrándolos. Para quitar una entrada, arrastrarla fuera del menú.

![Añadir una acción al menú de la barra de título y quitar otra.](images/customize-title-menu.gif)

![El menú de la barra de título con la acción Restaurar la disposición bloqueada.](images/customized-title-menu.png)

Las entradas gestionadas por Nilesoft Shell se modifican en su configuración, ya que sus reglas tienen prioridad sobre las de FileSpacer ([ver su integración más abajo](#nilesoft-shell)).

<div id="movimiento-y-cambio-de-tamaño"></div>
<div id="moving-and-resizing"></div>

Se pueden configurar **gestos del ratón para mover o cambiar el tamaño de una ventana** directamente desde su contenido, incluso arrastrando sobre un archivo. Por defecto:

| Acción | Gesto |
| --- | --- |
| Mover | Alt + arrastrar con el botón izquierdo |
| Cambiar tamaño | Alt + arrastrar con el botón derecho |

![Mover una ventana con Alt y el botón izquierdo.](images/move-window.gif)

![Cambiar el tamaño de una ventana con Alt y el botón derecho.](images/resize-window.gif)

Si hay archivos seleccionados, se mantiene la selección. Esc cancela la acción. Los atajos se personalizan en **Configuración > Métodos abreviados**. El botón izquierdo requiere Alt. Usado solo, el botón derecho únicamente actúa al arrastrar desde el fondo de la carpeta; un clic derecho sin arrastrar sigue abriendo el menú. El central se puede usar solo.

<a id="automation"></a>

### Automatización

FileSpacer le permite interactuar con su asistente de IA directamente en las ventanas de las carpetas. Puede indicarle con qué archivos quiere que trabaje y el asistente puede mostrarle los que ha encontrado, creado o modificado a petición suya.

**Usted indica los archivos al asistente**

Seleccione archivos en FileSpacer y pida al asistente, por ejemplo, que los compare, los resuma o les cambie el nombre.

- «Compara las dos facturas que he seleccionado».
- «Resume los artículos seleccionados en mi carpeta de investigación».
- «Cambia el nombre de los archivos seleccionados según la fecha en que se tomó cada foto».

**El asistente le muestra los archivos**

A su vez, el asistente puede mostrarle los resultados de su trabajo directamente en FileSpacer.

- «Busca el manual de instrucciones de la cafetera y selecciónalo en FileSpacer».
- «Selecciona los documentos de esta carpeta que traten sobre la transición energética».
- «Muéstrame en FileSpacer los archivos que acabas de modificar».

A continuación, puede revisar los archivos, cambiar la selección y seguir trabajando por su cuenta o con el asistente.

**¿Para qué sirve el skill de FileSpacer?**

El asistente utiliza sus propias herramientas para buscar, analizar y modificar archivos. El skill solo le explica cómo interactuar con FileSpacer a través de las interfaces estándar de Windows.

Descargue el skill desde **Configuración > Integración** (o [directamente desde el sitio web](https://raw.githubusercontent.com/LeBenco/FileSpacer/main/examples/automation/filespacer.zip)) e instálelo en el asistente compatible que prefiera. [Instalación y permisos](../en/automation.md#skill-setup).

<div class="fs-warning" role="note">
<strong>Privacidad y permisos</strong>
<p>FileSpacer no incorpora IA ni envía datos a servicios de IA. Instalar el skill no concede al asistente permisos adicionales sobre su equipo ni sus archivos.</p>
<p>Si utiliza un asistente externo, compruebe qué datos envía y a quién. <a href="#privacy">Más información sobre la privacidad</a>.</p>
</div>

**Automatización mediante scripts**

También puede automatizar FileSpacer sin un asistente de IA escribiendo sus propios scripts, por ejemplo en PowerShell. Para ello dispone de las interfaces estándar de Windows, entre ellas UI Automation y las interfaces COM del Shell de Windows. El [script de ejemplo](../../examples/automation/SpacerDemo.ps1) muestra cómo utilizarlas conjuntamente.

[Guía técnica (en inglés)](../en/automation.md)

<a id="powertoys"></a>

### PowerToys

[PowerToys](https://learn.microsoft.com/es-es/windows/powertoys/) reúne utilidades de Microsoft para ampliar y personalizar Windows.

<div id="powertoys-peek"></div>

**Peek** muestra una vista previa de los archivos. En FileSpacer, **Vista previa con Espacio**, en **Configuración > Integración**, permite abrirla con Espacio. Peek debe estar activado en PowerToys. Versión mínima: 0.96, o 0.102 para selección múltiple.

<div id="powertoys-grab-and-move"></div>

**Grab And Move** permite mover y cambiar el tamaño de las ventanas desde su contenido. Con los mismos atajos, tiene prioridad sobre los gestos equivalentes de FileSpacer. Para conservarlos, excluir `FileSpacer.exe` en Grab And Move o desactivar la herramienta.

<div id="búsqueda-e-historial"></div>
<div id="search-and-history"></div>

<a id="everything"></a>

### Everything

[Everything](https://www.voidtools.com/) es una herramienta de búsqueda que encuentra rápidamente archivos y carpetas por su nombre. FileSpacer permite iniciarla desde el campo de búsqueda de una carpeta. La integración se activa en **Configuración > Integración**, con detección automática o elección de una versión portátil.

**Buscar en Everything** inicia [la búsqueda](https://www.voidtools.com/support/everything/searching/) en la carpeta y sus subcarpetas, o en todos los [archivos indexados](https://www.voidtools.com/support/everything/indexes/) con **En todas partes**. Los resultados se abren en Everything. Para las carpetas virtuales, elegir En todas partes. Si se inicia correctamente, se vacían el campo y el filtro local de FileSpacer.

![Una consulta en FileSpacer y, al lado, los resultados correspondientes en Everything.](images/everything-search.png)

<a id="nilesoft-shell"></a>

### Nilesoft Shell

[Nilesoft Shell](https://nilesoft.org/) es una extensión de Windows que permite personalizar el aspecto y los comandos de los menús contextuales. Si se utiliza, también puede gestionar los menús de FileSpacer.

FileSpacer compone el menú de la barra de título y después Nilesoft Shell aplica sus reglas, que tienen prioridad. La [referencia de configuración](nilesoft-shell.md) describe los ajustes visuales y el acceso a las acciones de FileSpacer.

Si los menús tardan en abrirse, el ajuste `showdelay` de Nilesoft Shell permite eliminar ese retardo, para todas las aplicaciones o solo para FileSpacer ([configuración](nilesoft-shell.md#menu-opening-delay)).

Se recomiendan [esquinas rectas](nilesoft-shell.md#recommended-menu-appearance) en los tres menús: el desplegable de la barra de título, **…** y **Vista**.

**Menú de navegación**

| Esquinas predeterminadas | Esquinas rectas recomendadas |
| --- | --- |
| <img src="images/nilesoft-navigation-default.png" alt="Menú de navegación de la barra de título con las esquinas redondeadas predeterminadas del tema Modern." width="320"> | <img src="images/nilesoft-navigation-adapted.png" alt="El mismo menú de navegación con las esquinas rectas recomendadas." width="320"> |

**Menú principal**

| Esquinas predeterminadas | Esquinas rectas recomendadas |
| --- | --- |
| <img src="images/nilesoft-main-menu-default.png" alt="Menú principal con las esquinas redondeadas predeterminadas del tema Modern." width="320"> | <img src="images/nilesoft-main-menu-adapted.png" alt="El mismo menú principal con las esquinas rectas recomendadas." width="320"> |

<a id="updates-and-troubleshooting"></a>

## Actualizaciones y solución de problemas

<div id="configuración-y-actualizaciones"></div>
<div id="settings-and-updates"></div>

**Configuración > Acerca de** permite buscar actualizaciones y activar las comprobaciones semanales, desactivadas por defecto. La descarga y la instalación requieren confirmación.

<div id="datos-locales"></div>
<div id="local-data"></div>

En la misma página, **Mantenimiento > Restablecer el estado de todas las carpetas** cierra las ventanas y elimina sus disposiciones, historiales y bloqueos. Se conservan los archivos y las preferencias generales.

El restablecimiento de las preferencias y la solución avanzada de problemas se explican en la [nota técnica](../en/README.md#local-data), en inglés.

<a id="privacy"></a>

## Privacidad

FileSpacer no incluye telemetría, seguimiento de uso ni publicidad. Nunca se envían informes de errores automáticamente. Compartirlos es opcional y puede revelar rutas de archivos o fragmentos de memoria.

**Inteligencia artificial y automatización**

FileSpacer no incorpora IA ni envía datos a servicios de IA.

Las [funciones de automatización](#automation) de FileSpacer utilizan las interfaces estándar de Windows, incluidas las que usa el software de accesibilidad. No requieren conexión a ningún servicio de IA.

**La instalación de FileSpacer o de su skill no concede permisos adicionales a los asistentes de IA presentes en su equipo.** El skill solo contiene instrucciones para el asistente, metadatos y una licencia. No contiene código ejecutable ni modifica los permisos de Windows.

El asistente ya debe disponer de las herramientas y los permisos necesarios para interactuar con su escritorio o acceder a sus archivos.

Si utiliza un asistente u otra herramienta externa, compruebe qué datos podría compartir con terceros. Los nombres de archivo, las rutas, las selecciones y los términos de búsqueda pueden ser información sensible independientemente del contenido de los documentos.

**Actualizaciones**

Las actualizaciones contactan con GitHub, que recibe la dirección IP y la versión de la aplicación, pero no rutas de archivos ni estados de carpetas.

**Descarga de archivos de símbolos**

Para acelerar el manejo de carpetas grandes (a partir de mil elementos), FileSpacer descarga archivos de símbolos de Microsoft, que recibe la dirección IP y la versión de los componentes de Windows correspondientes, pero no rutas de archivos ni estados de carpetas. Una notificación informa de cada descarga, que se puede desactivar en **Configuración > Archivos**.

**Unidades de red**

Windows gestiona directamente las credenciales de las unidades de red. FileSpacer no las lee ni las guarda.

**Everything**

Una búsqueda de Everything envía la consulta y, si se limita a una carpeta, su ruta a la aplicación local de Everything.
