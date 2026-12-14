# Leonida-Map-Tracker — documentation technique

**Version `1.0.0-fr.14`**, par Dimouch-Mod — édition française de Leonida Interactive Map, version dérivée, **basée sur le projet original LeonidaInteractiveMap 1.0.0** (licence MIT, © LeonidaInteractiveMap Contributors ; voir `LICENSE` et `docs/README-upstream.md`). Ce n'est pas le projet original et il n'est pas maintenu par ses auteurs.

Le numéro de version reprend celui de la base (`1.0.0`) suivi de `-fr.N`. Il apparaît dans `ViceHook.log` à la ligne `Initializing LeonidaNativeMap v…`.

## Environnement de test

- **Édition NativeOverlay** (`LeonidaNativeMap.asi`) : les marqueurs sont projetés directement sur la carte du jeu. L'édition Standalone du projet d'origine n'a pas été modifiée ni testée.
- **VODKA** avec **ViceHook 0.3.3**, build du jeu `1794606036` (Xbox Series 1.0.2.1). Les décalages mémoire de la caméra de carte et la synchronisation avec le jeu ne valent que pour ce build.
- Écran ultralarge : sortie 3440 × 1440, viewport de l'interface 5160 × 2160, projection de la carte en 3840 × 2160 selon le réglage de VODKA, DPI 144 (150 %).

## Modifications par rapport à la 1.0.0

### Interface en français

- Troisième langue d'interface (`ui_language=fr`), en plus de l'anglais et du chinois : `native-overlay/src/ui_language.h`, textes dans `ui_renderer.cpp` et `input_controller.cpp`.
- Le bouton de langue fait tourner EN → FR → 中文.

### Données MapGenie traduites

- `assets/data/mapgenie.json` contient des champs français **ajoutés** aux textes d'origine (titres, catégories, groupes, 3 155 descriptions). Rien n'est remplacé : coordonnées, identifiants des marqueurs et clés de progression sont inchangés.
- La traduction est faite localement par `scripts/localize_mapgenie_fr.py` (modèle Argos EN→FR, plus un glossaire manuel pour les catégories). Les outils de traduction ne sont pas versionnés (voir `.gitignore`).

### Alignement des icônes en ultralarge

- Avec VODKA, le viewport que rapporte la caméra de carte (5160 × 2160) n'est pas forcément celui qu'utilise sa transformation écran (3840 × 2160 ou la résolution de sortie).
- `NativeMapSnapshot::resolveProjectionExtent` déduit les bonnes dimensions à partir de la projection du centre de la caméra ; `MapProjectionExtent` mémorise le résultat tant que la carte reste ouverte, pour qu'il ne soit pas redétecté pendant un déplacement.
- Le journal contient une ligne `NativeMapCam: projection … camera viewport … output client …` par ouverture de carte.

### Clignotement des icônes

- Si la caméra manque une mise à jour pendant un déplacement, la dernière capture valide est conservée jusqu'à 100 ms (`CameraSyncBuffer::holdLast`), en restant sur la ligne de temps retardée par `sync_delay_ms`, pour éviter un saut de toute la couche d'icônes.
- Le survol entre marqueurs proches a une hystérésis (`InputController::pickProjectedPinNear`) : le marqueur déjà survolé reste sélectionné tant qu'un autre n'est pas nettement plus proche.

### Suivi de collecte

- Panneau « SUIVI DE COLLECTE » sur la carte (menu fermé), en haut à droite par défaut, sous l'affichage de l'argent, pour ne recouvrir ni celui-ci ni la légende du jeu à gauche : total restant, puis une ligne par groupe (« Cartes à collectionner », « Exploration »…) qui additionne ses catégories cochées dans Filtres (« reste N · collectés/total ») avec une barre de progression.
- Ordre : groupes commencés, puis non entamés, puis terminés. 12 lignes au maximum.
- La fiche d'un marqueur affiche aussi le compte de sa catégorie.
- Le panneau se déplace à la souris : ouvrir le menu (N), puis glisser le panneau ; la position est enregistrée (`tracker_x` / `tracker_y`, en DIP ; valeur négative = coin par défaut). Choisir un coin dans les Réglages annule la position libre.
- La fiche du marqueur survolé se place à gauche du panneau quand ils partagent le même coin.
- Réglages (onglet Réglages, enregistrés dans `LeonidaNativeMap.ini`) : « Suivi de collecte sur la carte » (`show_tracker`, activé par défaut) et « Position du suivi de collecte » (`tracker_corner` : `top-left`, `top-right`, `bottom-left`, `bottom-right`).

## Reprendre ce qui a été collecté avant le mod

Le jeu ne connaît les objets que par un code interne, sans position. `data/game_items.txt` relie ces codes aux marqueurs MapGenie, avec des règles vérifiées chacune en jeu sur des points déjà cochés à la main :

