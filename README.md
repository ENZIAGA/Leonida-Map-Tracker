<p align="center">
  <img src="docs/images/banner.svg" alt="Leonida-Map-Tracker" width="100%">
</p>

<p align="center">
  <b>Version 1.21</b> ·
  build du jeu <code>1794606036</code> ·
  VODKA + ViceHook 0.10.0 ·
  par <b>Dimouch-Mod</b><br>
  <a href="#français">Français</a> · <a href="#english">English</a> · <a href="CHANGELOG.md">Journal des versions</a>
</p>

> **Version dérivée, non officielle.** Leonida-Map-Tracker est basé sur le projet original **LeonidaInteractiveMap 1.0.0** (MIT, © LeonidaInteractiveMap Contributors). Ce n'est pas le projet original et il n'est pas maintenu par ses auteurs. Le README d'origine est conservé dans [docs/README-upstream.md](docs/README-upstream.md).
>
> *Unofficial derivative of LeonidaInteractiveMap 1.0.0, not maintained by its authors.*

---

## Français

Un plugin `.asi` qui intègre les objets à collectionner et les points d'intérêt **à la carte du jeu elle-même, sur la grande carte comme sur la mini-carte**, en français, et qui **coche tout seul** ce que vous ramassez.

- **Sur la grande carte** (carte de pause), les icônes du mod suivent la carte du jeu pendant les déplacements, à la souris comme à la manette.
- **Sur la mini-carte**, ce sont **les propres repères du jeu**, avec ses icônes : le mod lui demande de les poser sur les objets les plus proches qu'il vous reste à trouver, et le jeu les dessine comme les siens (à activer dans le menu).

<p align="center">
  <img src="docs/images/carte-fiche-suivi.webp" alt="Carte du jeu avec les icônes du mod, la fiche d'une variante d'arme et le suivi de collecte" width="100%">
  <br><sub>La carte du jeu avec les icônes du mod, la fiche d'un objet et le suivi de collecte.</sub>
</p>

### Fonctionnalités

#### 🗺️ Sur la grande carte
- **Plus de 4 000 marqueurs MapGenie** (et ceux de Gamersky) posés au bon endroit sur la carte du jeu, y compris sur écran ultralarge, sans clignotement pendant les déplacements.
- **Fiche détaillée** au survol d'une icône : titre, emplacement expliqué en français (3 155 descriptions traduites), distance, et si l'objet est déjà collecté.
- **À la souris comme à la manette** : la fiche s'ouvre aussi quand le sélecteur de la manette passe sur une icône.
- **Guide de configuration** à la première ouverture de la carte : langue, marqueurs, premier filtre, mini-carte, son… Il se rouvre depuis les réglages.
- **Menu** (touche `N`) : filtres par catégorie, recherche, réglages, langue (français, anglais, russe, chinois). Vos filtres sont **gardés d'une partie à l'autre**.
- **Vos préréglages de filtres** : enregistrez jusqu'à 8 sélections sous un nom (« Cartes », « Braquages »…) avec `+` dans l'onglet Filtres, et passez de l'une à l'autre d'un clic.
- **Traductions ouvertes** : chaque langue est un simple fichier texte. Vous pouvez ajouter la vôtre, avec l'aide d'une IA, et la proposer : voir [TRADUIRE.md](TRADUIRE.md).
- **Téléportation** vers un point (touche `G`), au sol ou à la surface de l'eau, avec retour au départ si aucun sol n'est trouvé, et **marquage manuel** (touche `C`).

#### 💯 Votre progression vers les 100 %
- L'onglet **100 %** du menu montre le total donné par le jeu et ses **35 lignes** : histoire, braquages, flamants, cascades, animaux…
- À côté, le nombre de marqueurs cochés sur la carte, **en orange quand le jeu en compte plus** : il vous en reste à cocher.
- **Un clic sur une ligne** ne montre que ce qui reste à faire dans cette catégorie. Un second clic, et vos filtres reviennent.
- Le bouton **100 %** de l'onglet Filtres n'affiche que les catégories qui comptent, sans celles que le jeu dit finies.
- Certaines lignes n'ont pas de marqueur sur la carte : argent, animaux, véhicules scannés, défis…

<p align="center">
  <img src="docs/images/onglet-100-fr.webp" alt="Le menu du mod : onglet 100 %, une ligne choisie, et le filtre 100 %" width="100%">
  <br><sub>L'onglet 100 %, une ligne choisie (seuls ses points restants sont affichés) et le filtre 100 %. Menu du mod dessiné hors du jeu, avec les chiffres d'une vraie partie.</sub>
