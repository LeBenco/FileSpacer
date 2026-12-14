<p align="center">
    <img height="200" alt="FileSpacer" src="../../src/res/FileSpacer.svg" />
</p>


<a id="filespacer"></a>

# FileSpacer — Χωρικός διαχειριστής αρχείων για τα Windows

[![Λήψη](https://img.shields.io/github/v/release/LeBenco/FileSpacer?label=%CE%9B%CE%AE%CF%88%CE%B7&color=blue)](https://github.com/LeBenco/FileSpacer/releases/latest) &emsp;
[![Windows 10+](https://img.shields.io/badge/Windows%2010%2B-0078D6?logo=data:image/svg%2Bxml;base64,PHN2ZyB4bWxucz0iaHR0cDovL3d3dy53My5vcmcvMjAwMC9zdmciIHZpZXdCb3g9IjAgMCAyNCAyNCI+PHBhdGggZmlsbD0iI2ZmZiIgZD0iTTAgMGgxMXYxMUgwem0xMyAwaDExdjExSDEzem0tMTMgMTNoMTF2MTFIMHptMTMgMGgxMXYxMUgxM3oiLz48L3N2Zz4=)](#system--languages)
[![τηλεμετρία: καμία](https://img.shields.io/badge/%CF%84%CE%B7%CE%BB%CE%B5%CE%BC%CE%B5%CF%84%CF%81%CE%AF%CE%B1-%CE%BA%CE%B1%CE%BC%CE%AF%CE%B1-2ea44f)](#privacy)
[![Άδεια: GPL v3](https://img.shields.io/badge/%CE%86%CE%B4%CE%B5%CE%B9%CE%B1-GPLv3-blue.svg)](#license-and-credits)

Το FileSpacer είναι ένας διαχειριστής αρχείων για τα Windows που βασίζεται στο [χωρικό μοντέλο](https://en.wikipedia.org/wiki/Spatial_file_manager): κάθε φάκελος έχει ένα μοναδικό παράθυρο που θυμάται τη θέση και το μέγεθός του, τις ρυθμίσεις προβολής και τις θέσεις των εικονιδίων. Έτσι δημιουργούνται [σταθερά οπτικά σημεία αναφοράς](https://www.csse.canterbury.ac.nz/~andy/papers/transforms.pdf), ώστε η [χωρική μνήμη](https://www.microsoft.com/en-us/research/wp-content/uploads/1998/01/p153-robertson.pdf) να σας βοηθά να αναγνωρίζετε γνώριμους φακέλους με μια ματιά. Σε έναν διαχειριστή αρχείων που βασίζεται στην πλοήγηση, το ίδιο παράθυρο εμφανίζει διαδοχικά διαφορετικούς φακέλους: η θέση και οι διαστάσεις του δεν αρκούν για να προσδιορίσετε τον ανοιχτό φάκελο, οπότε πρέπει να κοιτάξετε το περιεχόμενό του για να προσανατολιστείτε. Διατηρώντας ξεχωριστά σημεία αναφοράς για κάθε φάκελο, η χωρική προσέγγιση μπορεί να μειώσει τη νοητική προσπάθεια που χρειάζεται για να βρείτε τον δρόμο σας ανάμεσα στα αρχεία σας. Οι καρτέλες δεν είναι συμβατές με το χωρικό μοντέλο και δεν θα προστεθούν ποτέ.

<img src="images/spatial-windows.png" alt="Τρία παράθυρα φακέλων χωρίς επικάλυψη, με διαφορετικό μέγεθος, προβολή και μεγέθυνση, με ένα σε ελεύθερη διάταξη εικονιδίων." width="560">

Το FileSpacer δίνει προτεραιότητα σε μια ελαφριά και απλή εμπειρία χρήσης. Για να περιορίσει τη συσσώρευση παραθύρων, ένα γνωστό μειονέκτημα του χωρικού μοντέλου, το FileSpacer κλείνει από προεπιλογή το παράθυρο προέλευσης όταν ανοίγετε έναν φάκελο. Κρατήστε πατημένο το Ctrl κατά το άνοιγμα για να το διατηρήσετε ανοιχτό όταν θέλετε να εργαστείτε με πολλούς φακέλους ταυτόχρονα. Το FileSpacer διατηρεί μια σκόπιμα λιτή διεπαφή, σε αντίθεση με ορισμένα παραφορτωμένα περιβάλλοντα που αφήνουν ίσα ίσα χώρο ανάμεσα στα κουμπιά για να διακρίνετε ένα αρχείο.

Το FileSpacer χρησιμοποιεί τις δυνατότητες προσβασιμότητας των Windows και δεν διαθέτει ενσωματωμένη τεχνητή νοημοσύνη. Για να [αυτοματοποιήσετε ορισμένες εργασίες](#integration), μπορείτε να επιλέξετε και να ρυθμίσετε εσείς έναν συμβατό πράκτορα τεχνητής νοημοσύνης.

<a id="system--languages"></a>**Σύστημα και γλώσσες:** Windows 10 ή νεότερη έκδοση, x64. Διατίθεται σε δέκα γλώσσες: αγγλικά, γαλλικά, γερμανικά, ιταλικά, ισπανικά, πορτογαλικά (Πορτογαλία), ελληνικά, πολωνικά, ολλανδικά και ουκρανικά.

<a id="privacy"></a>**Απόρρητο:** **Χωρίς τηλεμετρία, παρακολούθηση χρήσης ή διαφημίσεις.** Οι έλεγχοι ενημερώσεων επικοινωνούν με το GitHub. Οι εβδομαδιαίοι είναι προαιρετικοί και απενεργοποιημένοι από προεπιλογή. Η λήψη και η εγκατάσταση απαιτούν επιβεβαίωση. Αρχεία συμβόλων που επιταχύνουν τον χειρισμό μεγάλων φακέλων λαμβάνονται από τη Microsoft· αυτό είναι προαιρετικό και ενεργοποιημένο από προεπιλογή. [Προστασία προσωπικών δεδομένων](user-guide.md#privacy).

**Εγκατάσταση:**

- **Χειροκίνητη εγκατάσταση:** λήψη και εκτέλεση του <a href="https://github.com/LeBenco/FileSpacer/releases/download/v1.7.4/FileSpacer-1.7.4-install.exe" id="last-release-url">προγράμματος εγκατάστασης της τελευταίας έκδοσης</a>.
- **WinGet:** `winget install --id Benco.FileSpacer --exact`
- **Chocolatey** (τερματικό με δικαιώματα διαχειριστή): `choco install filespacer -y`

Τα πακέτα WinGet αναμένουν έγκριση στον κατάλογο.

<a id="features"></a>

## Δυνατότητες

- **Ένα παράθυρο για κάθε φάκελο**. Η θέση, το μέγεθος, η λειτουργία προβολής και οι θέσεις των εικονιδίων [αποθηκεύονται](user-guide.md#window-navigation). Τα εικονίδια μπορούν να τοποθετηθούν ελεύθερα ή να ευθυγραμμιστούν στο [κλασικό πλέγμα](user-guide.md#icon-layout).
- **Διάταξη παραθύρων**. Το άνοιγμα ενός άλλου φακέλου κλείνει από προεπιλογή το παράθυρο προέλευσης. Τα παράθυρα χωρίς αποθηκευμένη θέση τοποθετούνται έτσι ώστε να [περιορίζεται η επικάλυψη](user-guide.md#window-placement).
- **Διαχείριση παραθύρων**. Μετακίνηση ή αλλαγή μεγέθους παραθύρων με [χειρονομίες του ποντικιού](user-guide.md#moving-and-resizing). Αποθήκευση και επαναφορά [ομάδων φακέλων](user-guide.md#folder-groups). [Κλείδωμα της διάταξης των παραθύρων](user-guide.md#locking-a-saved-layout).

**Τεκμηρίωση:**

[![Docs](https://img.shields.io/badge/Docs-%CE%9F%CE%B4%CE%B7%CE%B3%CF%8C%CF%82%20%CF%87%CF%81%CE%AE%CF%83%CE%B7%CF%82-blue)](user-guide.md)
[![Docs](https://img.shields.io/badge/Docs-%CE%99%CF%83%CF%84%CE%BF%CF%81%CE%B9%CE%BA%CF%8C%20%CE%B5%CE%BA%CE%B4%CF%8C%CF%83%CE%B5%CF%89%CE%BD-orange)](CHANGELOG.md)

<a id="integration"></a>

## Ενσωμάτωση

Χάρη στη διαλειτουργικότητά του με τα Windows, μπορείτε να χρησιμοποιήσετε ένα εργαλείο προσβασιμότητας για να διαβάσετε το περιεχόμενο του πεδίου αναζήτησης όταν αυτό είναι ορατό. Μπορείτε επίσης να [αυτοματοποιήσετε την επιλογή αρχείων](user-guide.md#automation) με μια δέσμη ενεργειών ή να ρυθμίσετε έναν συμβατό πράκτορα τεχνητής νοημοσύνης ώστε να βρίσκει και να επιλέγει αρχεία όταν του το ζητάτε, χωρίς να αναλύει την εικόνα της οθόνης.

Το FileSpacer μπορεί να οριστεί ως προεπιλεγμένος διαχειριστής αρχείων κατά την εγκατάσταση ή αργότερα από τις ρυθμίσεις. Τα αρχεία ανοίγουν με τη συνηθισμένη εφαρμογή των Windows. Οι φάκελοι δικτύου ακολουθούν τη λειτουργία των Windows. [Ενσωμάτωση στα Windows](user-guide.md#windows-integration).

Με το **Everything** μπορούν να ξεκινήσουν σύνθετες αναζητήσεις από το πεδίο του FileSpacer, στον τρέχοντα φάκελο και τους υποφακέλους του ή σε όλα τα αρχεία του ευρετηρίου. Τα αποτελέσματα ανοίγουν στο Everything. [Ενσωμάτωση και χρήση](user-guide.md#everything).

Με το **Nilesoft Shell**, τα μενού του FileSpacer μπορούν να χρησιμοποιούν τα θέματά του και προσαρμοσμένες εντολές. Συνιστάται προσαρμογή της διαμόρφωσης για ομοιόμορφη εμφάνιση. [Ενσωμάτωση και διαμόρφωση](user-guide.md#nilesoft-shell).

<a id="build"></a>

## Μεταγλώττιση

[![Publish FileSpacer](https://github.com/LeBenco/FileSpacer/actions/workflows/release.yml/badge.svg)](https://github.com/LeBenco/FileSpacer/actions/workflows/release.yml)

Η μεταγλώττιση χρησιμοποιεί MSVC/NMAKE, Visual Studio 2022 Build Tools με ATL και ένα Windows SDK, Inkscape και ImageMagick. Για το πρόγραμμα εγκατάστασης απαιτείται το NSIS. Το SQLite περιλαμβάνεται. Δείτε τον [οδηγό μεταγλώττισης](../en/build.md).

Οι δοκιμές παλινδρόμησης συνδυάζουν σενάρια PowerShell με βοηθητικά εργαλεία C++ και C# για εσωτερικούς ελέγχους και πραγματικές δοκιμές του περιβάλλοντος των Windows και του Shell. Η [ροή εργασίας παλινδρόμησης του GitHub Actions](https://github.com/LeBenco/FileSpacer/actions/workflows/regression.yml) εκτελεί αυτή τη σουίτα της εφαρμογής κατόπιν αιτήματος και αυτόματα πριν από μια δημοσίευση. Οι ίδιες περιπτώσεις εκτελούνται με το `tests.cmd` σε τοπική επιφάνεια εργασίας Windows ή σε ρυθμισμένη εικονική μηχανή Hyper-V. Ο [οδηγός δοκιμών](../en/tests/regression/README.md) εξηγεί την επιλογή περιπτώσεων, τις προϋποθέσεις και τα αποτελέσματα.

<a id="license-and-credits"></a>

## Άδεια χρήσης και συντελεστές

<a id="copyright-and-license"></a>

### Πνευματικά δικαιώματα και άδεια χρήσης
Το FileSpacer διανέμεται με την άδεια <img align="absbottom" src="https://img.shields.io/badge/%CE%86%CE%B4%CE%B5%CE%B9%CE%B1-GPLv3-blue.svg" alt="Άδεια: GPL v3">.<br>
Copyright © 2026 Benco για τις τροποποιήσεις του FileSpacer. Η πλήρης άδεια βρίσκεται στο [LICENSE](../../LICENSE) στον πηγαίο κώδικα ή στο `LICENSE.txt` στον φάκελο εγκατάστασης. Το FileSpacer παρέχεται χωρίς εγγύηση. Η αναδιανομή και η τροποποίηση επιτρέπονται σύμφωνα με αυτή την άδεια.

<a id="fork-and-upstream-credits"></a>

### Προέλευση του έργου και συντελεστές
Το FileSpacer αποτελεί διακλάδωση του [ChromaFiler](https://github.com/vanjac/chromafiler), που δημιούργησε ο J. van’t Hoog (vanjac). Ευχαριστούμε θερμά τον vanjac για αυτή τη βάση! Αρχικός κώδικας του ChromaFiler © 2023 J. van’t Hoog.

<a id="third-party-notices"></a>

### Σημειώσεις για στοιχεία τρίτων
Δείτε τις [σημειώσεις για στοιχεία τρίτων](THIRD_PARTY_NOTICES.md) και την [πολιτική απορρήτου](privacy-policy.md).
