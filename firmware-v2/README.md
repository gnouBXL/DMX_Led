# DMX_Led V2 — firmware

Contrôleur LED pour ESP32 : réception Art-Net, visuel autonome et limite de courant.
La V1 reste disponible dans [`../firmware`](../firmware).

> **État : v2-0.1.0, étape 1 sur 6.** Le firmware compile et le limiteur est testé sur ordinateur.
> **Il n'a pas encore été essayé sur un ESP réel.**

## Nouveautés par rapport à la V1

- **Limiteur de courant** total et par sortie : [PUISSANCE.md](../docs/v2/PUISSANCE.md).
- **Perte de l'Art-Net** au choix : noir, dernière image ou visuel autonome.
- **Plusieurs cartes** avec le même code : [MATERIEL.md](../docs/v2/MATERIEL.md).
- **Page web incluse dans le firmware** : plus besoin de `uploadfs`.
- **Corrections :**
  - les effets visent la bonne bande, même si une bande précédente est désactivée ;
  - l'arc-en-ciel respecte la luminosité globale et fonctionne au-delà de 255 LED ;
  - les boutons de test restent prioritaires pendant la réception Art-Net, sans modifier le visuel autonome ;
  - les réglages hors limites sont corrigés à l'enregistrement et au démarrage.

## Compiler et flasher

```bash
cd firmware-v2
pio test -e native                          # tests sur l'ordinateur, sans ESP
pio run                                     # compile toutes les cartes
pio run -e esp32-s3-devkitc-1 -t upload     # flashe une carte en USB
pio device monitor
```

**Avant le premier allumage**, commence avec une trentaine de LED. La limite est de 500 mA tant qu'elle n'est pas réglée dans la page web.

Les réglages de la V1 (Wi-Fi, bandes, univers) sont repris sur la même carte. Pour revenir à la V1, reflashe `../firmware` avec `upload` puis `uploadfs`.

## API

Celle de la V1, avec ces ajouts :

| Route | Ajout |
|---|---|
| `GET /api/power` | `estimatedMa`, `requestedMa`, `maxTotalMa`, `limited`, `idleTooHigh`, `configured`, `outputs[]` |
| `GET /api/status` | `board`, `power` |
| `GET` / `POST /api/config` | `signalLoss` (0 noir, 1 dernière image, 2 autonome), `maxTotalMa`, `idleMaPerLed`, et par bande `maPerLed`, `maxMa` |
| `POST /api/test` | `mode: "off"` met fin au test, au lieu d'éteindre la bande |

## Organisation

| Dossier | Rôle |
|---|---|
| `lib/PowerLimiter` | Calcul du courant, sans dépendance à l'ESP |
| `src/boards` | GPIO et nom de chaque carte |
| `src/leds` | Dessin et envoi. `LedController::show()` est le seul point de sortie vers les LED |
| `src/network`, `src/web` | Wi-Fi, Art-Net, découverte, page web |
| `test` | Tests du limiteur |

## Limites connues

- 4 sorties et 300 LED par sortie au maximum.
- LED de type WS2812B en ordre GRB uniquement.
- Univers Art-Net de 0 à 255, comme en V1, même si la page permet d'en saisir davantage.
- Pas encore de mise à jour par Wi-Fi.
