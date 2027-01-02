# Protocole frontend ⇄ backend C++

Une seule connexion **WebSocket**, messages **JSON texte**. Par défaut le frontend se connecte à `/ws`
(en dev, Vite redirige `/ws` vers `ws://localhost:8080`, voir `vite.config.ts`).

Les types TypeScript correspondants sont dans `src/api/types.ts`. Côté C++, `nlohmann/json` + une lib
WebSocket (IXWebSocket, Boost.Beast, uWebSockets…) suffisent.

## 1. Forme des messages

Requête (frontend → backend) :

```json
{ "id": 12, "method": "getMap", "params": { "id": "smoke_limiter" } }
```

Réponse (backend → frontend), avec le même `id` :

```json
{ "id": 12, "result": { ... } }
{ "id": 12, "error": "Calculateur non connecté" }
```

Événement poussé par le backend (sans `id`) :

```json
{ "event": "status", "data": { ... } }
{ "event": "frame",  "data": { ... } }
```

Le frontend abandonne une requête après 10 s sans réponse.

## 2. Méthodes

| Méthode        | params                                   | result                   |
|----------------|------------------------------------------|--------------------------|
| `listPorts`    | `{}`                                     | `string[]`               |
| `listMaps`     | `{}`                                     | `MapInfo[]`              |
| `getMap`       | `{ "id": string }`                       | `MapData`                |
| `writeCells`   | `{ "id": string, "cells": CellWrite[] }` | `null`                   |
| `listChannels` | `{}`                                     | `LiveChannel[]`          |
| `connect`      | `ConnectionSettings`                     | `null`                   |
| `disconnect`   | `{}`                                     | `null`                   |

`connect` peut répondre tout de suite : l'avancement (`connecting` → `connected` ou `error`) passe par
l'événement `status`.

### MapInfo

```json
{
  "id": "smoke_limiter",
  "name": "Smoke limiter",
  "category": "Limiteurs",
  "description": "Limiteur de fumée",
  "address": 369632,
  "rows": 16,
  "cols": 16,
  "dataType": "u16",
  "factor": 0.01,
  "offset": 0,
  "unit": "mg/stk",
  "decimals": 2,
  "min": 0,
  "max": 90
}
```

- `dataType` : `u8`, `s8`, `u16` ou `s16`.
- valeur physique = `raw * factor + offset`.
- `min` / `max` (facultatifs) : bornes physiques. Le frontend les impose à chaque modification.

### MapData

```json
{
  "id": "smoke_limiter",
  "x": { "name": "Masse d'air", "unit": "mg/stk", "values": [150, 200, 250], "channel": "maf" },
  "y": { "name": "Régime", "unit": "rpm", "values": [750, 1000, 1250], "channel": "rpm" },
  "raw":      [[784, 1045, 1306], [784, 1045, 1306], [784, 1045, 1306]],
  "original": [[784, 1045, 1306], [784, 1045, 1306], [784, 1045, 1306]]
}
```

- `raw[row][col]` : `rows` lignes de `cols` valeurs. La ligne suit l'axe Y, la colonne l'axe X.
- `raw` = ce qui est **actuellement en RAM** (ou dans le fichier si pas de live tuning).
- `original` = la référence (flash / fichier d'origine), utilisée pour le Δ et le bouton « Original ».
- Valeurs d'axes **physiques et strictement croissantes**. Le backend décode les axes EDC15.
- `channel` (facultatif) : id du canal live qui pilote cet axe. Sans lui, pas de pointeur live sur la map.
- Map à une dimension : `rows = 1`, `y.values = [0]`. Valeur seule : `rows = cols = 1`.

### CellWrite (live tuning)

```json
{ "id": "smoke_limiter", "cells": [ { "row": 3, "col": 5, "raw": 2010 } ] }
```

Valeurs **brutes**, déjà arrondies et bornées par le frontend. Le backend écrit en RAM et ne répond
qu'une fois l'écriture confirmée par le calculateur (ou renvoie `error`). Les cellules sont envoyées par
lots (anti-rebond de 150 ms côté frontend). Une seule écriture à la fois par map.

### LiveChannel

```json
{ "id": "rpm", "name": "Régime", "unit": "rpm", "min": 0, "max": 5000, "decimals": 0 }
```

### ConnectionSettings

```json
{ "protocol": "KWP2000", "port": "COM3", "baudrate": 10400, "autoReconnect": true }
```

`autoReconnect` est géré par le frontend (il relance `connect` 3 s après une perte du lien). Le backend
peut l'ignorer.

## 3. Événements

### status

À envoyer à la connexion du WebSocket, puis à chaque changement d'état.

```json
{
  "event": "status",
  "data": {
    "state": "connected",
    "protocol": "KWP2000",
    "port": "COM3",
    "sampleRate": 24.8,
    "ecu": {
      "partNumber": "038906019FR",
      "softwareVersion": "1039S02900 1166",
      "hardwareNumber": "0281010302",
      "description": "1,9l R4 EDC  G000SG"
    },
    "error": null
  }
}
```

`state` : `disconnected`, `connecting`, `connected` ou `error` (avec `error` renseigné).
`sampleRate` : fréquence réelle des trames live, mesurée par le backend.

### frame

Une trame par cycle de mesure, uniquement quand `state = connected`.

```json
{ "event": "frame", "data": { "t": 123456, "values": { "rpm": 2150, "iq": 31.4, "maf": 612, "boost": 1980 } } }
```

- `t` en millisecondes, monotone (horloge du backend, pas l'heure murale).
- `values` en unités physiques. Un canal absent d'une trame est simplement ignoré.

## 4. Ce que fait déjà le frontend

- Conversions brut ⇄ physique, arrondis, bornes du type et de la map.
- Annuler / refaire, historique, différence avec l'original.
- Lots d'écriture RAM et suivi des cellules en attente. À chaque (re)connexion, le frontend relit
  chaque map ouverte pour savoir ce qu'il y a vraiment en RAM.
- Enregistrement des logs, export / import CSV, relecture.

Le backend n'a donc qu'à : décoder les maps et les axes, parler KWP au calculateur, écrire la RAM et
diffuser les mesures.
