# Maclock Plus · Guide de prise en main

**Sur le Maclock** : touchez le fond du cadran, puis **Suiv. >** pour ouvrir
le premier favori ou **Tous** pour parcourir les applications disponibles.
Le coin inférieur droit est réservé à cet accès, quel que soit le cadran.

**Dans le navigateur** : ouvrir **Maclock Plus** depuis le bureau du panneau
local. Ouvrir la rubrique voulue, régler les valeurs puis enregistrer.
« Recharger » remplace les modifications non enregistrées. Les réglages Plus
restent sur l’appareil, dans un espace distinct de la sauvegarde v3. Les noter
séparément avant de changer de carte. L’heure de référence est celle du Maclock.

## Applications Macintosh

Le cadran conserve son thème et ne fait pas partie des 17 applications.
Les boutons du bas changent d’application en boucle. Ceux du dessus agissent
sur son contenu. Pour revenir au cadran, touchez en dehors de la fenêtre
(barre de menus ou marge), touchez la case à gauche du titre ou appuyez sur
**Clock**. **Alarm** ouvre les alarmes et minuteurs même sans widget. La molette
règle la luminosité sur le cadran et parcourt les applications, sauf dans
Diagnostic où elle est testée. Sans écran tactile : **Configuration → Système
→ Outils → Apps**, tournez la molette puis validez avec le capteur supérieur.

Dans le panneau web, ouvrez **Apparence → Ordre des apps et favoris**.
Utilisez ↑ et ↓, cochez les favoris puis enregistrez. Réglez la durée du bandeau
(3 s par défaut), la molette et le délai de retour (120 s, 0 pour désactiver).
La lecture, une partie en cours ou une notification suspendent le retour.
Sans favori disponible, les flèches parcourent tous les écrans utilisables.

Les applications sans données disparaissent sans perdre leur ordre ni leur
sélection. Home exige une connexion MQTT et au moins une tuile avec une valeur
reçue, y compris OFF ou 0. Messages, Agenda et RSS demandent respectivement un
message conservé, un événement ou un titre. Monde, Mois et Décompte nécessitent
une heure fiable. Retirer toutes les villes ou effacer la cible puis enregistrer
masque l’application correspondante. Jukebox nécessite un MP3 reconnu dans
`/jukebox` ou l’un de ses sous-dossiers.

Dans **Éditeur de cadrans**, sélectionnez un calque puis **Action au toucher**,
ou ajoutez une zone invisible. La dernière zone visible superposée est prioritaire.
Si sa destination est indisponible, le bandeau s’affiche. Les cadrans existants
sans raccourci restent utilisables. Sur les modèles fournis, la date ouvre le
mois et les valeurs météo ouvrent l’historique quand il est disponible.

## Sur l’horloge

| Fonction | Utilisation |
| --- | --- |
| Minuteurs | Sélectionner l’un des trois minuteurs, démarrer, suspendre, reprendre ou réinitialiser. Les autres continuent indépendamment. Régler la durée dans Alarm ou sur le web. |
| Disquette intelligente | Choisir séparément quoi faire à l’insertion et au retrait : son, minuteur libre, économiseur sélectionné ou rien. Le contact détecte une présence, pas l’identité de la disquette. |
| Rotation des cadrans | Créer une liste ordonnée de 16 cadrans maximum. Rotation à intervalle fixe, par jour à partir du lundi ou par météo (soleil, nuages, pluie). La désactiver pour retrouver le cadran manuel. |
| Pomodoro | Configurer travail, pause et objectif. Sur l’appareil, démarrer, suspendre ou reprendre. La session se réinitialise à l’enregistrement des paramètres ou au redémarrage. |
| Calendrier rétro | Parcourir les mois avec −1 et +1. Le jour courant est inversé et les événements de l’agenda sont signalés par un point. Touchez une date pour la sélectionner. Auj. revient au mois courant. |
| Historique météo | Courbes sur 6 ou 24 h dès deux relevés consécutifs, et sur 6, 12 ou 24 h dans Maclock Plus sur le web. Température et pression (BMP5xx) ou humidité (HTU2x), échantillons de 10 min conservés en RAM jusqu’au redémarrage. Les lacunes restent vides. |
| Prévisions barométriques | Sans réseau, le BMP5xx donne une tendance indicative après 19 mesures consécutives, soit environ 3 heures. Une variation estimée d’au moins ±1,5 hPa suggère une amélioration ou une dégradation. Ce n’est pas une alerte météo. |
| Horloge mondiale | Ajouter jusqu’à quatre villes avec décalage en minutes par rapport au Maclock. Ajuster les décalages au changement d’heure si nécessaire. |
| Compte à rebours | Entrer une date et une heure locales, puis ouvrir la page du décompte. À échéance, il reste à zéro. |
| Thèmes système | Choisir classique, négatif, ambre, phosphore ou papier. Les applications conservent le style Macintosh ; les images enregistrées et Mini vMac restent inchangés. |
| Mini-jeux natifs | **Reflex** : toucher Stop après GO. **Memory** : reproduire la séquence A/B/C une fois masquée, jusqu’à neuf symboles. |
| Animal virtuel | Nourrir Pixel, jouer ou l’endormir. Ses jauges évoluent toutes les dix minutes et se réinitialisent au démarrage. |
| Mode terminal | Consulter la version et le temps de fonctionnement, le réseau ou la synchronisation RTC. Aucun shell distant. |
| Fausses erreurs | Parcourir les messages humoristiques sur la page PARODY. Ils ne remplacent jamais les vraies alertes. |
| Jukebox | Choisir jusqu’à 12 MP3 de `/jukebox` dans l’ordre souhaité. Liste vide : tous les MP3 lisibles de ce dossier uniquement. Les sons système et les fichiers de `/downloaded` sont exclus. Dans le simulateur, déposer les fichiers dans `data/jukebox/` puis redémarrer. |
| Diagnostic interactif | Vérifier les coordonnées, le codeur et les boutons. RGB fait défiler cinq couleurs. I²C interroge les adresses connues. Son joue un effet de test. |

