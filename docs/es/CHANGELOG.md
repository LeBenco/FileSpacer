<a id="changelog"></a>

# Historial de versiones

<a id="181"></a>

## 1.8.1

- Al arrastrar un elemento, manténgalo sobre una carpeta para abrirla. Suéltelo sobre el icono de una carpeta o en el fondo de la ventana. En la configuración de ventanas puede ajustar el tiempo de espera (un segundo de forma predeterminada) y elegir si la carpeta de destino permanece abierta.
- Se ha corregido un error de la vista previa que impedía personalizar el menú de la barra de título con Nilesoft Shell 1.9.15.
- «Volver a abrir la última ventana cerrada» ahora abre la carpeta que se cerró al navegar en lugar de una ventana anterior.

<a id="180"></a>

## 1.8.0

- Se han corregido las demoras al abrir unidades de red, también desde Acceso rápido.
- Use **Vista > Mostrar archivos ocultos** para mostrar u ocultar archivos y carpetas ocultos en FileSpacer y en el Explorador de archivos de Windows. La configuración de los archivos protegidos del sistema no cambia.
- Gracias a las funciones de accesibilidad de Windows, NVDA y el Narrador de Windows pueden leer los nombres de los archivos seleccionados en FileSpacer. También puede usar scripts para automatizar tareas como buscar y seleccionar archivos.
- El skill opcional de FileSpacer permite que un agente de IA compatible controle FileSpacer cuando se lo pida mediante las funciones de accesibilidad de Windows. Descargue el skill desde **Configuración > Integración** y configure el agente que prefiera. No necesita saber programar.

<a id="174"></a>

## 1.7.4

- La ayuda integrada ahora aclara que la versión 1.7.2 no se publicó.

<a id="173"></a>

## 1.7.3

- Si una carpeta tarda en cargarse, la carga se cancela al cerrar la ventana, incluso con Ctrl+W.
- El menú de la barra de título se abre más rápido cuando otras ventanas de FileSpacer tardan en responder.

<a id="172"></a>

## 1.7.2

