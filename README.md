# Chess Royale

Chess Royale est une application de bureau en C avec Raylib. Le jeu reprend le périmètre simplifié du cahier des charges : plateau 8 × 8, sans roi ni pion, avec une tour, un cavalier, un fou et une reine par camp. Les blancs commencent en rangée 1 (A1 à D1) et les noirs en rangée 8 (A8 à D8).

**Jouer en ligne :** [Chess Royale sur GitHub Pages](https://poatydieudonnee84-cmyk.github.io/chess-royale/).

La version navigateur se trouve dans [`web/`](web/) et reprend les règles et modes du jeu de bureau, avec une sauvegarde dans le stockage local du navigateur.

## Fonctionnalités

- Partie locale à deux joueurs ou contre l'ordinateur (qui joue les noirs).
- Déplacements et captures vérifiés, avec blocage des trajectoires des pièces glissantes.
- Victoire par capture de toutes les pièces adverses.
- Cinq thèmes : Royal Blue, Emerald, Classic, Lavender et Black Edition.
- Pause, sauvegarde et reprise locales. Le fichier `chess-royale-save.txt` est créé dans le répertoire courant.

Le choix de la victoire par capture de toutes les pièces est la règle provisoire retenue pour cette version, conformément à la décision de projet; le cahier des charges demande encore sa confirmation par l'enseignant.

## Compiler et lancer

Prérequis : un compilateur C pris en charge par CMake, CMake 3.16 ou plus récent et Git. Si Raylib 5.x n'est pas déjà installé, la configuration CMake le récupère depuis le dépôt officiel.

Depuis la racine du portfolio, lancer :

```powershell
cmake -S .\chess-royale -B .\chess-royale\build -DCMAKE_BUILD_TYPE=Release
cmake --build .\chess-royale\build --config Release
.\chess-royale\build\Release\chess_royale.exe
```

Le jeu s'ouvre dans une fenêtre de 1120 × 780 pixels (taille minimale). Cliquer sur une pièce puis sur une case surlignée pour la déplacer. La touche Échap ouvre ou ferme la pause. La partie doit être sauvegardée depuis le menu Pause pour être reprise après fermeture.

## Tests

Les tests du moteur et de la sauvegarde ne dépendent pas de Raylib :

```powershell
cmake -S .\chess-royale -B .\chess-royale\build-tests -DBUILD_GAME_APP=OFF -DBUILD_TESTING=ON
cmake --build .\chess-royale\build-tests --config Release
ctest --test-dir .\chess-royale\build-tests -C Release --output-on-failure
```

Ils couvrent la position initiale, les règles de déplacement et les obstacles, les tours, les captures, la victoire, le coup de l'ordinateur ainsi que le chargement/sauvegarde et le rejet d'un fichier invalide.