</p>

#### 📋 Suivi de collecte
- Un panneau indique, groupe par groupe, combien il reste à trouver, avec une barre de progression.
- Il se déplace à la souris quand le menu est ouvert, et se masque dans les réglages.

#### 🔄 Synchronisation avec le jeu
Le mod demande au jeu lui-même ce que vous avez trouvé, sans autre plugin. Ce que le jeu déclare trouvé est coché ; le mod ne décoche jamais rien. Le détail par famille est donné plus bas.

#### 📍 Repères sur la mini-carte
<img src="docs/images/mini-carte-reperes.png" alt="Mini-carte avec les repères du mod" align="right" width="340">

- Le jeu affiche lui-même sur sa mini-carte les **5, 10 ou 20 objets non collectés les plus proches** (dans un rayon de 300 m).
- **Une icône par famille**, prise parmi celles du jeu :

| Famille | Icône |
|---|---|
| Variantes d'armes | pistolet |
| Braquages, distributeurs remorquables | billets |
| Coffres-forts | cadenas |
| Contacts | personnage |
| Labos Kitty Litter | emoji caca |
| Bijouteries | diamant |
| Doublons d'or, trésors de Kenton | visage « argent » |
| Épaves | bateau |
| Véhicules, sauts acrobatiques, passages sous un pont, courses | voiture |
| Drones, base jumps, vols sur la tranche | avion |
| Stands de tir, Ammu-Nation | emoji pistolet |
| Boîtes de nuit | fête |
| Opérations illégales | tête de mort |
| Cartes à collectionner | étoile |
| Météorites | feu |
| Lieux WAiNK, découvertes sous-marines | appareil photo |
| Art urbain AHOL | yeux |
| Flamants | cœur |
| Style : montres, vêtements, looks de magazine | lunettes de soleil |

