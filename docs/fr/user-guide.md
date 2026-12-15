<a id="using-filespacer"></a>

# Utiliser FileSpacer

FileSpacer mémorise la position et l’apparence de chaque fenêtre d’une ouverture à l’autre. Les dossiers retrouvent ainsi leur place et deviennent reconnaissables, à la manière d’objets disposés sur un bureau. Il propose aussi des raccourcis configurables, des actions rapides et une interface épurée et personnalisable.

<a id="window-navigation-and-layout"></a>

## Navigation et disposition des fenêtres

<div id="navigation-entre-les-fenêtres"></div>
<div id="window-navigation"></div>
<div id="placement-des-fenêtres"></div>
<div id="window-placement"></div>
<div id="gestion-des-fenêtres"></div>
<div id="managing-windows"></div>

**Chaque dossier possède sa propre fenêtre.** S’il est déjà ouvert, FileSpacer ramène sa fenêtre au premier plan. Position, taille, affichage, disposition des icônes et position de défilement sont mémorisés, même après déplacement ou renommage du dossier. Les fenêtres sans position mémorisée sont placées en limitant le chevauchement (option dans **Paramètres > Fenêtres**).

<div id="verrouillage-de-létat-enregistré"></div>
<div id="locking-a-saved-layout"></div>

**On peut verrouiller la position, la taille et l’affichage actuels d’un dossier pour les retrouver à chaque réouverture.** Les modifications faites ensuite restent temporaires. Les positions des icônes continuent de s’enregistrer. On peut par la suite **rétablir la disposition verrouillée** pour retrouver les réglages sauvegardés sans fermer la fenêtre.

**Déverrouiller l’état de la fenêtre** conserve sa disposition actuelle et permet d’enregistrer à nouveau les changements.

