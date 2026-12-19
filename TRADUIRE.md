# Traduire Leonida-Map-Tracker

*[English below](#translating-leonida-map-tracker)*

Le mod est entretenu en **français** et en **anglais**. Vous pouvez y ajouter votre langue : il suffit de traduire des fichiers texte, sans programmer ni compiler. Une IA (ChatGPT, Claude…) fait l'essentiel du travail ; vous relisez et testez.

## Ce qu'il y a à traduire

| Fichier | Contenu | Taille |
|---|---|---|
| `data/lang/<code>.txt` | l'interface : menu, fiche, suivi, messages | environ 200 lignes, **à faire en premier** |
| `data/markers.<code>.json` | les titres et descriptions des marqueurs de la carte | plusieurs milliers de textes, **facultatif** |

`<code>` est le code de votre langue : `es` (espagnol), `de` (allemand), `it` (italien), `pt-BR` (portugais du Brésil)… Dans le dépôt, ces fichiers sont dans `assets/data/` ; une fois le mod installé, dans `mods\LeonidaMap\data\`.

Tout ce qui n'est pas traduit s'affiche en anglais : une traduction partielle fonctionne déjà.

## 1. L'interface

1. Copiez `data/lang/en.txt` en `data/lang/<code>.txt`.
2. Changez la ligne `@name` (le nom affiché dans le menu Langue, dans votre langue : `@name = Español`) et la ligne `@locale` (`@locale = es-ES`, sert à chercher sans tenir compte des accents).
3. Donnez le fichier à une IA avec la consigne ci-dessous.
4. Relisez le résultat : il doit avoir exactement les mêmes clés, dans le même ordre.

Le format, ligne par ligne :

```
# commentaire
@name = Español
@locale = es-ES
menu.title = Texte traduit
input.collected = "✓ Recogido: "
```

- On ne traduit que ce qui est **après** le `=`. La clé à gauche ne change jamais.
- Un texte entre guillemets garde les espaces au début ou à la fin : gardez les guillemets.
- Une ligne laissée vide (`clé =`) est signalée et affiche l'anglais.
- `%d`, `%s`, `%ls`, `%.0f`… sont remplacés par des nombres ou des noms : ils doivent rester **tous**, **dans le même ordre**. Sinon le mod affiche l'anglais pour cette ligne.
- `\n` est un retour à la ligne, à garder.
- `[G]`, `[C]`, `[ / ]`, `Tab`, `M` sont des touches : à garder.
- Les noms propres du jeu (lieux, personnages, objets) restent tels quels.
- L'interface a peu de place : restez aussi court que l'anglais.

### Consigne à coller dans l'IA

```text
Translate this interface file of a game map mod from English to <LANGUAGE>.
Rules:
- Translate only the text after the first "=" on each line. Never change the keys, the lines
  starting with "#", or the order of the lines.
- Set "@name" to the name of the language in that language, and "@locale" to its Windows locale.
- Keep every %d, %s, %ls, %.0f, %zu (and any other %-code) exactly, in the same order.
- Keep "\n", the quotes around texts that have them, the key names in brackets like [G] or [C],
  and the symbols (✓, ⚡, ○, ●, ·).
- Keep the proper names of the game (places, characters, items) as they are.
- Be as short as the English: the texts are shown in small buttons and lists.
- Use the usual tone of game interfaces in that language.
Return the whole file, nothing else.
```

## 2. Les marqueurs (facultatif)

1. Créez le modèle, pré-rempli en anglais :
   ```powershell
   python scripts\make_marker_template.py <code>
   ```
   Si vous n'avez pas Python, ouvrez une *issue* sur GitHub en demandant le modèle pour votre langue.
2. Faites traduire `assets/data/markers.<code>.json` **par morceaux** (le fichier est gros), avec la consigne :
   ```text
   Translate the values of this JSON file of game map markers from English to <LANGUAGE>.
   Translate only the texts of "title", "desc" and the values under "groups" and "categories".
   Never change the keys (names on the left, numbers), the structure, "language", or anything
   under "source" (the English reference, kept as it is).
   Keep "\n", bullet points, and the proper names of the game (places, characters, items).
   Return valid JSON only.
   ```
3. Chaque marqueur garde son texte anglais sous `source` : c'est une référence, à ne pas traduire. Relancer la commande de l'étape 1 après une mise à jour des données ajoute les nouveaux marqueurs sans perdre vos traductions, et met à jour les textes pas encore traduits.
4. Les marqueurs de Gamersky (en chinois) se traduisent dans le même fichier, sous `"gamersky"`, avec les trois mêmes parties (`groups`, `categories`, `markers`) et les numéros de `gamersky.json`. Facultatif : ce qui manque reste en chinois.

## 3. Tester en jeu

Jeu fermé, copiez vos fichiers dans `mods\LeonidaMap\data\lang\` (et `mods\LeonidaMap\data\` pour les marqueurs). Lancez le jeu, ouvrez le menu (`N`) et changez la langue dans les réglages. Vérifiez que les textes tiennent dans les boutons.

## 4. Vérifier puis proposer

```powershell
python scripts\check_translations.py
```

Ce contrôle signale ce qui doit être corrigé (`ERROR`) : ligne sans `=`, clé en double ou inconnue, `%d` perdu ou déplacé, `@name` absent, JSON invalide, marqueur inconnu. Les clés manquantes ne sont qu'une information (`INFO`) : elles s'affichent en anglais.

Ouvrez ensuite une *pull request* sur [le dépôt](https://github.com/dimouch-design/Leonida-Map-Tracker) avec vos fichiers. GitHub relance ce contrôle automatiquement et affiche le résultat sur la pull request. Les traductions proposées sont publiées sous la même licence que le mod (MIT).

Une langue que vous utilisez sans l'avoir proposée doit être recopiée après chaque mise à jour du mod (la mise à jour remplace le dossier `data`).

---

# Translating Leonida-Map-Tracker

The mod is maintained in **French** and **English**. You can add your language by translating text files: no programming, no compiler. An AI (ChatGPT, Claude…) does most of the work; you review and test.

## What to translate

| File | Content | Size |
|---|---|---|
| `data/lang/<code>.txt` | the interface: menu, card, tracker, messages | about 200 lines, **start here** |
| `data/markers.<code>.json` | titles and descriptions of the map markers | thousands of texts, **optional** |

`<code>` is your language code: `es`, `de`, `it`, `pt-BR`… In the repository these files are under `assets/data/`; once the mod is installed, under `mods\LeonidaMap\data\`. Anything not translated is shown in English, so a partial translation already works.

## 1. The interface

1. Copy `data/lang/en.txt` to `data/lang/<code>.txt`.
2. Set `@name` (the language's own name, shown in the language menu) and `@locale` (its Windows locale, e.g. `es-ES`, used for accent-blind search).
3. Give the file to an AI with the prompt of the French section above ("Consigne à coller dans l'IA"), written in English.
4. Review the result: same keys, same order.

Rules: translate only after the `=`; keep the quotes of quoted texts (they keep leading or trailing spaces); an empty line (`key =`) is reported and shows English; keep every `%d`, `%s`, `%ls`, `%.0f`… in the same order (otherwise the mod shows English for that line); keep `\n`, key names such as `[G]`, the game's proper names; stay as short as the English.

## 2. The markers (optional)

Run `python scripts\make_marker_template.py <code>` (or ask for the template in a GitHub issue), have `assets/data/markers.<code>.json` translated in chunks with the JSON prompt above, and run the command again after a data update: new markers are added, your translations are kept. The markers of Gamersky (in Chinese) go in the same file, under `"gamersky"`, with the same three parts (`groups`, `categories`, `markers`) and the ids of `gamersky.json`; what is missing stays in Chinese.

## 3. Test in game, check, propose

With the game closed, copy your files to `mods\LeonidaMap\data\lang\` (and `mods\LeonidaMap\data\` for markers), start the game, open the menu (`N`) and switch the language in the settings. Then run `python scripts\check_translations.py` (`ERROR` lines must be fixed, `INFO` lines only list missing keys) and open a pull request on [the repository](https://github.com/dimouch-design/Leonida-Map-Tracker). GitHub runs the same check on it. Contributions are published under the mod's license (MIT).
