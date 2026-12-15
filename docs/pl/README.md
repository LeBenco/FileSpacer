<p align="center">
    <img height="200" alt="FileSpacer" src="../../src/res/FileSpacer.svg" />
</p>

<a id="filespacer"></a>

# FileSpacer — Przestrzenny menedżer plików dla Windows

[![Pobierz](https://img.shields.io/github/v/release/LeBenco/FileSpacer?label=Pobierz&color=blue)](https://github.com/LeBenco/FileSpacer/releases/latest) &emsp;
[![Windows 10+](https://img.shields.io/badge/Windows%2010%2B-0078D6?logo=data:image/svg%2Bxml;base64,PHN2ZyB4bWxucz0iaHR0cDovL3d3dy53My5vcmcvMjAwMC9zdmciIHZpZXdCb3g9IjAgMCAyNCAyNCI+PHBhdGggZmlsbD0iI2ZmZiIgZD0iTTAgMGgxMXYxMUgwem0xMyAwaDExdjExSDEzem0tMTMgMTNoMTF2MTFIMHptMTMgMGgxMXYxMUgxM3oiLz48L3N2Zz4=)](#system--languages)
[![Bez telemetrii](https://img.shields.io/badge/telemetria-brak-2ea44f)](#privacy)
[![Licencja: GPL v3](https://img.shields.io/badge/Licencja-GPLv3-blue.svg)](#license-and-credits)

FileSpacer to menedżer plików dla Windows oparty na [paradygmacie przestrzennym](https://en.wikipedia.org/wiki/Spatial_file_manager): każdy folder ma jedno okno zapamiętujące położenie, rozmiar, ustawienia widoku i rozmieszczenie ikon. Zapewnia to [stałe punkty orientacyjne](https://www.csse.canterbury.ac.nz/~andy/papers/transforms.pdf), dzięki którym [pamięć przestrzenna](https://www.microsoft.com/en-us/research/wp-content/uploads/1998/01/p153-robertson.pdf) pomaga natychmiast rozpoznawać znane foldery. W nawigacyjnym menedżerze to samo okno kolejno wyświetla różne foldery: samo położenie i rozmiar nie identyfikują folderu, więc trzeba spojrzeć na zawartość. Stałe punkty odniesienia dla każdego folderu mogą ograniczyć obciążenie poznawcze podczas poruszania się po plikach. Karty są niezgodne z modelem przestrzennym i nigdy nie zostaną dodane.

<img src="images/spatial-windows.png" alt="Trzy nienakładające się okna folderów o różnych rozmiarach, widokach i wielkościach ikon, w tym ze swobodnym układem." width="560">

FileSpacer stawia na lekkość i przejrzystość. Aby ograniczyć gromadzenie okien, znaną wadę modelu przestrzennego, domyślnie zamyka okno źródłowe przy otwieraniu folderu. Przytrzymaj Ctrl, aby je zachować i pracować z kilkoma folderami. Interfejs celowo pozostaje dyskretny — w odróżnieniu od tych, w których między przyciskami ledwo można dostrzec plik. Dzięki [funkcjom ułatwień dostępu systemu Windows](user-guide.md#accessibility) możesz też przeglądać pliki za pomocą NVDA lub Narratora.

Narzędzia do automatyzacji mogą sterować programem FileSpacer przez standardowe interfejsy systemu Windows. Jeśli korzystasz ze zgodnego asystenta AI, możesz wskazać mu pliki do pracy i poprosić o pokazanie wyników bezpośrednio w oknach folderów. W tym celu zainstaluj [skill FileSpacer](user-guide.md#automation), który wyjaśnia asystentowi, jak obsługiwać aplikację. FileSpacer nie ma wbudowanej sztucznej inteligencji i **nie przyznaje asystentowi żadnych dodatkowych uprawnień**.

<a id="system--languages"></a>**System i języki:** Windows 10 lub nowszy, x64. Dziesięć języków: angielski, francuski, niemiecki, włoski, hiszpański, portugalski (Portugalia), grecki, polski, niderlandzki i ukraiński.

<a id="privacy"></a>**Prywatność:** **Bez telemetrii, śledzenia użycia i reklam**. Sprawdzanie aktualizacji łączy się z GitHub. Cotygodniowe sprawdzanie jest opcjonalne i domyślnie wyłączone. Pobieranie i instalacja wymagają potwierdzenia. Pliki symboli, które przyspieszają obsługę dużych folderów, są pobierane od Microsoftu; jest to opcjonalne i domyślnie włączone. [Polityka prywatności](user-guide.md#privacy).

**Instalacja:**

- **Instalacja ręczna:** pobierz i uruchom <a href="https://github.com/LeBenco/FileSpacer/releases/download/v1.8.0/FileSpacer-1.8.0-install.exe" id="last-release-url">instalator najnowszej wersji</a>.
- **WinGet:** `winget install --id Benco.FileSpacer --exact`
- **Chocolatey** (terminal uruchomiony jako administrator): `choco install filespacer -y`

Pakiety WinGet oczekują na zatwierdzenie w katalogu.

<a id="features"></a>

## Funkcje

- **Jedno okno na folder**. Położenie, rozmiar, tryb widoku i pozycje ikon [są zapamiętywane](user-guide.md#window-navigation). Ikony można rozmieszczać dowolnie lub wyrównywać do [klasycznej siatki](user-guide.md#icon-layout).
- **Rozmieszczanie okien**. Otwarcie innego folderu domyślnie zamyka okno źródłowe. Okna bez zapisanego położenia są rozmieszczane tak, aby [ograniczyć ich nakładanie się](user-guide.md#window-placement).
- **Zarządzanie oknami**. Przenoszenie i zmiana rozmiaru okien za pomocą [gestów myszy](user-guide.md#moving-and-resizing). Zapisywanie i ponowne otwieranie [grup folderów](user-guide.md#folder-groups). [Blokowanie układu okien](user-guide.md#locking-a-saved-layout).
- **Przeglądanie podczas przeciągania**. [Przeglądanie folderów podczas przeciągania plików](user-guide.md#drag-and-browse).
- **[Ułatwienia dostępu](user-guide.md#accessibility)**. Poruszaj się za pomocą klawiatury, powiększaj ikony i czytaj długie nazwy.

**Dokumentacja:**

[![Dokumentacja](https://img.shields.io/badge/Docs-Instrukcja-blue)](user-guide.md)
[![Dokumentacja](https://img.shields.io/badge/Docs-Historia-orange)](CHANGELOG.md)

<a id="integration"></a>

## Integracja

FileSpacer można ustawić jako domyślny menedżer plików podczas instalacji lub później w ustawieniach. Pliki otwierają się w zwykłych aplikacjach Windows. Foldery sieciowe korzystają z obsługi Windows. [Integracja z Windows](user-guide.md#windows-integration).

W widoku Szczegóły **NVDA** i **Narrator systemu Windows** odczytują nazwę zaznaczonego pliku i jego pozycję na liście. Gdy naciśniesz **F2**, aby zmienić nazwę pliku, czytnik ekranu poinformuje, która część nazwy jest zaznaczona. Jeśli pasek narzędzi jest widoczny, naciśnij **Ctrl+L**, aby usłyszeć ścieżkę folderu.

**Everything** umożliwia zaawansowane wyszukiwanie z pola FileSpacer w bieżącym folderze i podfolderach lub we wszystkich indeksowanych plikach. Wyniki otwierają się w Everything. [Integracja i użycie](user-guide.md#everything).

**Nilesoft Shell** nadaje menu FileSpacer motywy i własne polecenia. Zaleca się dostosowanie konfiguracji dla spójnego wyglądu. [Integracja i konfiguracja](user-guide.md#nilesoft-shell).

<a id="file-automation"></a>Standardowe interfejsy systemu Windows pozwalają [sterować programem FileSpacer](user-guide.md#automation) za pomocą skryptu lub samodzielnie skonfigurowanego agenta AI bez analizowania obrazu na ekranie.

- Odnaleźć otwarty folder i wyświetlić listę widocznych w nim plików i podfolderów.
- Sprawdzić bieżące zaznaczenie lub zaznaczyć pliki na podstawie ich ścieżek.
- Odczytać tekst w polu wyszukiwania i filtrować zawartość folderu według nazwy, gdy pasek narzędzi jest widoczny.
- Otworzyć folder lub przywrócić jego zminimalizowane okno.
- Poprosić system Windows o przeniesienie okna na pierwszy plan.

<a id="build"></a>

## Kompilacja

[![Publikacja FileSpacer](https://github.com/LeBenco/FileSpacer/actions/workflows/release.yml/badge.svg)](https://github.com/LeBenco/FileSpacer/actions/workflows/release.yml)

Kompilacja wymaga MSVC/NMAKE, Visual Studio 2022 Build Tools z ATL i Windows SDK, Inkscape oraz ImageMagick. Instalator wymaga NSIS. SQLite jest dołączony. Zobacz [przewodnik kompilacji](build.md).

Testy regresji łączą scenariusze PowerShell z pomocnikami C++ i C# do kontroli wewnętrznych oraz rzeczywistych testów interfejsu i powłoki Windows. [Przepływ pracy regresji w GitHub Actions](https://github.com/LeBenco/FileSpacer/actions/workflows/regression.yml) uruchamia ten zestaw testów aplikacji na żądanie i automatycznie przed wydaniem. Te same przypadki można uruchomić przez `tests.cmd` na lokalnym pulpicie Windows lub w skonfigurowanej maszynie wirtualnej Hyper-V. [Przewodnik testów](tests/regression/README.md) opisuje wybór przypadków, wymagania i wyniki.

<a id="license-and-credits"></a>

## Licencja i podziękowania

<a id="copyright-and-license"></a>

### Prawa autorskie i licencja
FileSpacer jest udostępniany na licencji <img align="absbottom" src="https://img.shields.io/badge/License-GPLv3-blue.svg" alt="Licencja: GPL v3">.<br>
Copyright © 2026 Benco za modyfikacje FileSpacer. Pełny tekst licencji znajduje się w pliku [LICENSE](../../LICENSE) w źródłach lub `LICENSE.txt` w folderze instalacyjnym. FileSpacer jest dostarczany bez gwarancji. Redystrybucja i modyfikacje są dozwolone na warunkach tej licencji.

<a id="fork-and-upstream-credits"></a>

### Fork i podziękowania dla oryginalnego projektu
FileSpacer jest forkiem [ChromaFiler](https://github.com/vanjac/chromafiler) (oryginalny kod ChromaFiler © 2023 J. van't Hoog), którego autorem jest J. van't Hoog (vanjac). Dziękujemy vanjac za tę podstawę!

<a id="third-party-notices"></a>

### Informacje o składnikach innych firm
Zobacz [informacje o składnikach innych firm](THIRD_PARTY_NOTICES.md) oraz [politykę prywatności](privacy-policy.md).
