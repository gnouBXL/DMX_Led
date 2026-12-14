# DMX_Led V2 — plan

## But

Créer un visuel dans TouchDesigner, puis le faire jouer par un ESP **sans ordinateur**. L'ESP garde une page web de réglages et peut aussi recevoir l'Art-Net.

**Premier visuel :** un bruit noir et blanc coloré par une ramp. Le son agit sur la vitesse de défilement et d'autres réglages. Sortie sur 1 ou 2 bandes LED.

## Étapes

| # | Étape | État |
|---|---|---|
| 1 | Puissance : limiteur, estimation, perte de signal, plusieurs cartes | Codée, à essayer sur ESP |
| 2 | Visuel : bruit + ramp, comparé à TouchDesigner sur les mêmes LED | À faire |
| 3 | Page web : réglages du visuel, mode Autonome / Art-Net / Auto | À faire |
| 4 | Son : micro et liaisons (« grave → vitesse ») | À faire |
| 5 | Export depuis TouchDesigner (fichier JSON, sans recompiler) | À faire |
| 6 | Gledopto GL-C-010WL et mise à jour par Wi-Fi | À faire |

## Principe de la conversion

On ne convertit pas n'importe quel réseau. Le visuel est construit avec quelques blocs, qui ont chacun leur équivalent dans l'ESP.

| Bloc | TouchDesigner | ESP |
|---|---|---|
| Bruit | GLSL TOP fourni | La même formule en C++ |
| Couleur | Ramp TOP + Lookup TOP | Table de 256 couleurs |
| Son | Niveaux grave, médium, aigu | Micro I2S et même analyse |
| Liaisons | Source → réglage, avec une quantité | Même tableau |
| LED | Position de chaque LED dans l'image | Même liste |

Contraintes dans TouchDesigner :

1. Pas de Noise TOP standard : sa formule exacte n'est pas garantie sur l'ESP.
2. Bruit noir et blanc + ramp, plutôt que bruit couleur : un seul bruit à calculer au lieu de trois.
3. Le son modifie la vitesse à travers un Speed CHOP, jamais en multipliant le temps : sinon l'image saute.
4. Pas de feedback, de flou, de vidéo ni de 3D dans la première version.

## Décisions

- **La V1 reste intacte** dans `firmware/`. La V2 est dans `firmware-v2/`, développée sur la branche `v2`.
- **La V2 ne publie pas de release** pour l'instant : le flash du dashboard utilise la dernière release, qui doit rester la V1.
- **La puissance passe en premier** : un bruit lumineux peut allumer toutes les LED à la fois.

## Questions ouvertes

- Son : micro sur l'ESP ou entrée ligne ?
- LED : ruban droit ou matrice ? Par défaut, un ruban droit.
