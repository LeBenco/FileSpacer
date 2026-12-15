<a id="using-filespacer"></a>

# FileSpacer gebruiken

FileSpacer onthoudt de positie en het uiterlijk van elk venster bij het opnieuw openen. Mappen keren terug naar hun vertrouwde plek, zoals voorwerpen op een bureau. Daarnaast zijn er instelbare sneltoetsen, snelle acties en een rustige, aanpasbare interface.

<a id="window-navigation-and-layout"></a>

## Navigatie en vensterindeling

<div id="navigeren-tussen-vensters"></div>
<div id="window-navigation"></div>
<div id="vensterplaatsing"></div>
<div id="window-placement"></div>
<div id="vensters-beheren"></div>
<div id="managing-windows"></div>

**Elke map heeft een eigen venster.** Is de map al open, dan brengt FileSpacer dat venster naar de voorgrond. Positie, afmetingen, weergave, pictogramindeling en schuifpositie worden onthouden, ook na verplaatsen of hernoemen van de map. Vensters zonder opgeslagen positie worden zo geplaatst dat ze zo min mogelijk overlappen (optie onder **Instellingen > Vensters**).

<div id="een-opgeslagen-indeling-vergrendelen"></div>
<div id="locking-a-saved-layout"></div>

**De huidige positie, afmetingen en weergave van een map kunnen worden vergrendeld om ze bij elke opening terug te krijgen.** Latere wijzigingen zijn tijdelijk. Pictogramposities worden nog steeds opgeslagen. De **vergrendelde indeling kan worden hersteld** zonder het venster te sluiten.

**Vensterstatus ontgrendelen** behoudt de huidige indeling en maakt het weer mogelijk wijzigingen op te slaan.