- Un objet ramassé ou coché perd son repère, et le suivant le plus proche en reçoit un.
- Sur la grande carte, la **fiche du jeu** donne le **nom de l'arme** pour les variantes d'armes (par exemple « 1922 L'argenté »), « Pick-up » pour le reste.
- Réglage « Repères sur la mini-carte » dans le menu, **désactivé par défaut**.

<br clear="right">

<p align="center">
  <img src="docs/images/fiche-jeu-arme.png" alt="Fiche du jeu sur un repère d'arme : 1922 L'argenté" width="70%">
  <br><sub>La fiche du jeu sur un repère d'arme du mod affiche le nom de l'arme.</sub>
</p>

<p align="center">
  <img src="docs/images/manette-fiche.webp" alt="Sélecteur de la manette sur une carte à collectionner, avec la fiche du mod et celle du jeu" width="100%">
  <br><sub>À la manette : le sélecteur sur une carte à collectionner ouvre la fiche du mod (à droite) et celle du jeu (« Pick-up »).</sub>
</p>

### Ce qui se coche tout seul

Selon la famille, le jeu dit quel objet est trouvé, seulement qu'un objet l'a été, ou rien du tout. Le comportement dépend donc de la famille.

| Famille | Déjà ramassé avant le mod | Ramassé ensuite |
|---|---|---|
| Cartes à collectionner, flamants, boîtes à livres, doublons d'or, 46 des 100 paniers de basket | ✅ au chargement de la partie | ✅ tout seul |
| Épaves de Kenton et leurs trésors | ✅ en bloc, quand tous les trésors d'une épave sont trouvés | ✅ en bloc |
| Opérations illégales (40) et leurs coffres-forts (40) | ✅ pour les lieux que le jeu déclare nettoyés | ✅ tout seul |
| Variantes d'armes uniques (98) | ✅ quand l'arme est dans l'inventaire du personnage joué | ✅ à l'obtention |
| Magazines, livres et BD | ✋ à la main | ✅ par le compteur du jeu, le plus proche dans un rayon de 60 m |
| Art urbain AHOL, montres, météorites, autres paniers, tatouages et coiffures de magazine, lieux WAiNK, découvertes sous-marines, objets sans nom | ✋ à la main, sauf : famille entièrement trouvée (art urbain, montres, tatouages, styles de Lucia, quatre séries de cartes) et objet déjà reconnu une fois par le mod | ✅ le plus proche dans un rayon de 60 m |
| Cascades : sauts acrobatiques, passages sous un pont, vols sur la tranche (372) | ✅ au chargement de la partie | ✅ tout seul |
| Base jumps (25) | ✋ à la main, sauf tous faits | ✅ le départ le plus proche sur le trajet des deux dernières minutes |
| Points de méditation | ✋ à la main | ✅ le plus proche dans un rayon de 60 m |
| Braquages : supérettes, magasins d'alcool, fast-foods, bijouteries, prêteurs sur gage, banques, prêts sur salaire (168 lieux) | ✅ au chargement, dès qu'un lieu a été braqué une fois | ✅ tout seul |
| Drones Top Fun (42 parcours) | ✅ au chargement, dès qu'un parcours a été terminé | ✅ tout seul |
| Défis de course (13) | ✅ au chargement, dès le bronze | ✅ tout seul |
| Stands de tir (12) | ✅ au chargement, quand tous les niveaux du stand ont au moins le bronze | ✅ tout seul |
| Courses (40) | ✅ par circuit entier, quand toutes ses courses sont gagnées | ✅ par circuit entier |
| Distributeurs remorquables (127) | ✋ à la main | ✅ celui que vous venez d'arracher |
| Labos (20) | ✋ à la main | ✅ celui que vous venez de terminer, si vous êtes sur place |
| Distributeurs ordinaires, contacts | ✋ à la main | ✋ à la main |
| Véhicules remarquables, le reste | ✋ à la main | ✋ à la main |

À savoir :
- **Délai** : comptez de quelques secondes à une minute entre le ramassage et le cochage. Restez à proximité : le cochage par proximité prend le marqueur le plus proche de vous.
- **Un titre, plusieurs emplacements** : un magazine, un livre ou une BD peut figurer à plusieurs endroits de la carte, mais le jeu ne compte qu'un exemplaire par titre. Les autres emplacements d'un titre déjà trouvé sont à cocher à la main.
- **Armes** : une arme seulement visible en boutique n'est pas cochée, il faut la posséder. Celles de l'autre personnage s'ajoutent quand on passe sur lui.
- Un point décoché à la main alors que le jeu le déclare trouvé sera recoché.
- **Le mod apprend** : quand il coche un objet par proximité (à 25 m au plus), il retient quel code du jeu correspond à quel marqueur, dans `LeonidaMap\learned_items.txt`. Au chargement suivant, cet objet est coché directement, même si la progression a été perdue. Une ligne fausse peut être supprimée.

### Installation

**Avant de commencer** : il faut le jeu lancé avec VODKA et **ViceHook** déjà installé (un fichier `ViceHook.dll` dans un dossier `mods`). Sans ViceHook, le mod ne se charge pas.

**Pas de `ViceHook.dll` ?** C'est un programme séparé, qui n'est pas dans notre archive :

- **Le télécharger** : `ViceHook-<version>-windows-x64.zip` sur la [page officielle de ViceHook](https://github.com/0x000NULL/vicehook/releases/latest) (section *Assets*).
- **L'installer** : jeu fermé, extraire l'archive et lancer `install.bat`. Il trouve le dossier `mods` et y place `ViceHook.dll`.
- **Version** : le mod est testé avec ViceHook 0.10.0 (version officielle) et 0.3.3 (copie fournie avec Kerosene 0.11).

1. **Fermer le jeu.**
2. **Télécharger** le fichier `Leonida-Map-Tracker-<version>.zip` de la dernière version sur la page [Releases](https://github.com/dimouch-design/Leonida-Map-Tracker/releases/latest) (section *Assets*).
3. **Extraire** l'archive (clic droit, *Extraire tout*).
4. **Ouvrir le dossier `mods` du jeu** : celui qui contient `ViceHook.dll`, en général `<dossier de VODKA>\mods`.
5. **Copier dedans** les deux éléments du dossier `mods` de l'archive : le fichier `LeonidaNativeMap.asi` et le dossier `LeonidaMap`.
6. **Lancer le jeu**, charger une partie et **ouvrir la carte** : les marqueurs apparaissent. La touche `N` ouvre le menu.

```text
<dossier de VODKA>\
└── mods\
    ├── ViceHook.dll                (déjà présent)
    ├── LeonidaNativeMap.asi        (copié)
    └── LeonidaMap\                 (copié)
        ├── data\                   cartes, textes par langue (lang\), table des objets du jeu, icônes de la mini-carte
        └── icons\                  icônes des marqueurs
```

- **Avec VISE** (un autre chargeur) : copier les mêmes éléments dans le dossier `plugins` au lieu de `mods`. Signalé par un utilisateur, pas testé par l'auteur.
- **Vérifier que ça marche** : `mods\ViceHook.log` doit contenir une ligne `Initializing LeonidaNativeMap v1.21`.
- **Mise à jour** : jeu fermé, remplacer `LeonidaNativeMap.asi` et le dossier `data` (une langue ajoutée par vous et pas encore intégrée au mod est à recopier ensuite dans `data\lang`). Garder `LeonidaNativeMap.ini`, `filters.txt`, `presets.txt`, `progress.json` et `learned_items.txt` : ce sont vos réglages, vos filtres et préréglages, votre progression et les correspondances apprises en jeu.
- **Un seul mod de carte à la fois** : si `LeonidaMap.asi` (édition d'origine) est dans `mods`, le retirer. Même chose pour une ancienne copie du mod gardée sous un autre nom en `.asi` : elle serait lancée aussi.
- **Votre progression** est dans `LeonidaMap\progress.json`, avec une copie de secours à côté (`progress.json.bak`). Pour repartir de zéro, supprimer les deux, jeu fermé.
- **Désinstaller** : supprimer `LeonidaNativeMap.asi` et le dossier `LeonidaMap`.

### Raccourcis

| Touche | Action |
|---|---|
| `N` | Ouvrir ou fermer le menu (filtres, recherche, réglages) |
| `O` | Afficher ou masquer les icônes du mod sur la carte |
| `C` | Marquer le point survolé comme collecté |
| `G` | Se téléporter au point survolé |
| `Tab` | Changer de source (MapGenie, Gamersky, les deux) |
| `[` / `]` | Ajuster le délai de synchronisation de la carte (±5 ms) |

### Réglages utiles

Tout se règle dans le menu (`N`, onglet Réglages). Les réglages sont enregistrés dans `LeonidaMap\LeonidaNativeMap.ini` :

| Réglage du menu | Clé du fichier | Valeurs |
|---|---|---|
| Langue de l'interface | `ui_language` | `fr`, `en`, `ru`, `zh` |
| Suivi de collecte sur la carte | `show_tracker` | `1` / `0` |
| Synchronisation avec le jeu | `game_sync` | `1` (par défaut) / `0` |
| Son quand un point est collecté | `collect_sound` | `1` (par défaut) / `0` |
| Prévenir des nouvelles versions | `update_check` | `1` / `0` (par défaut : non, tant que vous n'avez pas accepté) |
| Repères sur la mini-carte | `minimap_blips` | `0` (par défaut), `5`, `10`, `20` |
| *(fichier seulement)* rayon des repères | `minimap_blip_range` | en mètres, `300` par défaut |

Les icônes de la mini-carte se changent dans `LeonidaMap\data\minimap_icons.txt`, une ligne par famille.

### Problèmes connus

- **L'écran devient noir quand j'ouvre la carte** : une autre fenêtre (Discord, une notification…) est passée devant le jeu. Un clic ou Alt+Tab le fait revenir ; fermer Discord pendant la partie règle le problème. Ce n'est pas le mod.
- **Un objet ramassé ne se coche pas** : vérifiez sa famille dans le tableau ci-dessus. Pour un magazine, un livre ou une BD, l'emplacement est peut-être un autre exemplaire d'un titre déjà trouvé.
- **Rien ne s'affiche** : vérifiez la ligne `Initializing LeonidaNativeMap` dans `mods\ViceHook.log` et le build du jeu (`1794606036` uniquement).

### Compatibilité

| | |
|---|---|
| Jeu | build `1794606036` (Xbox Series 1.0.2.1) uniquement |
| Environnement | VODKA avec ViceHook 0.10.0 ou 0.3.3 (testés). Devrait aussi fonctionner sur les autres ports qui ont cette version du jeu et ViceHook, mais ce n'est pas testé : [dites-nous si c'est le cas](https://github.com/dimouch-design/Leonida-Map-Tracker/issues) |
| Contrôles | clavier et souris ; manette pour parcourir la carte |
| Autres mods | utilisé avec Kerosene et Dispatch Life sans conflit constaté |

Sur un autre build, l'affichage sur la carte, la synchronisation et les repères se désactivent. Testé sur une seule machine.

### Vie privée et sécurité

- **Internet** : seulement si vous acceptez d'être prévenu des nouvelles versions (question posée par le guide, réglage `update_check`). Le mod consulte alors sa page GitHub une fois par lancement ; il n'envoie rien sur vous ni sur votre partie, mais GitHub voit votre adresse IP, comme tout site. Il ne télécharge et n'installe rien. Sinon, il ne se connecte à rien. Il n'ouvre aucun port réseau.
- Il lit la mémoire du jeu sans la modifier, pose et retire ses propres repères de carte, et pose au jeu des questions en lecture seule pour savoir ce qui est trouvé.
- Il n'écrit que dans son dossier `LeonidaMap` (réglages, progression, journaux).

### Aller plus loin

- [CHANGELOG.md](CHANGELOG.md) : le détail de chaque version.
- [TRADUIRE.md](TRADUIRE.md) : ajouter une langue.
- [LISEZMOI-FR.md](LISEZMOI-FR.md) : la documentation technique (fonctionnement, compilation, tests, scripts, outils de recherche).

---

## English

A `.asi` plugin that puts collectibles and points of interest **into the game's own map, on the pause map and on the minimap alike**, and **ticks what you pick up by itself**.

- **On the pause map**, the mod's icons follow the game's map as you pan, with the mouse or the controller.
- **On the minimap**, they are **the game's own blips**, with its own icons: the mod asks the game to place them on the nearest items you still have to find, and the game draws them like its own (turn it on in the menu).

Interface in French, English, Russian or Chinese, and open to more: every language is a plain text file you can translate with an AI and propose (see [TRADUIRE.md](TRADUIRE.md#translating-leonida-map-tracker)).

### Features

- **Setup guide** the first time you open the map: language, markers, your first filter, minimap, sound… It can be opened again from the settings.
- **On the pause map**: 4,000+ MapGenie markers (plus Gamersky's) at the right place, ultrawide included, no flicker while panning. A detailed card on hover (title, location, distance, collected or not), **with the mouse or the controller's map selector**. Menu (`N`) with filters (**kept from one session to the next**), **your own filter presets** (up to 8 named selections, one click to switch), search and settings; teleport (`G`) and manual marking (`C`).
- **Your way to 100%**: the menu's **100%** tab shows the total given by the game and its **35 lines** (story, robberies, flamingos, stunts, animals…), next to the number of markers ticked on the map, **in orange when the game has more**. Click a line to see only what is left of it, click it again to get your filters back. The **100%** button of the Filters tab shows only the categories that count. Some lines have no marker on the map (money, animals, scanned vehicles, challenges…).
- **Collection tracker**: a panel showing what is left, group by group, with progress bars. Drag it with the mouse while the menu is open.
- **Game sync**: the mod asks the game itself what you have found, with no other plugin. What the game reports as found is ticked, with a short sound while you play (can be switched off); the mod never unticks anything.
- **Minimap blips**: the game itself shows the **5, 10 or 20 nearest uncollected items** on its minimap (within 300 m), with **one icon per family** taken from the game's own icons (pistol for weapons, cash for robberies, padlock for safes, plane for drones and base jumps, diamond for jewelry stores, star for cards, fire for meteorites, camera for WAiNK spots, eyes for street art, heart for flamingos, sunglasses for the Style family (watches, clothes, magazine looks), skull for illegal operations, and more). On the pause map, the game's card shows the **weapon's name** for weapon variants and "Pick-up" for the rest. "Minimap blips" setting in the menu, **off by default**.

<p align="center">
  <img src="docs/images/onglet-100-en.webp" alt="The mod's menu: 100% tab, a line chosen, and the 100% filter" width="100%">
  <br><sub>The 100% tab, a line chosen (only what is left of it is shown) and the 100% filter. The mod's menu drawn outside the game, with the figures of a real save.</sub>
</p>

### What gets ticked automatically

| Family | Collected before the mod | Collected afterwards |
|---|---|---|
| Collectible cards, flamingos, book swaps, gold doubloons, 46 of the 100 basketball hoops | ✅ when the save loads | ✅ automatically |
| Kenton's wrecks and treasures | ✅ as a block, once all of a wreck's treasures are found | ✅ as a block |
| Illegal operations (40) and their safes (40) | ✅ for the locations the game reports as cleared | ✅ automatically |
| Unique weapon variants (98) | ✅ when the weapon is in the played character's inventory | ✅ when obtained |
| Magazines, books and comics | ✋ by hand | ✅ through the game's counter, nearest one within 60 m |
| AHOL street art, watches, meteorites, other hoops, magazine tattoos and styles, WAiNK spots, underwater discoveries, unnamed items | ✋ by hand, except: whole family found (street art, watches, tattoos, Lucia's styles, four card series) and items the mod has already recognised once | ✅ nearest one within 60 m |
| Stunts: stunt jumps, under the bridge, knife flights (372) | ✅ when the save loads | ✅ automatically |
| Base jumps (25) | ✋ by hand, unless all done | ✅ nearest take-off along the last two minutes' path |
| Meditation spots | ✋ by hand | ✅ nearest one within 60 m |
| Robberies: convenience and liquor stores, fast food, jewelers, pawn shops, banks, payday loans (168 locations) | ✅ when the save loads, once a location has been robbed | ✅ automatically |
| Top Fun drones (42 routes) | ✅ when the save loads, once a route has been finished | ✅ automatically |
| Race challenges (13) | ✅ when the save loads, from bronze up | ✅ automatically |
| Shooting ranges (12) | ✅ when the save loads, once every course of the range has at least bronze | ✅ automatically |
| Races (40) | ✅ a whole circuit at once, when all its races are won | ✅ a whole circuit at once |
| Towable ATMs (127) | ✋ by hand | ✅ the one you have just pulled out |
| Labs (20) | ✋ by hand | ✅ the one you have just finished, if you are on the spot |
| Ordinary ATMs, contacts | ✋ by hand | ✋ by hand |
| Standout vehicles, the rest | ✋ by hand | ✋ by hand |

Allow a few seconds to a minute after a pickup, and stay close: proximity ticking takes the marker nearest to you. A magazine, book or comic title may appear at several places on the map, but the game counts one copy per title. When the mod ticks an item by proximity (within 25 m), it remembers which game id matches which marker in `LeonidaMap\learned_items.txt`, so that item is ticked straight away at the next load.

### Installation

**Requirements**: the game running under VODKA with **ViceHook** installed (`ViceHook.dll` in a `mods` folder).

**Other ports**: it should also work on those that run the same game build (`1794606036`) with ViceHook, but this is not tested. [Tell us if it does](https://github.com/dimouch-design/Leonida-Map-Tracker/issues).

**No `ViceHook.dll`?** It is a separate program, not included in our archive:

- **Download it**: `ViceHook-<version>-windows-x64.zip` from the [official ViceHook page](https://github.com/0x000NULL/vicehook/releases/latest) (*Assets* section).
- **Install it**: with the game closed, extract the archive and run `install.bat`. It finds the `mods` folder and puts `ViceHook.dll` there.
- **Version**: the mod is tested with ViceHook 0.10.0 (official release) and 0.3.3 (the copy shipped with Kerosene 0.11).

1. **Close the game.**
2. **Download** the `Leonida-Map-Tracker-<version>.zip` file of the latest version from the [Releases](https://github.com/dimouch-design/Leonida-Map-Tracker/releases/latest) page (*Assets* section).
3. **Extract** the archive.
4. **Open the game's `mods` folder**: the one holding `ViceHook.dll`, usually `<VODKA folder>\mods`.
5. **Copy into it** both items of the archive's `mods` folder: `LeonidaNativeMap.asi` and the `LeonidaMap` folder.
6. **Start the game**, load a save and **open the map**. `N` opens the menu.

- **With VISE** (another loader): copy the same items into the `plugins` folder instead of `mods`. Reported by a user, not tested by the author.
- **Check that it works**: `mods\ViceHook.log` must contain a line `Initializing LeonidaNativeMap v1.21`.
- **Updating**: with the game closed, replace `LeonidaNativeMap.asi` and the `data` folder (copy back afterwards into `data\lang` a language of your own not yet part of the mod). Keep `LeonidaNativeMap.ini`, `filters.txt`, `presets.txt`, `progress.json` and `learned_items.txt`: they hold your settings, filters and presets, progress and the matches learnt in game.
- **One map mod at a time**: remove `LeonidaMap.asi` (original edition) if present, and any older copy of this mod kept under another `.asi` name: it would be loaded too.
- **Your progress** is in `LeonidaMap\progress.json`, with a backup beside it (`progress.json.bak`). To start again from zero, delete both with the game closed.
- **Uninstalling**: delete `LeonidaNativeMap.asi` and the `LeonidaMap` folder.

### Keys

`N` menu · `O` show or hide the mod's icons · `C` mark the hovered point as collected · `G` teleport to it · `Tab` switch source · `[` / `]` map sync delay (±5 ms). If the icons lag behind or run ahead while the map moves, try **Automatic Sync Delay** in the settings.

### Known issues

- **The screen turns black when opening the map**: another window (Discord, a notification…) came in front of the game. Click or Alt+Tab brings it back; closing Discord while playing fixes it. Not caused by the mod.
- **Nothing shows up**: check for the `Initializing LeonidaNativeMap` line in `mods\ViceHook.log` and the game build (`1794606036` only).

### Privacy and safety

**Internet**: only if you agree to be told about new versions (asked by the setup guide, `update_check` setting). The mod then visits its GitHub page once per launch; it sends nothing about you or your game, though GitHub sees your IP address, as any site does. It downloads and installs nothing. Otherwise it connects to nothing. It reads the game's memory without changing it, adds and removes its own map blips, and asks the game read-only questions to know what is found. It opens no network port and only writes inside its own `LeonidaMap` folder.

### Building

Visual Studio Build Tools 2022 (MSVC x64): run `build-fr\compile-local.cmd`, then `build-fr\leonida_native_verify.exe <installed LeonidaMap folder>`. See [LISEZMOI-FR.md](LISEZMOI-FR.md) (French) and [CHANGELOG.md](CHANGELOG.md).

---

## Contributors

- [Mathieux83](https://github.com/Mathieux83) (Star_Lore): faster pause map rendering ([pull request 4](https://github.com/dimouch-design/Leonida-Map-Tracker/pull/4), [pull request 6](https://github.com/dimouch-design/Leonida-Map-Tracker/pull/6)), smoother start of the map and smoother zoom ([issue 5](https://github.com/dimouch-design/Leonida-Map-Tracker/issues/5)) and the VISE install instructions ([issue 2](https://github.com/dimouch-design/Leonida-Map-Tracker/issues/2)).
- [Logard0](https://github.com/Logard0): safer teleport, automatic sync delay and Russian interface, adapted from [Leonida-Map-Tracker-3D](https://github.com/Logard0/Leonida-Map-Tracker-3D).

## Licences and credits

- **Code**: MIT, see [LICENSE](LICENSE). Original project © LeonidaInteractiveMap Contributors; Leonida-Map-Tracker changes © Dimouch-Mod.
- **`assets/data/game_items.txt`**: generated from the game ids listed by [Save Garage](https://github.com/NotHGM/save-garage) (NotHGM), and therefore distributed under **GPL-3.0**, see [assets/data/game_items.LICENSE.md](assets/data/game_items.LICENSE.md).
- **Game categories, minimap icons and the controller's selector**: own research of Leonida-Map-Tracker, read from the game while it runs.
- **List of the 100% checklist** (lines, goals, weights and codes): [SumoNoir Achievements](https://github.com/Sumo1433/SumoNoir-Achievements), © 2026 SumoNoir, MIT, see [licenses/SumoNoir-Achievements-MIT.txt](licenses/SumoNoir-Achievements-MIT.txt). The mod asks the game itself for the figures.
- **Positions of doubloons and basketball hoops**: map data from [jeanropke's interactive map](https://jeanropke.github.io/GTAVIMap/).
- **Map data and icons**: [MapGenie](https://mapgenie.io/grand-theft-auto-6/maps/leonida) and [Gamersky](https://www.gamersky.com/tools/map/gta6/), as shipped by the original project. French texts are translations of MapGenie's descriptions.
- **Idea of syncing with the game's own collectible ids, and the list of still-unnamed collectible ids**: [LootGoblinTracker](https://github.com/Matotoru/LootGoblinTracker) by Matotoru. None of its code is included.
- **Runtime**: [ViceHook](https://github.com/0x000NULL/vicehook), [VODKA](https://github.com/skuza-oss/vodka).

All map data, icons and artwork belong to their respective owners (MapGenie, Gamersky, Rockstar Games). Screenshots are from the author's own game, except the 100% tab, drawn by the mod outside the game. This project contains no game files. It is not affiliated with or endorsed by Rockstar Games, Take-Two Interactive, MapGenie or Gamersky. Use at your own risk.