Le verrouillage s’active dans **Paramètres > Fenêtres**. On peut aussi y personnaliser l’affichage du cadenas à gauche de la barre de titre et activer le clic sur cette icône pour verrouiller ou déverrouiller l’état de la fenêtre. Cette commande peut aussi être [ajoutée au menu de la barre de titre](#customize-the-title-bar-menu). Désactiver la fonction supprime tous les verrouillages et masque le badge.

<img src="images/locked-title.png" alt="Gros plan du titre du dossier et de son badge de cadenas." width="280">

Ouvrir un dossier ou son parent ferme par défaut la fenêtre source. **Maintenir Ctrl pendant l’ouverture** fait l’inverse, quelle que soit la manière d’ouvrir. Ce comportement se règle dans **Paramètres > Fenêtres**. L’ouverture de plusieurs dossiers sélectionnés garde la fenêtre source ouverte.

Le menu à côté du titre permet de passer entre les dossiers ouverts et de fermer les fenêtres parentes. **Ctrl+Maj+T** rouvre le dernier dossier fermé avec sa disposition et sa sélection. La liste de raccourcis de la barre des tâches retrouve aussi les dossiers fermés récemment et ceux épinglés dans l’Accès rapide.

<div id="groupes-de-dossiers"></div>

| Raccourci | Action |
| --- | --- |
| Ctrl+N | Ouvrir le dossier de démarrage choisi dans les paramètres, ou réactiver sa fenêtre, en conservant la fenêtre source. |
| Ctrl+W | Fermer la fenêtre, y compris depuis l’adresse ou la recherche. |
| Retour arrière | Remonter au parent en respectant le réglage de conservation de la fenêtre source. |
| Ctrl+Retour arrière | Ouvrir ou réactiver le parent en inversant le réglage de conservation de la fenêtre source. |
| F4, Ctrl+L ou Alt+D | Sélectionner l’adresse. |
| F3, Ctrl+E ou Ctrl+F | Placer le curseur dans la recherche. |
| F5 ou Ctrl+R | Actualiser le dossier, y compris pendant la saisie dans l’adresse ou la recherche. |

Dans l’adresse, la recherche et le renommage d’un fichier, Retour arrière et Ctrl+Retour arrière conservent leur fonction d’édition. La création de fichier texte reste disponible dans le menu contextuel **Nouveau**.

<div id="folder-groups"></div>

**Enregistrer / rappeler un groupe de dossiers**, dans le menu du titre, permet de retrouver ensemble plusieurs dossiers avec leurs dispositions enregistrées.

<div id="drag-and-browse"></div>

**Glisser-parcourir.** Pendant un glisser-déposer depuis FileSpacer avec le bouton gauche, s’arrêter sur un dossier l’ouvre temporairement sans fermer la fenêtre de départ. Continuer vers ses sous-dossiers ou revenir à une fenêtre précédente, puis relâcher sur le fond ou sur une icône de dossier. Il n’est pas nécessaire d’attendre l’ouverture pour déposer sur une icône. **Ctrl** impose la copie, **Maj** le déplacement. **Échap** annule.

Les fenêtres déjà ouvertes restent ouvertes. Parmi celles ouvertes pendant le geste, seule la destination reste par défaut. Si l’on entre dans un sous-dossier puis revient déposer dans son parent, le parent reste et le sous-dossier se ferme. **Paramètres > Fenêtres** permet de choisir le délai de survol (une seconde par défaut), ou de désactiver **Garder le dossier d’arrivée ouvert après le dépôt** pour refermer toutes les fenêtres ouvertes pendant le geste.

![Parcours d’un sous-dossier pendant un glisser-déposer, puis retour dans son parent pour y déposer le fichier.](images/drag-and-browse.gif)

<a id="folder-contents-and-display"></a>

## Affichage du contenu des dossiers

FileSpacer étend la personnalisation Windows des icônes de dossiers aux partages réseau. Dans la vue d’un serveur, comme `\\serveur`, chaque partage affiche l’icône déclarée par `IconResource` ou par `IconFile` et `IconIndex` dans son fichier `desktop.ini`. Voir [la documentation Microsoft sur la personnalisation des icônes de dossiers](https://learn.microsoft.com/fr-fr/windows/win32/shell/how-to-customize-folders-with-desktop-ini).

<div id="affichage-et-disposition"></div>

**Ctrl+molette** parcourt les tailles d’icônes et les modes d’affichage. Le geste de zoom du pavé tactile utilise la même action lorsqu’il est transmis par Windows. **Ctrl+Maj+1 à 8** choisit directement, dans l’ordre : très grandes icônes, grandes icônes, icônes moyennes, petites icônes, liste, détails, mosaïques et contenu. Le mode choisi est mémorisé pour le dossier ; le verrouillage de l’état enregistré conserve ses règles habituelles.

<div id="view-and-layout"></div>
<div id="disposition-des-icônes"></div>
<div id="icon-layout"></div>

Dans **Affichage > Placement**, choisir comment disposer les icônes :

- **Automatique** range les icônes à la suite, sans espaces vides.
- **Sur la grille** permet de choisir leurs emplacements sur la grille et de laisser des espaces vides.
- **Libre** permet de les placer où on le souhaite, comme sur le Bureau Windows.

Ces choix sont disponibles avec toutes les tailles d’icônes. Les vues **Liste**, **Détails** et **Contenu** gardent leur disposition ordonnée.

**Réaligner les icônes** recale ponctuellement la disposition actuelle sur la grille Windows, sans changer le mode de placement ni combler les espaces vides.

En mode **Libre**, maintenir **S** pendant le déplacement et jusqu’au relâchement du bouton de la souris pour aligner uniquement les icônes déplacées sur la grille. Les autres restent en place. Relâcher **S** avant le dépôt conserve le placement libre. En vue Icônes, un cadre gris indique la destination.

Les commandes **Espacement horizontal des icônes** et **Espacement vertical des icônes** du menu **Affichage** règlent l’espacement entre les icônes, séparément pour chaque dossier. Elles s’appliquent à toutes les tailles d’icônes, mais pas aux vues **Liste**, **Détails**, **Mosaïques** ou **Contenu**. Elles s’activent dans **Paramètres > Fichiers**, avec **Autoriser le réglage de l’espacement par dossier**. En placement **Libre**, les icônes déjà placées gardent leur position.

Déplacer le curseur pour régler l’espacement. **100 %** correspond à celui de Windows. Les paramètres permettent aussi de repositionner les icônes pendant le réglage et de réinitialiser l’espacement de tous les dossiers.

<div id="details-columns"></div>

En mode **Détails**, les colonnes peuvent remplir automatiquement toute la largeur de la fenêtre. On peut l’autoriser dans **Paramètres > Fichiers**, puis activer ou désactiver l’option pour chaque dossier dans son menu **Affichage**.

![Remplissage des colonnes en mode Détails, puis élargissement de la colonne Nom.](images/details-columns.gif)

L’**actualisation en continu**, également proposée dans les paramètres, peut rendre le redimensionnement moins fluide. Par prudence, éviter de l’activer au-delà de quelques dizaines de fichiers.

<div id="options-daffichage"></div>
<div id="view-options"></div>

Par défaut, les dossiers sont regroupés avant les fichiers, comme dans l’Explorateur de fichiers. **Mélanger les dossiers et les fichiers dans le tri**, dans **Paramètres > Fichiers**, les classe ensemble, comme sous [macOS](https://support.apple.com/en-au/guide/mac-help/mchlp1745/27/mac/27) et [Linux](https://www.gnu.org/s/coreutils/manual/html_node/Sorting-the-output.html). L’option concerne les modes Détails, Liste et Icônes réorganisées automatiquement. Les dossiers virtuels et les archives gardent l’ordre de Windows.

![Dossiers et fichiers mélangés dans le même ordre alphabétique.](images/mixed-sorting.png)

Dans les mêmes paramètres, **Afficher le nom complet d’un fichier sélectionné** permet de lire entièrement son nom en mode Icônes, même s’il est très long. Cette option s’applique lorsqu’un seul fichier est sélectionné.

![Un nom de fichier long, sélectionné et affiché en entier en mode Icônes.](images/selected-name.png)

<div id="sélection-et-activation"></div>
<div id="selection-and-activation"></div>

Par défaut, cliquer sur l’arrière-plan d’une fenêtre inactive efface sa sélection, comme dans l’Explorateur de fichiers. **Conserver la sélection lors d’un clic sur une fenêtre inactive**, dans **Paramètres > Fenêtres**, permet de l’activer sans perdre la sélection.

<a id="accessibility"></a>

## Accessibilité

Lorsque la barre d’outils est visible, appuyez sur **Ctrl+L** pour sélectionner l’adresse ou sur **Ctrl+F** pour accéder à la recherche.

Pour afficher de très grandes icônes, appuyez sur **Ctrl+Maj+1**. Vous pouvez aussi [afficher le nom complet d’un fichier sélectionné](#view-options) en mode Icônes.

Un lecteur d’écran compatible peut annoncer le nom du fichier sélectionné et lire le chemin du dossier dans la barre d’adresse.

<a id="integration"></a>

## Intégration

<div id="intégration-windows"></div>

<a id="windows-integration"></a>

### Intégration à Windows

On peut définir FileSpacer comme gestionnaire de fichiers par défaut lors de l’installation, ou dans **Paramètres > Intégration**, avec **Définir comme explorateur par défaut**. Lorsque FileSpacer est le gestionnaire par défaut, son menu contextuel des dossiers propose **Ouvrir dans l’explorateur Windows**. Si l’Explorateur Windows reste le gestionnaire par défaut, son menu propose **Ouvrir dans FileSpacer**.

<div id="customization"></div>

<a id="changing-the-interface"></a>

### Personnalisation de l’interface

<div id="personnaliser-le-menu-de-la-barre-de-titre"></div>
<div id="customize-the-title-bar-menu"></div>

Le **menu de la barre de titre** se personnalise dans **Paramètres > Interface > Éléments de l’interface**. Les commandes s’ajoutent et se réorganisent par glisser-déposer. Pour retirer une entrée, la faire glisser hors du menu.

![Ajout d’une action au menu de barre de titre, puis retrait d’une autre.](images/customize-title-menu.gif)

![Le menu de barre de titre avec l’action Rétablir la disposition verrouillée.](images/customized-title-menu.png)

Les entrées gérées par Nilesoft Shell se modifient dans sa configuration, car ses règles sont prioritaires sur celles de FileSpacer ([voir son intégration ci-dessous](#nilesoft-shell)).

<div id="déplacement-et-redimensionnement"></div>
<div id="moving-and-resizing"></div>

On peut définir des **raccourcis souris pour déplacer ou redimensionner une fenêtre** directement depuis son contenu, y compris en faisant glisser sur un fichier. Par défaut :

| Action | Raccourci |
| --- | --- |
| Déplacer | Alt + glisser avec le bouton gauche |
| Redimensionner | Alt + glisser avec le bouton droit |

![Déplacer une fenêtre avec Alt et un glisser du bouton gauche.](images/move-window.gif)

![Redimensionner une fenêtre avec Alt et un glisser du bouton droit.](images/resize-window.gif)

Si des fichiers sont sélectionnés, la sélection est conservée. Échap annule l’action. Les raccourcis se personnalisent dans **Paramètres > Raccourcis**. Le bouton gauche nécessite Alt. Le bouton droit utilisé seul n’agit qu’en glissant depuis le fond du dossier ; un clic droit sans glisser ouvre toujours le menu. Le bouton central peut s’utiliser seul.

<a id="automation"></a>

### Automatisation

FileSpacer vous permet d’interagir avec votre assistant IA directement à travers vos fenêtres de dossiers. Vous pouvez lui désigner les fichiers sur lesquels vous souhaitez qu’il travaille, et lui-même peut vous montrer ceux qu’il a trouvés, créés ou modifiés à votre demande.

**Vous désignez les fichiers à votre assistant**

Sélectionnez des fichiers dans FileSpacer, puis demandez par exemple à votre assistant de les comparer, de les résumer ou de les renommer.

- « Compare les deux factures que j’ai sélectionnées. »
- « Résume les articles sélectionnés dans mon dossier de recherche. »
- « Renomme les fichiers sélectionnés en utilisant la date de prise de vue de chaque photo. »

**Votre assistant vous désigne les fichiers**

Inversement, votre assistant peut vous présenter les résultats de son travail directement dans FileSpacer.

- « Retrouve le mode d’emploi de la machine à café et sélectionne-le dans FileSpacer. »
- « Parmi les documents de ce dossier, sélectionne ceux qui traitent de la transition énergétique. »
- « Montre-moi dans FileSpacer les fichiers que tu viens de modifier. »

Vous pouvez ensuite examiner ces fichiers, modifier la sélection et poursuivre votre travail, seul ou avec votre assistant.

**Quel est le rôle du skill FileSpacer ?**

Les capacités de recherche, d’analyse et de modification des fichiers restent celles de votre assistant. Le skill lui explique simplement comment interagir avec FileSpacer grâce aux interfaces standard de Windows.

Téléchargez le skill depuis **Paramètres > Intégration** (ou [directement depuis le site](https://raw.githubusercontent.com/LeBenco/FileSpacer/main/examples/automation/filespacer.zip)) et installez-le dans l’assistant compatible de votre choix. [Installation et autorisations](automation.md#skill-setup).

<div class="fs-warning" role="note">
<strong>Confidentialité et autorisations</strong>
<p>FileSpacer n’intègre aucune IA et ne transmet aucune donnée à un service d’IA. L’installation du skill n’accorde à votre assistant aucun droit supplémentaire sur votre ordinateur ou vos fichiers.</p>
<p>Si vous utilisez un assistant externe, vérifiez quelles données il transmet et à qui. <a href="#privacy">En savoir plus sur la confidentialité</a>.</p>
</div>

**Automatisation par script**

Vous pouvez également automatiser FileSpacer indépendamment de tout assistant IA, en écrivant vos propres scripts, par exemple avec PowerShell. Vous disposez pour cela des interfaces standard de Windows, notamment UI Automation et les interfaces COM du Shell. Le [script d’exemple](../../examples/automation/SpacerDemo.ps1) illustre l’utilisation conjointe de ces deux interfaces.

[Guide technique](automation.md)

<a id="powertoys"></a>

### PowerToys

[PowerToys](https://learn.microsoft.com/fr-fr/windows/powertoys/) regroupe des utilitaires Microsoft pour enrichir et personnaliser Windows.

<div id="powertoys-peek"></div>

**Peek** affiche un aperçu des fichiers. Dans FileSpacer, **Aperçu avec Espace**, dans **Paramètres > Intégration**, permet de l’ouvrir avec Espace. Peek doit être activé dans PowerToys. Version minimale : 0.96, ou 0.102 pour une sélection multiple.

<div id="powertoys-grab-and-move"></div>

**Grab And Move** permet de déplacer et redimensionner les fenêtres depuis leur contenu. Avec les mêmes raccourcis, il a la priorité sur les gestes équivalents de FileSpacer. Pour les conserver, exclure `FileSpacer.exe` dans Grab And Move ou désactiver cet outil.

<div id="recherche-et-historique"></div>
<div id="search-and-history"></div>

<a id="everything"></a>

### Everything

[Everything](https://www.voidtools.com/) est un outil de recherche qui retrouve rapidement des fichiers et dossiers par leur nom. FileSpacer permet de le lancer depuis le champ de recherche d’un dossier. Cette intégration s’active dans **Paramètres > Intégration**, avec détection automatique ou choix d’une version portable.

**Rechercher dans Everything** lance [la recherche](https://www.voidtools.com/support/everything/searching/) dans le dossier et ses sous-dossiers, ou dans tous les [fichiers indexés](https://www.voidtools.com/support/everything/indexes/) avec **Partout**. Les résultats s’ouvrent dans Everything. Pour les dossiers virtuels, choisir Partout. Un lancement réussi efface le champ et le filtre local de FileSpacer.

![Une requête dans FileSpacer et les résultats correspondants dans Everything, à côté.](images/everything-search.png)

<a id="nilesoft-shell"></a>

### Nilesoft Shell

[Nilesoft Shell](https://nilesoft.org/) est une extension Windows qui permet de personnaliser l’apparence et les commandes des menus contextuels. Si elle est utilisée, elle peut également gérer les menus de FileSpacer.

FileSpacer compose le menu de la barre de titre, puis Nilesoft Shell applique ses règles, qui ont priorité. Les réglages visuels et l’accès aux actions de FileSpacer sont décrits dans la [référence de configuration](nilesoft-shell.md).

Si les menus s’ouvrent avec un délai, le réglage `showdelay` de Nilesoft Shell permet de le supprimer, globalement ou seulement dans FileSpacer ([configuration](nilesoft-shell.md#menu-opening-delay)).

[Des coins carrés](nilesoft-shell.md#recommended-menu-appearance) sont recommandés pour les trois menus : le menu déroulant de la barre de titre, **…** et **Affichage**.

**Menu de navigation**

| Coins par défaut | Coins carrés recommandés |
| --- | --- |
| <img src="images/nilesoft-navigation-default.png" alt="Menu de navigation avec les coins arrondis par défaut." width="320"> | <img src="images/nilesoft-navigation-adapted.png" alt="Le même menu avec des coins carrés." width="320"> |

**Menu principal**

| Coins par défaut | Coins carrés recommandés |
| --- | --- |
| <img src="images/nilesoft-main-menu-default.png" alt="Menu principal avec les coins arrondis par défaut." width="320"> | <img src="images/nilesoft-main-menu-adapted.png" alt="Le même menu avec des coins carrés." width="320"> |

<a id="updates-and-troubleshooting"></a>

## Mises à jour et dépannage

<div id="paramètres-et-mises-à-jour"></div>
<div id="settings-and-updates"></div>

**Paramètres > À propos** permet de rechercher des mises à jour et d’activer les vérifications hebdomadaires, désactivées par défaut. Téléchargement et installation demandent confirmation.

<div id="données-locales"></div>
<div id="local-data"></div>

Dans cette même page, **Maintenance > Réinitialiser l’état de tous les dossiers** ferme les fenêtres et efface leurs dispositions, historiques et verrouillages. Les fichiers et les préférences générales sont conservés.

La réinitialisation des préférences et le dépannage avancé sont décrits dans la [note technique](../en/README.md#local-data), en anglais.

<a id="privacy"></a>

## Confidentialité

FileSpacer ne contient ni télémétrie, ni suivi d’usage, ni publicité. Aucun rapport de plantage n’est envoyé automatiquement. Leur partage est facultatif et peut révéler des chemins de fichiers ou des portions de mémoire.

**Intelligence artificielle et automatisation**

FileSpacer n’intègre aucune intelligence artificielle et ne transmet aucune donnée à un service d’IA.

Les [possibilités d’automatisation](#automation) de FileSpacer reposent sur les interfaces standard de Windows, notamment celles utilisées par les logiciels d’accessibilité. Elles ne nécessitent aucune connexion à un service d’IA.

**L’installation de FileSpacer ou de son skill n’accorde aucun droit supplémentaire aux assistants IA présents sur votre ordinateur.** Le skill contient uniquement des instructions destinées à l’assistant, accompagnées de métadonnées et d’une licence. Il ne contient aucun programme exécutable et ne modifie aucune autorisation Windows.

Un assistant doit déjà disposer des outils et des autorisations nécessaires pour interagir avec votre bureau ou accéder à vos fichiers.

Si vous choisissez d’utiliser un assistant ou un autre outil externe, vérifiez quelles données il est susceptible de transmettre à des tiers. Les noms de fichiers, les chemins, les sélections et les termes de recherche peuvent eux-mêmes constituer des informations sensibles, indépendamment du contenu des documents.

**Mises à jour**

Les vérifications de mises à jour contactent GitHub, qui reçoit l’adresse IP et la version de l’application, mais aucun chemin de fichier ni état de dossier.

**Téléchargement de symboles**

Pour accélérer la gestion des gros dossiers (à partir du millier d’éléments), FileSpacer télécharge des fichiers de symboles auprès de Microsoft, qui reçoit l’adresse IP et la version des composants Windows concernés, mais aucun chemin de fichier ni état de dossier. Une notification signale chaque téléchargement, qui se désactive dans **Paramètres > Fichiers**.

**Lecteurs réseau**

Les identifiants d’accès aux lecteurs réseau sont gérés directement par Windows. FileSpacer ne les lit ni ne les enregistre.

**Everything**

Une recherche Everything transmet la requête et, lorsqu’elle est limitée au dossier, son chemin à l’application Everything locale.
