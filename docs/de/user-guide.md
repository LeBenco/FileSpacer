<a id="using-filespacer"></a>

# FileSpacer verwenden

FileSpacer merkt sich Position und Aussehen jedes Fensters beim erneuten Öffnen. Ordner kehren an ihren vertrauten Platz zurück, ähnlich wie Gegenstände auf einem Schreibtisch. Dazu kommen anpassbare Tastenkombinationen, Schnellaktionen und eine aufgeräumte, anpassbare Oberfläche.

<a id="window-navigation-and-layout"></a>

## Navigation und Anordnung der Fenster

<div id="fensternavigation"></div>
<div id="window-navigation"></div>
<div id="fensterpositionierung"></div>
<div id="window-placement"></div>
<div id="fenster-verwalten"></div>
<div id="managing-windows"></div>

**Jeder Ordner hat sein eigenes Fenster.** Ist er bereits geöffnet, holt FileSpacer dieses Fenster in den Vordergrund. Position, Größe, Ansicht, Symbolanordnung und Scrollposition bleiben auch nach dem Verschieben oder Umbenennen des Ordners erhalten. Fenster ohne gespeicherte Position werden so platziert, dass sie sich möglichst wenig überlappen (Option unter **Einstellungen > Fenster**).

<div id="gespeicherten-fensterzustand-sperren"></div>
<div id="locking-a-saved-layout"></div>

**Die aktuelle Position, Größe und Ansicht eines Ordners lassen sich sperren, um sie bei jedem erneuten Öffnen wiederherzustellen.** Spätere Änderungen sind vorübergehend. Symbolpositionen werden weiterhin gespeichert. Die **gesperrte Anordnung lässt sich wiederherstellen**, ohne das Fenster zu schließen.

**Fensterzustand entsperren** behält die aktuelle Anordnung bei und ermöglicht wieder das Speichern von Änderungen.

