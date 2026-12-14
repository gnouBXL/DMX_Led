# Matériel

## Cartes

| Carte | Environnement | GPIO LED | État |
|---|---|---|---|
| ESP32-S3 DevKitC-1 (flash 8 Mo) | `esp32-s3-devkitc-1` | 4, 5, 6, 7 | Compile, à essayer |
| ESP32 DevKit (flash 4 Mo) | `esp32dev` | 18, 19, 21, 22 | Compile, à essayer |
| Gledopto GL-C-010WL | Étape 6 | 2 et 16 | **Ne pas flasher** : pas d'USB, donc pas de retour facile sans mise à jour par Wi-Fi |

## Ajouter une carte

1. Ajoute son bloc dans `firmware-v2/src/boards/Board.h` : nom et GPIO.
2. Ajoute son environnement dans `firmware-v2/platformio.ini`.
3. Compile, puis note le résultat dans le tableau ci-dessus.

## Adapter un produit du commerce

Beaucoup de contrôleurs LED Wi-Fi contiennent un ESP, mais pas tous. À vérifier **avant de flasher** :

- [ ] **Alimentation :** basse tension uniquement (5, 12 ou 24 V). Ne jamais ouvrir ni brancher en USB un appareil relié au 230 V.
- [ ] **Puce :** lire son marquage. ESP32, ESP32-S3 ou ESP32-C3 : possible. Beken (BK72xx), Realtek ou autre : ce firmware ne fonctionnera pas.
- [ ] **Indice favorable :** le produit est vendu avec WLED.
- [ ] **LED :** adressables (fil de données) ou simple ruban RGB (PWM) ? Ce firmware ne gère que les WS2812B.
- [ ] **Accès :** port USB, ou pastilles TX, RX, GND, 3V3 et GPIO0.
- [ ] **GPIO :** relever ceux des LED, du micro, des boutons et des relais, par exemple dans les réglages de WLED.
- [ ] **Taille de la flash :** au moins 4 Mo.

**Toujours sauvegarder le firmware d'origine d'abord :**

```bash
esptool.py --port /dev/cu.XXXX flash_id
esptool.py --port /dev/cu.XXXX read_flash 0 0x400000 sauvegarde.bin   # 0x400000 = 4 Mo, 0x800000 = 8 Mo
```

Si la flash est chiffrée ou le démarrage sécurisé activé, la sauvegarde ne sera pas réutilisable : choisir un autre produit.

La sauvegarde peut contenir le mot de passe Wi-Fi : ne pas la publier.

### Fiche à remplir

| Champ | Valeur |
|---|---|
| Produit, version et lien | |
| Puce et taille de la flash | |
| Alimentation et courant maximal | |
| GPIO : LED, micro, bouton, relais | |
| Méthode de flash | |
| Sauvegarde faite et retour testé | |
