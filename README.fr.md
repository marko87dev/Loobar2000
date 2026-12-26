# loobar2000

[English](README.md) · [Français](README.fr.md)

loobar2000 0.4 est un lecteur Hi-Fi personnalisable créé par marko8787dev à partir de Fooyin. Il cible Linux x86-64, Windows x86-64 et macOS sur Apple Silicon. Foobar2000 sert de référence pour la migration et la parité fonctionnelle.

[Téléchargements](https://github.com/marko87dev/Loobar2000/releases) · [Instructions de compilation](BUILD.md) · [Mémoire du projet](MEMORY.MD) · [Matrice de parité](docs/loobar2000/PARITE.md) · [Plan de développement](docs/loobar2000/PLAN.md)

## Fonctionnalités

### Lecture

- Prise en charge des principaux formats audio et conteneurs, dont FLAC, MP3, MP4, Vorbis, Opus, WavPack, WAV, AIFF, MKA, Musepack et Monkey’s Audio
- Lecture native des fichiers VGM et des modules de trackers via des extensions facultatives
- Lecture directe de fichiers contenus dans des archives
- Prise en charge des fichiers CUE et des feuilles CUE intégrées
- Lecture et extraction des CD audio sous Linux
- Contrôle de l’intégrité des fichiers et vérification AccurateRip pour les disques complets
- Découverte des radios Internet et lecture de flux audio distants
- Lecture sans interruption entre les pistes et sortie PCM transparente sur les configurations compatibles
- Lecture par liste ou par file d’attente
- Fondus simples et enchaînés configurables pour la pause, l’arrêt, le déplacement dans la piste, les changements manuels et les transitions automatiques
- Barre de progression en forme d’onde, spectre, spectrogramme, oscilloscope, vumètre, mesure de crête et visualisations projectM
- Configuration des sorties et des périphériques audio
- Commandes de lecture en ligne de commande et ouverture de fichiers, de dossiers et d’URL distantes

### Audio et métadonnées

- Lecture avec ReplayGain et analyse ReplayGain
- Chaînes DSP avec égaliseur, rééchantillonnage, réglages du tempo, de la hauteur et de la vitesse, et traitements fournis par des extensions
- Éditeur de tags intégré et outils de gestion des métadonnées
- Saisie rapide de tags avec des actions configurables
- Recherche de métadonnées dans MusicBrainz
- Intégration, téléchargement, affichage, export et extraction des pochettes
- Renommage, copie, déplacement et suppression de fichiers
- Conversion vers WAV, FLAC, ALAC, WavPack, MP3, AAC, Vorbis et Opus avec des préréglages réutilisables

### Bibliothèque et listes de lecture

- Recherche et filtres avancés dans la bibliothèque et les listes de lecture
- Notes, compteurs de lecture et favoris
- Statistiques de bibliothèque et historique d’écoute
- Listes de lecture classiques et automatiques
- File d’attente de lecture
- Import et export M3U/M3U8
- Arborescence de la bibliothèque et navigateur de dossiers
- Filtres de bibliothèque avec défilement des pochettes et dépliage des pistes sur place

### Widgets, scripts et personnalisation

- Interface entièrement modifiable à partir d’une disposition vierge ou prédéfinie
- Couleurs communes aux dispositions intégrées et mode nuit global accessible dans **Affichage → Mode nuit**
- Style d’application personnalisable et éditeur de thème par composant, avec couleurs dérivées des pochettes
- Recherche, édition, synchronisation et affichage des paroles
- FooScript pour le formatage avancé, la logique d’affichage, les requêtes et les listes automatiques
- Texte enrichi et formatage par script dans la plupart des widgets et des vues
- Raccourcis clavier configurables dans l’application et à l’échelle du système

### Extensions et intégrations

- Intégration au bureau et aux touches multimédias via MPRIS
- Notifications de changement de piste avec commandes de lecture
- Désactivation de la mise en veille et de l’extinction de l’écran pendant la lecture
- Envoi de l’historique d’écoute à Last.fm, Libre.fm, ListenBrainz et aux services personnalisés
- Discord Rich Presence avec affichage de la pochette
- Services configurables pour lancer des applications externes

## Installation et documentation

La page [Téléchargements](https://github.com/marko87dev/Loobar2000/releases) propose l’installateur et le ZIP portable pour Windows x86-64, ainsi que l’AppImage Linux x86-64 et les paquets natifs pour Ubuntu 24.04 et Arch Linux. Le [rapport de validation](docs/loobar2000/VALIDATION.md) détaille les plateformes testées. Pour compiler le lecteur, consulte les [instructions de compilation](BUILD.md).

Choisis **Français** ou **English** dans **Édition → Paramètres → Général → Langue**, puis redémarre le lecteur. **Langue du système** sélectionne le français sur un système en français et l’anglais sur les autres systèmes.

## Crédits et licence

Créé par marko8787dev. loobar2000 inclut les travaux de Luke Taylor et des [contributeurs de Fooyin](https://github.com/fooyin/fooyin). Le lecteur est distribué sous la [Licence publique générale GNU version 3 ou ultérieure](COPYING).
