# Leonida-Map-Tracker

French edition of Leonida Interactive Map: collectibles on the in-game map, with a tracker and game sync. By **Dimouch-Mod**.

**Version `1.0.0-fr.14`** · [Français](#français) · [English](#english)

> **Unofficial derivative.** This is a modified version **based on the original project LeonidaInteractiveMap 1.0.0** (MIT, © LeonidaInteractiveMap Contributors). It is not the original project and is not maintained by its authors. The original README is kept in [docs/README-upstream.md](docs/README-upstream.md).

---

## Français

Un plugin `.asi` qui affiche les objets à collectionner et les points d'intérêt **directement sur la carte du jeu**, en français, avec un suivi de ce qu'il reste à trouver.

### Ce que cette édition ajoute

- **Interface en français** (en plus de l'anglais et du chinois) et **3 155 descriptions MapGenie traduites**, ajoutées à côté des textes d'origine.
- **Écrans ultralarges** sous VODKA : les icônes restent alignées sur la carte, sans clignotement pendant les déplacements.
- **Suivi de collecte** : un panneau sur la carte indique, par groupe, ce qu'il reste à collecter. Il se déplace à la souris (menu ouvert).
- **Synchronisation avec le jeu**, sans autre plugin : les cartes, flamants, boîtes à livres, doublons, opérations illégales, variantes d'armes possédées et une partie des paniers de basket que le jeu déclare trouvés se cochent tout seuls, y compris ceux ramassés avant d'installer le mod. Pour l'art urbain, les montres, les météorites et quelques autres familles, le marqueur le plus proche se coche au moment du ramassage.
- **Import depuis la sauvegarde** (script optionnel) : magazines, braquages et cascades déjà faits.

### Ce qui se coche tout seul, et ce qui ne le fait pas

Le jeu ne dit pas tout : selon la famille d'objets, il indique lequel est trouvé, seulement qu'un objet l'est, ou rien du tout. Le comportement dépend donc de la famille.

| Famille | Déjà ramassé avant d'installer le mod | Ramassé ensuite |
|---|---|---|
| Cartes à collectionner (480), flamants (125), boîtes à livres (7), doublons d'or (99), 46 des 100 paniers de basket | Coché au chargement de la partie | Coché tout seul |
| Épaves de Kenton et leurs trésors | Coché en bloc : les 5 épaves espagnoles quand les 30 trésors sont trouvés, l'épave del Ocio quand ses 4 doublons le sont | Idem, pas trésor par trésor |
| Opérations illégales (38) | Coché au chargement de la partie, pour les lieux que le jeu déclare nettoyés | Coché tout seul |
| Variantes d'armes uniques (98) | Coché quand l'arme est dans l'inventaire du personnage joué ; celles de l'autre personnage s'ajoutent quand on passe sur lui | Coché tout seul à l'obtention |
| Art urbain AHOL, montres, météorites, les 54 autres paniers de basket, tatouages et coiffures de magazine, lieux WAiNK et découvertes sous-marines, livres, BD et objets sans nom | **Non** : à cocher à la main (touche C) | Le marqueur non collecté le plus proche se coche au ramassage (60 m au plus) |
| Magazines, braquages, cascades | Uniquement par le script d'import depuis la sauvegarde (outils tiers, voir la documentation technique) | À la main |
| Véhicules remarquables, points de méditation, tout le reste | À la main | À la main |

À savoir :

- Une variante d'arme seulement visible en boutique n'est pas cochée : il faut la posséder. Le jeu compte 130 variantes, la carte en situe 98.
- Le cochage par proximité n'a été vérifié en jeu que sur l'art urbain AHOL. Si vous vous téléportez juste après un ramassage, il peut ne rien cocher ou cocher un voisin de la même famille.
- Le mod ne décoche jamais rien tout seul. Un point décoché à la main alors que le jeu le déclare trouvé sera recoché.
- Trouver une solution pour les familles « à la main » est le prochain chantier.

### Compatibilité

| | |
|---|---|
| Jeu | build `1794606036` (Xbox Series 1.0.2.1) uniquement |
| Environnement | VODKA avec ViceHook 0.3.3 (testé) ; LarpCity non testé avec cette édition |
| Édition | NativeOverlay (`LeonidaNativeMap.asi`), clavier et souris |

Sur un autre build, l'affichage sur la carte et la synchronisation se désactivent. Cette édition n'a été testée que sur une seule machine.

### Installation

**Avant de commencer** : il faut le jeu lancé avec VODKA et **ViceHook** déjà installé (un fichier `ViceHook.dll` dans un dossier `mods`). Sans ViceHook, le mod ne se charge pas.

1. **Fermer le jeu.**
2. **Télécharger** `Leonida-Map-Tracker-1.0.0-fr.14.zip` sur la page [Releases](https://github.com/dimouch-design/Leonida-Map-Tracker/releases/latest) (section *Assets*).
3. **Extraire** l'archive (clic droit, *Extraire tout*).
4. **Ouvrir le dossier `mods` du jeu** : c'est celui qui contient `ViceHook.dll`, en général `<dossier de VODKA>\mods`.
5. **Copier dedans** les deux éléments du dossier `mods` de l'archive : le fichier `LeonidaNativeMap.asi` et le dossier `LeonidaMap`.
6. **Lancer le jeu**, charger une partie et **ouvrir la carte** : les marqueurs apparaissent dessus. La touche `N` ouvre le menu.

Le résultat doit ressembler à ceci :

```text
<dossier de VODKA>\
└── mods\
    ├── ViceHook.dll                (déjà présent)
    ├── LeonidaNativeMap.asi        (copié)
    └── LeonidaMap\                 (copié)
        ├── data\                   mapgenie.json, gamersky.json, calibration.json, game_items.txt
        └── icons\                  mapgenie_atlas.png, gamersky_atlas.png
```

- **Langue** : le mod choisit le français sur un Windows en français. Sinon, bouton de langue en haut du menu, ou `ui_language=fr` dans `LeonidaMap\LeonidaNativeMap.ini` (créé au premier lancement).
- **Un seul mod de carte à la fois** : si `LeonidaMap.asi` (édition d'origine) est dans `mods`, le retirer.
- **Mise à jour** : jeu fermé, remplacer `LeonidaNativeMap.asi` et le dossier `data`. Ne pas supprimer `LeonidaNativeMap.ini` ni `progress.json`, qui contiennent vos réglages et votre progression.
- **Vérifier que ça marche** : `mods\ViceHook.log` doit contenir une ligne `Initializing LeonidaNativeMap v1.0.0-fr.14`.
- **Désinstaller** : supprimer `LeonidaNativeMap.asi` et le dossier `LeonidaMap`.

### Raccourcis

| Touche | Action |
|---|---|
| N | Ouvrir ou fermer le menu (filtres, recherche, réglages) |
| O | Afficher ou masquer les marqueurs |
| C | Marquer le point survolé comme collecté |
| G | Se téléporter au point survolé |
| [ / ] | Ajuster le délai de synchronisation de la carte (±5 ms) |

### Vie privée et sécurité

- Le mod n'envoie rien sur Internet.
- Il lit la mémoire du jeu sans la modifier et appelle une fonction du jeu pour savoir ce qui est trouvé.
- Il écoute le port UDP 8766 sur la machine locale uniquement (127.0.0.1), en réception seule. Les annonces d'un plugin de suivi n'y sont prises en compte que pour ce que le jeu ne permet pas de vérifier.
- Il n'écrit que dans son dossier `LeonidaMap` (réglages, progression, journaux optionnels).

### Aller plus loin

La documentation technique (fonctionnement, compilation, scripts, import depuis la sauvegarde) est dans [LISEZMOI-FR.md](LISEZMOI-FR.md).

---

## English

An `.asi` plugin that draws collectibles and points of interest **directly on the in-game map**, with a French interface and a tracker of what is left to find. English and Chinese interfaces from the original project are kept.

### What this edition adds

- **French interface** and **3,155 translated MapGenie descriptions**, stored next to the original texts.
- **Ultrawide screens** under VODKA: icons stay aligned with the map and no longer flicker while panning.
- **Collection tracker**: a panel on the map shows what is left per group. Drag it with the mouse while the menu is open.
- **Game sync**, with no other plugin needed: cards, flamingos, book swaps, doubloons, illegal operations, owned weapon variants and part of the basketball hoops that the game reports as found are ticked automatically, including those collected before installing the mod. For street art, watches, meteorites and a few other families, the nearest marker is ticked when you pick the item up.
- **Save import** (optional script): magazines, robberies and stunts already done.

### What gets ticked automatically, and what does not

The game does not tell everything: depending on the family, it says which item is found, only that one is, or nothing at all. So the behaviour depends on the family.

| Family | Already collected before installing the mod | Collected afterwards |
|---|---|---|
| Collectible cards (480), flamingos (125), book swaps (7), gold doubloons (99), 46 of the 100 basketball hoops | Ticked when the save loads | Ticked automatically |
| Kenton's wrecks and their treasures | Ticked as a block: the 5 Spanish wrecks once all 30 treasures are found, the del Ocio wreck once its 4 doubloons are | Same, not treasure by treasure |
| Illegal operations (38) | Ticked when the save loads, for the locations the game reports as cleared | Ticked automatically |
| Unique weapon variants (98) | Ticked when the weapon is in the inventory of the character being played; the other character's are added when you switch to them | Ticked automatically when obtained |
| AHOL street art, watches, meteorites, the other 54 basketball hoops, magazine tattoos and styles, WAiNK spots and underwater discoveries, books, comics and unnamed items | **No**: tick them by hand (C key) | The nearest uncollected marker is ticked on pickup (within 60 m) |
| Magazines, robberies, stunts | Only through the save import script (third-party tools, see the technical documentation) | By hand |
| Standout vehicles, meditation spots, everything else | By hand | By hand |

Good to know:

- A weapon variant that is only visible in a shop is not ticked: you have to own it. The game counts 130 variants, the map locates 98.
- Ticking by proximity has only been verified in game on AHOL street art. If you teleport right after a pickup, it may tick nothing, or a neighbour of the same family.
- The mod never unticks anything by itself. A marker you untick while the game reports it as found gets ticked again.
- Finding a solution for the "by hand" families is the next step.

### Compatibility

| | |
|---|---|
| Game | build `1794606036` (Xbox Series 1.0.2.1) only |
| Runtime | VODKA with ViceHook 0.3.3 (tested); LarpCity untested with this edition |
| Edition | NativeOverlay (`LeonidaNativeMap.asi`), keyboard and mouse |

On any other build the map overlay and the game sync switch themselves off. This edition has only been tested on one machine.

### Installation

**Before you start**: you need the game running under VODKA with **ViceHook** already installed (a `ViceHook.dll` file in a `mods` folder). Without ViceHook the mod is not loaded.

1. **Close the game.**
2. **Download** `Leonida-Map-Tracker-1.0.0-fr.14.zip` from the [Releases](https://github.com/dimouch-design/Leonida-Map-Tracker/releases/latest) page (*Assets* section).
3. **Extract** the archive.
4. **Open the game's `mods` folder**: the one that contains `ViceHook.dll`, usually `<VODKA folder>\mods`.
5. **Copy into it** the two items of the archive's `mods` folder: the file `LeonidaNativeMap.asi` and the folder `LeonidaMap`.
6. **Start the game**, load a save and **open the map**: the markers are drawn on it. `N` opens the menu.

The result should look like this:

```text
<VODKA folder>\
└── mods\
    ├── ViceHook.dll                (already there)
    ├── LeonidaNativeMap.asi        (copied)
    └── LeonidaMap\                 (copied)
        ├── data\                   mapgenie.json, gamersky.json, calibration.json, game_items.txt
        └── icons\                  mapgenie_atlas.png, gamersky_atlas.png
```

- **Language**: French is picked on a French Windows, Chinese on a Chinese one, English otherwise. Change it with the language button at the top of the menu, or `ui_language` (`fr`, `en`, `zh`) in `LeonidaMap\LeonidaNativeMap.ini` (created on first launch).
- **Only one map mod at a time**: if `LeonidaMap.asi` (original edition) is in `mods`, remove it.
- **Updating**: with the game closed, replace `LeonidaNativeMap.asi` and the `data` folder. Keep `LeonidaNativeMap.ini` and `progress.json`: they hold your settings and progress.
- **Check that it works**: `mods\ViceHook.log` must contain a line `Initializing LeonidaNativeMap v1.0.0-fr.14`.
- **Uninstalling**: delete `LeonidaNativeMap.asi` and the `LeonidaMap` folder.

### Privacy and safety

- The mod sends nothing over the Internet.
- It reads the game's memory without changing it and calls one game function to know what is found.
- It listens on UDP port 8766 on the local machine only (127.0.0.1), receive-only. A tracker plugin's announcements are only taken into account for what the game cannot be asked about.
- It only writes inside its own `LeonidaMap` folder (settings, progress, optional logs).

### Building

Visual Studio Build Tools 2022 (MSVC x64): run `build-fr\compile-local.cmd`, then `build-fr\leonida_native_verify.exe <installed LeonidaMap folder>`. See [LISEZMOI-FR.md](LISEZMOI-FR.md) (French) for details.

---

## Licences and credits

- **Code**: MIT, see [LICENSE](LICENSE). Original project © LeonidaInteractiveMap Contributors; Leonida-Map-Tracker changes © Dimouch-Mod.
- **`assets/data/game_items.txt`**: generated from the game ids listed by [Save Garage](https://github.com/NotHGM/save-garage) (NotHGM), and therefore distributed under **GPL-3.0**, see [assets/data/game_items.LICENSE.md](assets/data/game_items.LICENSE.md).
- **Positions of doubloons and basketball hoops**: map data from [GTAVIMap](https://jeanropke.github.io/GTAVIMap/) by jeanropke.
- **Map data and icons**: [MapGenie](https://mapgenie.io/grand-theft-auto-6/maps/leonida) and [Gamersky](https://www.gamersky.com/tools/map/gta6/), as shipped by the original project. French texts are translations of MapGenie's descriptions.
- **Idea of syncing with the game's own collectible ids, and the list of still-unnamed collectible ids**: [LootGoblinTracker](https://github.com/Matotoru/LootGoblinTracker) by Matotoru. None of its code is included.
- **Runtime**: [ViceHook](https://github.com/0x000NULL/vicehook), [VODKA](https://github.com/skuza-oss/vodka).

All map data, icons and artwork belong to their respective owners (MapGenie, Gamersky, Rockstar Games). This project contains no game files. It is not affiliated with or endorsed by Rockstar Games, Take-Two Interactive, MapGenie or Gamersky. Use at your own risk.
