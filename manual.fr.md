# Manuel d’utilisation de Maclock

[English](manual.md) · **Français** · [Español](manual.es.md) ·
[Deutsch](manual.de.md) · [Italiano](manual.it.md)

Ce manuel explique l’utilisation de Maclock. Pour l’assemblage et
l’installation, consultez le [guide de construction](BUILD.md).

## 1. Découvrir Maclock

Maclock possède un écran tactile, une molette, deux boutons en façade, un
capteur tactile supérieur et un levier de disquette.

| Commande | Horloge | Émulateur Macintosh |
| --- | --- | --- |
| Molette | Luminosité, ou navigation sans écran tactile | Luminosité |
| Horloge | Configuration, arrêter une alarme, réveiller l’écran | Entrée |
| Alarme | Alarmes et minuteur, répétition, réveiller l’écran | Échap |
| Horloge + Alarme | Configuration | Quitter proprement l’émulateur |
| Écran tactile | Menus et pointeur | Déplacer le pointeur |
| Capteur supérieur | Luminosité maximale temporaire ou répétition | Clic souris |

### Sans écran tactile

Tournez la molette pour déplacer la sélection clignotante et touchez le
capteur supérieur pour valider. Sur l’horloge et les économiseurs, la molette
règle toujours la luminosité. L’étalonnage et l’émulateur restent indisponibles
jusqu’au rebranchement de l’écran tactile et au redémarrage.

![Sélection par molette autour de Général](img/manual/touchless-focus.png)

## 2. Premier démarrage

1. Branchez Maclock.
2. Insérez la disquette lorsque les symboles alternés apparaissent.
3. Attendez la fin du démarrage.
4. Le cadran choisi s’affiche.

| Configuration | Horloge Macintosh |
| --- | --- |
| ![Accueil de la configuration](img/manual/fr/configuration-hub.png) | ![Cadran Macintosh](img/manual/clock-macintosh.png) |

Si un avertissement réapparaît après un redémarrage, consultez le
[dépannage](TROUBLESHOOTING.md).

## 3. Configuration

Depuis l’horloge, appuyez sur **Horloge**. Vous pouvez aussi maintenir ce
bouton pendant la mise sous tension. Les quatre rubriques sont :

- **Général** — langue, région, date et heure.
- **Affichage** — cadrans, apparence, économiseurs et mode nuit.
- **Son** — carillon, sons, volume et heures silencieuses.
- **Système** — démarrage, Wi-Fi, mises à jour, outils et À propos.

Utilisez **Sections** pour revenir au choix des rubriques et **Quitter** pour
revenir à l’horloge.

### Choisir le mode de démarrage

Ouvrez **Système > Démarrage**. Les grands boutons ouvrent immédiatement
l’horloge ou l’émulateur. **Démarrage : Horloge/Émulateur** choisit le mode du
prochain allumage. Vous pouvez aussi conserver la dernière luminosité, choisir
le minimum visible ou le maximum.

| Luminosité au démarrage | Mode de démarrage |
| --- | --- |
| ![Préférences de luminosité](img/manual/fr/preferences.png) | ![Choix horloge ou émulateur](img/manual/fr/start-mode.png) |

## 4. Langue, région, date et heure

Dans **Général > Langue**, choisissez English, Français, Español, Deutsch ou
Italiano. Dans **Général > Région**, choisissez l’ordre jour/mois/année, le
format 12/24 heures et Celsius/Fahrenheit.

La langue choisie s’applique à Maclock, au panneau de contrôle web, aux cadrans
intégrés, aux écrans de chargement, aux libellés météo et aux entrées `{tr.*}`
des projets personnalisés. Les noms de produit restent inchangés.

| Langue | Réglages régionaux |
| --- | --- |
| ![Choix de la langue](img/manual/fr/language.png) | ![Formats régionaux](img/manual/fr/regional.png) |

Pour régler l’horloge, ouvrez **Général > Date / Heure**, sélectionnez une
valeur puis utilisez **-** et **+**. Un appui prolongé répète l’action.

![Réglage de la date et de l’heure](img/manual/fr/date-time.png)

## 5. Cadrans et affichage

Dans **Affichage > Cadran**, choisissez un cadran intégré ou personnalisé.
Appuyez sur **Suivant** pour ouvrir **Réglages du cadran**. Vous pouvez
régler la vitesse d’animation, le clignotement des deux-points, le mouvement
continu de la trotteuse et l’affichage des secondes. Le résultat dépend du
cadran. Sur un cadran personnalisé, **Afficher secondes** commande aussi
les calques qui dépendent de cette option.

