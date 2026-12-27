# Mémoire de loobar2000

## Objectif

Créer un lecteur Hi-Fi natif et extensible avec la profondeur fonctionnelle et la liberté de personnalisation de foobar2000. Le dépôt est un fork de Fooyin. foobar2000 Windows et macOS servent de références pour spécifier les comportements observables et la migration. L'identité visuelle de loobar2000 sera originale.

## État au 26 décembre 2026

- Dossier local : `F:\foobar2000`.
- Branche locale : `loobar2000`. Branche de publication : `origin/main` sur [marko87dev/Loobar2000](https://github.com/marko87dev/Loobar2000). Distant amont : `upstream`, pointant vers https://github.com/fooyin/fooyin.git.
- La [release 0.4](https://github.com/marko87dev/Loobar2000/releases/tag/v0.4) livre les paquets Windows, Linux et Arch, la palette commune, le mode nuit et les correctifs PCM Linux. La validation macOS ARM64 suit le workflow **Build macOS**. Un conflit de nom avec une méthode héritée de QObject a été corrigé sur `main` après la publication de la 0.4.
- La [release 0.3](https://github.com/marko87dev/Loobar2000/releases/tag/v0.3) introduit Contour. Les paquets Windows, Linux et Arch ont été recompilés et vérifiés. La validation macOS ARM64 reste ouverte. Voir la [validation 0.3](docs/loobar2000/VALIDATION.md#livraison-03).
- Sur le dépôt loobar2000, la matrice **Build** se lance à la demande. Le contrôle Clang-format reste automatique pour les modifications du code ou de sa configuration et les workflows dédiés Windows et macOS restent accessibles.
- La [release 0.2](https://github.com/marko87dev/Loobar2000/releases/tag/v0.2) regroupe l’installateur et le portable Windows, l’AppImage Linux, le paquet Ubuntu et le paquet natif Arch Linux. Le workflow amont de remplacement automatique des fichiers de release est limité au dépôt Fooyin.
- Créateur de loobar2000 : marko8787dev. Version du projet : `0.5` en cours de qualification. Dernière version publiée : `0.4`.
- Base : Fooyin `v0.16.2`, commit `c7596b2ac1f511df8411b7d7026e2582b455732d`. Conserver l'historique, les crédits et les en-têtes existants. Voir [COPYING](COPYING) et les notices par fichier.
- Référence initiale de parité : foobar2000 2.26.5 sur Windows et macOS, options et composants versionnés séparément.
- Cibles de livraison confirmées : Linux x86-64, Windows x86-64, macOS Apple Silicon ARM64. Les configurations Linux ARM64 et Windows ARM64 sont des acquis amont à préserver lorsqu'elles ne ralentissent pas le périmètre. Mobile, Apple TV et Mac Intel sont hors du premier cycle desktop.
- Pile retenue : C++23, Qt 6 Widgets, CMake, FFmpeg, TagLib, SQLite et les sorties audio natives. On conserve le moteur, le SDK et les widgets de Fooyin comme point de départ.
- La branche livre l'identité loobar2000, des profils et dossiers de plugins isolés, l'import de sélections M3U `#foo-subsongs`, l'export des sélections CUE numérotées et cinq fonctions de compatibilité Title Formatting.
- Le banc Linux utilise Ubuntu 24.04 x86-64 sous QEMU/WHPX. La compilation Windows utilise MSVC 19.44, Qt 6.10.2 et les dépendances vcpkg épinglées. Les paquets locaux et les rapports détaillés vont dans `build/artifacts`.
- La version 0.2 a passé 982 tests sous Linux et 919 sous Windows. Le paquet Debian a été installé et la version exacte du binaire portable Windows a été vérifiée. Le build macOS ARM64 et les mesures sur DAC restent à valider.
- Le titre de lecture utilise `[loobar2000]`. Le profil migre l'ancien script de titre par défaut et conserve les scripts personnalisés. Les libellés, les rapports et les métadonnées du produit utilisent l'identité loobar2000.
- Le lecteur propose English, Français et Langue du système dans les paramètres généraux. Le changement de langue prend effet au redémarrage. Le français utilise les catalogues livrés avec le lecteur et Qt. Tenir à jour les 6 888 entrées actives et les descriptions bilingues des plugins intégrés lors des changements d’interface.
- L’AppImage x86-64 a démarré en français et en anglais sur Ubuntu 24.04, Debian 13, Fedora 44, Arch Linux et openSUSE Tumbleweed. Le repli sans FUSE sert aux essais en conteneur. Le module projectM est construit par défaut dans les scripts de paquets natifs Linux et inclus dans cette AppImage.
- Les paquets natifs x86-64 Ubuntu 24.04, Debian 13 et Fedora 44 ont été installés et lancés sur leurs distributions respectives. Chacun a réussi 982 tests. Les dérivées n’ont pas été testées séparément.
- Le paquet natif Arch Linux x86-64 `loobar2000-0.2-1-x86_64.pkg.tar.zst` a réussi 986 tests. L’installation par pacman et le démarrage en français et en anglais ont été vérifiés avec JACK2 et PipeWire-JACK dans deux conteneurs Arch distincts. Voir la [validation Arch Linux](docs/loobar2000/VALIDATION.md#paquet-natif-arch-linux).
- La préversion Windows x86-64 de la passerelle foobar2000 charge des DLL DSP dans un processus séparé construit à partir d’un worker MIT et du SDK BSD. Reference Gain et Utility DSP Array 1.3.2 (Gain / Scale) ont réussi le cas PCM de [parité E02.01](docs/loobar2000/PARITE.md#e0201--dsp-binaires-windows-x86-64). Le périmètre initial couvre les DSP mono/stéréo à format et nombre de trames fixes, sans latence déclarée. Les composants pour les autres familles et plateformes demandent leur propre validation.
- Pour Linux, les composants s’intègrent sous forme de modules natifs. Privilégier les portages autorisés et les bibliothèques d’origine disponibles sur Linux. La passerelle pour DLL Windows reste réservée à Windows.
- Premier portage natif du catalogue foobar2000 sous Linux x86-64 avec Bauer Crossfeed et `libbs2b` 3.1.0. Les paquets dans `build/artifacts/linux-bs2b` ont conservé la version 0.2. Le build Ubuntu a réussi 983 tests et l’AppImage a chargé le module sur cinq grandes distributions. Voir [E02.02](docs/loobar2000/PARITE.md#e0202--portage-natif-bs2b-sous-linux-x86-64).
- Priorité Hi-Fi. Le moteur quantifie le PCM 24 bits dans un conteneur 32 bits à alignement explicite. ALSA adapte cet alignement à la sortie et conserve un format de repli plus précis quand il est disponible. Le tramage 24 bits est réglable par périphérique. La capture logicielle stéréo à 96 kHz a vérifié la valeur exacte des échantillons envoyés au backend. La campagne de `build/artifacts/linux-hifi` a réussi 985 tests Linux et 922 tests du build Windows. Les mesures sur DAC restent ouvertes dans [A04](docs/loobar2000/PARITE.md#a0401--conversion-et-sortie-pcm-24-bits).
- Les paramètres ALSA sont enregistrés par périphérique. Le dialogue sonde les fréquences et formats pour le nombre de canaux choisi et affiche les plages de tampon et de période annoncées. Le mode matériel exact refuse les incompatibilités. La page de sortie affiche le format négocié par le moteur. Rox est une référence de comparaison pour la lisibilité de l’état de sortie et de la négociation. Voir [A04.02](docs/loobar2000/PARITE.md#a0402--paramètres-par-périphérique-alsa) et [l’architecture](docs/loobar2000/ARCHITECTURE.md#comparaison-avec-rox).
- L’objectif audio prioritaire est la lecture PCM bit-perfect sur les trois cibles. Le choix de sortie propose ALSA exclusif, WASAPI exclusif à format exact et Core Audio avec réservation native. La validation matérielle nécessite une capture numérique et une comparaison échantillon par échantillon. La compilation et le test natifs macOS ARM64 font partie du prochain jalon. Voir [A04.03](docs/loobar2000/PARITE.md#a0403--sortie-exclusive-et-format-pcm-exact).
- Depuis la 0.4, le mode matériel exact ALSA peut utiliser un conteneur entier plus large, par exemple `S32_LE` pour une piste 24 bits. La sortie vérifie la précision annoncée par le pilote. Le mode exclusif réserve tous les sous-flux de lecture du PCM et refuse l’ouverture si l’un d’eux est occupé.
- Le décodeur libsndfile conserve la profondeur entière des fichiers PCM, notamment WAV et AIFF. Le banc de lecture Linux compare les captures des paquets finaux sur `snd-aloop` avec des échantillons synthétiques de référence. Voir [la validation ALSA 0.4](docs/loobar2000/VALIDATION.md#alsa-04).
- Sous Windows x86-64, le périmètre des sorties directes inclut WASAPI exclusif, ASIO et WDM Kernel Streaming. Les deux dernières utilisent une instance privée de PortAudio et le SDK ASIO 2.3 sous GPLv3. La qualification exige un pilote ASIO x64 du constructeur et une sortie WDM/KS compatible pour faire les captures. Voir [A04.04](docs/loobar2000/PARITE.md#a0404--asio-et-kernel-streaming-sous-windows-x86-64).
- La barre d’état affiche le statut PCM bit-perfect pendant la lecture. Elle utilise le transport réellement ouvert, les formats du moteur et les traitements configurés. La vérification au DAC reste un jalon distinct. Voir [A04.05](docs/loobar2000/PARITE.md#a0405--état-bit-perfect-pendant-la-lecture).
- Studio est la disposition par défaut des nouveaux profils. Elle réunit bibliothèque et listes à gauche, pistes et recherche au centre, et lecture, pochette, sortie et volume en bas. Les profils existants peuvent sélectionner Studio depuis le menu de disposition. Les palettes Studio claire et sombre restent personnalisables. Les paquets et rapports sont répertoriés dans la [validation Studio](docs/loobar2000/VALIDATION.md#interface-studio).
- Contour est une disposition facultative et éditable. Elle place les albums au centre, la pochette et les pistes à venir à droite et les commandes de lecture en bas. Studio, Ember et les dispositions enregistrées restent disponibles. Voir [U01.03](docs/loobar2000/PARITE.md#u0103--disposition-contour).
- Depuis la 0.4, les dispositions intégrées partagent les couleurs système ou le thème choisi. **Affichage → Mode nuit** applique une palette sombre globale et restaure le thème choisi quand on le désactive. Les préréglages Studio et Contour restent disponibles dans l’éditeur de thèmes.
- Les curseurs de lecture et de volume restent lisibles quand la fenêtre perd le focus dans le style du lecteur. Voir [U01.02](docs/loobar2000/PARITE.md#u0102--visibilité-des-curseurs-hors-focus).
- Les anciens paquets, extractions de tests, images de transfert et dossiers intermédiaires sont déplacés dans `F:\foobar2000-archive-nettoyage-20261225-224413`. Le fichier `inventaire.csv` indique leur emplacement d’origine. Les builds incrémentaux, la VM Linux, les dépendances, les sources et les paquets utiles aux cibles restent dans le dossier du projet.
- Référence Windows téléchargée auprès de l'éditeur et vérifiée Authenticode. Les manuels livrés avec l'installeur ont servi à inventorier les fonctions, sans intégrer leurs fichiers au fork.

## Documents de travail

- [Audit de foobar2000](docs/loobar2000/ETAT-DES-LIEUX.md)
- [Matrice de parité](docs/loobar2000/PARITE.md)
- [Architecture et validation Hi-Fi](docs/loobar2000/ARCHITECTURE.md)
- [Plan de développement et de livraison](docs/loobar2000/PLAN.md)
- [Résultats de validation](docs/loobar2000/VALIDATION.md)

## Reprise

Le [plan 0.5](docs/loobar2000/PLAN.md#feuille-de-route-05) fixe le prochain jalon. La branche de développement comprend l'inspecteur, les alertes, le test de sortie, l'assistant d'import par formats d'échange, les profils portables avec restauration, la comparaison PCM/ABX et le DSP Gain PCM natif. Avant livraison, qualifier Apple Silicon, mesurer sur des DAC physiques et poursuivre les essais croisés d'import et de restauration. Le FPL passe par un export M3U8.

1. Reprendre les écarts et preuves de [validation](docs/loobar2000/VALIDATION.md). Compiler et tester le fork sur Mac ARM64 dès qu'un runner Apple Silicon est accessible.
2. Qualifier les sorties audio et le gapless sur les périphériques du banc Hi-Fi, avec mesure au point de capture.
3. Étendre la compatibilité des scripts et imports à partir de la matrice. Marquer chaque cas avec l'identifiant, la plateforme, la fixture, le résultat et la version.
4. Conserver des changements testables, le comportement des utilisateurs existants et des copies de profils fictifs pour les migrateurs.

Mettre ce fichier à jour lorsque la base amont, les contrats techniques, le prochain jalon ou les blocages changent. Les résultats détaillés de validation ont leur place dans les rapports ou à côté des tests concernés.
