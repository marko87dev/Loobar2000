# Validation locale de loobar2000

Campagne des 24 et 25 décembre 2026 pour loobar2000 0.2, créé par marko8787dev. Les binaires et fichiers JUnit sont générés sous `build/artifacts`. Les sources et le plan sont versionnés sur la branche `loobar2000`.

Les étapes historiques citent les chemins utilisés lors de chaque campagne. Les paquets remplacés ont été déplacés dans l’archive locale de nettoyage décrite dans [MEMORY.MD](../../MEMORY.MD), avec leur arborescence d’origine. Les rapports et les binaires utilisés par les campagnes en cours restent dans le dossier de construction.

| Cible | Référence Fooyin 0.16.2 | loobar2000 |
|---|---|---|
| Linux x86-64 | Ubuntu 24.04 sous QEMU/WHPX. Build et **976 / 976 tests** réussis. | Build 0.2 et **982 / 982 tests** réussis. Paquet Debian crédité à marko8787dev, installé et lancé dans la VM. |
| Windows x86-64 | MSVC 19.44, Qt 6.10.2 et dépendances vcpkg épinglées. L'amont a rencontré une erreur de syntaxe des littéraux UTF-16 sous ce compilateur dans le banc local. | Build 0.2 et **919 / 919 tests** réussis. Version portable démarrée et crédit marko8787dev vérifié dans la charge utile NSIS. |
| macOS ARM64 | Le build de l'amont est passé pour le commit de référence dans sa CI. | Métadonnées du bundle et configuration CI vérifiées statiquement. Le build et les tests d'exécution de la branche n'ont pas tourné sur Apple Silicon. [Exécution amont](https://github.com/fooyin/fooyin/actions/runs/49188174264/job/151316747091) |

## Scénarios locaux

- **D06**. Les tests M3U vérifient les séquences ordonnées, plages et doublons de `#foo-subsongs`, le retour aux entrées ordinaires lorsque la directive est invalide, les numéros de pistes CUE et la réexportation d'une sélection. Voir [le journal des changements macOS](https://www.foobar2000.org/changelog-mac).
- **U04**. Vérification des opérations `caps2`, `char`, `fix_eol`, `muldiv` et `peak_to_db` via l'évaluateur réel. Le comportement complet des expressions d'origine reste à comparer en boîte noire.
- **R01/R02**. Le paquet Debian a été installé et démarré dans la VM. Le contrôle a exercé la coexistence des profils utilisateur Fooyin et loobar2000. Le premier essai a détecté un chemin privé de plugins Fooyin partagé. Le calcul du répertoire a été corrigé pour utiliser les emplacements de données de loobar2000.
- **R01/R02 sous Windows**. La préversion précédente a démarré avec le backend Qt Windows dans un environnement sans les chemins Qt de développement. Elle a créé sa configuration à côté de l'exécutable et s'est arrêtée via la commande normale de l'application. L'archive portable 0.2 a exécuté la commande de version pendant que la préversion était ouverte. La charge utile de l'installeur NSIS 0.2 contient la version 0.2 et le crédit marko8787dev. L'installeur local est non signé.
- **R04**. Vérification statique des identifiants des paquets, des fichiers d'icône et des liens de documentation. Le test CLI intégré au build vérifie l'identité de l'exécutable.
- **Identité dans l'interface**. Le banc Linux a démarré avec le script de titre par défaut d'un ancien profil et a constaté sa migration vers `[loobar2000]`. Un second lancement avec un script personnalisé a confirmé sa conservation.

## Interface en français et en anglais

Ouvrir **Edit → Settings → General → Language** ou **Édition → Réglages → Général → Langue**. Les options **English** et **Français** imposent la langue au prochain démarrage. **Langue du système** choisit le français sur un système configuré en français et l’anglais sur les autres.

Qt Linguist compile 6 888 entrées actives en français sans entrée inachevée. Un contrôle automatique vérifie la présence des variables de substitution et des formes plurielles. Les 41 modules intégrés qui exposent une description disposent aussi d’une version française.

