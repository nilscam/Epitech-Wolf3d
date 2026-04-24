# WOLFENSTEIN3D

**Nom du binaire :** wolf3d  
**Langage :** C / CSFML  
**Fonctions autorisées :** Toutes les fonctions standards de la bibliothèque C et les fonctions mathématiques.  
**Compilation :** via Makefile, incluant les règles `re`, `clean`, `fclean`

> ⚠️ La totalité de vos fichiers sources, à l'exception des fichiers inutiles (binaires, fichiers temporaires, fichiers objets…), doit être incluse dans votre rendu.  
> Les messages d'erreur doivent être écrits sur la sortie d'erreur, et le programme doit ensuite quitter avec le code d'erreur 84 (0 s'il n'y a pas d'erreur).  
> La taille de votre dépôt (assets inclus) doit être aussi réduite que possible. Pensez au format et à l'encodage de vos fichiers de ressources (sons, musiques, images…). Une taille maximale moyenne acceptable est de 20 Mo, tout compris.

---

## Introduction

Ce projet consiste à développer un jeu inspiré du classique Wolfenstein 3D. L'objectif est de créer un FPS (first-person shooter) en 3D en utilisant une technique de rendu simple appelée **raycasting**.

Vous pouvez choisir de reproduire fidèlement le jeu original, ou de vous en inspirer pour concevoir une expérience unique. Dans ce dernier cas, vous êtes encouragé à imaginer et développer votre propre univers, incluant vos propres assets visuels, éléments sonores, atmosphère et scénario.

Ce projet vous permettra de mettre en pratique vos compétences en programmation, développement logiciel et game design. Le défi principal sera de construire un produit complet en combinant connaissances techniques et créativité.

À la fin du projet, vous devrez avoir :

- ✅ Une interface agréable et conviviale.
- ✅ Un univers cohérent, avec des assets visuels et audio (originaux ou recréés).
- ✅ Un jeu amusant avec au moins un objectif clair pour le joueur.
- ✅ Une expérience complète, avec un début et une fin.

---

## Contexte

> ⚠️ Ce projet implique de créer une vue à la première personne à l'intérieur d'un labyrinthe.  
> Vous devrez programmer cette vue en perspective ainsi que le déplacement de la caméra sur la carte.  
> La technique de dessin à employer est le **raycasting**.  
> Vous devrez pouvoir charger des fichiers de carte contenant un ou plusieurs labyrinthes, une position de départ et les emplacements de divers éléments du jeu.  
> Vous êtes libre d'utiliser n'importe quel format de carte. Cependant, nous vous encourageons à concevoir un format unique permettant un échange facile de cartes.  
> Le joueur doit pouvoir se déplacer en temps réel sur la carte à l'aide du clavier.  
> La couleur des murs doit varier selon leur orientation ou posséder une texture.

---

## Exigences Techniques

> ⚠️ Pour valider votre projet, vous devez vous assurer que les quatre aspects suivants sont correctement implémentés :

- ✅ **Raycasting :** Utiliser la technique du raycasting pour afficher les murs et les environnements en 3D.
- ✅ **Sprites :** Utiliser des sprites pour les ennemis et les objets.
- ✅ **Animations :** Les animations doivent être indépendantes du framerate et rythmées par des horloges.

---

## Fonctionnalités

### 🔴 MUST (Obligatoire)

#### Général

- La fenêtre peut être fermée via des événements.
- La fenêtre peut avoir différents modes :
  - Mode fenêtré
  - Mode plein écran
- Le jeu gère les entrées souris et clavier.
- Le jeu contient des sprites animés rendus grâce à des sprite sheets.
- Les animations sont indépendantes du framerate.
- Les animations et mouvements sont rythmés par des horloges.

#### Gameplay et méchaniques

- **Déplacements :** Mouvements de base (avant, arrière, gauche, droite).
- **Première personne :** Vue à la première personne.
- **Textures et sprites :** Utilisation de textures et sprites pour les objets.
- **Lumière :** Lampe torche.
- **Arme de base** (couteau ou pistolet) : possibilité de frapper les murs sans ennemis — les ennemis ne sont **pas** obligatoires.
- **Système de sauvegarde.**

#### Environnement

- Affichage de l'environnement (sol, plafond et murs).
- Système de collision.

#### Sons et graphismes

- Au moins une animation : déplacement, tirs, ennemis, etc.
- Effets sonores et musique pour enrichir l'expérience de jeu.

#### Interface utilisateur

- **HUD :** Interface affichant les informations essentielles (santé, munitions, etc.).
- **Options et Paramètres.**
- Le menu principal doit contenir :
  - Démarrer le jeu
  - Paramètres : volumes et fenêtre
- Quitter le jeu.
- Options de volume : pour les sons et la musique.
- Options de résolution de fenêtre.

---

### 🟡 SHOULD (Recommandé)

- **Armes :** Plusieurs armes allant du couteau au lance-missiles, en passant par les mitrailleuses.
- **Carte / mini-carte :** Affichage de la carte du niveau pour faciliter la navigation.
- **Niveaux labyrintiques procéduraux :** Génération procédurale de niveaux avec murs, portes, sol et plafond.
- **Ennemis variés :** Différents types d'ennemis avec des comportements distincts.
- **Inventaire :** Interface pour gérer les objets collectés.
- **Système de dégâts localisés :** Dégâts différents selon les zones touchées sur les ennemis.
- **Système de santé :** Indicateur de santé du joueur.
- **Effets de particules :** Utilisation de particules pour les explosions, tirs, etc.
- **Munitions :** Gestion des munitions pour chaque arme.
- **Portes et secrets :** Portes verrouillées nécessitant des clés, murs cachés avec secrets.
- **Collectibles :** Trésors, clés et autres objets à ramasser.
- **Interactions environnementales :** Par exemple, tirer sur des barils explosifs ou déclencher des pièges.

---

### 🟢 COULD (Bonus)

- **Gestion des étages :** Mécanique pour se déplacer entre différents niveaux.
- **Système de santé avancé :** Effets de santé tels que saignements ou bandages.
- **Armes spéciales :** Armes uniques avec des effets spéciaux.
- **Météo dynamique :** Conditions météorologiques changeantes affectant la visibilité et le gameplay.
- **Niveaux de difficulté :** Différents niveaux ajustant les paramètres du jeu.
- **Score et temps :** Système de score et de chronométrage pour mesurer la performance du joueur.
- **Environnement destructible :** Éléments du décor pouvant être détruits ou modifiés.
- **Formes complexes :** Affichage et gestion de formes autres que des carrés.
- **Éditeur de carte.**