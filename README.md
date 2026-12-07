# Système de recyclage intelligent

Une simulation en C d'un centre de recyclage. Des capteurs signalent le niveau de remplissage des bacs de la ville, un camion collecte les bacs pleins, puis les déchets sont triés, notés et consignés dans un rapport.
Version console pour l'administrateur + interface graphique pour les clients.

## Comment l'exécuter

    make gen        # génère nos données
    make run        # la console d'administration
    make run-gui    # l'interface graphique admin/client

Pour un rapport détaillé : cat data/report.txt (après avoir quitté la console d'administration)

## Fonctionnement

- Les stations forment un arbre binaire. Des passerelles sont placées pour toutes les couvrir en répétant les messages des capteurs de chaque station.
- Dès que le bac d'une station atteint 90 %, le camion est alerté et doit le collecter.
- Les dépôts parviennent à notre centre via deposits.txt, passent par une file d'attente, puis un arbre de décision choisit la catégorie.
- Chaque catégorie possède une pile avec une capacité. À 90 %, elle est vidée pour un traitement adapté à chaque type.
- Les clients sont un tableau de structures, sauvegardé dans clients.dat.
- Les dépôts lourds ou répétés sont conservés dans une liste chaînée en attente de l'approbation de l'administrateur.
- D'autres calculs déterminent les points et le rang de chaque client selon ses contributions.

## Fichiers

- code/main.c : version console
- code/gui_client.c : version GTK
- code/waste.c : file, piles, arbre de décision, clients, fichiers
- code/network.c : arbre des stations et trajet du camion
- gen.c : génère les données de test
## Autres

- J'ai deux versions de l'interface graphique. Une version plus simple mais expressive est disponible sur demande.(via mail)