Die Sperrfunktion wird unter **Einstellungen > Fenster** aktiviert. Dort lassen sich auch die Anzeige des Schlosses links in der Titelleiste anpassen und das Sperren oder Entsperren des Fensterzustands per Klick auf das Symbol aktivieren. Der Befehl lässt sich auch [zum Titelleistenmenü hinzufügen](#customize-the-title-bar-menu). Das Abschalten der Funktion entfernt alle Sperren und blendet das Symbol aus.

<img src="images/locked-title.png" alt="Nahaufnahme des Ordnertitels mit Schlosssymbol." width="280">

Beim Öffnen eines Ordners oder seines übergeordneten Ordners wird das Ausgangsfenster standardmäßig geschlossen. **Strg beim Öffnen gedrückt halten** bewirkt das Gegenteil, unabhängig von der Art des Öffnens. Das Verhalten lässt sich unter **Einstellungen > Fenster** ändern. Beim Öffnen mehrerer ausgewählter Ordner bleibt das Ausgangsfenster offen.

Das Menü neben dem Titel wechselt zwischen geöffneten Ordnern und schließt übergeordnete Fenster. **Strg+Umschalt+T** öffnet den zuletzt geschlossenen Ordner mit seiner Anordnung und Auswahl erneut. Die Sprungliste der Taskleiste bietet auch zuletzt geschlossene und im Schnellzugriff angeheftete Ordner.

<div id="ordnergruppen"></div>

| Tastenkombination | Aktion |
| --- | --- |
| Strg+N | Den in den Einstellungen gewählten Startordner öffnen oder sein vorhandenes Fenster aktivieren; das Ausgangsfenster bleibt offen. |
| Strg+W | Das Fenster schließen, auch aus dem Adress- oder Suchfeld. |
| Rücktaste | Den übergeordneten Ordner öffnen; die Einstellung zum Offenhalten des Ausgangsfensters gilt weiterhin. |
| Strg+Rücktaste | Den übergeordneten Ordner öffnen oder aktivieren und dabei die Einstellung zum Offenhalten des Ausgangsfensters umkehren. |
| F4, Strg+L oder Alt+D | Die Adresse markieren. |
| F3, Strg+E oder Strg+F | Die Suche fokussieren. |
| F5 oder Strg+R | Den Ordner aktualisieren, auch beim Schreiben im Adress- oder Suchfeld. |

In Adress-, Such- und Dateiumbenennungsfeldern behalten Rücktaste und Strg+Rücktaste ihre Textbearbeitungsfunktion. Textdateien lassen sich weiterhin über das Kontextmenü **Neu** erstellen.

<div id="folder-groups"></div>

**Ordnergruppe speichern / öffnen** im Titelmenü öffnet mehrere Ordner gemeinsam mit ihren gespeicherten Anordnungen.

<div id="drag-and-browse"></div>

**Ordner beim Ziehen öffnen.** Beim Ziehen aus einem FileSpacer-Fenster mit der linken Maustaste kurz über einem Ordner verweilen, um ihn vorübergehend zu öffnen, ohne das Ausgangsfenster zu schließen. So lassen sich Unterordner durchlaufen oder vorherige Fenster wieder aufsuchen. Anschließend auf dem Hintergrund oder einem Ordnersymbol ablegen. Zum Ablegen auf einem Symbol muss der Ordner nicht erst geöffnet werden. **Strg** erzwingt Kopieren, **Umschalt** Verschieben. **Esc** bricht ab.

Bereits geöffnete Fenster bleiben offen. Von den während des Ziehens geöffneten Fenstern bleibt standardmäßig nur das Ziel offen. Wird erst ein Unterordner geöffnet und danach in dessen übergeordnetem Ordner abgelegt, bleibt dieser offen und der Unterordner schließt sich. Unter **Einstellungen > Fenster** lässt sich die Wartezeit einstellen (standardmäßig eine Sekunde). Wird **Zielordner nach dem Ablegen geöffnet lassen** ausgeschaltet, schließen sich alle während des Ziehens geöffneten Fenster.

![Beim Ziehen einen Unterordner öffnen und anschließend in dessen übergeordnetem Ordner ablegen.](images/drag-and-browse.gif)

<a id="folder-contents-and-display"></a>

## Anzeige der Ordnerinhalte

FileSpacer erweitert die Windows-Anpassung von Ordnersymbolen auf Netzwerkfreigaben. In einer Serveransicht wie `\\Server` erhält eine Freigabe das Symbol, das in ihrer Datei `desktop.ini` mit `IconResource` oder mit `IconFile` und `IconIndex` angegeben ist. Siehe [Microsoft-Dokumentation zur Anpassung von Ordnersymbolen](https://learn.microsoft.com/en-us/windows/win32/shell/how-to-customize-folders-with-desktop-ini).

<div id="ansicht-und-anordnung"></div>

**Strg+Mausrad** wechselt zwischen Symbolgrößen und Ansichten. Die Zoomgeste des Touchpads verwendet dieselbe Aktion, wenn Windows sie weiterleitet. **Strg+Umschalt+1 bis 8** wählt nacheinander extra große, große, mittelgroße und kleine Symbole, Liste, Details, Kacheln und Inhalt. Der Modus wird für den Ordner gespeichert; die Zustandssperre verhält sich unverändert.

<div id="view-and-layout"></div>
<div id="symbolanordnung"></div>
<div id="icon-layout"></div>

Unter **Ansicht > Anordnung** lässt sich festlegen, wie die Symbole angeordnet werden:

- **Automatisch** ordnet die Symbole lückenlos an.
- **Am Raster** erlaubt selbst gewählte Rasterpositionen mit Lücken.
- **Frei** erlaubt beliebige Positionen, wie auf dem Windows-Desktop.

Diese Möglichkeiten stehen für alle Symbolgrößen zur Verfügung. **Liste**, **Details** und **Inhalt** behalten ihre geordnete Anordnung.

**Symbole neu ausrichten** richtet die aktuelle Anordnung einmal am Windows-Raster aus, ohne den Anordnungsmodus zu ändern oder Lücken zu schließen.

Halten Sie im Modus **Frei** beim Ziehen **S** bis zum Loslassen der Maustaste gedrückt, um nur die gezogenen Symbole am Raster auszurichten. Die anderen bleiben an ihrem Platz. Wird **S** vor dem Ablegen losgelassen, bleibt die Platzierung frei. In der Symbolansicht zeigt ein grauer Rahmen die Zielposition an.

**Horizontaler Symbolabstand** und **Vertikaler Symbolabstand** im Menü **Ansicht** passen den Abstand zwischen den Symbolen für jeden Ordner getrennt an. Das gilt für alle Symbolgrößen, nicht jedoch für **Liste**, **Details**, **Kacheln** oder **Inhalt**. Die Befehle lassen sich unter **Einstellungen > Dateien** mit **Symbolabstand pro Ordner anpassen** aktivieren. Im Platzierungsmodus **Frei** bleiben die vorhandenen Symbolpositionen erhalten.

Den Abstand mit dem Schieberegler einstellen. **100 %** entspricht dem üblichen Windows-Abstand. In den Einstellungen lassen sich außerdem die Symbole schon beim Ziehen des Reglers neu anordnen und die Abstände aller Ordner zurücksetzen.

<div id="details-columns"></div>

In der Ansicht **Details** können die Spalten automatisch die gesamte Fensterbreite ausfüllen. Die Funktion wird unter **Einstellungen > Dateien** allgemein zugelassen und lässt sich für jeden Ordner im Menü **Ansicht** ein- oder ausschalten.

![Detailspalten auf Fensterbreite verteilen und anschließend die Spalte Name verbreitern.](images/details-columns.gif)

Eine **fortlaufende Aktualisierung** ist ebenfalls in den Einstellungen möglich und kann Größenänderungen weniger flüssig machen. Bei mehr als einigen Dutzend Dateien ist vorsorglich davon abzuraten.

<div id="ansichtsoptionen"></div>
<div id="view-options"></div>

Standardmäßig stehen Ordner vor Dateien, wie im Datei-Explorer. **Ordner und Dateien beim Sortieren mischen** unter **Einstellungen > Dateien** sortiert beide gemeinsam, wie unter [macOS](https://support.apple.com/en-au/guide/mac-help/mchlp1745/27/mac/27) und [Linux](https://www.gnu.org/s/coreutils/manual/html_node/Sorting-the-output.html). Das gilt für Details, Liste und automatisch angeordnete Symbole. Virtuelle Ordner und Archive behalten die Windows-Sortierung.

![Ordner und Dateien in einer gemeinsamen alphabetischen Reihenfolge.](images/mixed-sorting.png)

In denselben Einstellungen macht **Vollständigen Namen einer ausgewählten Datei anzeigen** auch sehr lange Namen in der Symbolansicht vollständig lesbar. Das gilt bei genau einer ausgewählten Datei.

![Ein langer ausgewählter Dateiname wird in der Symbolansicht vollständig angezeigt.](images/selected-name.png)

<div id="auswahl-und-aktivierung"></div>
<div id="selection-and-activation"></div>

Ein Klick auf den Hintergrund eines inaktiven Fensters hebt dessen Auswahl standardmäßig auf, wie im Datei-Explorer. **Auswahl beim Klicken auf inaktives Fenster beibehalten** unter **Einstellungen > Fenster** aktiviert es ohne Verlust der Auswahl.

<a id="accessibility"></a>

## Barrierefreiheit

Wenn die Symbolleiste sichtbar ist, drücken Sie **Strg+L**, um die Adresse auszuwählen, oder **Strg+F**, um zum Suchfeld zu wechseln.

Mit **Strg+Umschalt+1** zeigen Sie besonders große Symbole an. In der Symbolansicht können Sie auch [den vollständigen Namen einer ausgewählten Datei anzeigen](#view-options).

Ein kompatibler Screenreader kann den Namen der ausgewählten Datei ansagen und den Ordnerpfad in der Adressleiste vorlesen.

<a id="integration"></a>

## Integration

<a id="windows-integration"></a>

### Integration in Windows

FileSpacer lässt sich bei der Installation oder unter **Einstellungen > Integration** mit **Als Standard-Dateibrowser festlegen** als Standard-Dateimanager festlegen. Wenn FileSpacer der Standard-Dateimanager ist, bietet sein Kontextmenü für Ordner den Befehl **Im Windows-Datei-Explorer öffnen** an. Bleibt der Datei-Explorer der Standard-Dateimanager, bietet sein Kontextmenü **In FileSpacer öffnen** an.

<div id="customization"></div>

<a id="changing-the-interface"></a>

### Oberfläche anpassen

<div id="titelleistenmenü-anpassen"></div>
<div id="customize-the-title-bar-menu"></div>

Das **Titelleistenmenü** lässt sich unter **Einstellungen > Oberfläche > Oberflächenelemente** anpassen. Befehle werden durch Ziehen und Ablegen hinzugefügt und umgeordnet. Zum Entfernen einen Eintrag aus dem Menü herausziehen.

![Eine Aktion zum Titelleistenmenü hinzufügen und eine andere entfernen.](images/customize-title-menu.gif)

![Das Titelleistenmenü mit der Aktion Gesperrtes Fensterlayout wiederherstellen.](images/customized-title-menu.png)

Von Nilesoft Shell verwaltete Einträge werden in dessen Konfiguration geändert, da seine Regeln Vorrang vor denen von FileSpacer haben ([siehe Integration unten](#nilesoft-shell)).

<div id="verschieben-und-größenänderung"></div>
<div id="moving-and-resizing"></div>

**Mausgesten zum Verschieben und Ändern der Fenstergröße** lassen sich direkt im Dateiinhalt verwenden, auch durch Ziehen über einer Datei. Standardbelegung:

| Aktion | Geste |
| --- | --- |
| Verschieben | Alt + Ziehen mit der linken Maustaste |
| Größe ändern | Alt + Ziehen mit der rechten Maustaste |

![Fenster mit Alt und der linken Maustaste verschieben.](images/move-window.gif)

![Fenstergröße mit Alt und der rechten Maustaste ändern.](images/resize-window.gif)

Sind Dateien ausgewählt, bleibt die Auswahl erhalten. Esc bricht die Aktion ab. Die Belegung lässt sich unter **Einstellungen > Tastenkombinationen** anpassen. Die linke Maustaste erfordert Alt. Allein verwendet wirkt die rechte Maustaste nur beim Ziehen vom Ordnerhintergrund aus; ein Rechtsklick ohne Ziehen öffnet weiterhin das Menü. Die mittlere kann allein verwendet werden.

<a id="automation"></a>

### Automatisierung

In den Ordnerfenstern von FileSpacer können Sie direkt mit Ihrem KI-Assistenten zusammenarbeiten. Sie zeigen ihm, mit welchen Dateien er arbeiten soll. Er kann Ihnen die Dateien zeigen, die er in Ihrem Auftrag gefunden, erstellt oder geändert hat.

**Sie zeigen Ihrem Assistenten die Dateien**

Wählen Sie in FileSpacer Dateien aus und bitten Sie Ihren Assistenten beispielsweise, sie zu vergleichen, zusammenzufassen oder umzubenennen.

- „Vergleiche die beiden ausgewählten Rechnungen.“
- „Fasse die ausgewählten Artikel in meinem Forschungsordner zusammen.“
- „Benenne die ausgewählten Dateien nach dem Aufnahmedatum des jeweiligen Fotos um.“

**Ihr Assistent zeigt Ihnen die Dateien**

Umgekehrt kann Ihnen Ihr Assistent seine Ergebnisse direkt in FileSpacer zeigen.

- „Suche die Bedienungsanleitung für die Kaffeemaschine und wähle sie in FileSpacer aus.“
- „Wähle in diesem Ordner die Dokumente aus, die sich mit der Energiewende befassen.“
- „Zeige mir in FileSpacer die Dateien, die du gerade geändert hast.“

Anschließend können Sie die Dateien prüfen, die Auswahl ändern und allein oder mit Ihrem Assistenten weiterarbeiten.

**Was macht der FileSpacer-Skill?**

Zum Suchen, Analysieren und Ändern von Dateien nutzt Ihr Assistent seine eigenen Werkzeuge. Der Skill erklärt ihm lediglich, wie er FileSpacer über die Standardschnittstellen von Windows bedient.

Laden Sie den Skill unter **Einstellungen > Integration** (oder [direkt von der Website](https://raw.githubusercontent.com/LeBenco/FileSpacer/main/examples/automation/filespacer.zip)) herunter und installieren Sie ihn im kompatiblen Assistenten Ihrer Wahl. [Installation und Berechtigungen](../en/automation.md#skill-setup).

<div class="fs-warning" role="note">
<strong>Datenschutz und Berechtigungen</strong>
<p>FileSpacer enthält keine KI und sendet keine Daten an KI-Dienste. Die Installation des Skills erteilt Ihrem Assistenten keine zusätzlichen Zugriffsrechte auf Ihren Computer oder Ihre Dateien.</p>
<p>Wenn Sie einen externen Assistenten verwenden, prüfen Sie, welche Daten er an wen übermittelt. <a href="#privacy">Mehr zum Datenschutz</a>.</p>
</div>

**Automatisierung mit Skripten**

Sie können FileSpacer auch ohne KI-Assistenten mit eigenen Skripten automatisieren, etwa mit PowerShell. Dazu stehen Ihnen Standardschnittstellen von Windows wie UI Automation und die COM-Schnittstellen der Windows-Shell zur Verfügung. Das [Beispielskript](../../examples/automation/SpacerDemo.ps1) zeigt, wie Sie beide zusammen verwenden.

[Technische Anleitung (Englisch)](../en/automation.md)

<a id="powertoys"></a>

### PowerToys

[PowerToys](https://learn.microsoft.com/de-de/windows/powertoys/) ist eine Sammlung von Microsoft-Werkzeugen zum Erweitern und Anpassen von Windows.

<div id="powertoys-peek"></div>

**Peek** zeigt eine Dateivorschau. In FileSpacer öffnet **Vorschau mit der Leertaste** unter **Einstellungen > Integration** die Vorschau mit der Leertaste. Peek muss in PowerToys aktiviert sein. Mindestversion: 0.96 bzw. 0.102 für Mehrfachauswahl.

<div id="powertoys-grab-and-move"></div>

**Grab And Move** verschiebt Fenster und ändert ihre Größe direkt aus dem Fensterinhalt. Bei gleichen Tastenkombinationen hat es Vorrang vor den entsprechenden FileSpacer-Gesten. Für FileSpacer-Gesten `FileSpacer.exe` in Grab And Move ausschließen oder das Werkzeug abschalten.

<div id="suche-und-verlauf"></div>
<div id="search-and-history"></div>

<a id="everything"></a>

### Everything

[Everything](https://www.voidtools.com/) findet Dateien und Ordner schnell anhand ihres Namens. FileSpacer kann es über das Suchfeld eines Ordners starten. Die Integration wird unter **Einstellungen > Integration** aktiviert, mit automatischer Erkennung oder manueller Auswahl einer portablen Version.

**In Everything suchen** startet [die Suche](https://www.voidtools.com/support/everything/searching/) im Ordner und seinen Unterordnern oder mit **Überall** in allen [indizierten Dateien](https://www.voidtools.com/support/everything/indexes/). Die Ergebnisse öffnen sich in Everything. Für virtuelle Ordner Überall wählen. Ein erfolgreicher Start leert das Suchfeld und entfernt den lokalen Filter von FileSpacer.

![Eine Suchanfrage in FileSpacer und daneben die passenden Ergebnisse in Everything.](images/everything-search.png)

<a id="nilesoft-shell"></a>

### Nilesoft Shell

[Nilesoft Shell](https://nilesoft.org/) ist eine Windows-Erweiterung zum Anpassen von Aussehen und Befehlen der Kontextmenüs. Bei Verwendung kann sie auch die Menüs von FileSpacer verwalten.

FileSpacer stellt das Titelleistenmenü zusammen. Danach wendet Nilesoft Shell seine Regeln an, die Vorrang haben. Die [Konfigurationsreferenz](nilesoft-shell.md) beschreibt die Darstellung und den Zugriff auf FileSpacer-Aktionen.

Öffnen sich Menüs verzögert, lässt sich diese Verzögerung mit der Nilesoft-Shell-Einstellung `showdelay` global oder nur für FileSpacer aufheben ([Konfiguration](nilesoft-shell.md#menu-opening-delay)).

Für das Dropdownmenü der Titelleiste sowie **…** und **Ansicht** werden [Ecken ohne Abrundung](nilesoft-shell.md#recommended-menu-appearance) empfohlen.

**Navigationsmenü**

| Standardecken | Empfohlene eckige Menüs |
| --- | --- |
| <img src="images/nilesoft-navigation-default.png" alt="Navigationsmenü der Titelleiste mit den standardmäßig abgerundeten Ecken des Modern-Themes." width="320"> | <img src="images/nilesoft-navigation-adapted.png" alt="Dasselbe Navigationsmenü mit den empfohlenen eckigen Menürändern." width="320"> |

**Hauptmenü**

| Standardecken | Empfohlene eckige Menüs |
| --- | --- |
| <img src="images/nilesoft-main-menu-default.png" alt="Hauptmenü mit den standardmäßig abgerundeten Ecken des Modern-Themes." width="320"> | <img src="images/nilesoft-main-menu-adapted.png" alt="Dasselbe Hauptmenü mit den empfohlenen eckigen Menürändern." width="320"> |

<a id="updates-and-troubleshooting"></a>

## Updates und Fehlerbehebung

<div id="einstellungen-und-updates"></div>
<div id="settings-and-updates"></div>

**Einstellungen > Info** bietet die Suche nach Updates und wöchentliche Prüfungen, die standardmäßig ausgeschaltet sind. Download und Installation erfordern eine Bestätigung.

<div id="lokale-daten"></div>
<div id="local-data"></div>

Auf derselben Seite schließt **Wartung > Alle Ordnerzustände zurücksetzen** die Fenster und löscht deren Anordnungen, Verlauf und Sperren. Dateien und allgemeine Einstellungen bleiben erhalten.

Das Zurücksetzen der Einstellungen und die erweiterte Fehlerbehebung beschreibt die [technische Notiz](../en/README.md#local-data) auf Englisch.

<a id="privacy"></a>

## Datenschutz

FileSpacer enthält weder Telemetrie noch Nutzungsverfolgung oder Werbung. Absturzberichte werden nie automatisch versendet. Ihre Weitergabe ist freiwillig und kann Dateipfade oder Speicherinhalte offenlegen.

**Künstliche Intelligenz und Automatisierung**

FileSpacer enthält keine KI und sendet keine Daten an KI-Dienste.

Die [Automatisierungsfunktionen](#automation) von FileSpacer nutzen Standardschnittstellen von Windows, die auch von Hilfstechnologien verwendet werden. Sie benötigen keine Verbindung zu einem KI-Dienst.

**Die Installation von FileSpacer oder des Skills erteilt den KI-Assistenten auf Ihrem Computer keine zusätzlichen Berechtigungen.** Der Skill enthält nur Anweisungen für den Assistenten, Metadaten und eine Lizenz. Er enthält keinen ausführbaren Code und ändert keine Windows-Berechtigungen.

Ein Assistent muss bereits über die erforderlichen Werkzeuge und Berechtigungen verfügen, um Ihren Desktop zu bedienen oder auf Ihre Dateien zuzugreifen.

Wenn Sie einen Assistenten oder ein anderes externes Werkzeug verwenden, prüfen Sie, welche Daten es an Dritte weitergeben kann. Auch Dateinamen, Pfade, Auswahlen und Suchbegriffe können unabhängig vom Dateiinhalt vertraulich sein.

**Updates**

Updates kontaktieren GitHub. Dabei werden IP-Adresse und Anwendungsversion übermittelt, aber keine Dateipfade oder Ordnerzustände.

**Download von Symboldateien**

Um den Umgang mit großen Ordnern (ab etwa tausend Elementen) zu beschleunigen, lädt FileSpacer Symboldateien von Microsoft herunter. Dabei werden IP-Adresse und Version der betreffenden Windows-Komponenten übermittelt, aber keine Dateipfade oder Ordnerzustände. Eine Benachrichtigung meldet jeden Download; er lässt sich unter **Einstellungen > Dateien** deaktivieren.

**Netzlaufwerke**

Anmeldedaten für Netzlaufwerke werden direkt von Windows verwaltet. FileSpacer liest oder speichert sie nicht.

**Everything**

Eine Everything-Suche übergibt die Suchanfrage und bei einer auf einen Ordner begrenzten Suche dessen Pfad an die lokale Everything-Anwendung.
