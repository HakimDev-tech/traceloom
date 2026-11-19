# TLE — Architecture de fondation

## Objectif

TLE est un runtime C++ léger dédié à TRACELOOM. La fondation sépare les types noyau, la simulation déterministe, l'enregistrement/rejeu, et les adaptateurs SDL.

## Targets et frontières

| Target | Responsabilité | Dépendances |
| --- | --- | --- |
| tle_core | Types et utilitaires C++ indépendants de toute plateforme | Bibliothèque standard |
| tle_simulation | Tick logique, état, commandes et transitions déterministes | tle_core |
| tle_recording | Capturer des commandes de simulation, format de fichier et replay contrôlé | tle_simulation |
| tle_platform | Cycle de vie SDL3, fenêtre, événements et rendu de démonstration | tle_core, SDL3 |
| traceloom_game | Point d'entrée et composition de l'application | tle_platform, tle_simulation, SDL3 (bootstrap) |
| tle_tests | Tests unitaires headless | tle_core, tle_simulation, tle_recording, GoogleTest |

Les dépendances sont unidirectionnelles. Le recording ne dépend ni du jeu, ni de SDL, ni du temps réel. Il exécute les commandes par l'API de simulation existante, pas par une seconde implémentation.

## Graphe

    traceloom_game -> tle_platform -> tle_core
    traceloom_game -> tle_simulation -> tle_core
    tle_recording -> tle_simulation
    tle_tests -> tle_core + tle_simulation + tle_recording + GoogleTest

## Simulation

Le tick compte les transitions logiques terminées. Advance traite les commandes ciblant le tick suivant selon leur ordre et commit l'état atomiquement. La donnée entière de démonstration n'est pas du gameplay. Voir docs/engine/SIMULATION.md.

## Recording & Replay

tle_recording contient le cycle de capture, validation, format TLER version 1, persistance et contrôleur de replay. Il est SDL-free et utilise tle_simulation. Voir docs/engine/RECORDING_REPLAY.md.

## Cycle de vie plateforme

Application::Run() initialise SDL, puis crée la fenêtre et le renderer dans des pointeurs RAII. L'ordre de destruction est inverse de l'ordre de création. La boucle attend un événement, traite et dessine. Elle n'est pas reliée au recording ou au kernel de simulation.

## Portabilité

Le noyau, simulation et recording sont C++20 indépendants de l'OS. SDL3 reste encapsulé dans tle_platform. Android n'est pas configuré à ce stade.

## Principes

- C++20 strict, sans extensions.
- Dépendances externes épinglées.
- Targets et propriétés CMake locales.
- RAII et validation explicite.
- Tests sans initialisation SDL ni fenêtre.
- Aucun gameplay, entité, collision, puzzle ou niveau dans ces modules.
