# Leonida-Map-Tracker

French edition of Leonida Interactive Map: collectibles on the in-game map, with a tracker and game sync. By **Dimouch-Mod**.

**Version `1.0.0-fr.10`** · [Français](#français) · [English](#english)

> **Unofficial derivative.** This is a modified version **based on the original project LeonidaInteractiveMap 1.0.0** (MIT, © LeonidaInteractiveMap Contributors). It is not the original project and is not maintained by its authors. The original README is kept in [docs/README-upstream.md](docs/README-upstream.md).

---

## Français

Un plugin `.asi` qui affiche les objets à collectionner et les points d'intérêt **directement sur la carte du jeu**, en français, avec un suivi de ce qu'il reste à trouver.

### Ce que cette édition ajoute

- **Interface en français** (en plus de l'anglais et du chinois) et **3 155 descriptions MapGenie traduites**, ajoutées à côté des textes d'origine.
- **Écrans ultralarges** sous VODKA : les icônes restent alignées sur la carte, sans clignotement pendant les déplacements.
- **Suivi de collecte** : un panneau sur la carte indique, par groupe, ce qu'il reste à collecter. Il se déplace à la souris (menu ouvert).
- **Synchronisation avec le jeu** : les cartes, flamants, boîtes à livres, doublons et une partie des paniers de basket que le jeu déclare trouvés se cochent tout seuls, y compris ceux ramassés avant d'installer le mod. Pour l'art urbain, les montres, les météorites et quelques autres familles, le marqueur le plus proche se coche au moment du ramassage.
- **Import depuis la sauvegarde** (script optionnel) : magazines, braquages et cascades déjà faits.

### Ce qui se coche tout seul, et ce qui ne le fait pas

Le jeu ne dit pas tout : selon la famille d'objets, il indique lequel est trouvé, seulement qu'un objet l'est, ou rien du tout. Le comportement dépend donc de la famille.

| Famille | Déjà ramassé avant d'installer le mod | Ramassé ensuite |
|---|---|---|
| Cartes à collectionner (480), flamants (125), boîtes à livres (7), doublons d'or (99), 46 des 100 paniers de basket | Coché au chargement de la partie | Coché tout seul |
| Épaves de Kenton et leurs trésors | Coché en bloc : les 5 épaves espagnoles quand les 30 trésors sont trouvés, l'épave del Ocio quand ses 4 doublons le sont | Idem, pas trésor par trésor |
| Variantes d'armes uniques (98), opérations illégales (38) | Coché seulement si un plugin de suivi les annonce sur le port local (par exemple `auto_tracker.asi` de LootGoblinTracker) | Idem |
| Art urbain AHOL, montres, météorites, les 54 autres paniers de basket, tatouages et coiffures de magazine, lieux WAiNK et découvertes sous-marines, livres, BD et objets sans nom | **Non** : à cocher à la main (touche C) | Le marqueur non collecté le plus proche se coche au ramassage (60 m au plus) |
| Magazines, braquages, cascades | Uniquement par le script d'import depuis la sauvegarde (outils tiers, voir la documentation technique) | À la main |
| Véhicules remarquables, points de méditation, tout le reste | À la main | À la main |

À savoir :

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

1. Fermer le jeu.
2. Télécharger l'archive depuis les *Releases* et copier le contenu de son dossier `mods` dans le dossier `mods` du jeu (à côté de `ViceHook.dll`) : `LeonidaNativeMap.asi` et le dossier `LeonidaMap`.
3. Lancer le jeu et ouvrir la carte. Le fichier de réglages `LeonidaMap\LeonidaNativeMap.ini` est créé au premier lancement ; mettre `ui_language=fr` si l'interface n'est pas en français.

N'installer qu'un seul `.asi` de carte à la fois.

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
- Il écoute le port UDP 8766 sur la machine locale uniquement (127.0.0.1), en réception seule, pour les plugins de suivi qui y annoncent les objets trouvés.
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
- **Game sync**: cards, flamingos, book swaps, doubloons and part of the basketball hoops that the game reports as found are ticked automatically, including those collected before installing the mod. For street art, watches, meteorites and a few other families, the nearest marker is ticked when you pick the item up.
- **Save import** (optional script): magazines, robberies and stunts already done.

### What gets ticked automatically, and what does not

The game does not tell everything: depending on the family, it says which item is found, only that one is, or nothing at all. So the behaviour depends on the family.

| Family | Already collected before installing the mod | Collected afterwards |
|---|---|---|
| Collectible cards (480), flamingos (125), book swaps (7), gold doubloons (99), 46 of the 100 basketball hoops | Ticked when the save loads | Ticked automatically |
| Kenton's wrecks and their treasures | Ticked as a block: the 5 Spanish wrecks once all 30 treasures are found, the del Ocio wreck once its 4 doubloons are | Same, not treasure by treasure |
| Unique weapon variants (98), illegal operations (38) | Ticked only if a tracker plugin announces them on the local port (for example LootGoblinTracker's `auto_tracker.asi`) | Same |
| AHOL street art, watches, meteorites, the other 54 basketball hoops, magazine tattoos and styles, WAiNK spots and underwater discoveries, books, comics and unnamed items | **No**: tick them by hand (C key) | The nearest uncollected marker is ticked on pickup (within 60 m) |
| Magazines, robberies, stunts | Only through the save import script (third-party tools, see the technical documentation) | By hand |
| Standout vehicles, meditation spots, everything else | By hand | By hand |

Good to know:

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

1. Close the game.
2. Download the archive from *Releases* and copy the content of its `mods` folder into the game's `mods` folder (next to `ViceHook.dll`): `LeonidaNativeMap.asi` and the `LeonidaMap` folder.
3. Start the game and open the map. `LeonidaMap\LeonidaNativeMap.ini` is created on first launch; set `ui_language` to `fr`, `en` or `zh`.

Install only one map `.asi` at a time.

### Privacy and safety

- The mod sends nothing over the Internet.
- It reads the game's memory without changing it and calls one game function to know what is found.
- It listens on UDP port 8766 on the local machine only (127.0.0.1), receive-only, for tracker plugins that announce found items there.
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