| Cadran | Réglages du cadran |
| --- | --- |
| ![Cadran](img/manual/fr/clock-face.png) | ![Réglages du cadran](img/manual/fr/face-style.png) |

| Macintosh | Compact | Analogique |
| --- | --- | --- |
| ![Macintosh](img/manual/clock-macintosh.png) | ![Compact](img/manual/clock-compact.png) | ![Analogique](img/manual/clock-analog.png) |

| Flip | Compteur | Mac OS 8 |
| --- | --- | --- |
| ![Flip](img/manual/clock-flip.png) | ![Compteur](img/manual/clock-odometer.png) | ![Mac OS 8](img/manual/clock-macos8.png) |

Les cadrans peuvent afficher des textes traduits et un calque uniquement si
une alarme est active. L’aperçu de l’éditeur ne change pas le cadran de la Maclock.

## 6. Économiseurs d’écran

Dans le panneau web, ouvrez **Économiseur d’écran → Éditeur d’économiseurs**
pour créer votre propre animation. [Guide détaillé du studio](docs/SAVER-STUDIO.md).


Ouvrez **Affichage > Économiseur**. Le bouton **Lecture** prévisualise un choix
sans modifier celui qui est enregistré. **Aléatoire** alterne les modes et
**Désactivé** coupe le lancement automatique.

![Réglages de l’économiseur](img/manual/fr/screensaver.png)

| After Dark | Champ d’étoiles | Mac rebondissant |
| --- | --- | --- |
| ![](img/manual/screensaver-after-dark.png) | ![](img/manual/screensaver-starfield.png) | ![](img/manual/screensaver-bouncing-mac.png) |

| Pluie Matrix | Tuyaux | Horloges volantes |
| --- | --- | --- |
| ![](img/manual/screensaver-matrix-rain.png) | ![](img/manual/screensaver-pipes.png) | ![](img/manual/screensaver-flying-clocks.png) |

| Grille-pain volants | Bandeau | Horloge pluie numérique |
| --- | --- | --- |
| ![](img/manual/screensaver-flying-toasters.png) | ![](img/manual/screensaver-marquee.png) | ![](img/manual/screensaver-digital-rain-clock.png) |

| Mystify | Aquarium | Jeu de la vie |
| --- | --- | --- |
| ![](img/manual/screensaver-mystify.png) | ![](img/manual/screensaver-aquarium.png) | ![](img/manual/screensaver-life.png) |

| Labyrinthe | Parade d’erreurs | Fenêtre pluvieuse |
| --- | --- | --- |
| ![](img/manual/screensaver-maze.png) | ![](img/manual/screensaver-error-parade.png) | ![](img/manual/screensaver-rainy-window.png) |

| Feux d’artifice | Diaporama photo |
| --- | --- |
| ![](img/manual/screensaver-fireworks.png) | ![](img/manual/screensaver-photo-slideshow.png) |

L’application Économiseur du panneau web permet d’ajouter, voir et supprimer
les photos du diaporama.

## 7. Mode nuit

Dans **Affichage > Nuit**, activez la programmation, choisissez ses heures et
décidez de réduire la luminosité ou d’éteindre l’écran. L’horloge et les
alarmes restent actives. Touchez l’écran ou le capteur, ou appuyez sur un
bouton frontal, pour réveiller temporairement l’affichage.

| Horaire | Comportement |
| --- | --- |
| ![](img/manual/fr/night-schedule.png) | ![](img/manual/fr/night-behavior.png) |

## 8. Alarmes

Appuyez sur **Alarme**, choisissez **Alarme** puis l’une des huit alarmes.
Réglez l’heure, la répétition hebdomadaire ou unique, le libellé, le son et le
volume. Le volume progressif et l’écran lever de soleil sont facultatifs.
Terminez avec **Enregistrer**.

| Choix | Alarme | Heure |
| --- | --- | --- |
| ![](img/manual/alarm-timer-home.png) | ![](img/manual/alarm-selection.png) | ![](img/manual/alarm-time.png) |

| Jours | Son | Volume |
| --- | --- | --- |
| ![](img/manual/alarm-days.png) | ![](img/manual/alarm-sound.png) | ![](img/manual/alarm-volume.png) |

