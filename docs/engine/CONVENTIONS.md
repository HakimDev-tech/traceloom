# TLE — Conventions de développement

## 1. Principes généraux

- C++20 strict ; aucune extension de compilateur ni fonctionnalité C++23.
- Préférer le code explicite aux abstractions prématurées.
- Une classe, fonction ou target doit avoir une responsabilité identifiable.
- Les dépendances entre modules restent orientées vers le cœur : game peut utiliser engine, jamais l'inverse.
- Les changements doivent rester dans le périmètre de la version/chantiers en cours.

## 2. Nommage

| Élément | Convention | Exemple |
| --- | --- | --- |
| Namespace | minuscules | tle::core |
| Type, classe, struct | PascalCase | Extent2D, Application |
| Fonction/méthode | PascalCase | IsValid(), Run() |
| Variable locale/paramètre | camelCase | windowExtent |
| Constante locale/namespace | préfixe k + PascalCase | kWindowExtent |
| Macro | réservé aux interfaces C/préprocesseur indispensables | SDL_MAIN_* |
| Fichier de type | même nom que le type | Extent2D.hpp / Extent2D.cpp |
| Point d'entrée | nom conventionnel | main.cpp |

Les noms doivent décrire le rôle et éviter les abréviations non standard. Les acronymes restent lisibles dans les noms de types (par exemple SDL, TLE).

## 3. Organisation des headers et sources

- Les headers publics d'un module résident dans include/tle/<module>/.
- Les implémentations résident dans src/.
- Utiliser l'extension .hpp pour les headers C++ et .cpp pour les sources.
- Chaque header public doit pouvoir être inclus seul et contenir les includes nécessaires à ses déclarations.
- Utiliser #pragma once.
- Garder les includes au minimum nécessaire.
- Ne pas exposer un type SDL dans les headers publics du noyau ou de la façade plateforme.
- Dans un .cpp, inclure d'abord son header correspondant, puis les headers du projet, les dépendances externes et enfin la bibliothèque standard. L'exception du point d'entrée est l'inclusion unique de SDL_main.h, requise avant la définition de main.

## 4. Gestion des erreurs

- Les erreurs de démarrage ou d'initialisation doivent être propagées explicitement et produire un code de sortie non nul.
- Pour les fonctions simples, utiliser un booléen ou un type de retour qui exprime clairement le succès/échec.
- Ne jamais ignorer silencieusement un résultat d'erreur.
- Ajouter un message de diagnostic utile au niveau où l'erreur peut être contextualisée ; éviter les logs redondants à chaque couche.
- Ne pas utiliser les exceptions comme mécanisme normal de contrôle de flux.
- Marquer noexcept les fonctions qui ne peuvent réellement pas propager d'exception.

## 5. Durée de vie et ressources

- Toute ressource système ou SDL possède un propriétaire clairement identifié.
- Préférer RAII et les types standard (std::unique_ptr avec deleter adapté, conteneurs standard).
- Détruire les ressources dans l'ordre inverse de leur création.
- Éviter les allocations dynamiques lorsqu'une durée de vie automatique suffit.
- Pas de singleton ni de variable globale mutable sans décision d'architecture motivée.

## 6. Formatage

Le fichier .editorconfig définit UTF-8, fins de ligne LF et indentation à espaces :
- C++ : 4 espaces.
- CMake, JSON et YAML : 2 espaces, sauf CMakeLists.txt qui suit l'indentation CMake à 4 espaces.
- Markdown : conserver les espaces de fin lorsqu'ils servent aux sauts de ligne.

Aucun clang-format n'est imposé à ce stade. Si le projet l'adopte, la configuration devra être versionnée et appliquée uniformément avant de l'ajouter à la CI.

## 7. Tests

- Tester les comportements observables, y compris les cas limites et les valeurs extrêmes.
- Les tests du noyau ne doivent pas initialiser SDL, ouvrir une fenêtre ou dépendre d'un GPU.
- Un test ne doit pas seulement vérifier qu'un objet existe : il doit vérifier une propriété ou un comportement.
- Les nouveaux comportements du core doivent être accompagnés de tests GoogleTest.
- Les tests graphiques/intégration SDL seront ajoutés lorsqu'un environnement de test fiable sera défini.

## 8. Politique de dépendances

- Privilégier les bibliothèques open source maintenues et compatibles avec les plateformes ciblées.
- Épingler chaque dépendance externe à un commit Git complet, jamais à main/master ou à une référence flottante.
- Vérifier et documenter version, origine et licence dans README et ADR.
- Utiliser FetchContent pour les dépendances de build actuelles.
- Ne pas committer une copie tierce dans third_party/ sauf nécessité documentée (build hors ligne, contrainte de plateforme ou politique de distribution).
- Toute nouvelle dépendance doit avoir une justification fonctionnelle et une décision documentée.

## 9. Conventions Git

Utiliser des messages de commit de type Conventional Commits :

    type(scope): description concise

Types usuels : feat, fix, refactor, test, build, ci, docs, chore.

Exemples :

    feat(platform): add SDL window lifecycle
    fix(build): correct Windows runtime DLL deployment
    test(core): cover extent overflow boundaries
    docs(engine): document module boundaries

Un commit doit représenter un changement cohérent. Ne pas réécrire l'historique partagé et ne jamais utiliser de push forcé sur main.
