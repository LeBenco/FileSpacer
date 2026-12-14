<a id="automation-and-accessibility"></a>

# Automatisation et accessibilité

[English](../en/automation.md) · [Guide d’utilisation](user-guide.md#automation) · [Essayer l’exemple PowerShell](../../examples/automation/README.fr.md) · [Télécharger le skill FileSpacer (ZIP)](https://raw.githubusercontent.com/LeBenco/FileSpacer/main/examples/automation/filespacer.zip)

Les sections techniques de ce guide expliquent comment écrire ou adapter un script pour piloter FileSpacer.

**Vous utilisez un agent d’IA compatible ?** Le skill FileSpacer lui indique comment utiliser les fonctions d’accessibilité de Windows. Vous n’avez rien à programmer ni à signer. Passez directement à la section [Installation et autorisations](#skill-setup).

**Confidentialité.** FileSpacer n’intègre aucune IA et n’envoie aucune donnée à un service d’IA. Vous pouvez utiliser les interfaces standard de Windows pour interroger FileSpacer depuis un script local. Lorsque vous lancez l’exemple, vous obtenez notamment les chemins, la sélection et le texte de recherche sans ouvrir les documents ni contacter un service d’IA. Si vous choisissez d’utiliser un assistant externe, vérifiez ses autorisations et les éventuels transferts de données à des tiers.

<a id="choose-an-interface"></a>

## Choisir une interface Windows

| Besoin | Point de départ | Vérification |
| --- | --- | --- |
| Trouver les fenêtres de dossiers | `Shell.Application.Windows()` et `IShellBrowser` | Recouper fenêtre, processus et dossier |
| Lire ou modifier la sélection par nom | UI Automation (UIA) | Relire tous les éléments sélectionnés |
| Identifier les fichiers par leur chemin complet | `IFolderView` | Comparer les identités complètes des éléments |
| Repérer un contrôle et lire son état | UI Automation (UIA) | Vérifier le périmètre, le type et les actions prises en charge |
| Filtrer un dossier par nom | Lecture, saisie et invocation par UIA | Relire les éléments de la vue Shell |
| Ouvrir un dossier | Lancer FileSpacer.exe avec le chemin du dossier | Attendre l’enregistrement puis la présence des éléments attendus |
| Activer ou restaurer une fenêtre | `ShowWindowAsync` et `SetForegroundWindow` | Vérifier la fenêtre au premier plan et l’état réduit |

L’[exemple](../../examples/automation/README.fr.md) s’exécute dans un processus Windows PowerShell 5.1 x64 distinct de FileSpacer. Les paramètres décrits appartiennent au script. FileSpacer ne fournit ni serveur MCP intégré ni interface JSON dédiée. Vous pouvez par exemple sélectionner deux factures avec le script. Pour les comparer, vous pouvez ensuite transmettre vous-même les deux chemins à un outil local de votre choix.

<a id="find-the-view"></a>

## Retrouver la bonne vue

1. Énumérer les fenêtres enregistrées auprès du Shell dans la session interactive. Pour chaque entrée, demander `SID_STopLevelBrowser` à `IServiceProvider`, puis appeler `IShellBrowser::GetWindow`. FileSpacer [enregistre ses fenêtres de dossiers](../../src/ItemWindow.cpp) auprès du Shell.
2. Contrôler la classe de fenêtre (`FileSpacer Item Window`), le processus et, si nécessaire, le chemin de l’exécutable attendu. Le script accepte un dossier et un identifiant de fenêtre facultatif. Deux dossiers intitulés *Documents* peuvent être ouverts simultanément.
3. Demander au même fournisseur `SID_SFolderView` et `IFolderView`. Utiliser `GetFolder` pour obtenir `IPersistFolder2`, puis appeler `GetCurFolder`. [FolderWindow](../../src/FolderWindow.cpp) expose ces services. Certaines méthodes du navigateur, dont `get_LocationURL`, ne sont pas implémentées.
4. Comparer le handle HWND à `GetForegroundWindow()`. Si le terminal ou l’assistant est au premier plan, aucune fenêtre FileSpacer ne sera nécessairement active. Cette observation ponctuelle ne permet pas de retrouver le dernier dossier utilisé avant de changer d’application.

Windows peut réutiliser les identifiants de fenêtre et de processus. Revérifier la cible avant chaque action et retrouver la vue après une navigation ou son remplacement. Le titre, la position ou l’ordre d’énumération ne suffisent pas à identifier une fenêtre.

<a id="selection"></a>

## Lire et modifier la sélection

Dans la liste de fichiers, vérifier que les deux noms sont uniques et que la sélection multiple est disponible. Avec `SelectionItemPattern`, utiliser `Select` pour le premier élément puis `AddToSelection` pour le second. Relire la sélection complète avec `GetSelection`. Les identifiants de ligne peuvent changer. Si des extensions sont masquées ou si la liste est incomplète, vérifier les chemins avec le Shell avant de modifier la sélection.

Interroger [IFolderView](https://learn.microsoft.com/en-us/windows/win32/api/shobjidl_core/nn-shobjidl_core-ifolderview) avec `SVGIO_SELECTION` ou `SVGIO_ALLVIEW`. Combiner la liste d’identifiants relative de chaque élément (PIDL) avec celle du dossier au moyen de `ILCombine`. Demander `SIGDN_DESKTOPABSOLUTEPARSING` à `SHGetNameFromIDList`. Pour les fichiers ordinaires, on obtient des chemins absolus. Les éléments virtuels peuvent avoir un nom propre au Shell. Éviter de déduire une identité d’un libellé affiché ou d’un numéro de ligne.

Le script recherche tous les chemins dans la vue avant de changer la sélection. Il revérifie chaque indice et appelle [SelectItem](https://learn.microsoft.com/en-us/windows/win32/api/shobjidl_core/nf-shobjidl_core-ifolderview-selectitem) avec `SVSI_SELECT | SVSI_NOTAKEFOCUS`. Pour le premier élément, il ajoute `SVSI_DESELECTOTHERS | SVSI_ENSUREVISIBLE`. Il relit ensuite la sélection. Un fichier absent ou filtré fait échouer la recherche initiale. Un changement simultané peut laisser une sélection partielle. La sélection, le focus clavier et la fenêtre au premier plan sont distincts.

<a id="json"></a>

## Interpréter le JSON

| Champ | Signification |
| --- | --- |
| `status` | Observation ou résultat de la commande. `registered` et `submitted` sont des états intermédiaires |
| `foregroundAtStart`, `windows[].active` | Premier plan au début de l’énumération puis lors de la lecture de chaque fenêtre |
| `id`, `pid`, `folder` | Handle de fenêtre, identifiant du processus et nom absolu du dossier fourni par le Shell |
| `selection`, `count`, `items` | Chemins sélectionnés, nombre d’éléments de la vue et chemins facultatifs avec `-Items` |
| `viewMode`, `searchText` | Mode d’affichage et texte du champ de recherche. Un champ inaccessible donne `null` |
| `warnings` | Échecs non bloquants de découverte ou de lecture. Le résultat peut être incomplet |

Le script effectue plusieurs appels entre lesquels la vue peut évoluer. Une commande en échec lève une exception PowerShell. Vérifier la vue avant de réessayer. Énumérer un grand dossier ou sélectionner par chemin peut nécessiter de nombreux appels entre processus.

<a id="control-identifiers"></a>

## Identifiants des contrôles et noms accessibles

Partir de la fenêtre cible et limiter chaque recherche au contrôle ou au panneau concerné. Le tableau recense les **identifiants numériques des contrôles enfants Win32** de FileSpacer. UIA peut les exposer sous forme de chaînes décimales dans `AutomationId`. Vérifier le fournisseur et les [modes d’interaction disponibles](https://learn.microsoft.com/en-us/dotnet/framework/ui-automation/ui-automation-control-patterns-overview) avant d’agir. Le nom accessible est traduit. Il se distingue de la valeur saisie dans un champ.

**Versions concernées.** La version 1.7.4 définit l’identifiant 1601. Les identifiants 1602 à 1614 ci-dessous décrivent la version expérimentale d’accessibilité testée au commit `be712785`. Ils sont absents de la 1.7.4. Détecter les capacités à l’exécution. Ces identifiants d’implémentation ne bénéficient d’aucune garantie de stabilité entre versions.

| ID | Constante | Contrôle ou fonction |
| ---: | --- | --- |
| 1601 | `IDC_SEARCH_SUBMIT` | Lancer la recherche locale · `InvokePattern` |
| 1602 | `IDC_SEARCH_BOX` | Conteneur de recherche |
| 1603 | `IDC_SEARCH_EDIT` | Requête · `ValuePattern` |
| 1604 | `IDC_SEARCH_LIST` | Suggestions dans la liste ouverte |
| 1605 | `IDC_SEARCH_SPLITTER` | Poignée de redimensionnement de la recherche |
| 1606 | `IDC_PATH_BAR` | Conteneur de la barre d’adresse |
| 1607 | `IDC_PATH_EDIT` | Adresse en cours d’édition |
| 1608 | `IDC_PATH_TOOLBAR` | Boutons du fil d’Ariane |
| 1609 | `IDC_COMMAND_TOOLBAR` | Commandes du dossier et recherche |
| 1610 | `IDC_QUICK_ACCESS_TOOLBAR` | Accès rapide |
| 1611 | `IDC_PARENT_TOOLBAR` | Dossier parent |
| 1612 | `IDC_TITLE_TOOLBAR` | Menu de la barre de titre |
| 1613 | `IDC_LOCK_TOOLBAR` | Indicateur ou commande de verrouillage |
| 1614 | `IDC_SPACING_TRACK` | Curseur d’espacement des icônes dans le panneau ouvert |

Certains contrôles n’existent que pendant l’édition ou l’ouverture d’un panneau. Les deux curseurs d’espacement partagent l’identifiant 1614. Vérifier le nom accessible de l’axe dans le panneau. Le bouton du menu de titre a été observé sous la forme `Item 1019` dans la barre 1612. D’autres boutons peuvent avoir des identifiants propres au fournisseur. Le cadenas peut décrire un état ou une action. Son absence ne permet pas de conclure que la disposition est déverrouillée. Le script ne déduit aucun état de verrouillage.

Les identifiants des lignes du Shell sont temporaires. Privilégier les identités Shell décrites plus haut. La version expérimentale améliore le repérage et le nom des contrôles. La restitution vocale et l’accessibilité complète au clavier nécessitent des essais distincts.

<a id="local-search"></a>

## Lancer une recherche locale

L’[auxiliaire C#](../../examples/automation/SpacerDemo.cs) charge les fournisseurs clients .NET sur un thread MTA et recherche 1603 et 1601. Sur la 1.7.4, il vérifie que le parent de 1601 est de classe `FileSpacer Search Box` et qu’il contient un seul champ d’édition. Il utilise `ValuePattern` pour saisir puis relire la requête et `InvokePattern` pour actionner le bouton. Une requête vide efface le filtre local.

La saisie, la validation et la fin de l’actualisation sont des événements distincts. La recherche peut alimenter l’historique local et ramener la fenêtre au premier plan. Comparer les éléments obtenus, surtout lorsque deux requêtes produisent le même nombre de résultats. La [note sur la recherche et Everything](../en/search-integration.md) distingue le filtre local de la recherche externe.

Barre masquée, UIA n’a pas exposé le champ dans la configuration testée. Une sonde Win32 distincte a envoyé `WM_SETTEXT` au champ, vérifié le texte puis envoyé `BM_CLICK` au bouton. Elle a contrôlé les résultats et le premier plan est resté inchangé pendant ces essais. Cette méthode dépend de la hiérarchie des contrôles. Le script fourni signale l’indisponibilité du champ sans utiliser ce repli.

<a id="activation"></a>

## Activation et assistants

[Windows peut refuser le premier plan](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-setforegroundwindow). Le script demande la restauration uniquement pour une fenêtre réduite, sollicite une fois l’activation puis en vérifie le résultat. Il ne simule aucune saisie physique et n’analyse pas l’écran.

Le [skill FileSpacer](https://raw.githubusercontent.com/LeBenco/FileSpacer/main/examples/automation/filespacer.zip) contient uniquement des instructions, des métadonnées et la licence. Vous pouvez aussi le télécharger dans **Paramètres > Intégration**. Le lien ouvre le navigateur. FileSpacer n’installe ni le skill ni un agent d’IA.

<a id="skill-setup"></a>

### Installation et autorisations

1. **Installer le skill.** Vérifiez le ZIP, puis importez-le dans un client compatible ou extrayez le dossier `filespacer` dans le répertoire de skills de votre agent. Si vous remplacez une ancienne version, retirez les anciennes copies de l’exemple du dossier du skill. Le skill ne nécessite ni PowerShell ni modification de la stratégie `AllSigned`.
2. **Configurer l’accès.** L’agent doit disposer d’un outil capable de lire les contrôles Windows et d’agir sur eux dans la même session que FileSpacer. L’installation du skill ne donne aucun accès au bureau. Pour vérifier des chemins complets, un accès au Shell Windows peut être nécessaire.
3. **Limiter les données partagées.** Décidez quels dossiers et quelles actions vous autorisez. Vérifiez ce que l’agent transmet et à qui. Les noms, les chemins et les recherches peuvent être sensibles même sans ouvrir les fichiers.

Pour un premier essai, ouvrez un seul dossier nommé `Justificatifs`, sélectionnez deux fichiers de test, puis demandez « Dans FileSpacer, donne-moi uniquement les noms des fichiers sélectionnés dans Justificatifs, sans les ouvrir. »

En VM Windows 10, un banc a utilisé uniquement UI Automation pour filtrer les fichiers, sélectionner deux factures et relire la sélection dans cinq modes d’affichage. Le Shell a servi à vérifier le résultat séparément. Ces essais ne valident pas les outils propres à chaque client d’IA.

[Instructions du skill](../../examples/automation/filespacer/SKILL.md) · [Script de création du ZIP](../../examples/automation/package_skill.py). Depuis la racine du dépôt, `python examples/automation/package_skill.py --check` vérifie l’archive. La même commande sans `--check` recrée `examples/automation/filespacer.zip`.

<a id="example-signing"></a>

### Signature de l’exemple PowerShell facultatif

L’[exemple PowerShell](../../examples/automation/README.fr.md) reste dans le dépôt. Ces consignes s’appliquent uniquement si vous décidez de l’exécuter vous-même.

Le script `SpacerDemo.ps1` est fourni sans signature. Avec `AllSigned`, faites-le vérifier et [signer](https://learn.microsoft.com/fr-fr/powershell/module/microsoft.powershell.core/about/about_signing?view=powershell-5.1) avec un certificat de signature de code approuvé. Vous ou votre administrateur gérez la confiance accordée à l’éditeur. Pour une exécution sans intervention, l’éditeur doit déjà être approuvé. Vérifiez aussi `SpacerDemo.cs` avant de le charger, car la signature du script ne couvre pas ce fichier.

Dans le dossier de l’exemple, utilisez `Get-AuthenticodeSignature -LiteralPath .\SpacerDemo.ps1`. Contrôlez le statut `Valid` et l’identité du signataire. Après une mise à jour, vérifiez les deux fichiers et faites signer à nouveau tout script modifié ou remplacé par une copie non signée.

<a id="compatibility"></a>

## Compatibilité et périmètre

L’exemple vise les petits dossiers locaux en session interactive. Il a été essayé sous Windows 10 x64 sur la 1.7.4 et la version expérimentale d’accessibilité, avec un compte standard et des données de test isolées. UIA dépend des contrôles visibles et des fournisseurs installés. Les autres versions de Windows, dossiers virtuels, différences de privilèges et grandes sélections nécessitent des essais distincts. Voir l’[architecture de la vue Shell](../en/native-shell-view.md) pour le cycle de vie des vues et l’identité des éléments.