La prochaine alarme est affichée. Une alarme unique se désactive après avoir
sonné. Pour répéter, appuyez sur **Alarme**, touchez le capteur supérieur ou
choisissez **Répéter 9 min**. Pour arrêter, appuyez sur **Horloge** ou
choisissez **Arrêter**.

## 9. Minuteur

Dans **Alarme > Minuteur**, choisissez l’un des trois minuteurs indépendants.
Réglez la durée avec **-10**, **-1**, **+1** et **+10**, puis utilisez **Libellé**
pour choisir un nom ou saisissez-le dans le panneau web. Appuyez sur **Démarrer**.
**Arrêter** ne concerne que le minuteur sélectionné. Le cadran affiche le
décompte le plus court. Les sonneries se succèdent après les alarmes.
Après un redémarrage, seuls les réglages sont conservés.

![Réglage du minuteur](img/manual/timer-editor.png)

## 10. Carillon horaire

Dans **Son**, choisissez aucun carillon, toutes les heures ou tous les quarts
d’heure, puis le son, le volume et les heures silencieuses.

| Fréquence | Son | Volume | Silence |
| --- | --- | --- | --- |
| ![](img/manual/fr/chime-mode.png) | ![](img/manual/fr/chime-sound.png) | ![](img/manual/fr/chime-volume.png) | ![](img/manual/fr/quiet-hours.png) |

## 11. Wi-Fi et météo

Le Wi-Fi reste facultatif. Ouvrez **Système > Wi-Fi > Configurer le Wi-Fi**,
scannez le QR code, choisissez votre réseau, saisissez son mot de passe puis
votre ville et pays. Une fois connecté, Maclock règle l’heure, affiche la
météo, recherche les mises à jour et propose son panneau web.

| Wi-Fi | QR de configuration |
| --- | --- |
| ![](img/manual/fr/wifi.png) | ![](img/manual/wifi-setup-qr.png) |

## 12. Panneau de contrôle web

**[Maclock Plus : bureau et applications](docs/MACLOCK-PLUS.fr.md)** · Sur l’appareil,
ouvrir **Configuration → Système → Outils → Maclock Plus**. Dans le navigateur,
choisir **Maclock Plus** ou **Éditeur de cadrans** pour les outils de création.

Pour les sauvegardes, les fichiers Mini vMac, les identifiants MQTT et les mises à jour, sélectionnez **Système → Wi-Fi → Web : 5 min** sur le Maclock. Tous les clients du réseau local y ont alors accès. **Verrouiller** ferme la fenêtre. Fournissez vos propres fichiers pour l’émulateur : le firmware standard ne les télécharge pas.

Depuis un appareil du même réseau, ouvrez l’adresse indiquée dans
**Système > Outils > Diagnostic**. Sur ordinateur, cliquez une fois pour
sélectionner et deux fois pour ouvrir ; sur écran tactile, touchez une fois.
Fermez la fenêtre ou cliquez à l’extérieur pour revenir au lanceur.

![Lanceur du panneau web](img/manual/control-panel-launcher.png)

Le panneau gère l’apparence, le lieu, les économiseurs, minuteurs, alarmes,
mode nuit, carillons, sons, mises à jour, sauvegardes et fichiers émulateur.
Une fermeture avec des modifications non enregistrées propose de continuer ou
de les abandonner.

### Éditeurs de cadrans et d’écrans de chargement

Les applications **Éditeur de cadrans** et **Éditeur d’écran de chargement**
servent à créer et enregistrer un projet, le renommer, le dupliquer, le
protéger ou le supprimer. Importez ou exportez un cadran au format JSON ; pour
un écran de chargement, utilisez JSON ou une archive ZIP afin de conserver ses
images PNG. Les PNG propres à un projet se téléversent depuis son éditeur.

L’aperçu de l’Éditeur de cadrans montre le résultat sans modifier le cadran
actif. L’éditeur d’écran de chargement peut prévisualiser les modules I2C
détectés et l’écran de chargement actuellement sélectionné. Dans
**Apparence**, choisissez l’écran de chargement à utiliser, son son et son
volume.

Dans **Gestionnaire de sons**, déposez ou choisissez un MP3, importez une URL,
recherchez MyInstants, écoutez et supprimez vos sons. Les sons intégrés ne sont
pas supprimables.

![Gestionnaire de sons](img/manual/sound-manager-web.png)

