# TLE — Architecture de fondation

## Objectif

TLE est un runtime C++ léger dédié à TRACELOOM. Le chantier 1 fournit uniquement le socle de compilation, le noyau indépendant de SDL et l'adaptateur de plateforme nécessaire à une fenêtre et à un rendu SDL3 minimal.

## Targets et frontières

| Target | Responsabilité | Dépendances |
| --- | --- | --- |
| tle_core | Types et utilitaires C++ indépendants de toute plateforme | Bibliothèque standard |
| tle_simulation | Tick logique, état, commandes et transitions déterministes | tle_core |
| tle_platform | Cycle de vie SDL3, fenêtre, événements et rendu de démonstration | tle_core, SDL3 |
| traceloom_game | Point d'entrée et composition de l'application | tle_platform, tle_simulation, SDL3 (bootstrap d'entrée) |
| tle_tests | Tests unitaires headless du noyau et simulation | tle_core, tle_simulation, GoogleTest |

Le graphe est orienté vers le bas : le moteur ne dépend jamais de game/. Les headers publics de tle_platform ne révèlent aucun type SDL. Le seul contact SDL du fichier main du jeu est SDL_main.h, inclus une seule fois pour que SDL fournisse l'entrée native Windows (WinMain) et les adaptations de plateforme. Le runtime et les appels SDL restent encapsulés dans tle_platform.

Une target renderer séparée n'est pas créée : à ce stade, elle n'aurait aucune responsabilité autonome suffisante. Le rendu de démonstration est contenu dans l'adaptateur SDL et pourra être extrait lorsque le périmètre le justifiera.

## Arborescence de build

- Le CMake racine verrouille le langage, les options et les dépendances.
- Chaque module possède son propre CMakeLists.txt.
- cmake/CompilerWarnings.cmake centralise les avertissements appliqués uniquement au code TLE.
- CMakePresets.json fournit des configurations Debug et Release.
- BUILD_TESTING contrôle l'intégration CTest ; TLE_BUILD_TESTS permet de désactiver les tests du projet.

## Simulation

`tle_simulation` est indépendant de SDL, du temps réel, des FPS et des périphériques d'entrée. Le tick compte les transitions logiques terminées. Chaque `Advance()` traite les commandes ciblant le tick suivant selon un ordre explicite et commit l'état atomiquement. Le système utilise des entiers contrôlés et n'implémente aucun gameplay. Voir [SIMULATION.md](../engine/SIMULATION.md).

## Cycle de vie

Application::Run() initialise SDL, puis crée la fenêtre et le renderer dans des pointeurs RAII. L'ordre de destruction est inverse de l'ordre de création : renderer, fenêtre, puis SDL. Toute sortie anticipée conserve ce comportement.

La boucle attend un événement au maximum 16 ms, traite les événements en attente, puis dessine une frame. Elle ne tourne donc pas en boucle active lorsqu'aucun événement n'arrive. La forme affichée est un repère technique temporaire, pas un élément de gameplay.

## Portabilité

Le noyau ne dépend ni de SDL ni du système d'exploitation. L'adaptateur de plateforme encapsule SDL3. SDL3 est construit depuis ses sources avec CMake, ce qui évite de dépendre d'un SDK installé globalement. SDL3 supporte Android, mais le portage de l'application, son cycle de vie et son packaging ne sont pas configurés dans ce chantier.

## Principes

- C++20 strict, sans extensions compilateur.
- Dépendances externes épinglées à des commits immuables.
- Targets et propriétés CMake locales, pas de flags globaux de compilation spécifiques au compilateur.
- RAII pour les ressources système.
- Tests du noyau sans initialiser SDL ni ouvrir de fenêtre.
- Aucun gameplay, entité, collision ou puzzle ; le noyau de simulation reste neutre et sans logique de jeu.