- cartes à collectionner : même nom de personne, couleur comparée sur son dernier mot ;
- variantes d'armes uniques : le titre du marqueur commence par le nom du jeu ;
- flamants : « Cocaine Flamingo N » est le N-ième code de flamant, dans l'ordre des noms ;
- boîtes à livres : « Book Swap N » est `collectiblelibrarybook00N` ;
- opérations illégales : même nom que le marqueur ;
- doublons et une partie des paniers de basket : position exacte connue, marqueur le plus proche.

### Synchronisation automatique (depuis la 1.0.0-fr.6)

Le mod coche lui-même les objets que le jeu déclare trouvés, en ajout seul (il ne décoche jamais) :

- `data/game_items.txt` (généré par `scripts/build_game_item_map.py`) associe le code du jeu à la clé de progression du marqueur ;
- cartes, flamants et boîtes à livres : le fil de script interroge le jeu avec `_COLLECTABLE_GET_NUM_FOUND`, quelques objets par tick, puis recommence régulièrement, ce qui prend aussi en compte les ramassages en cours de partie (uniquement sur le build `1794606036`) ;
- opérations illégales : le fil de script lit la statistique `ganglocationcleared` de chaque lieu (`STAT_ID_GET_BOOL`) ; variantes d'armes : il regarde si le kit est dans l'inventaire d'un des personnages (`_INVENTORY_GET_INVENTORY_ITEM_COUNT_WITH_ITEMID`). Seul l'inventaire du personnage joué est lisible ; celui de l'autre s'ajoute quand on change de personnage. Ce que le jeu a répondu est écrit dans `sync_state.txt`. Vérifié en jeu : 14 lieux sur 14, et un compte d'armes cohérent avec le compteur « Variantes » du jeu. Les annonces d'un plugin de suivi sur le port local UDP 8766 ne sont prises en compte que pour les objets de type `w` (aucun actuellement) : un ancien plugin annonçait comme trouvées des armes seulement débloquées en boutique ;
- trésors de Kenton : le jeu les numérote de 1 à 30 sans nom ; quand les 30 sont trouvés, le mod coche d'un bloc les 30 trésors listés par les cinq épaves espagnoles et ces cinq épaves ;
- familles sans nom commun avec la carte (art urbain AHOL, montres, paniers de basket, tatouages et coiffures de magazine, doublons, météorites, lieux WAiNK et découvertes sous-marines, lectures et autres objets que le jeu ne nomme pas) : quand le jeu commence à déclarer l'objet trouvé en cours de partie, le mod coche le marqueur non collecté le plus proche du joueur dans la famille, à 60 m au plus (vérifié en jeu sur l'art urbain : 3 à 5 m d'écart). Ne rattrape pas ce qui a été ramassé avant la session ;
- l'écoute du port démarre dès le chargement du plugin, avant l'annonce initiale d'un éventuel plugin de suivi ;
- réglage « Synchronisation avec le jeu » (`game_sync` dans le `.ini`, activé par défaut) ; le journal contient des lignes `Game sync: …`.

### Import depuis la sauvegarde du jeu

Pour ce que le jeu ne permet pas d'interroger en direct (braquages, cascades, magazines), `scripts/import_save_progress.py` lit le résultat de l'analyse d'une **copie** de la sauvegarde et ajoute les points correspondants à `progress.json` (ajout seul, sauvegarde `.before-save-import.bak`). Il ne lit ni ne modifie jamais la sauvegarde elle-même.

L'analyse est faite par des outils tiers, volontairement hors de ce dépôt :

