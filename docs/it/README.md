<p align="center">
    <img height="200" alt="FileSpacer" src="../../src/res/FileSpacer.svg" />
</p>


<a id="filespacer"></a>

# FileSpacer — Gestore di file spaziale per Windows

[![Scarica](https://img.shields.io/github/v/release/LeBenco/FileSpacer?label=Scarica&color=blue)](https://github.com/LeBenco/FileSpacer/releases/latest) &emsp;
[![Windows 10+](https://img.shields.io/badge/Windows%2010%2B-0078D6?logo=data:image/svg%2Bxml;base64,PHN2ZyB4bWxucz0iaHR0cDovL3d3dy53My5vcmcvMjAwMC9zdmciIHZpZXdCb3g9IjAgMCAyNCAyNCI+PHBhdGggZmlsbD0iI2ZmZiIgZD0iTTAgMGgxMXYxMUgwem0xMyAwaDExdjExSDEzem0tMTMgMTNoMTF2MTFIMHptMTMgMGgxMXYxMUgxM3oiLz48L3N2Zz4=)](#system--languages)
[![telemetria: nessuna](https://img.shields.io/badge/telemetria-nessuna-2ea44f)](#privacy)
[![Licenza: GPL v3](https://img.shields.io/badge/Licenza-GPLv3-blue.svg)](#license-and-credits)

FileSpacer è un gestore di file per Windows basato sul [paradigma spaziale](https://en.wikipedia.org/wiki/Spatial_file_manager): ogni cartella ha un’unica finestra che ricorda posizione, dimensioni, impostazioni di visualizzazione e posizioni delle icone. Si creano così [riferimenti visivi stabili](https://www.csse.canterbury.ac.nz/~andy/papers/transforms.pdf), che consentono alla [memoria spaziale](https://www.microsoft.com/en-us/research/wp-content/uploads/1998/01/p153-robertson.pdf) di aiutarti a riconoscere a colpo d’occhio le cartelle familiari. In un gestore di file basato sulla navigazione, la stessa finestra mostra cartelle diverse una dopo l’altra: posizione e dimensioni non bastano quindi a identificare la cartella aperta, e per orientarti devi guardarne il contenuto. Conservando riferimenti distinti per ogni cartella, l’approccio spaziale può ridurre lo sforzo necessario per ritrovarti tra i tuoi file. Le schede sono incompatibili con il modello spaziale e non verranno mai aggiunte.

<img src="images/spatial-windows.png" alt="Tre finestre di cartelle non sovrapposte, con dimensioni, modalità di visualizzazione e ingrandimenti diversi, inclusa una disposizione libera delle icone." width="560">

FileSpacer privilegia un’esperienza leggera e ordinata. Per limitare l’accumulo di finestre, un noto inconveniente del paradigma spaziale, FileSpacer chiude per impostazione predefinita la finestra di origine quando apri una cartella. Tieni premuto Ctrl durante l’apertura per mantenerla aperta quando vuoi lavorare con più cartelle contemporaneamente. FileSpacer mantiene un’interfaccia volutamente sobria, a differenza di certe interfacce sovraccariche che lasciano appena lo spazio tra i pulsanti per intravedere un file. Grazie alle [funzioni di accessibilità di Windows](user-guide.md#accessibility), puoi anche esplorare i tuoi file con NVDA o l’Assistente vocale.

I tuoi strumenti di automazione possono controllare FileSpacer tramite le interfacce standard di Windows. Se usi un assistente IA compatibile, puoi indicargli i file su cui lavorare e chiedergli di mostrarti i risultati direttamente nelle finestre delle cartelle. Installa la [skill di FileSpacer](user-guide.md#automation), che spiega all’assistente come interagire con l’applicazione. FileSpacer non integra funzioni di IA e **non concede ulteriori autorizzazioni al tuo assistente**.

<a id="system--languages"></a>**Sistema e lingue:** Windows 10 o versioni successive, x64. Disponibile in dieci lingue: inglese, francese, tedesco, italiano, spagnolo, portoghese (Portogallo), greco, polacco, neerlandese e ucraino.

<a id="privacy"></a>**Privacy:** **Nessuna telemetria, monitoraggio dell’utilizzo o pubblicità.** I controlli degli aggiornamenti contattano GitHub. Quelli settimanali sono facoltativi e disattivati per impostazione predefinita. Scaricamento e installazione richiedono conferma. I file di simboli che velocizzano la gestione delle cartelle grandi vengono scaricati da Microsoft; è facoltativo e attivo per impostazione predefinita. [Privacy](user-guide.md#privacy).

**Installazione:**

- **Installazione manuale:** scaricare ed eseguire <a href="https://github.com/LeBenco/FileSpacer/releases/download/v1.9.0/FileSpacer-1.9.0-install.exe" id="last-release-url">il programma di installazione dell’ultima versione</a>.
- **WinGet:** `winget install --id Benco.FileSpacer --exact`
- **Chocolatey** (terminale come amministratore): `choco install filespacer -y`

I pacchetti WinGet sono in attesa di approvazione nel catalogo.

<a id="features"></a>

## Funzionalità

- **Una finestra per ogni cartella**. Posizione, dimensioni, modalità di visualizzazione e posizioni delle icone [vengono memorizzate](user-guide.md#window-navigation). Le icone si possono disporre liberamente o allineare alla [griglia classica](user-guide.md#icon-layout).
- **Organizzazione delle finestre**. L’apertura di un’altra cartella chiude per impostazione predefinita la finestra di origine. Le finestre senza una posizione salvata vengono collocate [limitando la sovrapposizione](user-guide.md#window-placement).
- **Gestire le finestre**. Spostare o ridimensionare le finestre con [gesti del mouse](user-guide.md#moving-and-resizing). Salvare e riaprire [gruppi di cartelle](user-guide.md#folder-groups). [Bloccare la disposizione delle finestre](user-guide.md#locking-a-saved-layout).
- **Esplorare le cartelle durante il trascinamento**. [Esplorare le cartelle mentre si trascinano i file](user-guide.md#drag-and-browse).
- **[Accessibilità](user-guide.md#accessibility)**. Navigare con la tastiera, ingrandire le icone e leggere i nomi lunghi.

**Documentazione:**

[![Docs](https://img.shields.io/badge/Docs-Guida%20all%E2%80%99uso-blue)](user-guide.md)
[![Docs](https://img.shields.io/badge/Docs-Cronologia%20delle%20versioni-orange)](CHANGELOG.md)

<a id="integration"></a>

## Integrazione

FileSpacer può essere impostato come gestore di file predefinito durante l’installazione o in seguito nelle impostazioni. I file si aprono con la consueta applicazione Windows. Le cartelle di rete seguono il normale funzionamento di Windows. [Integrazione con Windows](user-guide.md#windows-integration).

Nella visualizzazione Dettagli, **NVDA** e l’**Assistente vocale di Windows** indicano il nome del file selezionato e la sua posizione nell’elenco. Quando premi **F2** per rinominarlo, il lettore di schermo indica quale parte del nome è selezionata. Se la barra degli strumenti è visibile, premi **Ctrl+L** per ascoltare il percorso della cartella.

Con **Everything** si possono avviare ricerche avanzate dal campo di FileSpacer, nella cartella corrente e nelle sottocartelle oppure in tutti i file indicizzati. I risultati si aprono in Everything. [Integrazione e utilizzo](user-guide.md#everything).

Con **Nilesoft Shell**, i menu di FileSpacer possono usare i suoi temi e comandi personalizzati. Si consiglia di adattare la configurazione per un aspetto coerente. [Integrazione e configurazione](user-guide.md#nilesoft-shell).

<a id="file-automation"></a>Le interfacce standard di Windows ti consentono di [controllare FileSpacer](user-guide.md#automation) con uno script o un agente di IA che hai configurato, senza analizzare lo schermo.

- Individuare una cartella aperta ed elencare i file e le sottocartelle visualizzati.
- Verificare la selezione corrente o selezionare i file in base al percorso.
- Leggere il testo della casella di ricerca e filtrare la cartella per nome quando la barra degli strumenti è visibile.
- Aprire una cartella o ripristinare la sua finestra se è ridotta a icona.
- Chiedere a Windows di portare la finestra in primo piano.

<a id="build"></a>

## Compilazione

[![Publish FileSpacer](https://github.com/LeBenco/FileSpacer/actions/workflows/release.yml/badge.svg)](https://github.com/LeBenco/FileSpacer/actions/workflows/release.yml)

La compilazione usa MSVC/NMAKE, Visual Studio 2022 Build Tools con ATL e un Windows SDK, Inkscape e ImageMagick. Per il programma di installazione è necessario NSIS. SQLite è incluso. Consulta la [guida alla compilazione](../en/build.md).

I test di regressione combinano scenari PowerShell con strumenti C++ e C# per le verifiche interne e i test reali dell’interfaccia Windows e della shell. Il [workflow di regressione GitHub Actions](https://github.com/LeBenco/FileSpacer/actions/workflows/regression.yml) esegue questa suite applicativa su richiesta e automaticamente prima di una pubblicazione. Gli stessi casi possono essere eseguiti con `tests.cmd` su un desktop Windows locale o in una VM Hyper-V configurata. La [guida ai test](../en/tests/regression/README.md) descrive selezione dei casi, prerequisiti e risultati.

<a id="license-and-credits"></a>

## Licenza e riconoscimenti

<a id="copyright-and-license"></a>

### Copyright e licenza
FileSpacer è distribuito con la licenza <img align="absbottom" src="https://img.shields.io/badge/Licenza-GPLv3-blue.svg" alt="Licenza: GPL v3">.<br>
Copyright © 2026 Benco per le modifiche di FileSpacer. La licenza completa si trova in [LICENSE](../../LICENSE) nei sorgenti oppure in `LICENSE.txt` nella cartella di installazione. FileSpacer viene fornito senza garanzia. La ridistribuzione e la modifica sono consentite alle condizioni della licenza.

<a id="fork-and-upstream-credits"></a>

### Origine del progetto e riconoscimenti
FileSpacer è un fork di [ChromaFiler](https://github.com/vanjac/chromafiler), creato da J. van’t Hoog (vanjac). Un grande grazie a vanjac per questa base! Codice ChromaFiler originale © 2023 J. van’t Hoog.

<a id="third-party-notices"></a>

### Note sui componenti di terze parti
Vedi le [note sui componenti di terze parti](THIRD_PARTY_NOTICES.md) e l’[informativa sulla privacy](privacy-policy.md).
