# PS4 Home Editor — édition personnalisée

Version personnalisée de **PS4 Home Editor**, sous licence GNU GPL v3.0.

## Fonctions héritées du projet original

- Modifier le nom des applications et des jeux
- Remplacer les icônes des applications
- Afficher ou masquer les applications
- Réorganiser les tuiles de l'écran d'accueil
- Modifier les restrictions d'âge
- Modifier l'emplacement d'affichage des applications
- Autoriser ou empêcher la suppression d'une application
- Restaurer les applications homebrew manquantes avec la reconstruction de la base de données
- Appliquer un réglage à plusieurs utilisateurs
- Prévisualiser l'écran d'accueil pendant les modifications
- Créer des sauvegardes automatiques de la base de données

## Objectifs de cette version

- Traduire l'interface de l'application en français
- Étudier la personnalisation des icônes de la zone de fonctions (Notifications, Amis, Événements, Messages, Trophées, Paramètres, Alimentation)
- Étudier les possibilités de réorganisation et de masquage des éléments système
- Préparer une compilation automatisée du PKG avec GitHub Actions

**Important :** les fonctions de la zone de fonctions ne sont pas encore implémentées. Le code original modifie principalement la base de données des applications de l'écran d'accueil. La personnalisation de la zone de fonctions relève aussi du système de thèmes PS4 et doit être développée et testée séparément.

## Compilation

La compilation du projet original nécessite notamment :

- OpenOrbis PS4 Toolchain
- libjbc
- libSQLite
- SDL2 et les bibliothèques PS4 correspondantes

Les ressources binaires d'origine doivent également être présentes dans le dépôt avant de pouvoir produire un PKG complet.

## Projet d'origine

Code source : https://github.com/francistudor/PS4-Home-Editor

Le projet d'origine est distribué sous licence GNU General Public License v3.0. Cette version conserve cette licence.
