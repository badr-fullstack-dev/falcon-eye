# Falcon Eye — IA tactique d'aide à la décision policière

**Projet de théorie des graphes — INF2032**
**Trinôme :** EL AOUBA Badreddine, JAZIRI Ahmed, NASR Anthony — **Classe 23**

## Présentation

Falcon Eye est un outil d'aide à la décision pour les forces de police. Il
s'appuie sur un graphe orienté pondéré modélisant le réseau routier d'une ville
(carrefours, rues, sens uniques, trafic) et traite trois problématiques
opérationnelles, complétées par des outils d'analyse.

- **Poursuite** — plus court chemin en temps de trajet entre la police et un
  voleur, puis simulation de poursuite recalculée à chaque pas.
- **Surveillance** — placement d'un nombre minimal de caméras couvrant toutes
  les rues (couverture de sommets).
- **Logistique** — choix de l'équipement de valeur tactique maximale sous
  contrainte de poids (sac à dos 0/1).

## Compilation

Prérequis : `gcc` (conforme C11) et `make`.

    make        # compile le binaire falcon_eye
    make run    # compile puis exécute
    make clean  # supprime objets et binaire
    make re     # recompile entièrement

La compilation passe `-Wall -Wextra -std=c11` sans aucun avertissement ; la
bibliothèque mathématique (-lm) est liée automatiquement.

## Utilisation

Au lancement, le programme charge la ville (data/city_map.txt) et l'inventaire
(data/inventory.txt), puis propose un menu :

     1. Afficher la carte de la ville et l'inventaire
     2. Plus court chemin : police -> voleur
     3. Logistique : équiper le véhicule (sac à dos)
     4. Surveillance : placer les caméras
     5. Comparer les algorithmes de plus court chemin
     6. Démonstration : glouton vs optimal (couverture)
     7. Simulation de poursuite temps réel
     8. Analyse de connexité du réseau
     9. Dispatch : quelle unité intercepte ?
    10. Exporter la carte au format Graphviz
     0. Quitter

Les identifiants de carrefours sont saisis au clavier ; toute entrée invalide
est signalée et redemandée sans interrompre le programme.

## Organisation

    include/   en-têtes (.h) — interfaces des modules
    src/       implémentations (.c)
    data/      cartes de ville et inventaire
    Makefile   compilation

Modules :

- graph        — graphe orienté pondéré (listes d'adjacence), chargement.
- pathfinding  — Dijkstra (tas binaire), Bellman-Ford, A* et leur comparaison.
- knapsack     — sac à dos 0/1 : programmation dynamique, glouton, force brute.
- surveillance — couverture de sommets : glouton, 2-approximation, exact.
- simulation   — poursuite temps réel (trajet recalculé à chaque pas).
- render       — rendu ASCII de la ville dans le terminal.
- analysis     — connexité (BFS), dispatch multi-unités, export Graphviz.
- ui           — menu et saisie robuste.
- utils        — allocations mémoire vérifiées.

## Formats de données

data/city_map.txt — graphe de la ville :

    NODES <n>
    <id> <nom> <x> <y>
    EDGES <m>
    <départ> <arrivée> <distance_m> <vitesse_kmh> <trafic_0à1> <bidirectionnel>

Le poids d'une rue est son temps de parcours en secondes :
distance × 3,6 / (vitesse × (1 − trafic)).

data/inventory.txt — équipement tactique :

    ITEMS <n>
    <nom> <poids_kg> <valeur_tactique>

data/district_demo.txt — petit quartier servant à l'option 6 : il est construit
pour que la couverture gloutonne soit strictement sous-optimale.

## Fonctionnalités complémentaires

- Connexité (option 8) — vérifie que chaque carrefour reste joignable malgré
  les sens uniques (un BFS orienté par sommet).
- Dispatch (option 9) — désigne, parmi plusieurs patrouilles, celle qui atteint
  la cible le plus vite.
- Export Graphviz (option 10) — écrit city.dot, visualisable par
  dot -Tpng city.dot -o city.png.

## Auteurs

EL AOUBA Badreddine · JAZIRI Ahmed · NASR Anthony — Classe 23