- Esta versión no se publicó. Sus novedades se incluyen en la [versión 1.7.3](#173).

<a id="171"></a>

## 1.7.1

- Corregir el fallo de las actualizaciones mientras las Opciones de carpeta están abiertas desde FileSpacer, y volver al cuadro de diálogo estándar de Windows cuando no se puede adaptar.
- Corregir las posiciones guardadas de los iconos que no se aplicaban tras eliminar un archivo (además: un falso mensaje «no encontrado» en la barra de direcciones, menús de elementos bloqueados y el espaciado de los iconos del Explorador de archivos omitido en inicios lentos).
- Mostrar el icono de FileSpacer junto a Configuración de FileSpacer.

<a id="170"></a>

## 1.7.0

- Usar menos CPU en carpetas grandes (ahorro medido: alrededor del 10 % en la vista Iconos y del 8 % en la vista Detalles).
- Mejorar la capacidad de respuesta, especialmente cuando las ubicaciones responden lentamente, y reducir los retrasos al salir causados por tareas en segundo plano.

<a id="161"></a>

## 1.6.1

- Ajustar el espaciado horizontal y vertical de los iconos por carpeta desde el menú Ver, con actualización en directo opcional y restablecimientos independientes.
- Reorganizar las preferencias y añadir una pestaña Archivos con un comando para restaurar el espaciado predeterminado de los iconos en todas las carpetas.

<a id="160"></a>

## 1.6.0

- Permitir que las reglas de Nilesoft Shell se apliquen al menú Vista por separado del menú de la aplicación en la barra de herramientas.
- Abrir las Opciones de carpeta de Windows desde el menú de la barra de herramientas, mostrar solo las opciones pertinentes para FileSpacer y actualizar las ventanas de carpetas abiertas al aplicar los cambios.
- Admitir iconos personalizados para recursos compartidos de red mediante el formato estándar `desktop.ini` de Windows.

<a id="152"></a>

## 1.5.2

- Corregir la posición de una carpeta nunca visitada, que no tenía en cuenta la ventana de origen cuando abrirla cerraba dicha ventana.
- Corregir la agrupación en la barra de tareas: usar el icono de FileSpacer para las ventanas agrupadas, permitir anclar la aplicación y aplicar de inmediato los cambios de agrupación a las ventanas de carpetas abiertas.
- Corregir los iconos mal colocados al volver a abrir una carpeta grande cuya distribución se había guardado con una versión anterior y otra escala de pantalla.

<a id="151"></a>

## 1.5.1

- Corregir el comando **Cerrar todas las ventanas** del botón de la barra de tareas, que solo cerraba algunas de las ventanas de carpetas.

<a id="150"></a>

## 1.5.0

- Conservar las posiciones libres de los iconos al pasar por la vista Contenido, incluso después de volver a abrir la carpeta.
- Añadir tres modos de colocación de iconos mutuamente excluyentes: Automática, En cuadrícula y Libre, con una vista previa del destino al arrastrar en los modos Automática y En cuadrícula.
- Abrir más rápido el menú Vista conservando la personalización de Nilesoft.
- Mantener la distribución nativa en filas de las vistas Mosaicos y Contenido, sin colocación libre de iconos, realineación ni Snap.
- Añadir las ocho vistas del Explorador de archivos: Iconos muy grandes, Iconos grandes, Iconos medianos, Iconos pequeños, Lista, Detalles, Mosaicos y Contenido, con los atajos Ctrl+Mayús+1 a 8.
- Añadir el comando **Volver a alinear los iconos** para reajustar una vez la distribución actual y **Snap** durante el arrastre: mantener pulsada **S** para alinear con la cuadrícula de Windows solo los iconos arrastrados, sin mover los demás, con un marco de destino semitransparente del tamaño del icono.
- Reconstruir la base de datos si está dañada.
- Ofrecer «Abrir en FileSpacer» en los menús contextuales de carpetas de todos los programas.
- Corregir varios problemas de visualización y entrada: pérdida de posiciones libres en Iconos pequeños, pasos de Ctrl+rueda distintos a los del Explorador de archivos, repetición automática de Retroceso, valores numéricos no válidos en las preferencias, origen de la animación de apertura con distintos valores de PPP, posición de desplazamiento al reabrir en Windows 11 y bloqueo prolongado con iconos dispersos al reabrir una carpeta grande con una escala de pantalla superior al 100 %.
- Conservar las proporciones de las columnas que llenan la ventana en la vista Detalles al cerrar y volver a abrir una carpeta.
- Añadir una opción para desactivar la descarga de símbolos de Microsoft que acelera las carpetas grandes y mostrar una notificación cuando se realice.
- Detener los reintentos diarios de preparación de la aceleración de carpetas grandes tras tres errores iguales y eliminar sus datos para las versiones de Windows sustituidas.
- Restaurar la aceleración de la selección en carpetas grandes en las versiones actuales de Windows 11, donde una actualización de Windows la había desactivado.
- Hacer que Ctrl+Retroceso invierta la opción de la ventana de origen, como Ctrl con las demás formas de abrir una carpeta.
- Mostrar una barra de progreso en la barra de direcciones y en el botón de la barra de tareas mientras se carga una carpeta grande o lenta.

<a id="142--2026-11-12"></a>

## 1.4.2 — 2026-11-12

- Añadir menús contextuales nativos al hacer clic derecho en las carpetas de Acceso rápido.
- Corregir el icono del botón de Acceso rápido en Windows 11.
- Adaptar los colores de los iconos de los botones de navegación al tema de Windows.
- Extender a Windows 11 la gran aceleración de Seleccionar todo y de la deselección de miles de archivos en las vistas Shell clásicas.
- Corregir el bloqueo de todas las ventanas de carpetas durante las copias largas mediante arrastrar y soltar entre ventanas de FileSpacer.
- Mostrar en los menús contextuales de carpetas solo el comando «Abrir en…» del otro gestor de archivos.
- Añadir una animación fluida de contorno punteado al abrir carpetas, con activación global y ajuste de duración en las preferencias generales.

<a id="141--2026-11-09"></a>

## 1.4.1 — 2026-11-09

- Explicar los errores de la base de datos del estado de las carpetas con un diagnóstico que se puede copiar, acceso a la carpeta de datos e identificación de procesos cuando esté disponible. Ofrecer un restablecimiento con confirmación y una copia de seguridad completa si la base de datos no se puede cargar ni recuperar.
- Evitar escrituras innecesarias en el historial de búsqueda al aplicar preferencias que no han cambiado, para que una base de datos del estado de las carpetas no disponible no bloquee este paso antes de una actualización automática.

- Corregir el bloqueo del cambio de tamaño de la barra de herramientas tras abrir su menú o Configuración, también en la vista Detalles con el ajuste diferido de columnas.

<a id="140--2026-11-09"></a>

## 1.4.0 — 2026-11-09

- Conservar las posiciones libres guardadas de los iconos cuando el Shell indica que ha terminado una enumeración vacía antes de cargar el contenido de la carpeta.
- Mantener disponibles el menú Ver y la colocación libre de iconos cuando el estado guardado de la carpeta no se puede leer temporalmente.
- Cargar el icono del botón Acceso rápido directamente desde el Shell de Windows.
- Añadir el ajuste automático del ancho de las columnas en la vista Detalles, con actualización opcional durante el redimensionamiento.
- Añadir los atajos del Explorador y sus adaptaciones al modo espacial (Ctrl+N y Ctrl+Retroceso).
- Acelerar enormemente la reducción de selecciones grandes al hacer clic en un elemento o en el fondo de las vistas clásicas del Shell, con retorno automático y silencioso si la función privada de Windows no está disponible.
- Acelerar la lectura de selecciones completas y grandes selecciones parciales en vistas de iconos con colocación libre mediante las API públicas de Windows.
- Activar o desactivar las miniaturas de Windows globalmente desde el menú Ver.
- Restaurar la posición de desplazamiento de una carpeta al volver a abrir su ventana.
- Colocar las ventanas nuevas según el tamaño y la posición normales de las ventanas existentes de FileSpacer, incluidas las maximizadas, minimizadas o acopladas.
- Aceleración masiva de «Seleccionar todo» y de la deselección de miles de archivos en las vistas clásicas del Shell. Esta optimización utiliza funciones privadas de Windows cuya disponibilidad y comportamiento no están garantizados. Si faltan o son incompatibles, FileSpacer recurre automática y silenciosamente a las funciones públicas, sin las mejoras de rendimiento.

<a id="132--2026-11-04"></a>

## 1.3.2 — 2026-11-04

- Añadir polaco, neerlandés y ucraniano a la aplicación.

<a id="131--2026-11-03"></a>

## 1.3.1 — 2026-11-03

- Corrige la apertura con el gestor de archivos predeterminado que seleccionaba otra aplicación en lugar de FileSpacer.

<a id="130--2026-11-02"></a>

## 1.3.0 — 2026-11-02

- Corrige el acceso simultáneo al estado de las carpetas, conserva los cambios durante la recuperación diferida y reduce el redibujado de grandes distribuciones libres de iconos.
- Evita movimientos de ventana y menús contextuales no deseados tras interrumpir gestos de ventana.

- Añade vistas previas opcionales de PowerToys Peek y deja que Grab And Move gestione los gestos de ventana en conflicto.
- Personaliza el menú de la barra de título en siete idiomas, con arrastrar y soltar, valores predeterminados y apariencia nativa o de Nilesoft Shell.
- Añade acciones sobre las disposiciones guardadas, ajuste al contenido, cierre de ventanas descendientes u otras ventanas, grupos de carpetas con nombre y comandos estables de Nilesoft.
- Corregir las uniones entre las caras verdes del icono de la aplicación.

<a id="123--2026-10-30"></a>

## 1.2.3 — 2026-10-30

- Restaurar las ventanas de carpetas con la misma instalación de FileSpacer después de una actualización.
- Corrige las identidades, las superposiciones de iconos y las notificaciones de carpetas con el orden mixto. Conserva las posiciones libres de los iconos y usa vistas nativas cuando el proveedor no está disponible o es incompatible.
- Garantiza una sola ventana de Preferencias entre procesos y corrige la validación de atajos, las rutas de Everything, las teclas de acceso y las traducciones regionales.
- Corrige el cierre de carpetas, los clics de activación y la restauración tras la vista previa del menú Ver.
- Corregir la actualización de las listas de accesos directos.
- Añadir ayuda sin conexión en varios idiomas, accesible mediante F1 y Acerca de.

<a id="122--2026-10-28"></a>

## 1.2.2 — 2026-10-28

- Corrige el uso del proveedor de carpetas personalizado con el orden mixto y los iconos colocados libremente. Usa el proveedor nativo para la colocación libre y cambia de proveedor al confirmar una disposición ordenada, conservando las posiciones guardadas de los iconos, la selección y el foco.

<a id="121--2026-10-28"></a>

## 1.2.1 — 2026-10-28

- Reduce la aparición transitoria de iconos genéricos al abrir carpetas con orden mixto. Prepara los iconos visibles en la caché de Windows antes de mostrar la vista nativa, con un tiempo de espera limitado para los controladores de iconos lentos.

<a id="120--2026-10-28"></a>

## 1.2.0 — 2026-10-28

- Añade un orden mixto opcional para carpetas y archivos del sistema de archivos, en Visualización → Archivos, conservando la vista nativa de Windows y el estado guardado de las carpetas. La opción está desactivada de forma predeterminada.
- Añade traducciones de la interfaz al alemán, italiano, español, portugués (Portugal) y griego, además de inglés y francés.

[Todos los cambios](https://github.com/LeBenco/FileSpacer/compare/v1.1.10...v1.2.0)

<a id="1110--2026-10-27"></a>

## 1.1.10 — 2026-10-27

- Corrige cierres inesperados al salir provocados por la inicialización anticipada de datos de carpetas locales al hilo en hilos de trabajo tardíos del shell.
- Ofrece Abrir en el Explorador de archivos de Windows en los menús contextuales de carpetas cuando FileSpacer es predeterminado, y Abrir en FileSpacer en caso contrario.
- Corrige la apertura de accesos directos a servidores y recursos compartidos de red en el Explorador de archivos cuando FileSpacer es predeterminado.
- Amplía el icono de la aplicación de Acerca de a 48 píxeles con escala del 100 %, colocando el texto a su lado.
- Mantiene completamente visibles los títulos de las ventanas maximizadas y extiende la barra de herramientas por todo el ancho disponible.

[Todos los cambios](https://github.com/LeBenco/FileSpacer/compare/v1.1.9...v1.1.10)

<a id="119--2026-10-27"></a>

## 1.1.9 — 2026-10-27

- Muestra una vista previa de los modos al pasar el puntero por el menú Vista, con restauración progresiva al cancelar y una opción activada de forma predeterminada en Visualización.

[Todos los cambios](https://github.com/LeBenco/FileSpacer/compare/v1.1.8...v1.1.9)

<a id="118--2026-10-27"></a>

## 1.1.8 — 2026-10-27

- Sustituir el icono de la aplicación por una proyección de teseracto, conservando los tamaños pequeños optimizados.
- Aclara las etiquetas inglesas y francesas de la configuración y agrupa las opciones de bloqueo de ventanas.
- Añade una opción para ocultar el distintivo de candado de las ventanas bloqueadas sin cambiar el bloqueo de su estado.
- Usa los fondos nativos del tema de Windows en las páginas de configuración y los controles de métodos abreviados.
- Explica la colocación de ventanas y la agrupación en la barra de tareas con información sobre herramientas estándar de Windows junto a las opciones.
- Vincula la configuración a la ventana de carpeta desde la que se abrió y descarta los cambios pendientes al cerrarla. Las operaciones de mantenimiento confirmadas cierran la configuración sin aplicar los cambios pendientes.

[Todos los cambios](https://github.com/LeBenco/FileSpacer/compare/v1.1.7...v1.1.8)

<a id="117--2026-10-26"></a>

## 1.1.7 — 2026-10-26

- Minimiza la superposición de ventanas nuevas con geometría exacta, buscando primero espacio libre. Cambia el nombre de la opción general a «Minimizar la superposición de ventanas».

[Todos los cambios](https://github.com/LeBenco/FileSpacer/compare/v1.1.6...v1.1.7)

<a id="116--2026-10-26"></a>

## 1.1.6 — 2026-10-26

- Corrige las ventanas de carpetas que permanecían abiertas al eliminar una carpeta superior o moverla a la Papelera de reciclaje.
- Evita que las listas de accesos directos ofrezcan volver a abrir carpetas que ya no están disponibles.
- Reduce la superposición al colocar ventanas sin posición guardada, ignorando la ventana de origen sustituida durante la navegación espacial. Activa este comportamiento de forma predeterminada con una opción en General > Navegación de carpetas.
- Mueve el mantenimiento del estado de carpetas de General a Acerca de.
- Abre las ventanas nuevas con una proporción equilibrada de 4:3 (580 × 435 a 96 PPP), conservando la altura existente y respetando las dimensiones configuradas y el tamaño guardado de cada carpeta.

[Todos los cambios](https://github.com/LeBenco/FileSpacer/compare/v1.1.5...v1.1.6)

<a id="115--2026-10-26"></a>

## 1.1.5 — 2026-10-26

- Corrige la creación involuntaria de un acceso directo después de Alt + doble clic seguido de un movimiento del ratón. Conserva las propiedades nativas, la selección y el foco sin reproducir una pulsación mantenida.

[Todos los cambios](https://github.com/LeBenco/FileSpacer/compare/v1.1.4...v1.1.5)

<a id="114--2026-10-25"></a>

## 1.1.4 — 2026-10-25

Esta versión se basa en la 1.1.3, que ya ofrece gestos configurables de teclado y ratón para mover las ventanas y cambiar su tamaño.

- Añade una búsqueda externa opcional con Everything, con detección automática, ruta manual del ejecutable, ámbito limitado a la carpeta y subcarpetas o a todas partes y errores de inicio explícitos.
- Muestra automáticamente Everything y las búsquedas recientes al activar el cuadro existente, sin añadir un botón. Conserva la búsqueda nativa, el filtro inmediato y la reutilización de consultas locales.
- Recuerda de forma predeterminada cinco búsquedas recientes por carpeta entre sesiones, con un límite de cero a veinte independiente de Everything. Conserva los datos existentes y limpia el historial según la política prudente del estado de carpetas.
- Muestra el icono del ejecutable de Everything al tamaño adecuado, con extracción en segundo plano y una caché en memoria que se actualiza al cambiar el ejecutable.

[Todos los cambios](https://github.com/LeBenco/FileSpacer/compare/v1.1.3...v1.1.4)

<a id="113--2026-10-25"></a>

## 1.1.3 — 2026-10-25

- Añade la pestaña Métodos abreviados a la configuración para personalizar o desactivar los gestos de movimiento y cambio de tamaño con teclas modificadoras y los botones izquierdo, central o derecho, captura directa y validación de conflictos.
- Deja a la vista nativa del Explorador la gestión de Alt + doble clic para abrir las propiedades.
- Restaura los nombres completos con fondo opaco para un único elemento seleccionado en la vista Iconos. Las selecciones múltiples conservan el aspecto nativo de Windows. El texto de la preferencia precisa ahora su ámbito.

[Todos los cambios](https://github.com/LeBenco/FileSpacer/compare/v1.1.2...v1.1.3)

<a id="112--2026-10-25"></a>

## 1.1.2 — 2026-10-25

- Añade el bloqueo opcional de la geometría y la vista guardadas de una ventana desde el menú del título. Permite cambios temporales y sigue guardando normalmente las posiciones individuales de los iconos.
- Muestra un distintivo de candado Small & Flat sobre los iconos de carpetas bloqueadas, con ICO nativos de varias resoluciones, adaptación a los PPP y colores de contraste alto.
- Confirma la desactivación global del bloqueo, elimina los bloqueos guardados de carpetas abiertas y cerradas y reanuda el guardado normal entre procesos.
- Volver a abrir una carpeta cerrada con Ctrl+Mayús+T o las listas de accesos directos restaura en Detalles y Lista la fila que estaba arriba al cerrarla.
- El diagnóstico de cierres inesperados sigue escribiendo un minivolcado y un informe en los datos locales de la aplicación. Elimina la atribución a la antigua representación de nombres completos, el cambio automático de su preferencia y el reinicio.

[Todos los cambios](https://github.com/LeBenco/FileSpacer/compare/v1.1.1...v1.1.2)

<a id="111--2026-10-24"></a>

## 1.1.1 — 2026-10-24

- Restaura la activación que conserva la selección: el primer clic sobre el fondo vacío de una carpeta inactiva activa su ventana sin borrar la selección. La preferencia vuelve a estar habilitada.
- Corrige un cierre inesperado al cerrar una ventana de carpeta mientras se actualiza la vista del shell, con Actualizar, filtro por nombre o comandos del shell Actualizar/Nuevo.

[Todos los cambios](https://github.com/LeBenco/FileSpacer/compare/v1.1.0...v1.1.1)

<a id="110--2026-10-24"></a>

## 1.1.0 — 2026-10-24

- Reorganiza las vistas de carpetas para usar las implementaciones de Windows Shell mediante API COM públicas en vez de adaptar controles internos del shell.
- Mantiene el estado espacial de las ventanas, la selección y el foco, las posiciones de los iconos y el filtrado conectados al almacenamiento SQLite de producción y a los eventos públicos del shell.
- Conserva los comandos nativos de archivos y los gestos Alt de FileSpacer para mover, cambiar el tamaño y abrir propiedades.
- Abre el Panel de control en una ventana propia de Windows, conservando la carpeta de origen y su selección.
- Elimina la selección automática de la carpeta de origen al subir a una carpeta superior por motivos ergonómicos: las selecciones posteriores con Ctrl no deben abrir ambas carpetas por error.
- Acepta tres diferencias en esta versión: no están disponibles la representación personalizada de nombres seleccionados completos con fondo opaco, la conservación de la selección al activar ni la restauración exacta del desplazamiento. Desactiva los dos controles de configuración inactivos, conservando sus preferencias guardadas.

[Todos los cambios](https://github.com/LeBenco/FileSpacer/compare/v1.0.8...v1.1.0)

<a id="108--2026-10-22"></a>

## 1.0.8 — 2026-10-22

- Mueve las ventanas con Alt + arrastrar con el botón izquierdo y cambia su tamaño con Alt + arrastrar con el derecho desde el área principal de archivos, conservando la selección.
- Mantiene activa la vista clásica del shell independientemente de la preferencia de mostrar completos los nombres seleccionados.
- Aplica el tema de Nilesoft Shell al menú de modos de visualización.
- Evita retrasos prolongados al salir debidos a las cachés pasivas de iconos del shell, conservando las referencias de ciclo de vida adquiridas por los comandos del shell invocados explícitamente.

[Todos los cambios](https://github.com/LeBenco/FileSpacer/compare/v1.0.7...v1.0.8)

<a id="107--2026-10-20"></a>

## 1.0.7 — 2026-10-20

- Selecciona la carpeta secundaria de origen al abrir una carpeta superior, conservando la selección de las ventanas ya abiertas.
- Corrige el filtrado por nombre al enviar, cambiar o borrar una consulta.
- Restaura el icono nativo de Acceso rápido de Windows y centra los botones Acceso rápido y Configuración.

[Todos los cambios](https://github.com/LeBenco/FileSpacer/compare/v1.0.6...v1.0.7)

<a id="106--2026-10-11"></a>

## 1.0.6 — 2026-10-11

- Restaura automáticamente las ventanas de carpetas abiertas después de una actualización desde la aplicación, conservando las posiciones, tamaños y opciones de visualización guardados.

[Todos los cambios](https://github.com/LeBenco/FileSpacer/compare/v1.0.5...v1.0.6)

<a id="105--2026-10-11"></a>

## 1.0.5 — 2026-10-11

- Busca actualizaciones de forma asíncrona desde Acerca de, con un botón de instalación y un texto de estado adaptados.
- Descarga las actualizaciones en un cuadro de progreso independiente y cancelable, manteniendo utilizables las ventanas de carpetas.
- Verificar el tamaño y el SHA-256 de la actualización antes de cerrar FileSpacer para aplicarla.

[Todos los cambios](https://github.com/LeBenco/FileSpacer/compare/v1.0.4...v1.0.5)

<a id="104--2026-10-11"></a>

## 1.0.4 — 2026-10-11

- Añade un comando al menú del título para cerrar las ventanas de las carpetas superiores.
- Vuelve a abrir carpetas cerradas desde el menú del título, las listas de accesos directos o Ctrl+Mayús+T, restaurando vista, selección y posición de desplazamiento.
- Añade a la lista de accesos directos de la barra de tareas las carpetas ancladas en Acceso rápido del Explorador.
- Muestra el comando para volver a abrir solo si la última carpeta cerrada no está ya abierta, con su nombre e icono nativo.
- Excluye la ventana actual de la lista de ventanas del menú del título.

[Todos los cambios](https://github.com/LeBenco/FileSpacer/compare/v1.0.3...v1.0.4)

<a id="103--2026-10-11"></a>

## 1.0.3 — 2026-10-11

- Restaura las comprobaciones manuales y las semanales opcionales de actualizaciones mediante las versiones GitHub de FileSpacer, desactivadas de forma predeterminada.


- Conserva la gestión nativa del shell de Alt + doble clic y Alt + Entrar en las propiedades de carpetas.

[Todos los cambios](https://github.com/LeBenco/FileSpacer/compare/v1.0.2...v1.0.3)

<a id="102--2026-10-11"></a>

## 1.0.2 — 2026-10-11

- Aplica los temas de Nilesoft Shell al menú de carpetas de la barra de título independientemente de la selección de archivos, manteniendo los comandos nativos del shell.
- Permite personalizaciones Nilesoft separadas para los menús de la barra de título y de la barra de herramientas.
- Centra la flecha del menú desplegable de la barra de título.

[Todos los cambios](https://github.com/LeBenco/FileSpacer/compare/v1.0.1...v1.0.2)

<a id="101--2026-10-09"></a>

## 1.0.1 — 2026-10-09

- Activa los controles nativos Minimizar y Maximizar y corrige los botones del título en ventanas maximizadas.
- Guardar y restaurar el estado maximizado por separado de la geometría normal de la ventana.
- Usa las animaciones nativas de la barra de tareas y las propiedades de reinicio específicas de cada carpeta.
- Aplica las preferencias de agrupación de la barra de tareas a las ventanas nuevas y aclara este comportamiento en la configuración.
- Permite eliminar carpetas abiertas y borra su estado guardado.
- Impide que la aplicación y su asistente de recuperación bloqueen carpetas a través de su directorio de trabajo.
- Conservar las rutas absolutas de las carpetas durante la recuperación tras un fallo.
- Restaura las etiquetas normales inmediatamente al quitar la selección cuando está activada la visualización del nombre completo.
- Libera las interfaces del shell almacenadas en caché al cerrar ventanas de carpetas y corrige la gestión de notificaciones del shell.

[Todos los cambios](https://github.com/LeBenco/FileSpacer/compare/v1.0.0...v1.0.1)

<a id="100--2026-10-09"></a>

## 1.0.0 — 2026-10-09

- Primera versión de FileSpacer para Windows 10 o posterior, x64, basada en ChromaFiler.
- Ofrece navegación espacial con una ventana por carpeta y estado persistente de ventanas, vistas, iconos y filtros guardado en SQLite.
- Sigue los cambios de ubicación y nombre de las carpetas y activa la ventana existente al volver a abrir una carpeta.
- Cierra de forma predeterminada la ventana de origen al abrir una carpeta o su carpeta superior, con comportamiento configurable y Ctrl para invertirlo.
- Añade una ruta de navegación, una barra de ruta editable y un filtro por nombre con filtrado opcional mientras se escribe.
- Ofrece elementos configurables de la barra de herramientas, una barra de estado inferior y preferencias de agrupación en la barra de tareas.
- Añade una opción experimental para mostrar completos los nombres de los elementos seleccionados.
- Ofrece interfaces inglesa y francesa, con el inglés como alternativa.
- Añade recuperación tras cierres inesperados y comandos de mantenimiento para restablecer preferencias o el estado guardado de las carpetas.
- Elimina la navegación en columnas Miller, el editor de texto integrado, las ventanas de vista previa y la bandeja flotante.

[Historial de la versión](https://github.com/LeBenco/FileSpacer/commits/v1.0.0)
