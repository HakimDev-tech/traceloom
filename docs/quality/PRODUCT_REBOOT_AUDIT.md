# TRACELOOM — Audit produit et reconstruction

Date : 17 décembre 2026  
Branche : `reboot/creative-product-audit`  
Base : `feature/chantier-26-final-ci`  
Méthode : audit documentaire et statique. Aucun build, test, screenshot ou playtest n'a été exécuté pendant cet audit.

## Verdict

TRACELOOM doit redémarrer au niveau de sa vision, de son game design et de sa couche expérience. Il n'est pas justifié de poursuivre l'empilement de correctifs UI et de niveaux.

Cela ne signifie pas qu'il faut jeter le moteur C++20. Le noyau déterministe, le World, les codecs et les tests headless sont des actifs potentiellement réutilisables, sous réserve de validation. En revanche, la promesse, la boucle de jeu, la campagne, le rendu, le HUD, les menus, le feedback et la direction artistique doivent être considérés comme provisoires.

Décisions immédiates : ne pas fusionner #31/#32 ; suspendre les ajouts de niveaux ; conserver C26 comme référence de démarrage connue du propriétaire, pas comme release validée ; construire un vertical slice avant de refaire la campagne.

## 1. Concept et règles

### P0 — Promesse insuffisamment distinctive
Le GDD C6 décrit un puzzle déterministe sur grille : enregistrer un chemin, le transformer en Echo, puis coopérer avec ces traces pour ouvrir des portes et atteindre une sortie. Le menu résume cela par « A puzzle of time, memory and motion ».

Le système possède un noyau intéressant — transformer ses tentatives passées en coéquipiers — mais l'expérience est présentée comme une suite d'opérations utilitaires. Le thème du temps et de la mémoire reste surtout déclaratif ; le joueur manque de motivation fictionnelle et de progression émotionnelle.

### P0 — Contrat d'enregistrement instable
Le GDD C6 indique que les pistes repartent du même état initial et jouent simultanément. C27 introduit des décalages temporels préservés et des relais séquentiels. C28 ajoute l'enregistrement de la cible exacte d'interaction et la vérification de la réussite réelle des commandes Echo.

Il faut figer ce qui est enregistré, quand une piste commence, comment les attentes sont représentées, ce qui arrive à la fin d'une piste, comment les Echoes interagissent et ce qui est conservé après une tentative. Aucune nouvelle campagne ne doit être conçue avant ce contrat.

### P1 — Variété de campagne insuffisante
Les douze niveaux réutilisent principalement plaques, plaques Echo-only, interrupteurs, portes et sorties. C22 identifie déjà un risque de similarité entre les chapitres 9 à 12. Ajouter des mécanismes ou des Echoes augmente la charge, mais ne garantit pas de nouvelles décisions intéressantes.

**Action :** réduire la campagne à trois ou quatre niveaux démonstrateurs. Chaque niveau doit enseigner une idée nouvelle et créer une décision distincte.

## 2. Identité graphique

### P0 — Univers de prototype
Le GDD C6 décrit des primitives SDL : cases alternées, murs inset, joueur doré, Echo cyan, mécanismes colorés. Les assets contiennent principalement audio, polices et logo ; pas de bibliothèque de décors, personnages ou environnements. Le plateau, les acteurs et mécanismes sont dessinés par rectangles, lignes, contours et formes géométriques.

C'est acceptable pour valider une simulation, pas pour constituer une identité finale. Le monde manque de matière, d'architecture, de silhouettes et de langage de formes. Les couleurs identifient les états mais ne racontent pas un univers.

### P1 — Marque incohérente
C26 demande d'éviter les dégradés génériques, mais le logo SVG utilise trois dégradés. Le logo du jeu est redessiné par une autre implémentation géométrique : l'identité n'est pas garantie identique entre asset et application.

**Direction candidate :** installation temporelle abandonnée, architecture top-down à profondeur légère ou 3/4 orthographique, salles/sas/passerelles/consoles, matériaux graphite mat/métal patiné/céramique/verre opalin. Palette bleu-noir, ivoire, cuivre/ambre pour le présent, cyan pâle pour les Echoes. L'Echo devient une silhouette reconnaissable avec trace temporelle, pas un carré cyan. C'est une direction de prototype, pas un style final approuvé.

## 3. UI, HUD et architecture

### P0 — Couplage excessif
Sur le snapshot C28 audité, `game/src/GameApplication.cpp` contenait environ 1 576 lignes ; le socle C26 utilisé comme base de reboot en contient 1 321. Dans les deux cas, le fichier concentre profil, audio, cache de texte, rendu, géométrie des menus, navigation, hit testing, gameplay et rendu du plateau. Les écrans sont dessinés directement avec des coordonnées locales. `DrawBoard` calcule géométrie du plateau, acteurs, mécanismes et HUD.

Ce couplage rend chaque changement visuel risqué pour le hit testing, le responsive et la navigation. Il faut créer une couche SDL légère : modèle d'écran, layout responsive, widgets avec géométrie commune au rendu et au hit testing, thème, texte/localisation et vues dédiées.

### P0 — Hiérarchie HUD incorrecte
Le HUD doit répondre dans cet ordre : quelle est ma mission ; quelles traces sont actives et que font-elles ; quelle action puis-je effectuer ? Les contrôles complets et compteurs secondaires doivent être contextuels. L'enregistrement doit afficher des états explicites : préparation, actif, finalisation, Echo matérialisé, erreur.

