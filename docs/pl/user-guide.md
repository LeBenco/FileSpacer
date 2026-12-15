<a id="using-filespacer"></a>

# Korzystanie z FileSpacer

FileSpacer zapamiętuje położenie i wygląd każdego okna między kolejnymi otwarciami. Foldery wracają na swoje miejsca i łatwo je rozpoznać, podobnie jak przedmioty ułożone na biurku. Program oferuje też konfigurowalne skróty, szybkie działania i przejrzysty interfejs, który można dostosować.

<a id="window-navigation-and-layout"></a>

## Nawigacja i rozmieszczenie okien

<div id="nawigacja-między-oknami"></div>
<div id="window-navigation"></div>
<div id="rozmieszczanie-okien"></div>
<div id="window-placement"></div>
<div id="zarządzanie-oknami"></div>
<div id="managing-windows"></div>

**Każdy folder ma własne okno.** Jeśli jest już otwarty, FileSpacer przenosi jego okno na pierwszy plan. Położenie, rozmiar, widok, układ ikon i pozycja przewijania są zapamiętywane nawet po przeniesieniu folderu lub zmianie jego nazwy. Okna bez zapisanego położenia są rozmieszczane tak, aby ograniczyć nakładanie się (opcja w **Ustawienia > Okna**).

<div id="blokowanie-zapisanego-układu"></div>
<div id="locking-a-saved-layout"></div>

**Można zablokować bieżące położenie, rozmiar i widok folderu, aby przywracać je przy każdym otwarciu.** Późniejsze zmiany są tymczasowe. Pozycje ikon nadal są zapisywane. Można **przywrócić zablokowany układ** bez zamykania okna.

**Odblokuj stan okna** zachowuje bieżący układ i ponownie umożliwia zapisywanie zmian.

