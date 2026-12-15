<p align="center">
    <img height="200" alt="FileSpacer" src="../../src/res/FileSpacer.svg" />
</p>


<a id="filespacer"></a>

# FileSpacer — Gestor de archivos espacial para Windows

[![Descargar](https://img.shields.io/github/v/release/LeBenco/FileSpacer?label=Descargar&color=blue)](https://github.com/LeBenco/FileSpacer/releases/latest) &emsp;
[![Windows 10+](https://img.shields.io/badge/Windows%2010%2B-0078D6?logo=data:image/svg%2Bxml;base64,PHN2ZyB4bWxucz0iaHR0cDovL3d3dy53My5vcmcvMjAwMC9zdmciIHZpZXdCb3g9IjAgMCAyNCAyNCI+PHBhdGggZmlsbD0iI2ZmZiIgZD0iTTAgMGgxMXYxMUgwem0xMyAwaDExdjExSDEzem0tMTMgMTNoMTF2MTFIMHptMTMgMGgxMXYxMUgxM3oiLz48L3N2Zz4=)](#system--languages)
[![telemetría: ninguna](https://img.shields.io/badge/telemetr%C3%ADa-ninguna-2ea44f)](#privacy)
[![Licencia: GPL v3](https://img.shields.io/badge/Licencia-GPLv3-blue.svg)](#license-and-credits)

FileSpacer es un gestor de archivos para Windows basado en el [paradigma espacial](https://en.wikipedia.org/wiki/Spatial_file_manager): cada carpeta tiene una única ventana que recuerda su posición, tamaño, opciones de visualización y la posición de los iconos. Esto crea [referencias visuales estables](https://www.csse.canterbury.ac.nz/~andy/papers/transforms.pdf) y permite que la [memoria espacial](https://www.microsoft.com/en-us/research/wp-content/uploads/1998/01/p153-robertson.pdf) te ayude a reconocer las carpetas habituales de un vistazo. En un gestor de archivos basado en la navegación, una misma ventana muestra distintas carpetas sucesivamente: su posición y sus dimensiones no bastan para identificar la carpeta abierta, y tienes que mirar su contenido para saber dónde estás. Al conservar referencias distintas para cada carpeta, el enfoque espacial puede reducir el esfuerzo necesario para orientarte entre tus archivos. Las pestañas son incompatibles con el modelo espacial y no se añadirán nunca.

<img src="images/spatial-windows.png" alt="Tres ventanas de carpetas sin superponerse, con distintos tamaños, modos de vista y niveles de zoom, incluida una disposición libre de iconos." width="560">

FileSpacer da prioridad a una experiencia ligera y despejada. Para limitar la acumulación de ventanas, un inconveniente conocido del paradigma espacial, FileSpacer cierra de forma predeterminada la ventana de origen al abrir una carpeta. Mantén pulsada Ctrl al abrirla para conservar la ventana de origen cuando quieras trabajar con varias carpetas a la vez. FileSpacer mantiene una interfaz deliberadamente sobria, a diferencia de ciertas interfaces recargadas que dejan justo el espacio entre botones para entrever un archivo. Gracias a las [funciones de accesibilidad de Windows](user-guide.md#accessibility), también puede explorar sus archivos con NVDA o el Narrador.

Sus herramientas de automatización pueden controlar FileSpacer mediante las interfaces estándar de Windows. Si utiliza un asistente de IA compatible, puede indicarle con qué archivos trabajar y pedirle que le muestre los resultados directamente en las ventanas de las carpetas. Para ello, instale el [skill de FileSpacer](user-guide.md#automation), que explica al asistente cómo interactuar con la aplicación. FileSpacer no incorpora IA y **no concede permisos adicionales a su asistente**.

<a id="system--languages"></a>**Sistema e idiomas:** Windows 10 o posterior, x64. Disponible en diez idiomas: inglés, francés, alemán, italiano, español, portugués (Portugal), griego, polaco, neerlandés y ucraniano.

<a id="privacy"></a>**Privacidad:** **Sin telemetría, seguimiento del uso ni publicidad.** Las comprobaciones de actualizaciones contactan con GitHub. Las semanales son opcionales y están desactivadas de forma predeterminada. La descarga y la instalación requieren confirmación. Los archivos de símbolos que aceleran el manejo de carpetas grandes se descargan de Microsoft; esto es opcional y está activado de forma predeterminada. [Privacidad](user-guide.md#privacy).

**Instalación:**

- **Instalación manual:** descargar y ejecutar <a href="https://github.com/LeBenco/FileSpacer/releases/download/v1.8.0/FileSpacer-1.8.0-install.exe" id="last-release-url">el instalador de la última versión</a>.
- **WinGet:** `winget install --id Benco.FileSpacer --exact`
- **Chocolatey** (terminal como administrador): `choco install filespacer -y`

Los paquetes de WinGet están pendientes de aprobación en el catálogo.

<a id="features"></a>

## Funciones

- **Una ventana por carpeta**. [Se guardan](user-guide.md#window-navigation) la posición, el tamaño, el modo de vista y las posiciones de los iconos. Los iconos se pueden colocar libremente o alinear con la [cuadrícula clásica](user-guide.md#icon-layout).
- **Organización de las ventanas**. Al abrir otra carpeta, la ventana de origen se cierra de forma predeterminada. Las ventanas sin una posición guardada se colocan [limitando la superposición](user-guide.md#window-placement).
- **Gestionar las ventanas**. Mover o cambiar el tamaño de las ventanas mediante [gestos del ratón](user-guide.md#moving-and-resizing). Guardar y volver a abrir [grupos de carpetas](user-guide.md#folder-groups). [Bloquear la disposición de las ventanas](user-guide.md#locking-a-saved-layout).
- **Recorrer carpetas al arrastrar**. [Recorrer las carpetas mientras se arrastran archivos](user-guide.md#drag-and-browse).
- **[Accesibilidad](user-guide.md#accessibility)**. Navegar con el teclado, ampliar los iconos y leer nombres largos.

**Documentación:**

[![Docs](https://img.shields.io/badge/Docs-Gu%C3%ADa%20de%20uso-blue)](user-guide.md)
[![Docs](https://img.shields.io/badge/Docs-Historial%20de%20versiones-orange)](CHANGELOG.md)

<a id="integration"></a>

## Integración

FileSpacer se puede establecer como gestor de archivos predeterminado durante la instalación o después, en la configuración. Los archivos se abren con su aplicación habitual de Windows. Las carpetas de red siguen el funcionamiento de Windows. [Integración con Windows](user-guide.md#windows-integration).

En la vista Detalles, **NVDA** y el **Narrador de Windows** indican el nombre del archivo seleccionado y su posición en la lista. Al pulsar **F2** para cambiarle el nombre, el lector de pantalla indica qué parte del nombre está seleccionada. Si la barra de herramientas está visible, pulse **Ctrl+L** para escuchar la ruta de la carpeta.

Con **Everything** se pueden lanzar búsquedas avanzadas desde el campo de FileSpacer, en la carpeta actual y sus subcarpetas o en todos los archivos indexados. Los resultados se abren en Everything. [Integración y uso](user-guide.md#everything).

Con **Nilesoft Shell**, los menús de FileSpacer pueden usar sus temas y comandos personalizados. Se recomienda adaptar la configuración para lograr una apariencia coherente. [Integración y configuración](user-guide.md#nilesoft-shell).

<a id="file-automation"></a>Las interfaces estándar de Windows le permiten [controlar FileSpacer](user-guide.md#automation) con un script o un agente de IA que haya configurado, sin analizar la pantalla.

- Localizar una carpeta abierta y enumerar los archivos y las subcarpetas que se muestran.
- Consultar la selección actual o seleccionar archivos por su ruta.
- Leer el texto del cuadro de búsqueda y filtrar la carpeta por nombre cuando la barra de herramientas esté visible.
- Abrir una carpeta o restaurar su ventana si está minimizada.
- Solicitar a Windows que traiga la ventana al primer plano.

<a id="build"></a>

## Compilación

[![Publish FileSpacer](https://github.com/LeBenco/FileSpacer/actions/workflows/release.yml/badge.svg)](https://github.com/LeBenco/FileSpacer/actions/workflows/release.yml)

La compilación usa MSVC/NMAKE, Visual Studio 2022 Build Tools con ATL y un Windows SDK, Inkscape e ImageMagick. El instalador requiere NSIS. SQLite está incluido. Consulta la [guía de compilación](../en/build.md).

Las pruebas de regresión combinan escenarios PowerShell con herramientas C++ y C# para las comprobaciones internas y las pruebas reales de la interfaz de Windows y del shell. El [workflow de regresión de GitHub Actions](https://github.com/LeBenco/FileSpacer/actions/workflows/regression.yml) ejecuta esta suite de la aplicación a petición y automáticamente antes de una publicación. Los mismos casos pueden ejecutarse con `tests.cmd` en un escritorio Windows local o en una VM Hyper-V configurada. La [guía de pruebas](../en/tests/regression/README.md) explica la selección de casos, los requisitos y los resultados.

<a id="license-and-credits"></a>

## Licencia y agradecimientos

<a id="copyright-and-license"></a>

### Derechos de autor y licencia
FileSpacer se distribuye bajo la licencia <img align="absbottom" src="https://img.shields.io/badge/Licencia-GPLv3-blue.svg" alt="Licencia: GPL v3">.<br>
Copyright © 2026 Benco por las modificaciones de FileSpacer. La licencia completa se encuentra en [LICENSE](../../LICENSE) en el código fuente, o en `LICENSE.txt` en la carpeta de instalación. FileSpacer se proporciona sin garantía. Su redistribución y modificación están permitidas según las condiciones de esa licencia.

<a id="fork-and-upstream-credits"></a>

### Origen del proyecto y agradecimientos
FileSpacer es una bifurcación de [ChromaFiler](https://github.com/vanjac/chromafiler), creado por J. van’t Hoog (vanjac). ¡Muchas gracias a vanjac por esta base! Código original de ChromaFiler © 2023 J. van’t Hoog.

<a id="third-party-notices"></a>

### Avisos sobre componentes de terceros
Consulta los [avisos sobre componentes de terceros](THIRD_PARTY_NOTICES.md) y la [política de privacidad](privacy-policy.md).