**Sauvegarde de configuration**

| Contenu du ZIP | Si la catégorie est cochée |
|---|---|
| Réglages et alarmes + MQTT | Applique les préférences et le calibrage tactile |
| Sons | Remplace les sons téléchargés de même nom |
| Cadrans | Restaure les cadrans et leurs images |
| Écrans de chargement | Restaure les écrans et leurs images |
| Photos du diaporama | Remplace les photos de même nom |
| Disquettes | Remplace les disquettes 1 à 9 présentes dans le ZIP |
| ROM | Remplace vMac.ROM si la ROM est incluse |

Les mots de passe sont exclus. Gardez le ZIP privé : les disquettes et la ROM peuvent contenir des données personnelles ou sous licence. Seuls les fichiers de même chemin sont remplacés.

Choisissez le ZIP, puis décochez les catégories à conserver sur la Maclock. Les sept
sont cochées au départ. Vérifiez les ajouts, les remplacements et l’espace libre
dans l’aperçu avant de confirmer. Les réglages incluent les alarmes, le calibrage
tactile et les préférences MQTT, sans mot de passe. En cas de conflit avec le
serveur MQTT enregistré, décochez les réglages ou effacez le mot de passe MQTT
si vous pouvez le saisir à nouveau.

L’application **MQTT** permet l’intégration facultative à une installation
domotique.

## 13. Mises à jour

Maclock vérifie les nouvelles versions en ligne. Ouvrez
**Système > Mise à jour logicielle** ou l’application web correspondante.

| Page de mise à jour | Nouvelle version |
| --- | --- |
| ![](img/manual/fr/software-update-page.png) | ![](img/manual/software-update.png) |

Choisissez **Mettre à jour**, **Plus tard** ou **Ignorer**. Gardez Maclock
alimenté et connecté au Wi-Fi jusqu’à la fin. Après une interruption,
redémarrez-le et attendez la fin de la récupération. Relancez la mise à jour si le téléchargement était incomplet. Vos sons et fichiers émulateur sont
conservés. En cas de manque d’espace, supprimez des sons inutiles.

## 14. Outils et À propos

**Système > Outils** donne accès au diagnostic et à la maintenance. Le
diagnostic indique la disponibilité des fonctions principales. **À propos**
affiche l’auteur et un QR code vers le projet.

| Outils | Diagnostic | À propos |
| --- | --- | --- |
| ![](img/manual/fr/tools.png) | ![](img/manual/diagnostics.png) | ![](img/manual/fr/about.png) |

## 15. Émulateur Macintosh

L’émulateur est disponible uniquement avec l’écran tactile. Glissez pour
déplacer le pointeur, touchez le capteur supérieur pour cliquer, utilisez
Horloge comme Entrée et Alarme comme Échap. La molette règle la luminosité.
Maintenez **Horloge + Alarme** deux secondes pour quitter proprement avant de
couper l’alimentation.

| À propos de ce Macintosh | MacPaint |
| --- | --- |
| ![](img/emulator_about.jpg) | ![](img/emulator_paint.jpg) |

Dans le panneau web, **Fichiers Mini vMac** permet de sauvegarder, remplacer ou
ajouter des fichiers. Sauvegardez les données importantes et utilisez
uniquement les logiciels auxquels vous avez légalement droit.

## 16. Étalonnage tactile

Si les touchers ne correspondent plus aux commandes, ouvrez Configuration et
appuyez de nouveau sur Horloge. Touchez puis relâchez les quatre croix dans
l’ordre. Maclock enregistre ensuite le réglage. Appuyez sur Horloge pendant
l’étalonnage pour annuler.

![Croix d’étalonnage](img/manual/touch-calibration.png)

## 17. Maintenance et récupération

Après un téléversement LittleFS, les cadrans et écrans de chargement intégrés
sont mis à jour ; vos projets et médias modifiés doivent donc être sauvegardés
avant cette opération. Si une liste d’éditeur est vide dans le simulateur,
réinitialisez son état puis redémarrez-le : les projets intégrés seront recréés.

Si l’écran de chargement sélectionné est absent ou invalide, Maclock choisit le
premier projet valide disponible et utilise l’écran de démarrage historique en
dernier recours. Vérifiez alors le JSON du projet, ses PNG, le son et les noms
des modules I2C, puis téléversez de nouveau LittleFS si nécessaire.