Blokowanie włącza się w **Ustawienia > Okna**. Można tam również dostosować wyświetlanie kłódki po lewej stronie paska tytułu i włączyć blokowanie lub odblokowywanie stanu okna kliknięciem tej ikony. Polecenie można też [dodać do menu paska tytułu](#customize-the-title-bar-menu). Wyłączenie funkcji usuwa wszystkie blokady i ukrywa ikonę.

<img src="images/locked-title.png" alt="Zbliżenie tytułu folderu z oznaczeniem kłódki." width="280">

Otwarcie folderu lub folderu nadrzędnego domyślnie zamyka okno źródłowe. **Przytrzymanie Ctrl podczas otwierania** działa odwrotnie, niezależnie od sposobu otwierania. Zachowanie można ustawić w **Ustawienia > Okna**. Otwarcie kilku zaznaczonych folderów pozostawia okno źródłowe otwarte.

Menu obok tytułu pozwala przełączać otwarte foldery i zamykać okna nadrzędne. **Ctrl+Shift+T** otwiera ostatnio zamknięty folder z jego układem i zaznaczeniem. Lista szybkiego dostępu na pasku zadań zawiera też ostatnio zamknięte foldery i foldery przypięte do Szybkiego dostępu.

<div id="grupy-folderów"></div>

| Skrót | Działanie |
| --- | --- |
| Ctrl+N | Otworzyć folder początkowy wybrany w ustawieniach lub uaktywnić jego istniejące okno, pozostawiając okno źródłowe otwarte. |
| Ctrl+W | Zamknąć okno, także z pola adresu lub wyszukiwania. |
| Backspace | Otworzyć folder nadrzędny zgodnie z ustawieniem zachowania okna źródłowego. |
| Ctrl+Backspace | Otworzyć lub uaktywnić folder nadrzędny, odwracając ustawienie pozostawiania okna źródłowego otwartego. |
| F4, Ctrl+L lub Alt+D | Zaznaczyć adres. |
| F3, Ctrl+E lub Ctrl+F | Przenieść fokus do wyszukiwania. |
| F5 lub Ctrl+R | Odświeżyć folder, także podczas pisania w polu adresu lub wyszukiwania. |

W polach adresu, wyszukiwania i zmiany nazwy Backspace oraz Ctrl+Backspace zachowują funkcję edycji tekstu. Pliki tekstowe nadal można tworzyć z menu kontekstowego **Nowy**.

<div id="folder-groups"></div>

**Zapisz / przywołaj grupę folderów** w menu tytułu pozwala otworzyć kilka folderów razem z ich zapisanymi układami.

<div id="drag-and-browse"></div>

**Przeglądanie podczas przeciągania.** Podczas przeciągania z okna FileSpacer lewym przyciskiem myszy zatrzymanie wskaźnika nad folderem otwiera go tymczasowo, bez zamykania okna źródłowego. Można przechodzić do podfolderów lub wracać do wcześniejszych okien, a następnie upuścić plik na tle okna albo na ikonie folderu. Upuszczenie na ikonie nie wymaga czekania na otwarcie folderu. **Ctrl** wymusza kopiowanie, **Shift** przenoszenie, a **Esc** anuluje.

Okna otwarte przed rozpoczęciem przeciągania pozostają otwarte. Spośród okien otwartych podczas przeciągania domyślnie pozostaje tylko okno docelowe. Wejście do podfolderu i powrót w celu upuszczenia pliku w folderze nadrzędnym pozostawia go otwartym i zamyka podfolder. W **Ustawienia > Okna** można wybrać opóźnienie (domyślnie jedna sekunda) lub wyłączyć **Po upuszczeniu pozostaw otwarty folder docelowy**, aby zamykać wszystkie okna otwarte podczas przeciągania.

![Otwarcie podfolderu podczas przeciągania i powrót do folderu nadrzędnego w celu upuszczenia pliku.](images/drag-and-browse.gif)

<a id="folder-contents-and-display"></a>

## Wyświetlanie zawartości folderów

FileSpacer rozszerza mechanizm dostosowywania ikon folderów systemu Windows na udziały sieciowe. W widoku serwera, na przykład `\\serwer`, udział ma ikonę określoną w pliku `desktop.ini` za pomocą `IconResource` lub pary `IconFile` i `IconIndex`. Zobacz [dokumentację Microsoft dotyczącą dostosowywania ikon folderów](https://learn.microsoft.com/en-us/windows/win32/shell/how-to-customize-folders-with-desktop-ini).

<div id="widok-i-układ"></div>

**Ctrl+kółko myszy** przełącza rozmiary ikon i tryby widoku. Gest powiększania na płytce dotykowej wykonuje tę samą czynność, jeśli Windows go przekazuje. **Ctrl+Shift+1–8** wybiera kolejno bardzo duże, duże, średnie i małe ikony, listę, szczegóły, kafelki oraz zawartość. Wybrany tryb jest zapamiętywany dla folderu; blokada zapisanego stanu działa jak dotychczas.

<div id="view-and-layout"></div>
<div id="układ-ikon"></div>
<div id="icon-layout"></div>

W menu **Widok > Rozmieszczenie** można wybrać sposób rozmieszczania ikon:

- **Automatyczne** układa ikony bez przerw.
- **Na siatce** pozwala wybierać pozycje na siatce i pozostawiać wolne miejsca.
- **Dowolne** pozwala umieszczać ikony w dowolnym miejscu, jak na pulpicie Windows.

Opcje te są dostępne dla wszystkich rozmiarów ikon. Widoki **Lista**, **Szczegóły** i **Zawartość** zachowują swój uporządkowany układ.

**Wyrównaj ikony ponownie** jednorazowo dopasowuje bieżący układ do siatki Windows, bez zmiany trybu rozmieszczenia ani wypełniania wolnych miejsc.

W trybie **Dowolne** należy przytrzymać **S** podczas przeciągania aż do zwolnienia przycisku myszy, aby wyrównać do siatki tylko przeciągane ikony. Pozostałe nie zmieniają położenia. Zwolnienie **S** przed upuszczeniem zachowuje swobodne pozycjonowanie. W widoku ikon szara ramka wskazuje docelową pozycję.

Polecenia **Poziomy odstęp między ikonami** i **Pionowy odstęp między ikonami** w menu **Widok** pozwalają dostosować odstępy między ikonami, niezależnie dla każdego folderu. Działają przy wszystkich rozmiarach ikon, ale nie w widokach **Lista**, **Szczegóły**, **Kafelki** ani **Zawartość**. Włącza je opcja **Zezwalaj na zmianę odstępów dla każdego folderu** w **Ustawienia > Pliki**. Tryb **Dowolne** zachowuje pozycje już rozmieszczonych ikon.

Przeciągnięcie suwaka zmienia odstęp. **100%** odpowiada standardowemu odstępowi systemu Windows. W ustawieniach można też włączyć przesuwanie ikon podczas przeciągania suwaka i przywrócić odstępy we wszystkich folderach.

<div id="details-columns"></div>

W widoku **Szczegóły** kolumny mogą automatycznie wypełniać całą szerokość okna. Można na to zezwolić w **Ustawienia > Pliki**, a następnie włączać lub wyłączać tę opcję osobno dla każdego folderu w menu **Widok**.

![Wypełnienie szerokości okna kolumnami widoku Szczegóły, a następnie poszerzenie kolumny Nazwa.](images/details-columns.gif)

**Odświeżanie na bieżąco**, dostępne także w ustawieniach, może zmniejszyć płynność zmiany rozmiaru. Dla ostrożności nie zaleca się włączania go przy więcej niż kilkudziesięciu plikach.

<div id="opcje-widoku"></div>
<div id="view-options"></div>

Domyślnie foldery są zgrupowane przed plikami, jak w Eksploratorze plików. **Sortuj foldery i pliki razem** w **Ustawienia > Pliki** sortuje je razem, jak w [macOS](https://support.apple.com/en-au/guide/mac-help/mchlp1745/27/mac/27) i [Linuksie](https://www.gnu.org/s/coreutils/manual/html_node/Sorting-the-output.html). Dotyczy to widoków Szczegóły, Lista i automatycznie rozmieszczanych ikon. Foldery wirtualne i archiwa zachowują kolejność systemu Windows.

![Pliki i foldery we wspólnej kolejności alfabetycznej.](images/mixed-sorting.png)

W tych samych ustawieniach **Pokaż pełną nazwę zaznaczonego pliku** pozwala odczytać całą nazwę w widoku ikon, nawet bardzo długą. Dotyczy to pojedynczego zaznaczonego pliku.

![Długa nazwa zaznaczonego pliku wyświetlona w całości w widoku ikon.](images/selected-name.png)

<div id="zaznaczenie-i-aktywacja"></div>
<div id="selection-and-activation"></div>

Domyślnie kliknięcie tła nieaktywnego okna usuwa jego zaznaczenie, jak w Eksploratorze plików. **Zachowaj zaznaczenie po kliknięciu nieaktywnego okna** w **Ustawienia > Okna** pozwala je aktywować bez utraty zaznaczenia.

<a id="accessibility"></a>

## Ułatwienia dostępu

Gdy pasek narzędzi jest widoczny, naciśnij **Ctrl+L**, aby zaznaczyć adres, lub **Ctrl+F**, aby przejść do pola wyszukiwania.

Naciśnij **Ctrl+Shift+1**, aby wyświetlić bardzo duże ikony. W widoku ikon możesz też [wyświetlić pełną nazwę zaznaczonego pliku](#view-options).

Zgodny czytnik ekranu może odczytać nazwę zaznaczonego pliku i ścieżkę folderu z paska adresu.

<a id="integration"></a>

## Integracja

<div id="integracja-z-windows"></div>

<a id="windows-integration"></a>

### Integracja z systemem Windows

FileSpacer można ustawić jako domyślny menedżer plików podczas instalacji lub w **Ustawienia > Integracja**, wybierając **Ustaw jako domyślny menedżer**. Gdy FileSpacer jest domyślnym menedżerem plików, w jego menu kontekstowym folderów dostępne jest polecenie **Otwórz w Eksploratorze plików Windows**. Jeśli domyślnym menedżerem pozostaje Eksplorator plików Windows, jego menu zawiera polecenie **Otwórz w FileSpacer**.

<div id="customization"></div>

<a id="changing-the-interface"></a>

### Dostosowywanie interfejsu

<div id="dostosowanie-menu-paska-tytułu"></div>
<div id="customize-the-title-bar-menu"></div>

**Menu paska tytułu** można dostosować w **Ustawienia > Interfejs > Elementy interfejsu**. Polecenia dodaje się i przestawia przez przeciąganie. Przeciągnięcie wpisu poza menu usuwa go.

![Dodawanie działania do menu paska tytułu i usuwanie innego.](images/customize-title-menu.gif)

![Dostosowane menu paska tytułu z dodanym przywracaniem zablokowanego układu.](images/customized-title-menu.png)

Wpisy obsługiwane przez Nilesoft Shell zmienia się w jego konfiguracji, ponieważ jego reguły mają pierwszeństwo przed regułami FileSpacer ([zobacz integrację poniżej](#nilesoft-shell)).

<div id="przenoszenie-i-zmiana-rozmiaru"></div>
<div id="moving-and-resizing"></div>

Można skonfigurować **gesty myszy do przenoszenia i zmiany rozmiaru okna** bezpośrednio z jego zawartości, również przeciągając po pliku. Domyślnie:

| Działanie | Gest |
| --- | --- |
| Przenoszenie | Alt + przeciągnięcie lewym przyciskiem |
| Zmiana rozmiaru | Alt + przeciągnięcie prawym przyciskiem |

![Przenoszenie okna z Alt i przeciągnięciem lewym przyciskiem.](images/move-window.gif)

![Zmiana rozmiaru okna z Alt i przeciągnięciem prawym przyciskiem.](images/resize-window.gif)

Jeśli zaznaczono pliki, zaznaczenie zostaje zachowane. Esc anuluje działanie. Skróty ustawia się w **Ustawienia > Skróty**. Lewy przycisk wymaga Alt. Używany samodzielnie prawy przycisk działa tylko przy przeciąganiu z tła folderu; kliknięcie prawym przyciskiem bez przeciągania nadal otwiera menu. Środkowego można używać samodzielnie.

<a id="automation"></a>

### Automatyzacja

W programie FileSpacer możesz współpracować z asystentem AI bezpośrednio w oknach folderów. Ty wskazujesz pliki, nad którymi ma pracować, a asystent może pokazać Ci pliki znalezione, utworzone lub zmodyfikowane na Twoją prośbę.

**Wskazujesz pliki asystentowi**

Zaznacz pliki w programie FileSpacer i poproś asystenta na przykład o ich porównanie, streszczenie lub zmianę nazw.

- „Porównaj dwie zaznaczone przeze mnie faktury”.
- „Streść zaznaczone artykuły w moim folderze z materiałami badawczymi”.
- „Zmień nazwy zaznaczonych plików, używając daty wykonania każdego zdjęcia”.

**Asystent pokazuje Ci pliki**

Asystent może z kolei pokazać Ci wyniki swojej pracy bezpośrednio w programie FileSpacer.

- „Znajdź instrukcję obsługi ekspresu do kawy i zaznacz ją w programie FileSpacer”.
- „Zaznacz w tym folderze dokumenty dotyczące transformacji energetycznej”.
- „Pokaż mi w programie FileSpacer pliki, które przed chwilą zostały przez Ciebie zmienione”.

Możesz następnie przejrzeć pliki, zmienić zaznaczenie i kontynuować pracę samodzielnie lub z asystentem.

**Do czego służy skill FileSpacer?**

Do wyszukiwania, analizowania i modyfikowania plików asystent używa własnych narzędzi. Skill wyjaśnia jedynie, jak obsługiwać program FileSpacer przez standardowe interfejsy systemu Windows.

Pobierz skill w sekcji **Ustawienia > Integracja** (lub [bezpośrednio z witryny](https://raw.githubusercontent.com/LeBenco/FileSpacer/main/examples/automation/filespacer.zip)) i zainstaluj go w wybranym zgodnym asystencie. [Instalacja i uprawnienia](../en/automation.md#skill-setup).

<div class="fs-warning" role="note">
<strong>Prywatność i uprawnienia</strong>
<p>FileSpacer nie ma wbudowanej sztucznej inteligencji i nie wysyła danych do usług AI. Instalacja skilla nie przyznaje asystentowi dodatkowych uprawnień dostępu do komputera ani plików.</p>
<p>Jeśli korzystasz z zewnętrznego asystenta, sprawdź, jakie dane wysyła i do kogo. <a href="#privacy">Więcej o prywatności</a>.</p>
</div>

**Automatyzacja za pomocą skryptów**

Program FileSpacer możesz też automatyzować bez asystenta AI, pisząc własne skrypty, na przykład w PowerShell. Służą do tego standardowe interfejsy systemu Windows, w tym UI Automation i interfejsy COM powłoki Windows. [Przykładowy skrypt](../../examples/automation/SpacerDemo.ps1) pokazuje, jak z nich korzystać łącznie.

[Przewodnik techniczny (po angielsku)](../en/automation.md)

<a id="powertoys"></a>

### PowerToys

[PowerToys](https://learn.microsoft.com/pl-pl/windows/powertoys/) to zestaw narzędzi Microsoft do rozszerzania i dostosowywania systemu Windows.

<div id="powertoys-peek"></div>

**Peek** wyświetla podgląd plików. W FileSpacer opcja **Podgląd klawiszem Spacja** w **Ustawienia > Integracja** otwiera go klawiszem Spacja. Peek musi być włączony w PowerToys. Minimalna wersja: 0.96 lub 0.102 dla wielu zaznaczonych elementów.

<div id="powertoys-grab-and-move"></div>

**Grab And Move** przenosi okna i zmienia ich rozmiar z obszaru zawartości. Przy tych samych skrótach ma pierwszeństwo przed odpowiednimi gestami FileSpacer. Aby je zachować, wykluczyć `FileSpacer.exe` w Grab And Move lub wyłączyć narzędzie.

<div id="wyszukiwanie-i-historia"></div>
<div id="search-and-history"></div>

<a id="everything"></a>

### Everything

[Everything](https://www.voidtools.com/) to narzędzie do szybkiego wyszukiwania plików i folderów po nazwie. FileSpacer pozwala uruchamiać je z pola wyszukiwania folderu. Integrację włącza się w **Ustawienia > Integracja**, z automatycznym wykrywaniem lub wyborem wersji przenośnej.

**Wyszukaj w Everything** uruchamia [wyszukiwanie](https://www.voidtools.com/support/everything/searching/) w folderze i podfolderach lub we wszystkich [zindeksowanych plikach](https://www.voidtools.com/support/everything/indexes/) po wybraniu **Wszędzie**. Wyniki otwierają się w Everything. Dla folderów wirtualnych wybrać Wszędzie. Udane uruchomienie czyści pole i lokalny filtr FileSpacer.

![Zapytanie w FileSpacer i odpowiadające mu wyniki Everything obok.](images/everything-search.png)

<a id="nilesoft-shell"></a>

### Nilesoft Shell

[Nilesoft Shell](https://nilesoft.org/) to rozszerzenie systemu Windows do zmiany wyglądu i poleceń menu kontekstowych. Jeśli jest używane, może też obsługiwać menu FileSpacer.

FileSpacer tworzy menu paska tytułu, a następnie Nilesoft Shell stosuje własne reguły, które mają pierwszeństwo. [Dokumentacja konfiguracji](nilesoft-shell.md) opisuje wygląd i dostęp do działań FileSpacer.

Jeśli menu otwierają się z opóźnieniem, ustawienie `showdelay` w Nilesoft Shell pozwala je usunąć dla wszystkich aplikacji lub tylko dla FileSpacer ([konfiguracja](nilesoft-shell.md#menu-opening-delay)).

Dla menu paska tytułu oraz menu **…** i **Widok** zalecane są [prostokątne narożniki](nilesoft-shell.md#recommended-menu-appearance).

**Menu nawigacji**

| Domyślne narożniki | Zalecane prostokątne narożniki |
| --- | --- |
| <img src="images/nilesoft-navigation-default.png" alt="Menu nawigacji z domyślnymi zaokrąglonymi narożnikami." width="320"> | <img src="images/nilesoft-navigation-adapted.png" alt="To samo menu z prostokątnymi narożnikami." width="320"> |

**Menu główne**

| Domyślne narożniki | Zalecane prostokątne narożniki |
| --- | --- |
| <img src="images/nilesoft-main-menu-default.png" alt="Menu główne z domyślnymi zaokrąglonymi narożnikami." width="320"> | <img src="images/nilesoft-main-menu-adapted.png" alt="To samo menu z prostokątnymi narożnikami." width="320"> |

<a id="updates-and-troubleshooting"></a>

## Aktualizacje i rozwiązywanie problemów

<div id="ustawienia-i-aktualizacje"></div>
<div id="settings-and-updates"></div>

**Ustawienia > Informacje** pozwala sprawdzać aktualizacje i włączyć cotygodniowe sprawdzanie, domyślnie wyłączone. Pobieranie i instalacja wymagają potwierdzenia.

<div id="dane-lokalne"></div>
<div id="local-data"></div>

Na tej samej stronie **Konserwacja > Zresetuj stan wszystkich folderów** zamyka okna i usuwa ich układy, historię oraz blokady. Pliki i ustawienia ogólne pozostają zachowane.

Resetowanie ustawień i zaawansowane rozwiązywanie problemów opisano w [notatce technicznej](../en/README.md#local-data) po angielsku.

<a id="privacy"></a>

## Prywatność

FileSpacer nie zawiera telemetrii, śledzenia użycia ani reklam. Raporty awarii nigdy nie są wysyłane automatycznie. Ich udostępnienie jest dobrowolne i może ujawnić ścieżki plików lub fragmenty pamięci.

**Sztuczna inteligencja i automatyzacja**

FileSpacer nie ma wbudowanej sztucznej inteligencji i nie wysyła danych do usług AI.

[Funkcje automatyzacji](#automation) programu FileSpacer korzystają ze standardowych interfejsów systemu Windows, w tym z interfejsów używanych przez technologie pomocnicze. Nie wymagają połączenia z usługą AI.

**Instalacja programu FileSpacer lub jego skilla nie przyznaje dodatkowych uprawnień asystentom AI na komputerze.** Skill zawiera wyłącznie instrukcje dla asystenta, metadane i licencję. Nie zawiera kodu wykonywalnego ani nie zmienia uprawnień w systemie Windows.

Asystent musi już dysponować narzędziami i uprawnieniami potrzebnymi do obsługi pulpitu lub dostępu do plików.

Jeśli korzystasz z asystenta lub innego zewnętrznego narzędzia, sprawdź, jakie dane może przekazywać innym podmiotom. Nazwy plików, ścieżki, zaznaczenia i wyszukiwane hasła mogą ujawniać poufne informacje niezależnie od treści dokumentów.

**Aktualizacje**

Aktualizacje łączą się z GitHubem, który otrzymuje adres IP i wersję aplikacji, ale nie ścieżki plików ani stan folderów.

**Pobieranie plików symboli**

Aby przyspieszyć obsługę dużych folderów (od około tysiąca elementów), FileSpacer pobiera pliki symboli od Microsoftu, który otrzymuje adres IP i wersję odpowiednich składników systemu Windows, ale nie ścieżki plików ani stan folderów. O każdym pobraniu informuje powiadomienie; pobieranie można wyłączyć w **Ustawienia > Pliki**.

**Dyski sieciowe**

Poświadczeniami dysków sieciowych zarządza bezpośrednio Windows. FileSpacer ich nie odczytuje ani nie zapisuje.

**Everything**

Wyszukiwanie Everything przekazuje zapytanie i, jeśli jest ograniczone do folderu, jego ścieżkę do lokalnej aplikacji Everything.