## Économiseurs

Le [studio d’économiseurs](SAVER-STUDIO.md) permet de composer une scène
animée depuis le panneau web puis de la lire sur l’horloge sans navigateur.

## Création de cadrans

Ouvrir **Éditeur de cadrans**, et non la rubrique Maclock Plus. Les contrôles
sont dans les volets de propriétés et les menus de l’éditeur.

| Fonction | Utilisation |
| --- | --- |
| Widgets personnalisables | Ajouter une valeur dynamique, choisir taille, couleur et alignement puis déplacer le calque. |
| Historique | Annuler et rétablir les modifications du projet courant avec le menu Édition ou Ctrl/⌘ Z et Maj Ctrl/⌘ Z. L’historique est local à la session. |
| Boutique de cadrans | Prévisualiser les quatre modèles intégrés hors ligne ou charger un catalogue HTTPS compatible. Installer ajoute une copie sans remplacer les modèles existants. |
| Générateur | Essayer « horloge analogique sombre, date et météo, accent bleu ». Le mode local interprète des mots-clés. Une URL facultative permet de brancher son propre service de génération. |
| Import de polices | Sélectionner une police TTF/OTF dont vous avez les droits. Le navigateur convertit le texte **fixe** en image PNG. La police n’est pas installée sur la carte. |
| Animations de calques | Choisir glissement, flottement ou rebond sur huit calques maximum. Régler la période et la distance signée. |
| GIF animés | Importer un GIF dans le cadran. Le navigateur le réduit si nécessaire à 32 images maximum dans un atlas PNG. Deux animations GIF maximum par projet. |
| Export ZIP universel | Fichier → exporter une archive. Le ZIP contient le manifeste et les ressources utilisées. Pour un son de chargement personnalisé, fournir le MP3 local demandé. Importer dans le bon éditeur sous un nouvel identifiant. |

Le générateur distant reçoit un POST JSON avec `prompt` et `vocabulary`.
Il doit renvoyer **un objet** de la forme ci-dessous. Le catalogue accepte
le même format dans une liste `{"faces":[…]}`. Autoriser l’origine du panneau
dans la configuration CORS du serveur. Aucun fournisseur n’est activé par défaut.

```json
{"name":"Minuit","layout":"digital","background":"#101820","ink":"#ffffff","accent":"#4488ff","fields":["date","weather"],"seconds":true}
```

## Réseau et accès local

Réserver ces fonctions à un réseau privé de confiance. L’accès Web de cinq
minutes se déverrouille **sur le Maclock** dans Système → Wi-Fi. Il s’agit
d’une autorisation pour le réseau local, pas d’un compte personnel. Les
configurations réseau Plus, l’historique des notifications et les valeurs
reçues ne sont pas inclus dans les sauvegardes.

| Fonction | Utilisation |
| --- | --- |
| Variables MQTT | Configurer le courtier puis jusqu’à six sujets de valeur. Insérer par exemple `{mqtt.1}` dans un calque texte. |
| Centre de notifications | Parcourir les huit derniers messages reçus et marquer les messages lus. Les alertes prioritaires portent un point d’exclamation. |
| Tableau Home Assistant | Relier jusqu’à quatre tuiles aux sujets MQTT d’état. Ajouter un sujet de commande pour envoyer ON ou OFF. Il ne s’agit pas d’un accès direct à l’API Home Assistant. |
| Webhooks | Configurer une URL pour chaque mouvement de disquette. Le bouton de test envoie un vrai POST. Préférer HTTPS. |
| Calendrier iCal | Utiliser un flux ICS direct, avec récurrences déjà développées. Les dates UTC utilisent le décalage configuré. Les autres sont lues en heure locale. |
| Flux RSS | Deux sources RSS ou Atom. Afficher les huit premiers titres de chacune. Comme l’agenda : flux UTF-8 direct, non compressé, 48 Kio maximum, actualisé toutes les 30 minutes. |
| API WebSocket | Ouvrir État en direct pour suivre horloge, minuteur, disquette et Wi-Fi chaque seconde. Un client à la fois, lecture seule. |
| Miroir de l’écran | Après déverrouillage physique, quitter la page Wi-Fi et ouvrir **Miroir de l’écran** directement sur le bureau web (`#mirror`). **Auto** choisit le plus grand zoom entier qui tient en largeur : 1× (304 × 224), 2× (608 × 448) ou 3× (912 × 672). Un zoom manuel plus large se parcourt par défilement. |

Cocher **Activer les commandes** pour cliquer sur l’écran et utiliser les
commandes du boîtier. Au-dessus, **Touch** simule le capteur supérieur
(réveil de l’écran, répétition d’alarme ou validation sans écran tactile).
En dessous, **Alarm** et **Clock** simulent des pressions brèves. Faire glisser
la molette, utiliser la roue de la souris en la survolant ou cliquer sur − / +.
Elle règle la luminosité ou change d’application selon l’écran actif.
L’étalonnage, l’autorisation Wi-Fi et Mini vMac restent hors du miroir.

Détails techniques : [Maclock Plus](MACLOCK-PLUS.md), [intégrations](NETWORK-PLUS.md)
et [autorisations](local-access.md).
