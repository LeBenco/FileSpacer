<a id="invoice-example"></a>

# Sélectionner deux factures dans FileSpacer

[English](README.md) · [Guide technique](../../docs/fr/automation.md)

Avec ce script local, vous pouvez sélectionner deux factures dans FileSpacer sans les ouvrir. Le script ne les compare pas et n’envoie rien à un service d’IA. Avant de partager le résultat JSON, vérifiez les noms, les chemins et les termes de recherche qu’il contient.

<a id="try-it"></a>

## Essai dans un dossier de démonstration

1. Ouvrez un dossier local dans FileSpacer avec deux fichiers d’essai nommés `Invoice 01.pdf` et `Invoice 02.pdf`, ainsi qu’un fichier `Notes.txt`. Effacez tout filtre.
2. Placez [SpacerDemo.ps1](SpacerDemo.ps1) et [SpacerDemo.cs](SpacerDemo.cs) ensemble. Ouvrez **Windows PowerShell 5.1 (64 bits)** dans leur répertoire. Le script charge le code C# à la première utilisation. Vérifiez les deux fichiers avant de les exécuter. Respectez les règles de votre poste pour le chargement du code C# et la [signature du script](../../docs/fr/automation.md#example-signing).
3. Remplacez le chemin ci-dessous par celui du dossier ouvert. Exécutez les blocs dans l’ordre, dans la même session.

**Commencez par lire le dossier.** Vérifiez le chemin et les trois éléments avant de modifier la sélection.

```powershell
$demo = Join-Path $PWD 'SpacerDemo.ps1'
$folder = 'C:\Demo\Documents'
$view = (& $demo -Folder $folder -Items | ConvertFrom-Json).windows[0]
$view.folder
$view.items
```

**Sélectionnez les deux factures.** La sélection actuelle sera remplacée. Les deux chemins doivent apparaître dans `selection` et les deux factures doivent être sélectionnées dans FileSpacer.

```powershell
$target = @{ Folder = $folder; Window = $view.id }
$files = @("$folder\Invoice 01.pdf", "$folder\Invoice 02.pdf")
& $demo @target -Action Select -Paths $files
```

<a id="other-actions"></a>

## Autres actions

Gardez le même dossier et les mêmes variables. Essayez les commandes une par une. La recherche peut ramener la fenêtre au premier plan et modifier son historique. Attendez l’actualisation de la vue avant de la relire.

```powershell
& $demo @target -Action Search -Query 'Invoice'
& $demo @target -Items
& $demo @target -Action Search -Query ''
& $demo @target -Action Activate
```

Le filtre laisse les deux factures visibles. Une requête vide rétablit les trois éléments. La dernière commande demande le premier plan à Windows, qui peut le refuser.

Pour ouvrir un dossier fermé, indiquez le chemin de **votre exécutable FileSpacer de confiance** et le dossier. Reprenez ensuite la lecture pour obtenir l’identifiant actuel de la fenêtre.

```powershell
$exe = 'C:\Program Files\FileSpacer\FileSpacer.exe'
& $demo -Action Open -Executable $exe -Folder $folder
```

<a id="results"></a>

## Lire le résultat

- Sans argument, `& $demo` renvoie les vues de dossiers FileSpacer enregistrées. `-Items` ajoute leur contenu, y compris les éléments hors écran. Limitez si possible la demande à un dossier.
- Conservez les chemins exacts renvoyés, majuscules comprises. `-Paths` accepte aussi un seul chemin. Un fichier absent ou filtré est refusé avant le remplacement de la sélection. Si le dossier change pendant une commande, relisez la vue.
- `registered` indique que la fenêtre est enregistrée. `submitted` confirme l’envoi de la recherche. Vérifiez les éléments affichés avant de les utiliser. Si la barre d’outils est masquée, le champ peut être inaccessible. Affichez-la pour essayer la recherche.
- Consultez `warnings` et traitez les exceptions PowerShell. Cet exemple indépendant de l’installateur est destiné à un usage interactif sur de petits dossiers locaux.

Déclarations COM adaptées du [banc de FileSpacer](../../tests/regression/common/EssentialUi.cs). [Licence GPL v3](../../LICENSE).