Vergrendeling wordt ingeschakeld onder **Instellingen > Vensters**. Daar kan ook de weergave van het slot links in de titelbalk worden aangepast en klikken op het pictogram worden ingeschakeld om de vensterstatus te vergrendelen of ontgrendelen. De opdracht kan ook [aan het titelbalkmenu worden toegevoegd](#customize-the-title-bar-menu). Uitschakelen wist alle vergrendelingen en verbergt het pictogram.

<img src="images/locked-title.png" alt="Detail van de maptitel met het slotje." width="280">

Een map of bovenliggende map openen sluit standaard het bronvenster. **Ctrl ingedrukt houden bij het openen** doet het omgekeerde, ongeacht de manier van openen. Dit gedrag is instelbaar onder **Instellingen > Vensters**. Meerdere geselecteerde mappen openen houdt het bronvenster open.

Het menu naast de titel wisselt tussen geopende mappen en sluit bovenliggende vensters. **Ctrl+Shift+T** opent de laatst gesloten map opnieuw met haar indeling en selectie. De Jump List op de taakbalk biedt ook recent gesloten mappen en mappen die in Snelle toegang zijn vastgemaakt.

<div id="mapgroepen"></div>

| Sneltoets | Actie |
| --- | --- |
| Ctrl+N | De in Instellingen gekozen startmap openen of het bestaande venster activeren; het bronvenster blijft open. |
| Ctrl+W | Het venster sluiten, ook vanuit het adres- of zoekveld. |
| Backspace | De bovenliggende map openen volgens de instelling voor het openhouden van het bronvenster. |
| Ctrl+Backspace | De bovenliggende map openen of activeren met de omgekeerde instelling voor het openhouden van het bronvenster. |
| F4, Ctrl+L of Alt+D | Het adres selecteren. |
| F3, Ctrl+E of Ctrl+F | Het zoekveld activeren. |
| F5 of Ctrl+R | De map vernieuwen, ook tijdens het typen in het adres- of zoekveld. |

In de velden voor adres, zoeken en bestandsnamen behouden Backspace en Ctrl+Backspace hun tekstbewerkingsfunctie. Tekstbestanden kunnen nog steeds via het contextmenu **Nieuw** worden gemaakt.

<div id="folder-groups"></div>

**Mapgroep opslaan / oproepen** in het titelmenu opent meerdere mappen samen met hun opgeslagen indelingen.

<div id="drag-and-browse"></div>

**Bladeren tijdens het slepen.** Tijdens het slepen vanuit een FileSpacer-venster met de linkermuisknop een map even aanwijzen om deze tijdelijk te openen, zonder het bronvenster te sluiten. Zo zijn submappen te doorlopen of eerdere vensters weer te bereiken. Daarna neerzetten op de achtergrond of op een mappictogram. Neerzetten op een pictogram kan zonder te wachten tot de map opent. **Ctrl** dwingt kopiëren af, **Shift** verplaatsen. **Esc** annuleert.

Vensters die al open waren, blijven open. Van de tijdens het slepen geopende vensters blijft standaard alleen de bestemming open. Na het openen van een submap teruggaan en in de bovenliggende map neerzetten houdt die map open en sluit de submap. Onder **Instellingen > Vensters** is de wachttijd in te stellen (standaard één seconde). **Doelmap openhouden na het neerzetten** uitschakelen sluit alle vensters die tijdens het slepen zijn geopend.

![Tijdens het slepen een submap openen en teruggaan om het bestand in de bovenliggende map neer te zetten.](images/drag-and-browse.gif)

<a id="folder-contents-and-display"></a>

## Weergave van de mapinhoud

FileSpacer breidt de aanpassing van Windows-mappictogrammen uit naar netwerkmappen. In een serverweergave zoals `\\server` gebruikt een gedeelde map het pictogram dat in `desktop.ini` is opgegeven met `IconResource` of met `IconFile` en `IconIndex`. Zie [de Microsoft-documentatie over het aanpassen van mappictogrammen](https://learn.microsoft.com/en-us/windows/win32/shell/how-to-customize-folders-with-desktop-ini).

<div id="weergave-en-indeling"></div>

**Ctrl+muiswiel** doorloopt de pictogramgroottes en weergaven. Het zoomgebaar van het touchpad gebruikt dezelfde actie als Windows het doorgeeft. **Ctrl+Shift+1 tot 8** kiest achtereenvolgens extra grote, grote, middelgrote en kleine pictogrammen, lijst, details, tegels en inhoud. De weergave wordt voor de map onthouden; de vergrendeling van de opgeslagen toestand blijft zoals gebruikelijk werken.

<div id="view-and-layout"></div>
<div id="pictogramindeling"></div>
<div id="icon-layout"></div>

Kies onder **Beeld > Plaatsing** hoe pictogrammen worden geplaatst:

- **Automatisch** plaatst pictogrammen zonder tussenruimten bij elkaar.
- **Op raster** laat u rasterposities kiezen en tussenruimten openlaten.
- **Vrij** laat u pictogrammen overal plaatsen, zoals op het Windows-bureaublad.

Deze opties zijn beschikbaar bij alle pictogramgroottes. **Lijst**, **Details** en **Inhoud** behouden hun geordende indeling.

**Pictogrammen opnieuw uitlijnen** lijnt de huidige indeling eenmalig uit op het Windows-raster, zonder de plaatsingsmodus te wijzigen of tussenruimten op te vullen.

Houd in de modus **Vrij** tijdens het slepen **S** ingedrukt totdat u de muisknop loslaat om alleen de gesleepte pictogrammen op het raster uit te lijnen. De andere blijven staan. Als u **S** vóór het neerzetten loslaat, blijft de plaatsing vrij. In de pictogramweergave toont een grijs kader de doelpositie.

**Horizontale pictogramafstand** en **Verticale pictogramafstand** in **Beeld** stellen de afstand tussen pictogrammen in, afzonderlijk voor elke map. Dit werkt bij alle pictogramgroottes, maar niet in **Lijst**, **Details**, **Tegels** of **Inhoud**. Schakel de opdrachten in via **Instellingen > Bestanden**, met **Afstand per map instellen**. Bij **Vrij** blijven al geplaatste pictogrammen op hun plek.

Sleep de schuifregelaar om de afstand aan te passen. **100%** is de gebruikelijke Windows-afstand. In de instellingen kunnen de pictogrammen ook al tijdens het slepen worden verplaatst en kan de afstand voor alle mappen worden hersteld.

<div id="details-columns"></div>

In de weergave **Details** kunnen de kolommen automatisch de volledige vensterbreedte vullen. Sta dit toe onder **Instellingen > Bestanden** en schakel het daarna voor elke map afzonderlijk in of uit via het menu **Beeld**.

![Detailskolommen over de volledige vensterbreedte en daarna de kolom Naam breder maken.](images/details-columns.gif)

**Continu bijwerken** is ook mogelijk via de instellingen en kan het wijzigen van de grootte minder vloeiend maken. Uit voorzorg wordt inschakelen bij meer dan enkele tientallen bestanden afgeraden.

<div id="weergaveopties"></div>
<div id="view-options"></div>

Standaard staan mappen vóór bestanden, zoals in Bestandenverkenner. **Mappen en bestanden samen sorteren** onder **Instellingen > Bestanden** sorteert ze samen, zoals op [macOS](https://support.apple.com/en-au/guide/mac-help/mchlp1745/27/mac/27) en [Linux](https://www.gnu.org/s/coreutils/manual/html_node/Sorting-the-output.html). Dit geldt voor Details, Lijst en automatisch gerangschikte pictogrammen. Virtuele mappen en archieven behouden de Windows-volgorde.

![Bestanden en mappen in dezelfde alfabetische volgorde.](images/mixed-sorting.png)

In dezelfde instellingen maakt **Volledige naam van geselecteerd bestand tonen** de hele naam leesbaar in de pictogramweergave, ook als die erg lang is. Dit geldt wanneer één bestand is geselecteerd.

![Een lange geselecteerde bestandsnaam volledig zichtbaar in de pictogramweergave.](images/selected-name.png)

<div id="selectie-en-activering"></div>
<div id="selection-and-activation"></div>

Klikken op de achtergrond van een inactief venster wist standaard de selectie, zoals in Bestandenverkenner. **Selectie behouden bij klikken op een inactief venster** onder **Instellingen > Vensters** activeert het venster zonder de selectie te verliezen.

<a id="accessibility"></a>

## Toegankelijkheid

Als de werkbalk zichtbaar is, drukt u op **Ctrl+L** om het adres te selecteren of op **Ctrl+F** om naar het zoekvak te gaan.

Druk op **Ctrl+Shift+1** voor extra grote pictogrammen. In de pictogramweergave kunt u ook [de volledige naam van een geselecteerd bestand weergeven](#view-options).

Een compatibele schermlezer kan de naam van het geselecteerde bestand en het pad van de map in de adresbalk voorlezen.

<a id="integration"></a>

## Integratie

<div id="windows-integratie"></div>

<a id="windows-integration"></a>

### Integratie met Windows

FileSpacer kan tijdens de installatie of onder **Instellingen > Integratie** met **Instellen als standaardbestandsbeheerder** als standaardbestandsbeheerder worden ingesteld. Als FileSpacer de standaardbestandsbeheerder is, biedt het contextmenu voor mappen in FileSpacer de optie **Openen in Windows Bestandenverkenner**. Blijft Windows Bestandenverkenner de standaardbestandsbeheerder, dan biedt het contextmenu van Bestandenverkenner de optie **Openen in FileSpacer**.

<div id="customization"></div>

<a id="changing-the-interface"></a>

### De interface aanpassen

<div id="het-titelbalkmenu-aanpassen"></div>
<div id="customize-the-title-bar-menu"></div>

Het **titelbalkmenu** is aanpasbaar onder **Instellingen > Interface > Interface-elementen**. Opdrachten kunnen door slepen worden toegevoegd en verplaatst. Een item uit het menu slepen verwijdert het.

![Een actie aan het titelbalkmenu toevoegen en een andere verwijderen.](images/customize-title-menu.gif)

![Het aangepaste titelbalkmenu met Vergrendelde indeling herstellen.](images/customized-title-menu.png)

Items die Nilesoft Shell beheert, worden in zijn configuratie aangepast omdat zijn regels voorrang hebben op die van FileSpacer ([zie de integratie hieronder](#nilesoft-shell)).

<div id="verplaatsen-en-formaat-wijzigen"></div>
<div id="moving-and-resizing"></div>

**Muisgebaren om vensters te verplaatsen of het formaat te wijzigen** zijn instelbaar en werken rechtstreeks vanuit de inhoud, ook door over een bestand te slepen. Standaard:

| Actie | Gebaar |
| --- | --- |
| Verplaatsen | Alt + slepen met de linkermuisknop |
| Formaat wijzigen | Alt + slepen met de rechtermuisknop |

![Een venster verplaatsen met Alt en slepen met de linkermuisknop.](images/move-window.gif)

![Het vensterformaat wijzigen met Alt en slepen met de rechtermuisknop.](images/resize-window.gif)

Als er bestanden zijn geselecteerd, blijft de selectie behouden. Escape annuleert de actie. Aanpassen kan onder **Instellingen > Sneltoetsen**. De linkermuisknop vereist Alt. Los gebruikt werkt de rechtermuisknop alleen bij slepen vanaf de mapachtergrond; rechtsklikken zonder slepen opent nog steeds het menu. De middelste knop werkt ook zonder Alt.

<a id="automation"></a>

### Automatisering

In de mapvensters van FileSpacer kunt u rechtstreeks met uw AI-assistent samenwerken. U wijst de bestanden aan waarmee de assistent aan de slag moet. De assistent kan u laten zien welke bestanden op uw verzoek zijn gevonden, gemaakt of gewijzigd.

**U wijst bestanden aan voor uw assistent**

Selecteer bestanden in FileSpacer en vraag uw assistent bijvoorbeeld om ze te vergelijken, samen te vatten of een andere naam te geven.

- ‘Vergelijk de twee facturen die ik heb geselecteerd.’
- ‘Vat de geselecteerde artikelen in mijn onderzoeksmap samen.’
- ‘Geef de geselecteerde bestanden een naam op basis van de opnamedatum van elke foto.’

**Uw assistent toont u de bestanden**

Omgekeerd kan uw assistent de resultaten direct in FileSpacer laten zien.

- ‘Zoek de handleiding van het koffiezetapparaat en selecteer die in FileSpacer.’
- ‘Selecteer de documenten in deze map die over de energietransitie gaan.’
- ‘Laat me in FileSpacer zien welke bestanden je net hebt gewijzigd.’

Daarna kunt u de bestanden bekijken, de selectie aanpassen en zelfstandig of samen met uw assistent verder werken.

**Wat doet de FileSpacer-skill?**

Uw assistent gebruikt eigen hulpmiddelen om bestanden te zoeken, te analyseren en te wijzigen. De skill legt alleen uit hoe de assistent FileSpacer via de standaardinterfaces van Windows kan bedienen.

Download de skill via **Instellingen > Integratie** (of [rechtstreeks van de website](https://raw.githubusercontent.com/LeBenco/FileSpacer/main/examples/automation/filespacer.zip)) en installeer deze in de compatibele assistent van uw keuze. [Installatie en machtigingen](../en/automation.md#skill-setup).

<div class="fs-warning" role="note">
<strong>Privacy en machtigingen</strong>
<p>FileSpacer heeft geen ingebouwde AI en stuurt geen gegevens naar AI-diensten. Door de skill te installeren geeft u uw assistent geen extra toegangsrechten tot uw computer of bestanden.</p>
<p>Gebruikt u een externe assistent, controleer dan welke gegevens deze verstuurt en naar wie. <a href="#privacy">Meer over privacy</a>.</p>
</div>

**Automatisering met scripts**

U kunt FileSpacer ook zonder AI-assistent automatiseren door zelf scripts te schrijven, bijvoorbeeld in PowerShell. Hiervoor kunt u standaardinterfaces van Windows gebruiken, zoals UI Automation en de COM-interfaces van de Windows-shell. Het [voorbeeldscript](../../examples/automation/SpacerDemo.ps1) laat zien hoe u beide combineert.

[Technische handleiding (Engels)](../en/automation.md)

<a id="powertoys"></a>

### PowerToys

[PowerToys](https://learn.microsoft.com/nl-nl/windows/powertoys/) is een verzameling Microsoft-hulpprogramma’s om Windows uit te breiden en aan te passen.

<div id="powertoys-peek"></div>

**Peek** toont een bestandsvoorbeeld. In FileSpacer opent **Voorbeeld met spatiebalk** onder **Instellingen > Integratie** dit met de spatiebalk. Peek moet in PowerToys zijn ingeschakeld. Minimumversie: 0.96, of 0.102 voor meervoudige selectie.

<div id="powertoys-grab-and-move"></div>

**Grab And Move** verplaatst vensters en wijzigt hun formaat vanuit de inhoud. Met dezelfde sneltoetsen heeft het voorrang op de overeenkomstige FileSpacer-gebaren. Om ze te behouden, `FileSpacer.exe` uitsluiten in Grab And Move of het hulpmiddel uitschakelen.

<div id="zoeken-en-geschiedenis"></div>
<div id="search-and-history"></div>

<a id="everything"></a>

### Everything

[Everything](https://www.voidtools.com/) is een zoekprogramma dat bestanden en mappen snel op naam vindt. FileSpacer kan het starten vanuit het zoekveld van een map. De integratie wordt ingeschakeld onder **Instellingen > Integratie**, met automatische detectie of een handmatig gekozen draagbare versie.

**Zoeken in Everything** voert [de zoekopdracht](https://www.voidtools.com/support/everything/searching/) uit in de map en submappen, of met **Overal** in alle [geïndexeerde bestanden](https://www.voidtools.com/support/everything/indexes/). Resultaten openen in Everything. Voor virtuele mappen Overal kiezen. Na geslaagd starten worden het zoekveld en lokale filter van FileSpacer gewist.

![Een zoekopdracht in FileSpacer met de bijbehorende Everything-resultaten ernaast.](images/everything-search.png)

<a id="nilesoft-shell"></a>

### Nilesoft Shell

[Nilesoft Shell](https://nilesoft.org/) is een Windows-uitbreiding om het uiterlijk en de opdrachten van contextmenu’s aan te passen. Bij gebruik kan het ook de menu’s van FileSpacer beheren.

FileSpacer stelt het titelbalkmenu samen. Daarna past Nilesoft Shell zijn regels toe, die voorrang hebben. De [configuratiereferentie](nilesoft-shell.md) beschrijft de vormgeving en toegang tot FileSpacer-acties.

Als menu’s met vertraging openen, kan de Nilesoft Shell-instelling `showdelay` die vertraging opheffen, voor alle toepassingen of alleen voor FileSpacer ([configuratie](nilesoft-shell.md#menu-opening-delay)).

[Rechte hoeken](nilesoft-shell.md#recommended-menu-appearance) worden aanbevolen voor het titelbalkmenu en de menu’s **…** en **Beeld**.

**Navigatiemenu**

| Standaardhoeken | Aanbevolen rechte hoeken |
| --- | --- |
| <img src="images/nilesoft-navigation-default.png" alt="Navigatiemenu met standaard afgeronde hoeken." width="320"> | <img src="images/nilesoft-navigation-adapted.png" alt="Hetzelfde menu met rechte hoeken." width="320"> |

**Hoofdmenu**

| Standaardhoeken | Aanbevolen rechte hoeken |
| --- | --- |
| <img src="images/nilesoft-main-menu-default.png" alt="Hoofdmenu met standaard afgeronde hoeken." width="320"> | <img src="images/nilesoft-main-menu-adapted.png" alt="Hetzelfde menu met rechte hoeken." width="320"> |

<a id="updates-and-troubleshooting"></a>

## Updates en probleemoplossing

<div id="instellingen-en-updates"></div>
<div id="settings-and-updates"></div>

**Instellingen > Info** biedt updatecontroles en optionele wekelijkse controles, die standaard uitstaan. Downloaden en installeren vereisen bevestiging.

<div id="lokale-gegevens"></div>
<div id="local-data"></div>

Op dezelfde pagina sluit **Onderhoud > Alle mapstatussen opnieuw instellen** de vensters en wist hun indelingen, geschiedenis en vergrendelingen. Bestanden en algemene voorkeuren blijven behouden.

Het herstellen van voorkeuren en geavanceerde probleemoplossing staan in de [technische notitie](../en/README.md#local-data), in het Engels.

<a id="privacy"></a>

## Privacy

FileSpacer bevat geen telemetrie, gebruiksregistratie of advertenties. Crashrapporten worden nooit automatisch verstuurd. Delen is vrijwillig en kan bestandspaden of delen van het geheugen onthullen.

**Kunstmatige intelligentie en automatisering**

FileSpacer heeft geen ingebouwde AI en stuurt geen gegevens naar AI-diensten.

De [automatiseringsfuncties](#automation) van FileSpacer maken gebruik van de standaardinterfaces van Windows, waaronder die voor toegankelijkheidssoftware. Hiervoor is geen verbinding met een AI-dienst nodig.

**De installatie van FileSpacer of de bijbehorende skill geeft AI-assistenten op uw computer geen extra machtigingen.** De skill bevat alleen instructies voor de assistent, metagegevens en een licentie. De skill bevat geen uitvoerbare code en wijzigt geen Windows-machtigingen.

Een assistent moet al over de juiste hulpmiddelen en machtigingen beschikken om uw bureaublad te bedienen of uw bestanden te openen.

Controleer bij een assistent of ander extern hulpmiddel welke gegevens het met derden kan delen. Ook bestandsnamen, paden, selecties en zoektermen kunnen gevoelig zijn, ongeacht de inhoud van de documenten.

**Updates**

Updates maken verbinding met GitHub, dat het IP-adres en de toepassingsversie ontvangt, maar geen bestandspaden of mapstatus.

**Symboolbestanden downloaden**

Om grote mappen (vanaf ongeveer duizend items) sneller te verwerken downloadt FileSpacer symboolbestanden van Microsoft, dat het IP-adres en de versie van de betrokken Windows-onderdelen ontvangt, maar geen bestandspaden of mapstatus. Een melding meldt elke download; die kan worden uitgeschakeld onder **Instellingen > Bestanden**.

**Netwerkstations**

Windows beheert de aanmeldgegevens voor netwerkstations rechtstreeks. FileSpacer leest of bewaart deze niet.

**Everything**

Een Everything-zoekopdracht geeft de zoektekst en, bij een zoekopdracht binnen een map, het pad door aan de lokale Everything-toepassing.
