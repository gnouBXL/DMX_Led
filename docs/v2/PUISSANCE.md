# Gestion de la puissance

Réglages inspirés des contrôleurs micro-SFX de GarageCube (mA par LED, courant maximal, courant estimé, action en cas de perte du signal). Le calcul est propre à ce projet.

> **C'est une estimation, pas une mesure.** Elle ne remplace ni un fusible, ni des câbles et une alimentation adaptés.

## Réglages

| Réglage | Défaut | Conseil |
|---|---|---|
| Limite totale | 500 mA | Environ 80 % du courant de l'alimentation |
| Limite de la sortie | Aucune | Selon le câble et le connecteur |
| mA par LED | 60 | Le courant d'une LED en blanc. 60 est prudent pour une WS2812B ; les micro-SFX étaient réglés sur 35 |
| Repos par LED | 1 mA | Une LED adressable consomme même éteinte |

La limite de 500 mA est une sécurité : la page affiche « à régler » tant qu'une valeur n'a pas été saisie.

## Calcul

```
courant = nb LED × repos + somme(R+V+B) / 765 × (mA par LED − repos) × luminosité
```

Exemple : 300 LED en blanc à 60 mA demandent 18 A. Avec une limite de 8 A, la lumière est réduite pour rester dessous.

## Comportement

- **Un seul facteur pour toutes les bandes :** les couleurs et l'équilibre entre bandes sont conservés.
- **Baisse immédiate, remontée en 1 seconde :** évite que la lumière pompe.
- **Démarrage progressif :** la lumière monte de 0 à 100 % en 1 seconde.
- **Repos trop élevé :** si les LED éteintes dépassent déjà la limite, tout reste noir et la page le signale.
- **Aucun contournement :** Art-Net, visuel autonome et tests passent tous par `LedController::show()`.

## Vérifier sur le vrai matériel

1. Règle la limite à 1 000 mA et allume une trentaine de LED en blanc.
2. Mesure le courant de l'alimentation des LED avec une pince ou un multimètre adapté.
3. Compare avec « Courant estimé », puis ajuste « mA par LED ».
4. Éteins les LED et compare de la même façon le courant de repos.