- [Save Garage](https://github.com/NotHGM/save-garage) (GPL-3) : moteur de lecture et `ui/map/places.json` ;
- [LootGoblinTracker](https://github.com/Matotoru/LootGoblinTracker) : `server/save_parser_bridge.py`, qui produit le JSON attendu par notre script (il cherche Save Garage dans son dossier `vendor/save-garage`) ;
- les sauvegardes sont chiffrées : les quatre valeurs nécessaires viennent du fichier `gta6_save_tool.py` référencé par Save Garage (`KEYS_SOURCE_URL` et son empreinte SHA-256 dans `engine/xboxsave.py`), lu comme du texte ; paquet Python `cryptography` requis. Ces valeurs ne doivent pas être versionnées.

Les sauvegardes sont dans `<jeu>\data\7952987A\saves\…\SARC00xx~…\v…\0` (`SARC0015` est la sauvegarde automatique). Procédure, jeu fermé : copier le fichier `0` le plus récent, lancer `save_parser_bridge.py <copie> --keys <keys.json>` et rediriger sa sortie vers un fichier, puis lancer notre script sans `--apply` pour voir, avec `--apply` pour écrire.

Règles, vérifiées sur des points déjà cochés à la main :

- magazines : le jeu n'a qu'une entrée par titre (11 titres), trouvable à plusieurs endroits ; tous les emplacements d'un titre trouvé sont cochés. 11:59 et Foiled ne sont pas encore départagés entre « conspiracy » et « prepper » ;
- braquages : même nom que le marqueur ;
- cascades : le code de la sauvegarde a une position exacte dans `places.json` ; marqueur du même type le plus proche (5 sauts sur 5 retrouvés, à 7–62 m) ;
- épave del Ocio : quatre trouvailles sans nom, cochées d'un bloc avec l'épave quand les quatre sont trouvées (règle aussi appliquée par le mod).

Restent non reliables faute de position ou de nom : lieux WAiNK et découvertes sous-marines déjà faits, art urbain et montres ramassés avant le mod, véhicules remarquables, points de méditation.

### Origine des codes

Les codes du jeu et leurs noms viennent de [Save Garage](https://github.com/NotHGM/save-garage) (NotHGM, GPL-3) : son moteur liste les objets à collectionner, les cartes, les kits d'armes et les lieux des gangs. Les 99 doublons et 46 paniers de basket sont reliés à leur marqueur exact grâce aux positions de son `ui/map/places.json`, elles-mêmes issues de [GTAVIMap](https://jeanropke.github.io/GTAVIMap/) par jeanropke, dont les conditions autorisent la réutilisation des données. Le générateur prend un checkout de Save Garage en argument (`--save-garage`) ; rien n'en est copié ici, sauf les codes qui se retrouvent dans la table générée, distribuée pour cette raison sous GPL-3 (`assets/data/game_items.LICENSE.md`). Le lien entre chaque code et un marqueur de la carte est fait par `scripts/game_item_rules.py`.

L'idée de s'appuyer sur ces codes vient de [LootGoblinTracker](https://github.com/Matotoru/LootGoblinTracker) (Matotoru), un tracker externe dont le plugin annonce les objets trouvés sur le port local. Aucune partie de son code n'est reprise ; seuls les identifiants des objets que personne n'a encore nommés (son `server/unnamed_collectibles.json`, option `--unnamed-ids`) sont ajoutés au lot « divers » de la table, avec mention de la source.

### Recherche de codes inconnus

Pour les familles dont on ne connaît pas les codes (magazines, livres, BD…) : placer dans `Vodka\mods\LeonidaMap\` un fichier `probe_names.txt` (un nom candidat par ligne, `#` pour un commentaire). Une fois la partie chargée, le mod interroge le jeu pour chaque nom et écrit `probe_results.txt` (`<réponse> <nom>`). Sans ce fichier, rien n'est fait.

### Journal des annonces non reconnues

Avec `feed_log=1` dans `LeonidaNativeMap.ini`, le mod écrit dans `feed_unknown.log` les annonces reçues sur le port local dont l'objet n'est pas dans `game_items.txt` (code, position du joueur, heure ; trois lignes au plus par objet). Sert à étudier ce qui est émis lors d'un ramassage. Désactivé par défaut.

### Import ponctuel

Procédure : capturer le flux UDP d'un plugin de suivi pendant le chargement d'une partie (un objet JSON par ligne), fermer le jeu, puis lancer `scripts/import_game_progress.py` sans `--apply` pour voir ce qui serait ajouté, et avec `--apply` pour écrire. Le jeu doit être fermé : le mod garde la progression en mémoire et réécrirait le fichier.

## Compiler et tester

Prérequis : Visual Studio Build Tools 2022 (MSVC x64).

```powershell
.\build-fr\compile-local.cmd
```

```powershell
.\build-fr\leonida_native_verify.exe <dossier LeonidaMap installé>
```

Le programme de vérification (`native-overlay/tests/test_verify.cpp`) contrôle la configuration, la projection (dont les cas ultralarges), la synchronisation caméra, les données françaises, le suivi de collecte et un rendu Direct2D hors écran. Il ne modifie ni `progress.json` ni le `.ini`.

## Installer

1. Fermer le jeu (le `.asi` est verrouillé tant qu'il tourne).
2. Sauvegarder le `.asi` installé **hors de** `mods` (un `.asi` laissé dans `mods` serait chargé).
3. Copier `build-fr\LeonidaNativeMap.asi` dans `Vodka\mods\`.
4. Copier `assets\data\game_items.txt` dans `Vodka\mods\LeonidaMap\data\` (nécessaire à la synchronisation avec le jeu).
5. Les données et réglages restent dans `Vodka\mods\LeonidaMap\` (`data\`, `icons\`, `LeonidaNativeMap.ini`, `progress.json`).

Ne pas toucher aux réglages graphiques du jeu ni aux autres mods pour corriger un problème propre à NativeOverlay.

## Raccourcis (édition NativeOverlay)

| Touche | Action |
|---|---|
| N | Ouvrir ou fermer le menu |
| O | Afficher ou masquer les marqueurs |
| C | Marquer le point survolé comme collecté |
| G | Se téléporter au point survolé |
| [ / ] | Ajuster le délai de synchronisation (±5 ms) |

## Non versionné

- Binaires compilés (`*.asi`, `*.exe`, `*.obj`) et outils de traduction (`build-fr/translation-tools`).
- Réglages et progression personnels (`*.ini`, `progress.json`).