Le paquettage Windows portable et NSIS a été contrôlé pour les catalogues du lecteur et de Qt. Le binaire portable 0.2 a démarré depuis une archive extraite dans un profil de test. L’aide en ligne de commande et les textes fournis par des plugins tiers peuvent encore être affichés en anglais. La traduction française a été complétée avec une assistance automatique et revue sur les libellés de navigation. Elle n’a pas fait l’objet d’une relecture intégrale.

## Installation sur Linux x86-64

| Distribution | Paquet | Vérification locale |
|---|---|---|
| Ubuntu 24.04 LTS | `loobar2000_0.2-noble_amd64.deb` ou AppImage | Installation du paquet natif et démarrage dans la VM. Lancement de l’AppImage dans les deux langues. |
| Debian 13 | `loobar2000_0.2-trixie_amd64.deb` ou AppImage | Installation et lancement du paquet natif. Lancement de l’AppImage dans les deux langues dans un conteneur Debian Trixie. |
| Fedora 44 | `loobar2000-0.2.fc44.x86_64.rpm` ou AppImage | Installation et lancement du paquet natif. Lancement de l’AppImage dans les deux langues dans un conteneur Fedora. |
| Arch Linux | AppImage | Lancement dans les deux langues dans un conteneur Arch. |
| openSUSE Tumbleweed | AppImage | Lancement dans les deux langues dans un conteneur Tumbleweed. |
| Linux Mint, Pop!_OS, Manjaro, EndeavourOS et autres dérivées x86-64 | AppImage | Les distributions parentes ont servi aux essais de lancement. Les dérivées n’ont pas été testées individuellement. |

- Ubuntu 24.04 LTS → `sudo apt install ./loobar2000_0.2-noble_amd64.deb`
- Debian 13 → `sudo apt install ./loobar2000_0.2-trixie_amd64.deb`
- Fedora 44 → `sudo dnf install ./loobar2000-0.2.fc44.x86_64.rpm`

Pour l’AppImage, autoriser son exécution puis lancer le fichier.

```sh
chmod +x loobar2000-0.2-x86_64.AppImage
./loobar2000-0.2-x86_64.AppImage
```

Sans FUSE, utiliser `./loobar2000-0.2-x86_64.AppImage --appimage-extract-and-run`. Les essais de portabilité utilisent ce mode avec le backend Qt hors écran. Ils contrôlent la version, le démarrage, le chargement des catalogues du lecteur et de Qt en français, et le retour à l’anglais sur un profil distinct.

Chaque compilation native Linux a réussi **982 / 982 tests**. Le paquet Ubuntu a également démarré avec le français et l’anglais dans deux profils isolés. Le module projectM est inclus dans les paquets Linux et l’AppImage.

## Portage natif BS2B sur Linux

Dans **Édition → Réglages → Lecture → Gestionnaire DSP**, ajouter **Mélange stéréo Bauer (BS2B)** à une chaîne. Le dialogue propose trois préréglages, une fréquence de coupure et un niveau de mélange personnalisables. L’effet est prévu pour l’écoute au casque sur une source stéréo. Les sources mono et multicanal traversent cette étape sans modification.

