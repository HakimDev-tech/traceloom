# TLE — Architecture de fondation

## Objectif

TLE est un runtime C++ léger dédié à TRACELOOM. Le chantier 1 fournit uniquement le socle de compilation, le noyau indépendant de SDL et l'adaptateur de plateforme nécessaire à une fenêtre et à un rendu SDL3 minimal.

## Targets et frontières

| Target | Responsabilité | Dépendances |
| --- | --- | --- |
| `tle_core` | Types et utilitaires C++ indépendants de toute plateforme | Bibliothèque standard |
| `tle_platform` | Cycle de vie SDL3, fenêtre, événements et rendu de démonstration | `tle_core`, SDL3 |
| `traceloom_game` | Point d'entrée et composition de l'application | `tle_platform` |
| `tle_tests` | Tests unitaires du noyau | `tle_core`, GoogleTest |

Le graphe est orienté vers le bas : le moteur ne dépend jamais de `game/`. Les headers publics de `tle_platform` ne révèlent aucun type SDL ; SDL reste un détail d'implémentation de l'adaptateur.

Une target renderer séparée n'est pas créée : à ce stade, elle n'aurait aucune responsabilité autonome suffisante. Le rendu de démonstration est contenu dans l'adaptateur SDL et pourra être extrait lorsque le périmètre le justifiera.

## Arborescence de build

- Le CMake racine verrouille le langage, les options et les dépendances.
- Chaque module possède son propre `CMakeLists.txt`.
- `cmake/CompilerWarnings.cmake` centralise les avertissements appliqués uniquement au code TLE.
- `CMakePresets.json` fournit des configurations Debug et Release.
- `BUILD_TESTING` contrôle l'intégration CTest ; `TLE_BUILD_TESTS` permet de désactiver les tests du projet.

## Cycle de vie

`Application::Run()` initialise SDL, puis crée la fenêtre et le renderer dans des pointeurs RAII. L'ordre de destruction est inverse de l'ordre de création : renderer, fenêtre, puis SDL. Toute sortie anticipée conserve ce comportement.

La boucle attend un événement au maximum 16 ms, traite les événements en attente, puis dessine une frame. Elle ne tourne donc pas en boucle active lorsqu'aucun événement n'arrive. La forme affichée est un repère technique temporaire, pas un élément de gameplay.

## Portabilité

Le noyau ne dépend ni de SDL ni du système d'exploitation. L'adaptateur de plateforme encapsule SDL3. SDL3 est construit depuis ses sources avec CMake, ce qui évite de dépendre d'un SDK installé globalement. La compilation Android n'est pas configurée dans ce chantier ; SDL3 supporte cette plateforme, mais le portage de l'application et le packaging feront l'objet d'un chantier dédié.

## Principes

- C++20 strict, sans extensions compilateur.
- Dépendances externes épinglées à des commits immuables.
- Targets et propriétés CMake locales, pas de flags globaux de compilation spécifiques au compilateur.
- RAII pour les ressources système.
- Tests du noyau sans initialiser SDL ni ouvrir de fenêtre.
- Aucune simulation, entité, collision ou mécanique de puzzle dans ce chantier.