C24 avait déjà relevé les risques de layout board/sidebar et de HUD compact déterminé surtout par la hauteur. Les seuils et réserves fixes doivent être remplacés par de vraies contraintes de layout.

## 4. Éléments à préserver

| Élément | Décision |
|---|---|
| C++20 et simulation déterministe | Préserver, auditer, valider |
| World, entités et mécanismes | Réutiliser si compatibles avec les règles finales |
| Recorder/Echo/Replay | Cœur du produit, contrat à stabiliser |
| Catalogue | Réécrire après le prototype |
| SDL frontend | Refactoriser en couche présentation |
| Rendu et identité | Refaire le langage visuel |
| Sauvegardes | Préserver et tester |

Ne pas réécrire le moteur par réflexe : cela ne corrigerait pas le manque de direction produit.

## 5. Concept candidat — TRACELOOM: The Echo Protocol

**Promesse :** « Chaque tentative devient un membre de votre équipe. Chorégraphiez vos actions passées pour accomplir une opération qu'aucun individu ne pourrait réaliser seul. »

Le joueur est un opérateur isolé dans une installation automatisée. Il rétablit des systèmes, extrait des archives et ouvre des secteurs en synchronisant plusieurs versions de ses propres actions. Chaque Echo est un coéquipier temporel, pas simplement un poids sur une plaque.

Boucle candidate : observer une salle et son objectif ; enregistrer une première séquence ; observer l'Echo ; enregistrer une seconde séquence qui exploite l'état créé ; synchroniser les traces ; déclencher une résolution forte (réactivation d'un secteur, ouverture d'un sas, extraction d'une archive).

Mécaniques candidates à prototyper : attente volontaire, états persistants/temporaires, portes à fenêtres temporelles, convoyeurs, faisceaux de détection, objets transportables, consoles multi-étapes. En sélectionner deux ou trois maximum pour le premier prototype.

## 6. Vertical slice obligatoire

Une tranche jouable de 8 à 12 minutes, pas douze niveaux :
1. menu qui montre le monde et la promesse ;
2. onboarding intégré au premier puzzle ;
3. salle d'apprentissage de l'enregistrement ;
4. salle exigeant un Echo persistant ;
5. salle exigeant deux pistes dépendantes ;
6. résolution mémorable ;
7. pause/progression cohérentes ;
8. options essentielles et sauvegarde fiable.

Critères : un nouveau joueur comprend l'enregistrement sans explication verbale, sait pourquoi chaque Echo est nécessaire, distingue joueur et Echo sans dépendre uniquement de la couleur, et rencontre trois décisions différentes. Build, tests et validation manuelle doivent porter sur le même commit.

## 7. Phases

A. Figer vision, règles Echo/timeline, cible et périmètre.  
B. Construire trois salles grises et les tester auprès de nouveaux joueurs.  
C. Créer une scène de référence, joueur, Echo, mécanismes, menu, HUD et tokens visuels.  
D. Refaire la campagne autour d'idées nouvelles et retirer les niveaux redondants.  
E. Stabiliser Debug/Release, CTest, Windows, résolutions, input, sauvegarde et RTL.

## Livrables de reconstruction

Les décisions sont maintenant détaillées dans :
- `docs/reboot/PRODUCT_VISION.md` — promesse, piliers et public cible ;
- `docs/reboot/ECHO_GAMEPLAY_CONTRACT.md` — règles temporelles et invariants ;
- `docs/reboot/PRESENTATION_ARCHITECTURE.md` — direction artistique, HUD, UI et architecture SDL ;
- `docs/reboot/VERTICAL_SLICE_SPEC.md` — trois salles et critères de playtest ;
- `docs/reboot/IMPLEMENTATION_ROADMAP.md` — phases, portes de validation et politique de branches.

Un premier module de layout gameplay indépendant de SDL a également été ajouté, intégré au rendu et couvert par des tests unitaires. Ces tests sont écrits mais n'ont pas encore été exécutés.

## Conclusion

Le noyau « mes anciennes tentatives deviennent mes coéquipiers » mérite un prototype radicalement mieux conçu et présenté. Le prochain livrable utile n'est pas un patch C27/C28 : c'est un vertical slice qui prouve simultanément le concept, le gameplay, l'identité et le HUD.


---

## Supplemental source audit — 17 December 2026

The original review was primarily a product/documentation audit. The subsequent source-level Phase 0 review found correctness defects that must be treated as blockers:

- Echo playback can advance its cursor when the World rejects its corresponding gameplay command; the scalar replay count is not proof of World execution.
- Live actions are recorded after queue acceptance but before the World reports execution success.
- Interactions are encoded as a generic action and resolved to the nearest mechanism during execution; exact target identity is not persisted.
- Gameplay Echo tapes are adapted through the scalar `ValueDeltaCommand` model, which is explicitly transitional in the architecture docs.
- TLES v1 saves do not bind the payload to a level content revision or canonical baseline fingerprint.
- `GameApplication.cpp` remains a 1,321-line orchestration/presentation unit on the C26 reboot base.

The detailed evidence, severity and required corrections are in [Phase 0 Technical Audit](../reboot/PHASE_0_TECHNICAL_AUDIT.md). The authoritative Phase 1 decisions are in [Phase 1 Gameplay Specification](../reboot/PHASE_1_GAMEPLAY_SPEC.md) and ADR-0010/ADR-0011.

GitHub Actions metadata for the audited PR head reports failed conclusions for Build and test (run 726) and Quality follow-up (run 654). The job logs were unavailable during the audit, so the cause is not attributed. No local build or CTest success is claimed.