Le plugin est un module natif Linux et traite le PCM flottant 64 bits de loobar2000 par `libbs2b`. Le build Ubuntu 24.04 a réussi **983 / 983 tests**. Le [cas E02.02](PARITE.md#e0202--portage-natif-bs2b-sous-linux-x86-64) décrit la comparaison des échantillons et les contrôles du dialogue.

- `build/artifacts/linux-bs2b/loobar2000-0.2-x86_64.AppImage` contient le module et la bibliothèque avec sa licence. Le démarrage et le chargement effectif du module ont été vérifiés sur Ubuntu 24.04, Debian 13, Fedora 44, Arch Linux et openSUSE Tumbleweed en mode sans FUSE, avec Qt hors écran.
- `build/artifacts/linux-bs2b/loobar2000_0.2-noble_amd64.deb` a été installé et lancé sous Ubuntu 24.04. APT installe `libbs2b0` comme dépendance du paquet.
- `build/artifacts/linux-bs2b/` contient aussi le résultat JUnit, le journal de chargement sur les cinq distributions et les sommes SHA-256 vérifiées après export.

## Sortie Hi-Fi PCM 24 bits

L’option **24 bits (avec tramage)** est disponible dans les réglages de sortie et dans les profils par périphérique. Le tramage reste facultatif. Pour une lecture à l’identique, la recette du banc utilise la profondeur automatique, un gain unitaire et des traitements désactivés.

Le test ALSA enregistre en logiciel les octets livrés au backend pour une fixture stéréo 24 bits à 96 kHz. Les quatre valeurs PCM correspondent exactement à la référence. Le test du convertisseur vérifie aussi la réduction de profondeur, le tramage et la conservation du PCM déjà sur 24 bits. Le [cas A04.01](PARITE.md#a0401--conversion-et-sortie-pcm-24-bits) contient les entrées et les conditions de reproduction.

La campagne a réussi **985 / 985 tests** sous Ubuntu 24.04 x86-64 et **922 / 922 tests** sous Windows x86-64. La vérification Windows couvre le moteur commun. La capture ALSA reste propre au banc Linux.

Les deux paquets Linux de cette campagne sont dans `build/artifacts/linux-hifi`. Le `.deb` a été installé et lancé sous Ubuntu 24.04. L’AppImage a démarré sous Ubuntu 24.04, Debian 13, Fedora 44, Arch Linux et openSUSE Tumbleweed, avec le module BS2B chargé. Les empreintes des deux paquets ont été comparées à celles calculées dans la VM après construction.

## Réglages ALSA par périphérique

Dans **Édition → Réglages → Plugins → Général**, sélectionner **ALSA** et cliquer sur **Configurer**. Choisir le périphérique, la fréquence, les canaux, le tampon et la période. **Vérifier les capacités du périphérique** affiche les combinaisons PCM que le pilote annonce pour les critères courants. Le profil s’applique à la prochaine ouverture de ce périphérique.

**Exiger un format matériel exact** demande une sortie ALSA directe et refuse les combinaisons incompatibles. **Autoriser le rééchantillonnage par ALSA** gouverne les conversions automatiques côté ALSA. Le commutateur du moteur, la profondeur et le tramage sont accessibles dans **Lecture → Sortie → Général**. Les profils de sortie existants permettent d’associer une profondeur, du tramage et une chaîne DSP à un périphérique.

Pendant la lecture, **Format négocié** présente les paramètres acceptés par la sortie, le périphérique effectivement ouvert et la durée du tampon quand le backend la fournit. Le relevé du moteur et les capacités annoncées par ALSA précèdent les mesures sur un DAC physique.

La campagne a réussi **985 / 985 tests** sur Ubuntu 24.04 x86-64 et **922 / 922 tests** sur Windows x86-64. Le test ALSA a exercé le dialogue et les profils sur des sorties virtuelles. Le paquet Ubuntu a été installé et l’AppImage a démarré sur Ubuntu, Debian, Fedora, Arch et openSUSE. Les deux binaires et leurs empreintes sont dans `build/artifacts/linux-device-controls`.

## Préversion de la passerelle DSP foobar2000

L’archive `build/artifacts/loobar2000-0.2-windows-x64-foobar-dsp-preview-portable.zip` contient le lecteur, sa passerelle DSP et le processus qui charge les composants. Les DLL de test et les composants tiers restent distribués par leurs auteurs.

1. Dans **Édition → Réglages → Lecture → Gestionnaire DSP**, ajouter **DSP foobar2000 (Windows x64)** à une chaîne, puis ouvrir ses réglages.
2. Cliquer sur **Ouvrir le dossier des composants**. Extraire la DLL x64 du paquet `.fb2k-component` d’un éditeur de confiance et la copier dans ce dossier. Rouvrir les réglages pour actualiser la liste.
3. Sélectionner la DLL et le numéro de l’entrée. Pour **Gain / Scale** dans Utility DSP Array 1.3.2, utiliser l’entrée **6**. **Configurer le DSP** ouvre le dialogue fourni par le composant quand il en possède un. Le préréglage est enregistré avec la chaîne. [Utility DSP Array](https://www.foobar2000.org/components/view/foo_dsp_utility)

Le banc Windows x64 a réussi **921 / 921 tests**, dont les cas **Reference Gain** et **Utility DSP Array 1.3.2** avec un gain de 0,5. Les tests exercent le plugin Qt du lecteur et le processus DSP sur des blocs PCM synthétiques. Le dialogue natif est raccordé au protocole du worker. La campagne automatisée a chargé le préréglage directement.

Le mode actuel accepte les DSP mono ou stéréo qui conservent le format et le nombre de trames et qui déclarent une latence nulle. Le transport utilise le PCM flottant 32 bits. Le traitement se replie sur le signal d’origine en cas d’échec. La fluidité en temps réel sur matériel et les autres familles de composants restent à qualifier. Le processus DSP dispose des droits de la session utilisateur.

La construction du worker est reproductible via `ci/windows-foobar-dsp-worker.ps1`. Le code du worker est sous licence MIT et le SDK embarqué sous BSD à deux clauses. Leurs notices accompagnent les binaires. [Sources du worker](https://github.com/cwilliams5/foobar-dsp-host/tree/bb4456b66b3673a7cdeb18cd1a3a570f232706bc)

## Interface Studio

Studio s’ouvre par défaut dans un profil neuf de loobar2000 0.2. Dans un profil existant, le menu **Disposition → Studio** permet de l’activer. La barre de lecture regroupe la pochette, les commandes de transport, la recherche dans la piste, la sortie et le volume. Elle affiche le format négocié pendant la lecture. Le statut PCM bit-perfect reste dans la barre d’état. Les palettes Studio suivent le système par défaut et peuvent être sélectionnées explicitement dans les réglages d’interface. Voir [U01.01](PARITE.md#u0101--disposition-studio).

- Sous Windows x86-64, le build MSVC a passé 924 tests. L’installateur NSIS, le ZIP portable et les empreintes vérifiées sont dans `build/artifacts/windows-studio`. Le résultat CTest est dans `build/artifacts/windows-studio-ctest.xml`. La capture `studio-apercu.png` présente la disposition chargée par un profil neuf en français, avec sept pistes et un statut PCM de démonstration.
- Sous Ubuntu 24.04 x86-64, le build a passé 986 tests. Le paquet DEB a été installé et son exécutable a renvoyé la version 0.2. L’AppImage a démarré sur Ubuntu 24.04, Debian 13, Fedora 44, Arch Linux et openSUSE Tumbleweed. Les deux paquets, leurs empreintes vérifiées et les rapports sont dans `build/artifacts/linux-studio`.
- La compilation native macOS ARM64 reste à faire.

## Curseurs hors focus

Le [cas U01.02](PARITE.md#u0102--visibilité-des-curseurs-hors-focus) couvre les curseurs de lecture et de volume dans Ember et Studio. Les paquets corrigés et leurs empreintes sont dans `build/artifacts/windows-slider` et `build/artifacts/linux-slider`. Les suites x86-64 ont réussi 924 tests sous Windows et 986 sous Ubuntu. La campagne AppImage couvre Ubuntu 24.04, Debian 13, Fedora 44, Arch Linux et openSUSE Tumbleweed. La compilation native macOS ARM64 reste à valider.

## Paquet natif Arch Linux

La recette [PKGBUILD](../../dist/linux/arch/PKGBUILD) construit loobar2000 0.2 depuis l’archive source de la révision `2bfac20b686c4aa686723fdc657254a1e9687fcb`. Les fichiers de la campagne sont regroupés dans `build/artifacts/arch-linux`. Le paquet utilise les bibliothèques d’Arch pour Qt, FFmpeg et les modules audio. ALSA, PipeWire, PulseAudio, SDL, Bauer Crossfeed et projectM sont compris. Le module JACK utilise la bibliothèque fournie par `jack2` ou `pipewire-jack`.

Le build x86-64 sous Arch Linux a réussi **986 tests** avec GCC 16.2.1, Qt 6.12.1 et FFmpeg 9.1. Deux conteneurs Arch propres ont installé le paquet par pacman, l’un avec `jack2` et l’autre avec `pipewire-jack`. Les sept modules listés ci-dessus ont résolu leurs bibliothèques. Le lecteur a démarré hors écran en anglais et en français dans les deux conteneurs. Les journaux ont confirmé le chargement du module Bauer Crossfeed et des catalogues français du lecteur et de Qt. Le SHA-256 du paquet a été revérifié après son export.

Pour reconstruire le paquet, placer le `PKGBUILD` et `loobar2000-0.2.tar.gz` dans le même dossier puis exécuter `makepkg --syncdeps` avec un compte utilisateur Arch Linux. Pour installer le binaire, exécuter `sudo pacman -U ./loobar2000-0.2-1-x86_64.pkg.tar.zst`.

## Disposition Contour

Contour est disponible dans le menu **Disposition** de loobar2000 0.2. La galerie d’albums, la file, la pochette et la barre de lecture sont des panneaux du même éditeur de disposition que Studio et Ember. Les nouveaux profils démarrent sur Studio. Voir [U01.03](PARITE.md#u0103--disposition-contour).

Les paquets x86-64 compilés passent 924 tests sous Windows et 986 sous Ubuntu. L’AppImage démarre sous Ubuntu 24.04, Debian 13, Fedora 44, Arch Linux et openSUSE Tumbleweed. Les binaires et leurs empreintes sont dans `build/artifacts/windows-contour` et `build/artifacts/linux-contour`. La compilation native macOS ARM64 reste à valider.

La capture `build/artifacts/windows-contour/contour-apercu.png` montre le lecteur avec le thème Contour sombre et une bibliothèque de démonstration. La campagne utilise un profil isolé pour vérifier que Studio, Ember et Contour restent sélectionnables et qu’un réglage de panneau est restauré après un changement de disposition.

## Livraison 0.3

La [release 0.3](https://github.com/marko87dev/Loobar2000/releases/tag/v0.3) introduit Contour et conserve les dispositions existantes. Les paquets sont dans `build/artifacts/windows-v0.3`, `build/artifacts/linux-v0.3` et `build/artifacts/arch-v0.3`.

- **Windows x86-64**. 924 tests réussis, dont la vérification exacte de `loobar2000 --version`. Le profil d’essai démarre dans Studio, affiche Contour avec une bibliothèque de démonstration et restaure le réglage de la file après un aller-retour par Ember.
- **Linux x86-64**. 986 tests réussis sous Ubuntu 24.04. Le DEB a été installé et a renvoyé la version 0.3. L’AppImage a démarré sous Ubuntu 24.04, Debian 13, Fedora 44, Arch Linux et openSUSE Tumbleweed.
- **Arch Linux x86-64**. La recette utilise l’archive `loobar2000-0.3.tar.gz` de la révision `640213cb4dfd36e1e9a95ed7f0d68942decf3243`. Le `PKGBUILD` est distribué séparément. Le paquet `0.3-1` a passé 986 tests, puis a été installé et lancé en français et en anglais dans deux conteneurs Arch, avec JACK2 et PipeWire-JACK.

## Interface 0.4

Studio, Contour et Ember utilisent les mêmes couleurs par défaut. Le réglage **Affichage → Mode nuit** est mémorisé par profil et accessible aussi depuis les réglages de thèmes. Il applique une palette sombre globale, y compris si le thème habituel est clair, puis restaure le thème choisi quand on le désactive. Les préréglages Studio et Contour sont disponibles dans l’éditeur de thèmes. Voir [U01.04](PARITE.md#u0104--palette-commune-et-mode-nuit).

La capture `build/artifacts/windows-v0.4/mode-nuit-apercu.png` présente le mode nuit avec une bibliothèque de démonstration. Les paquets et rapports se trouvent dans `build/artifacts/windows-v0.4`, `build/artifacts/linux-v0.4` et `build/artifacts/arch-v0.4`. La recette Arch utilise une archive source de la révision `719497a5f105ec9d20fc19a25f800a39d573cc1f`.

### ALSA 0.4

Le rapport `build/artifacts/linux-v0.4/alsa-loopback.log` enregistre le repli exact de 24 bits vers `S32_LE` à 96 kHz en stéréo, ainsi que l’essai de réservation sur quatre sous-flux du PCM matériel virtuel `snd-aloop`. Le protocole est dans [A04.03](PARITE.md#a0403--sortie-exclusive-et-format-pcm-exact). Il reste à tester sur un DAC physique.

- Les versions finales DEB, Arch et AppImage sur Ubuntu passent chacune les 51 cas de `tests/core/engine/linux_pcm_loopback.py`. Les fichiers WAV couvrent le PCM 8, 16, 24 et 32 bits, six fréquences de 44,1 à 192 kHz et un, deux ou six canaux. Le test vérifie aussi un FLAC 24 bits, le rangement compact `S24_3LE` et le refus d’une conversion avec perte en mode exact.
- L’AppImage réussit également 20 cas par distribution sous Debian 13, Fedora 44, Arch Linux et openSUSE Tumbleweed. Ces essais utilisent les bibliothèques et plugins de l’AppImage extraite avec un périphérique ALSA fourni par le noyau de la VM.
- Le DEB a réussi six répétitions à 44,1 kHz ainsi qu’une capture continue de 15 secondes à 96 kHz en 24 bits dans `S32_LE`. Un écart ponctuel est apparu lors d’un essai parallèle à la compilation dans la VM. La matrice complète et les répétitions suivantes ont réussi. Les premiers échecs liés à l’espace disque du banc sont exclus des mesures PCM.
- 986 tests CTest réussis sous Ubuntu et Arch. Une campagne Ubuntu avec les tests sensibles activés a réussi les 82 cas sélectionnés du moteur et du pipeline, dont l’indicateur bit-perfect, le rééchantillonnage, le passage sans blanc et la reprise.
- Les journaux du banc sont dans `build/artifacts/linux-v0.4/pcm-audit`. Deux essais PipeWire avec un périphérique virtuel ont capturé 96 000 trames à 48 kHz où loobar2000 et un autre lecteur jouaient simultanément, avec le DEB puis l’AppImage.

## Inspecteur audio et mises à jour 0.5

- Ubuntu x86-64. Compilation et démarrage hors écran. Les 26 tests ciblés du pipeline et d'ALSA passent. La boucle `snd-aloop` confirme la négociation de `S32_LE` pour une source 24 bits à 96 kHz et la réservation sur quatre sous-flux. Les journaux sont dans `build/artifacts/inspector-v05-linux`.
- Windows x86-64. Suite de 924 tests et scénario de l'inspecteur ouvert depuis l'indicateur PCM, avec mise à jour en français après une transition simulée du format et du périphérique. Les journaux sont dans `build/artifacts/inspector-v05-windows`.
- Le scénario Windows interroge la release publique GitHub. Les essais couvrent la version déjà à jour, la détection manuelle et automatique d'une version plus récente et l'erreur réseau. Le réglage automatique est actif par défaut, au plus une vérification par jour. Pour l'utilisateur, le bouton d'une notification ouvre la page de téléchargement.
- macOS ARM64 et DAC physiques restent à qualifier.

## Chantiers complémentaires 0.5

- **Windows x86-64**. 925 tests réussis, dont le chargement du DSP natif Gain PCM avec préservation du format et des trames. Les essais de l'application ont ouvert une sortie de test virtuelle et terminé la lecture du signal. Le comparateur a localisé un écart d'un échantillon à la trame 123. Les dix essais ABX ont abouti au bilan sans dévoiler X avant la fin.
- **Migration et profils**. Un M3U8 synthétique de trois entrées a été importé depuis l'aperçu avec ordre et doublon préservés, puis l'import a été annulé. Le redémarrage d'un autre profil isolé a appliqué une valeur importée puis restauré la valeur précédente, avec une préférence extérieure préservée. La lecture directe du FPL et la récupération des statistiques de foobar2000 ne figurent pas dans cette implémentation.
- **Linux x86-64**. 27 tests ciblés réussis sous Ubuntu, dont Gain PCM, le pipeline et ALSA. La capture noyau virtuelle a négocié `S32_LE` pour la source 24 bits à 96 kHz et a réservé les quatre sous-flux. L'exécutable a démarré hors écran et s'est fermé proprement.
- Les journaux Windows et Linux sont dans `build/artifacts/roadmap-v05-windows` et `build/artifacts/roadmap-v05-linux`. La validation native macOS ARM64, les scénarios sur DAC physiques et la qualification des paquets 0.5 restent ouvertes.

## Écarts et conditions de validation

La campagne de sortie exclusive de loobar2000 0.2 est documentée dans [A04.03](PARITE.md#a0403--sortie-exclusive-et-format-pcm-exact). Les nouveaux paquets sont dans `build/artifacts/linux-exclusive` et `build/artifacts/windows-exclusive`. Le rapport de contention ALSA utilise la boucle noyau `snd-aloop` et la validation Windows utilise le paquet portable extrait avec un profil isolé.

La campagne Windows WASAPI, ASIO et Kernel Streaming est documentée dans [A04.04](PARITE.md#a0404--asio-et-kernel-streaming-sous-windows-x86-64). Le rapport CTest est dans `build/artifacts/windows-direct-outputs-ctest.xml`. Les paquets x86-64 de cette campagne sont dans `build/artifacts/windows-direct-outputs`.

L’indicateur de lecture de [A04.05](PARITE.md#a0405--état-bit-perfect-pendant-la-lecture) a passé les 924 tests Windows x86-64 ainsi que le test ciblé de l’ouverture et de la fermeture du transport. Un test du contrôleur de lecture échouait avec la première disposition des données. Le statut PCM est désormais publié séparément et la suite complète passe. Le portable a été lancé puis fermé avec un profil isolé. L’installateur et le portable sont dans `build/artifacts/windows-pcm-status`.

Le build Ubuntu x86-64 a réussi 986 tests, dont le diagnostic PCM et la capture logicielle ALSA. Le paquet Ubuntu 24.04 a été installé et son exécutable a renvoyé la version 0.2. L’AppImage a démarré sur Ubuntu 24.04, Debian 13, Fedora 44, Arch Linux et openSUSE Tumbleweed. Les binaires, les rapports et les empreintes vérifiées sont dans `build/artifacts/linux-pcm-status`.

- Un test de migration a échoué lors d'un passage Linux sous forte concurrence. Il est passé isolément et lors du passage complet suivant avec trois tâches CTest en parallèle. Le cas M3U qui avait échoué utilisait un répertoire de base inexistant. Le test utilise désormais un répertoire temporaire réel.
- Sous Windows, les tests Qt hors écran nécessitaient le répertoire des plugins de la version Qt du build, dont QSQLITE. Les cas M3U acceptent maintenant les fins de ligne natives. Les tests de syntaxe échappée ont conservé les mêmes expressions en déplaçant les littéraux hors des macros qui posaient problème à MSVC.
- La campagne logicielle exerce des cas de décodage, conversion PCM, ReplayGain, DSP et transitions. Elle ne contient pas de capture numérique de sortie matérielle. La qualification Hi-Fi sur DAC, la validation macOS du fork et les cas encore ouverts de la [matrice de parité](PARITE.md) restent à faire.
- Le paquet `noble` cible Ubuntu 24.04 amd64. La version minimale de Windows reste à établir.
- Pour la VM qui avait installé la préversion étiquetée 0.16.2, APT a traité l'installation de 0.2 comme un retour de version. La campagne a exercé cette installation avec `--allow-downgrades`.

## Fichiers de la campagne

- `build/artifacts/loobar2000_0.2-noble_amd64.deb` et `build/artifacts/loobar2000_0.2-trixie_amd64.deb`
- `build/artifacts/loobar2000-0.2.fc44.x86_64.rpm`
- `build/artifacts/loobar2000-0.2-x86_64.AppImage` et `build/artifacts/appimage-locales-0.2.log`
- `build/artifacts/loobar2000-0.2-windows-x64-portable.zip`
- `build/artifacts/loobar2000-0.2-windows-x64.exe`
- `build/artifacts/linux-ctest-0.2.xml`, `build/artifacts/debian13-ctest-0.2.xml`, `build/artifacts/fedora44-ctest-0.2.xml`, `build/artifacts/windows-ctest-0.2.xml` et `build/artifacts/SHA256SUMS-0.2.txt`
