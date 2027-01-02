# EDC15 Tuner (frontend)

Interface Vite + React + TypeScript pour lister, visualiser et modifier les maps d'un EDC15, avec live
tuning en RAM, pointeur live et logs.

## Démarrer

```bash
npm install
npm run dev        # http://localhost:5173
npm run build      # build de production dans dist/
```

Par défaut l'app utilise un **backend simulé** : maps EDC15 factices et une voiture virtuelle qui roule.
La simulation lit les maps dans la « RAM », donc une modif du smoke limiter ou du driver wish change
vraiment le débit et la pression simulés.

Pour brancher le vrai backend C++ : **Paramètres → Backend → Backend C++ (WebSocket)**. Le protocole est
décrit dans [`PROTOCOL.md`](./PROTOCOL.md).

## Organisation

```
src/
  api/          types partagés, interface Backend, MockBackend (simulation), WsBackend (C++)
  services/     instance unique du backend, reconnexion auto
  store/        état (zustand) : maps, live, paramètres, buffer des trames
  lib/          opérations sur les maps (+ − % × =, lissage, interpolation), conversions, couleurs
  hooks/        pointeur live, taille d'un élément
  components/   tableau, vue 2D, vue 3D (three.js), barre d'outils, graphes de logs, statut
  pages/        Maps, Logs, Paramètres
```

## Raccourcis (page Maps)

| Touche | Action |
|---|---|
| Clic / glisser | sélection d'une cellule / d'un rectangle |
| Ctrl + clic | ajouter / retirer une cellule |
| Shift + clic | rectangle depuis la dernière cellule cliquée |
| Clic sur un en-tête | ligne / colonne entière (coin = tout) |
| Flèches, Shift + flèches | déplacer / étendre la sélection |
| Ctrl+A, Échap | tout / rien |
| + / − | ajoute / soustrait la valeur de la barre d'outils |
| S | lisser |
| H / V / B | interpolation horizontale / verticale / bilinéaire |
| Double-clic | éditer la cellule (Entrée), ou toute la sélection (Ctrl+Entrée) |
| Ctrl+Z / Ctrl+Y | annuler / refaire |
| Ctrl+C / Ctrl+V | copier / coller (compatible Excel) |

## Notes

- **Lissage** : chaque cellule sélectionnée prend une moyenne pondérée de ses 8 voisines (noyau 1-2-1).
  La force règle le mélange entre la valeur actuelle et cette moyenne. Les cellules non sélectionnées
  servent d'appui et ne bougent pas.
- **Interpolation** : droite entre les extrémités de chaque ligne ou colonne sélectionnée, en suivant les
  vraies valeurs d'axe (les points d'axe irréguliers sont respectés).
- **Garde-fou** : toute modif qui change une cellule de plus de 25 % demande une confirmation (seuil
  réglable dans Paramètres).
