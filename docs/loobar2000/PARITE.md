# Matrice de parité

Chaque ligne correspond à un comportement à spécifier et à valider. **Hérité** signifie que Fooyin présente déjà une base d'après le code ou sa documentation. **Partiel** indique un socle proche et des écarts à mesurer. **À observer** signifie que le besoin, l'écart ou le support exact doit être confirmé. **À développer** indique un besoin retenu du projet. Aucun statut ne vaut résultat d'exécution.

Les phases sont décrites dans le [plan](PLAN.md). Les lignes se déclinent par Linux x86-64, Windows x86-64 et macOS ARM64. Les comportements propres à un OS sont comparés à un équivalent concret et leur limite doit figurer dans le rapport. Versionner ensuite les cas en sous-identifiants, par exemple `A03.01` pour une transition FLAC–FLAC de même format.

| ID | Capacité à préserver | Point de départ | Phase | Preuve de parité attendue |
|---|---|---|---|---|
| A01 | PCM, formats lossless, lossy et conteneurs natifs | Hérité | P2 | Une ligne par codec/conteneur et combinaison significative, seek et métadonnées inclus. |
| A02 | Formats rares, FFmpeg configurable, Speex et décodeurs externes | Partiel | P2/P6 | Priorités, mapping extensions, codec indisponible, reprise après erreur et inventaire par build. |
| A03 | Gapless, priming/padding, crossfades et transitions | Hérité | P2 | Nombre de frames exact, frontière sans duplication, fades et renégociation documentés. |
| A04 | PCM transparent, sortie partagée/directe, volume et buffers | Partiel | P2 | Formats déclarés et négociés, capture PCM, fallback explicitement choisi. |
| A05 | Seek, pause, stop, reprise et commandes simultanées | Hérité | P2 | Table de séquences avec positions, notifications et chronologie reproductibles. |
| A06 | Répétition, shuffle, aléatoire et arrêt après piste | Hérité | P2 | Suite attendue sur piste, album, playlist, queue et redémarrage. |
| A07 | DSD, DSF/DFF, SACD, DoP et multicanal | Partiel | P2/P6 | Inventorier et vérifier séparément décodage, sous-pistes, sortie et périphériques. |
| A08 | ReplayGain piste/album, préamp, crêtes, écrêtage | Hérité | P2 | Captures par mode, tags manquants, gain réel et volume unité vérifiés. |
| A09 | Scanner ReplayGain par piste/album, modes et écriture | Partiel | P2/P5 | Mesures et tags comparés selon mode, formats et métadonnées existantes. |
| A10 | Chaînes DSP, presets, EQ, resampling, canaux et tempo | Hérité | P2/P3 | Restaurer l'ordre, les paramètres, les taux et l'état sur lecture/conversion. |
| A11 | VST, Audio Units et DSP externes | À observer | P6 | Hôte ou équivalent testé sur effets libres représentatifs, erreurs et latence comprises. |
| A12 | Informations de sortie, dispositif et panne au changement | Partiel | P2 | Historique source/graphe/périphérique et reprise testée avec unplug et changement de taux. |
| D01 | Bibliothèque, dossiers surveillés, exclusions, scan et relocalisation | Hérité | P4 | Échantillons 10k/100k/500k entrées, scan incrémental, disque démonté, renommages. |
| D02 | Arbres de bibliothèque, filtres, regroupements et recherche | Hérité | P3/P4 | Même sélection sur tags multiples, Unicode, chemins et filtre composé. |
| D03 | Playlists standard, onglets, ordre, doublons et tri | Hérité | P4 | Sauvegarde/rechargement et import sans changement d'ordre ni fusion. |
| D04 | Autoplaylists, requêtes, tri et actualisation | Hérité | P3/P4 | Compter les résultats lorsque tags et règles évoluent. Comparer les requêtes référentes. |
| D05 | File d'attente et position de lecture | Hérité | P4 | Ordre, priorité et état cohérents après réorganisation, arrêt et restauration. |
| D06 | M3U/M3U8/PLS, CUE et sous-pistes | Partiel | P4 | Matrice lecture/écriture par format, chemins relatifs/UNC et round-trip. Import des directives `#foo-subsongs` et export de la sélection CUE numérotée. La validation croisée avec un export de foobar2000 et les cas CUE sans numéro restent ouverts. |
| D07 | Playlists FPL et bibliothèques/profils foobar2000 | À observer | P4 | Échantillons par version, support exact ou export intermédiaire et bilan d'éléments. |
| D08 | Statistiques, historique, notes et dates de lecture | Partiel | P4 | Contrats de comptage, import documenté et conservation des identités. |
| D09 | Chapitres, archives, cue intégré et liens vers sous-pistes | Partiel | P4 | Identifiants stables, ordre, durées et résolution après déplacement. |
| T01 | Édition unitaire et par lot, champs libres et multivalués | Hérité | P5 | Lire-écrire-relire sur ID3, Vorbis, MP4, APE et formats couverts. |
| T02 | Tags historiques, champs inconnus, encodages, propriétés | Partiel | P5 | Préserver audio et champs non visés, détecter les pertes avant écriture. |
| T03 | Tags depuis chemins, Quick Tagger et traitement de casse | Hérité | P5 | Captures de remplacement, correspondance noms/valeurs et application en lot. |
| T04 | Pochettes embarquées/externes, rôles, recherche et affichage | Hérité | P3/P5 | Conserver rôles, ordre de recherche, fallback, résolution et données existantes. |
| T05 | Métadonnées en ligne et appariement | Partiel | P5 | Jeux de réponses enregistrés, édition avant application, erreur et limites de fournisseur. |
| T06 | Renommer, copier, déplacer, prévisualiser et mettre à jour les chemins | Hérité | P5 | Collision, disque plein, montage distant, annulation et restauration. |
| T07 | Intégrité de fichier et comparaison PCM | Partiel | P5 | Cas identiques, différents, lecture incomplète et pistes à fréquences incompatibles. |
| T08 | Comparaison ABX en double aveugle | Partiel | P5/P6 | Écoute des quatre premières secondes des deux sources avec un gain commun. X est attribué au hasard à chaque essai et dévoilé après dix réponses. Référence fonctionnelle : [ABX Comparator 2.2.3](https://www.foobar2000.org/components/view/foo_abx). |
| C01 | Convertisseur et presets, par piste/joint/chapitres | Hérité | P5 | Sortie valide, tags, chapitres, CUE et réapplication du même profil. |
| C02 | Encodage externe, arguments, reprise et diagnostics | Partiel | P5 | Matrice codecs et CLI, espaces/Unicode, annulation et isolation des fichiers temporaires. |
| C03 | DSP/ReplayGain en conversion, traitements après export | Partiel | P5 | Vérifier le pipeline exporté, les échecs par lot et leur visibilité. |
| C04 | Import/export des réglages de conversion 2.26 | À observer | P4/P5 | Presets INI témoins avec champs hérités, inconnus, paramètres et actions portables. |
| C05 | CD audio, extraction sécurisée, offsets et AccurateRip | Partiel | P5 | Fixtures CD et validation physique Linux, Windows et Mac selon lecteur. |
| C06 | Métadonnées CD, CUE/log d'extraction et outils CD tiers | Partiel | P5/P6 | Disc ID, pistes, préaccentuation, index/silences si exposés, rapports et erreurs. |
| U01 | Panneaux, conteneurs, splitters, onglets et mode édition | Hérité | P3 | Reconstruire trois layouts de complexité croissante et restaurer l'arborescence. |
| U02 | Presets, import/export de layouts et composants absents | Partiel | P3/P4 | Round-trip, version de profil, valeurs inconnues et placeholders récupérables. |
| U03 | Colonnes, groupes, tris, menus, actions et barres d'outils | Partiel | P3 | Workflows Default UI et Columns UI reproduits avec identité visuelle propre. |
| U04 | Title Formatting, variables, fonctions et échappements | Partiel | P3 | Catalogue des champs et fonctions, jeux entrée/sortie par contexte. Sur 79 noms du manuel livré avec foobar2000 2.26.5, 67 ont une correspondance nominale dans Fooyin 0.16.2. loobar2000 ajoute `caps2`, `char`, `fix_eol`, `muldiv` et `peak_to_db`. Restent à qualifier `ansi`, `channels`, `pad_right`, `padcut`, `padcut_right`, `roman` et `rot13`, ainsi que les différences de sémantique des fonctions communes. |
| U05 | Recherche avancée et syntaxe des autoplaylists | Partiel | P3 | Précédence, opérateurs, casse, dates et champs manquants sur même collection. |
| U06 | Thèmes, couleurs, photos, polices, espacement, densité et DPI | Hérité | P3 | Préréglages et thème custom, rendu et mise à l'échelle sur trois OS. |
| U07 | Panneaux JavaScript, events et API UI | Partiel | P3/P6 | Événements et peinture, exemples portés, permissions et erreurs traçables. |
| U08 | Spectre, spectrogramme, oscilloscope, VU, waveform et presets | Hérité | P3/P6 | Comportement pause, changement de taux et disponibilité par build. |
| U09 | Paroles, LRC, synchronisation, édition et recherche | Hérité | P3/P6 | Import/export horodaté, recherche explicite et stockage local. |
| U10 | Raccourcis locaux/globaux et accessibilité | Partiel | P3/P7 | Clavier seul, lecteurs d'écran, commandes natives, Wayland et localisations. |
| N01 | HTTP(S), radios, HLS, annuaire, métadonnées ICY | Partiel | P6 | Flux long/local et live, changement de format, redirection et reconnexion. |
| N02 | SMB/WebDAV et sources réseau dans la bibliothèque | À observer | P6 | Lecture/seek, montage, identifiants, reconnexion, URL et scan distant. |
| N03 | UPnP serveur, contrôleur, renderer, Play on et discovery | À observer | P6 | Matrice des rôles et appareils tiers, playlists, lecture et métadonnées. |
| N04 | CLI, médias système, notifications, inhibition et scrobbling | Partiel | P1/P6 | Commandes depuis une autre instance, intégration par OS et opt-in réseau. |
| E01 | Écosystème de plugins et SDK de services, widgets et formats | Hérité | P6 | Exemples compilés par OS, gestion d'erreur, installation et versions SDK. |
| E02 | Composants foobar2000 tiers | Partiel | P6 | Compatibilité binaire par famille, version et plateforme. Première passerelle expérimentale pour les DSP Windows x86-64. |
| E03 | Installation/suppression, mode sûr, rollback et diagnostics | Partiel | P1/P6 | Plugin incompatible, échec de démarrage, restauration et rapport utilisable. |
| R01 | Identité, paquet, associations, chemins de profil et cohabitation | À développer | P1/P7 | Installer à côté de Fooyin et foobar2000, vérifier dossiers et associations. |
| R02 | Mode portable, export de profil et sauvegarde/restauration | Partiel | P1/P4/P7 | Migration entre OS, profils isolés, reprise après import interrompu. |
| R03 | Localisation, ergonomie et documentation | Partiel | P7 | FR/EN, navigation clavier, documentation de migration et de dépannage. |
| R04 | Démarrage, consommation, robustesse et livraison | Partiel | P0/P7 | Build propre, CTest, corpus, perf enregistrée, installer/lancer/migrer/désinstaller. |

## Consignation d'une validation

Pour chaque sous-cas, consigner version foobar2000, options et extensions, version loobar2000, OS et backend, fixture et provenance, étapes, résultat attendu et observé, statut et lien vers la preuve. Statuts de résultat : **à inventorier**, **spécifié**, **implémenté**, **vérifié**, **équivalent documenté**, **bloqué**. Conserver un cas ouvert lorsque seul un sous-ensemble des architectures, formats ou dialectes a été validé.

### A04.01 — Conversion et sortie PCM 24 bits

- **Référence technique**. Mise à l’échelle entière et format PCM spécifié par ALSA. Le cas exerce la sortie de loobar2000 0.2. La comparaison croisée avec le lecteur foobar2000 2.26.5 reste ouverte. [Formats PCM ALSA](https://alsa.alsa-project.org/alsa-doc/alsa-lib/pcm.html)
- **Reproduction**. Dans le dossier du build, exécuter `ctest -R 'QuantisesToLeftAligned24BitPcm|AlsaNativePcm24' --output-on-failure --no-tests=error`. Le premier cas vérifie les bornes, le plus petit incrément dans les deux signes et les bits de bourrage avec ou sans dither. Le second compare les octets écrits dans un périphérique ALSA de capture logicielle pour deux trames stéréo à 96 kHz.
- **Vérifié**. Conversion commune sur Ubuntu et Windows, capture logicielle ALSA sur Ubuntu 24.04 x86-64. Les quatre échantillons attendus à l’écriture sont `−8 388 608`, `8 388 607`, `1` et `−1`. L’extrémité matérielle du trajet, la fréquence d’horloge du DAC et ses bits utiles demandent une mesure séparée.

### A04.02 — Paramètres par périphérique ALSA

- **Référence technique**. Ouverture PCM ALSA et validation des combinaisons format, fréquence et canaux. Le mode exact exige un PCM matériel. La référence générale de parité du projet reste foobar2000 2.26.5. [Paramètres PCM ALSA](https://alsa-project.org/alsa-doc/alsa-lib/group___p_c_m.html)
- **Reproduction**. Sur Ubuntu 24.04 x86-64, exécuter `ctest -R AlsaNativePcm24 --output-on-failure --no-tests=error`. Le test ouvre le dialogue ALSA, vérifie les capacités d’un périphérique virtuel, enregistre un profil, relance la sortie et contrôle l’isolation du profil. Il teste aussi le rejet d’un nombre de canaux incompatible et le refus d’un périphérique virtuel en mode matériel exact.
- **Vérifié en logiciel**. Le profil de la sortie de capture négocie 48 kHz et un tampon de 3 840 trames pour 80 ms. La seconde sortie conserve 96 kHz. Les incompatibilités conservent un message d’erreur. L’ouverture et les contraintes d’un DAC matériel restent à mesurer.

### A04.03 — Sortie exclusive et format PCM exact

- **Référence**. loobar2000 0.2 pour les sorties exclusives, loobar2000 0.4 pour la mise à jour ALSA, foobar2000 2.26.5 comme référence générale. Le comportement est défini par les API natives et le choix du périphérique dans les préférences. La comparaison croisée avec foobar2000 reste ouverte. [ALSA PCM](https://alsa.alsa-project.org/alsa-doc/alsa-lib/pcm.html) · [WASAPI](https://learn.microsoft.com/en-us/windows/win32/api/audioclient/nf-audioclient-iaudioclient-initialize) · [Réservation Core Audio](https://developer.apple.com/documentation/coreaudio/audiohardwaredevice/togglehogmode%28%29)
- **Reproduction logicielle**. Sur Linux, lancer `ctest -R 'AlsaNativePcm24|RoundTripThroughFloat64PreservesOriginalSamples' --output-on-failure --no-tests=error`. Pour exercer la réservation sur un PCM ALSA à un seul sous-flux, lancer `test_alsa_pcm /chemin/fyplugin_alsa.so hw:CARTE,0` avec `QT_QPA_PLATFORM=offscreen`. La seconde ouverture doit échouer jusqu’à la fermeture de la première. Sur macOS, `ctest -R CoreAudioExclusiveSelection --output-on-failure --no-tests=error` vérifie le chargement du plugin et le refus d’un périphérique par défaut ou inconnu. Ce test n’ouvre aucun périphérique réel.
- **Reproduction matérielle**. Dans **Réglages → Lecture → Sortie**, choisir ALSA et le périphérique `(Exclusif)` sous Linux, WASAPI et `(Exclusif, format exact)` sous Windows, ou macOS Core Audio et un périphérique compatible sur Apple Silicon. Laisser la profondeur sur **Automatique**, désactiver le rééchantillonnage automatique, les DSP, ReplayGain, les fondus et tout traitement de volume. Sous ALSA, laisser la fréquence et les canaux du profil sur Automatique. Lire des fichiers PCM lossless de référence en 16 et 24 bits à 44,1, 48 et 96 kHz. Vérifier la négociation, comparer numériquement les échantillons sur une boucle de mesure après alignement temporel, puis vérifier le refus de formats incompatibles et la libération à l’arrêt. Tester la contention avec une seconde application sur la même sortie.
- **Reproduction ALSA 0.4**. Charger `snd-aloop` avec `pcm_substreams=4`, puis lancer `test_alsa_pcm /chemin/fyplugin_alsa.so hw:N,0 hw:N,1,0` avec `QT_QPA_PLATFORM=offscreen`, où `N` est le numéro de la carte Loopback. Le test fixe la capture jumelée à `S32_LE` en stéréo à 96 kHz et demande à la sortie exclusive de négocier une source 24 bits à cette fréquence. Il vérifie aussi le refus d'une réservation partielle et la libération de tous les sous-flux.
- **Comparaison de bout en bout**. Sur un banc Linux isolé muni de `snd-aloop`, `arecord` et `flac`, exécuter `python3 tests/core/engine/linux_pcm_loopback.py --card N -- loobar2000`. La capture compare tous les échantillons des fichiers d’essai, de la première à la dernière trame, en exécutant le lecteur avec un profil temporaire. Le test vérifie aussi le refus d’une sortie 16 bits pour une source 24 bits en mode exact.
- **Contrat**. ALSA réserve les sous-flux de lecture du PCM matériel en mode exclusif et désactive les conversions de libasound en mode exact. Il accepte un autre conteneur entier avec au moins autant de bits utiles que la source. WASAPI demande le format exact en mode exclusif et refuse un format différent. Le backend Core Audio exige la propriété du périphérique, un flux PCM intercalé mono ou stéréo, et des formats virtuel et physique compatibles à la fréquence demandée. Il accepte un conteneur entier plus large lorsqu’il préserve les échantillons et adapte le rangement des mots PCM 24 bits.
- **Validation**. Ubuntu x86-64, 985 tests dont la comparaison des échantillons PCM envoyés à un périphérique logiciel et le rejet d’un alias virtuel en mode exclusif. La commande de réservation a confirmé sur `snd-aloop` à un sous-flux l’ouverture matérielle ALSA à 48 kHz, le refus d’une deuxième ouverture et sa réussite après libération. L’AppImage démarre sous Ubuntu 24.04, Debian 13, Fedora 44, Arch et openSUSE Tumbleweed. Windows x86-64, compilation MSVC, 922 tests et lancement de la version portable. macOS ARM64, implémentation et cas de test intégrés au build, exécution native et capture numérique en attente. La comparaison des échantillons au niveau d’un DAC reste ouverte sur les trois systèmes.
- **Vérification ALSA 0.4 sur périphérique virtuel du noyau**. Ubuntu 24.04 x86-64, 986 tests réussis. Sur `snd-aloop` à quatre sous-flux, la sortie exclusive a négocié `S32_LE` à 96 kHz en stéréo pour une source 24 bits. La réservation a échoué proprement si un sous-flux voisin était déjà ouvert. Une fois la sortie exclusive ouverte, le voisin est resté indisponible jusqu’à sa fermeture. La mesure sur un DAC physique reste ouverte.
- **Vérification des paquets 0.4**. 240 cas PCM réussis en cumulant les matrices du DEB, du paquet Arch, de l’AppImage sur cinq distributions et les répétitions. La capture la plus longue a comparé 1 440 000 trames stéréo à 96 kHz. Voir [le rapport de validation](VALIDATION.md#alsa-04).

### A04.04 — ASIO et Kernel Streaming sous Windows x86-64

- **Référence**. loobar2000 0.2. Comparaison fonctionnelle avec foobar2000 2.26.5, ses composants de sortie ASIO et Kernel Streaming, et la sortie WASAPI. L’implémentation utilise PortAudio 19.8 en développement, révision `628552ca`, et le SDK ASIO 2.3 de Steinberg, révision `496a0765`. [PortAudio](https://github.com/PortAudio/portaudio/tree/628552cae0e9fefc3d035cc86ad93fa7574928cf) · [SDK ASIO](https://github.com/audiosdk/asio/tree/496a0765b8bb9c26f764f22f9a9712a937177db2) · [Filtres et broches audio WDM](https://learn.microsoft.com/en-us/windows-hardware/drivers/audio/audio-filters--pins--and-nodes)
- **Reproduction logicielle**. Sur un build Windows x86-64 avec WASAPI et `winproaudio`, lancer `ctest -R WindowsDirectOutputSelection --output-on-failure --no-tests=error`. Vérifier que les deux nouvelles sorties et WASAPI se chargent, que leurs identifiants de périphérique sont utilisables dans les réglages, et qu’une sélection par défaut ou inconnue ne lance aucune lecture ASIO ou KS.
- **Reproduction matérielle**. Dans **Réglages → Lecture → Sortie**, choisir **Windows ASIO** avec un pilote ASIO x64 du constructeur, ou **Windows Kernel Streaming** avec un périphérique exposant une sortie WDM/KS compatible. Pour ASIO, les canaux suivent la numérotation du pilote à partir du premier canal. Reprendre le protocole PCM de A04.03 pour les deux sorties et pour **WASAPI → Exclusif, format exact**. Vérifier également l’arrêt et la libération de la sortie, le refus d’un format hors capacités et la réaction à un changement d’horloge ASIO durant la lecture.
- **Contrat**. ASIO vérifie la fréquence et la précision des canaux ouverts. Kernel Streaming ouvre directement une broche avec le format choisi et sans nouvelle tentative à précision moindre ou avec davantage de canaux. Les deux modes peuvent élargir le conteneur entier ou adapter le rangement des octets sans changer la valeur des échantillons. Le panneau affiche le format PCM livré au backend. Le pilote détermine les combinaisons admises, et l’identité des échantillons au DAC reste à mesurer.
- **Vérifié en logiciel**. Le build MSVC x86-64 réussit 923 tests. Le test charge les trois sorties, vérifie le refus de sélections indisponibles, recense un pilote ASIO et 17 sorties KS sur le banc, et exerce la fermeture du plugin. La phase de découverte ASIO lit les entrées de pilote sans démarrer le matériel. Le build Ubuntu 24.04 x86-64 réussit 985 tests de régression. L’ouverture positive et la capture PCM sur DAC via ASIO ou KS restent à vérifier.

### A04.05 — État bit-perfect pendant la lecture

- **Référence**. loobar2000 0.2. Ce diagnostic concerne le PCM entier décodé et le transport logiciel. La qualification de la sortie du DAC suit le protocole de A04.03.
- **Reproduction**. Choisir une sortie exacte de A04.03 ou A04.04. Pendant la lecture d’une piste PCM entière, regarder la barre d’état avec le volume à 0 dB et les DSP, ReplayGain, tramage et fondus désactivés. Le libellé **PCM bit-perfect** doit s’afficher. Activer un traitement, modifier le volume ou sélectionner une sortie partagée. Le libellé devient **Bit-perfect inactif** et une infobulle indique la première condition qui empêche la confirmation. Mettre la lecture en pause ou l’arrêter masque l’indicateur.
- **Vérification logicielle**. `AudioConverterTest.ExplainsChangesThatPreventBitPerfectPcm` exerce le transport, le rééchantillonnage, la réduction de précision, la permutation des canaux et les traitements. `AudioPipelineTest.ReportsBitPerfectPcmOnlyForAnActiveExactTransport`, disponible avec `BUILD_SENSITIVE_TESTING=ON`, exerce aussi l’ouverture et la fermeture du backend, ainsi que l’actualisation du tramage.

### A12.01 — Inspecteur du trajet audio

- **Référence**. La 0.4 de loobar2000 pour l'indicateur PCM et le format négocié des réglages. L'inspecteur de la 0.5 en développement étend ce diagnostic.
- **Reproduction**. Pendant la lecture, cliquer sur l'indicateur PCM ou ouvrir **Réglages → Lecture → Sortie → Inspecter le trajet audio**. Laisser le dialogue ouvert pendant un changement de sortie ou le passage vers une fréquence différente. Vérifier la source décodée, le format demandé, le format négocié et la cause du changement d'état. Sur ALSA, forcer une capture stéréo à 96 kHz en `S32_LE` avec une source 24 bits et vérifier le transport annoncé.
- **Vérification**. Le banc Ubuntu x86-64 a compilé l'application, exécuté 26 tests pipeline/ALSA et obtenu l'ouverture exclusive en `S32_LE` sur `snd-aloop`. Le scénario Windows de l'interface a montré le trajet en français et sa mise à jour après changement simulé de périphérique, de format et de tramage. La mesure sur un DAC et la vérification native Apple Silicon restent ouvertes.

### A12.02 — Test de sortie

- **Référence**. loobar2000 0.4 pour la sonde ALSA et la sélection de périphérique. Le test de la 0.5 utilise une instance indépendante du module sélectionné.
- **Reproduction**. Arrêter la lecture, puis choisir **Réglages → Lecture → Sortie → Tester la sortie audio**. Saisir la fréquence, le nombre de canaux et la profondeur, tester l'ouverture, puis écouter le signal à faible niveau si souhaité. Copier le rapport. Refaire l'ouverture avec un périphérique ALSA occupé ou limité à `S32_LE`.
- **Vérification**. Sous Windows, le dialogue a ouvert une sortie virtuelle indépendante et joué jusqu'au bout le signal de test. Sous Linux, la boucle ALSA couvre le transport et la contention. Les pilotes physiques et la reconnexion réelle restent à qualifier.

### D06.02 — Aperçu et migration de listes

- **Référence**. foobar2000 2.26.5, formats d'export M3U/M3U8, PLS et CUE. Pour FPL, passer par un export M3U8.
- **Reproduction**. Dans **Fichier → Importer depuis foobar2000**, choisir un export contenant un doublon et une piste manquante. Prévisualiser les chemins, créer les nouvelles listes, puis utiliser **Annuler cet import**. Tester également une fonction Title Formatting inconnue et un changement de préfixe de montage.
- **Vérification**. Sous Windows, la prévisualisation et l'import d'un M3U8 synthétique ont donné trois pistes dans l'ordre, dont un doublon. L'annulation a retiré la liste créée. La validation croisée sur les exports foobar2000 et les cas CUE complexes restent ouverts.

### R02.01 — Profil portable et restauration

- **Référence**. loobar2000 0.4 pour les profils installés et portables, les réglages et l'export de dispositions.
- **Reproduction**. Exporter un profil depuis **Fichier**, l'importer sur un profil isolé, associer la sortie locale et redémarrer. Restaurer la version précédente et vérifier qu'une préférence hors du profil importé conserve sa valeur.
- **Vérification**. Sur un profil portable Windows isolé, le redémarrage a appliqué la valeur de volume importée et le suivant a restauré la valeur précédente. Une préférence hors du profil importé est restée identique. Le transfert des dispositions et du matériel entre les trois systèmes reste à qualifier.

### T07.01 et T08 — Comparaison PCM et ABX

- **Référence**. loobar2000 0.4 pour la vérification d'intégrité et [ABX Comparator 2.2.3](https://www.foobar2000.org/components/view/foo_abx) comme référence fonctionnelle.
- **Reproduction**. Sélectionner deux pistes locales, puis **Utilitaires → Comparer le PCM et lancer un test ABX**. Pour le PCM, vérifier des pistes identiques et une différence d'un échantillon. Pour l'ABX, écouter A, B et X, répondre dix fois, puis vérifier la révélation et le bilan.
- **Vérification**. Sous Windows, le comparateur a localisé une différence synthétique à la trame 123 et la session ABX sur sortie virtuelle a révélé les résultats après dix essais. L'écoute sur matériel physique reste ouverte.

### U01.01 — Disposition Studio

- **Référence**. loobar2000 0.2. La disposition est spécifique au projet. La référence foobar2000 2.26.5 reste utilisée pour la personnalisation des dispositions.
- **Reproduction**. Ouvrir un profil neuf pour charger Studio ou le sélectionner depuis le menu de disposition. Importer des fichiers avec artiste, album et pochette. Vérifier la recherche, la navigation bibliothèque/listes, les colonnes de la liste de pistes, puis la lecture, le défilement dans la piste et le changement de volume et de sortie via la barre du bas. Vérifier l’indicateur de A04.05 en lecture. Passer à une autre disposition et revenir à Studio pour contrôler que les deux dispositions gardent leurs propres réglages. Essayer les palettes Studio claire et sombre dans les réglages d’interface.
- **Vérification logicielle**. Les builds x86-64 ont passé 924 tests sous Windows et 986 sous Ubuntu. La disposition par défaut a été ouverte dans un profil Windows isolé. La vérification visuelle de la liste de pistes, du bandeau de lecture et du statut PCM utilisait des métadonnées et un état de lecture de démonstration. La validation et les chemins des paquets sont consignés dans [VALIDATION.md](VALIDATION.md#interface-studio). La compilation native macOS ARM64 reste à faire.

### U01.02 — Visibilité des curseurs hors focus

- **Référence**. loobar2000 0.2, dispositions Ember et Studio, style du lecteur.
- **Reproduction**. Lancer une piste et placer une autre fenêtre au premier plan tout en laissant visibles les commandes de loobar2000. La portion lue, la portion restante et le niveau de volume doivent rester lisibles. Vérifier également l’aspect du curseur de volume quand la commande de volume est désactivée.
- **Vérification visuelle automatisée**. Sous Windows, un profil isolé a chargé Ember puis Studio. Le test a rendu les deux curseurs dans les états actif, inactif et désactivé avec une palette dans laquelle la couleur de surbrillance inactive se confond avec le fond. Le défaut a été reproduit avec le paquet précédent. Avec le correctif, les rendus actif et inactif des curseurs activés sont identiques, et le rendu désactivé utilise sa palette dédiée.

### U01.03 — Disposition Contour

- **Référence**. loobar2000 0.2. L’espace donné aux pochettes et aux pistes à venir s’inspire de [Rox 2.2.0](https://rox.music/windows). Les panneaux, les commandes et l’édition de disposition utilisent les widgets de loobar2000.
- **Reproduction**. Ajouter une bibliothèque dont les albums ont des pochettes, puis choisir **Disposition → Contour**. Déplier un album, lancer une piste et en ajouter à la file. Vérifier la galerie, la liste de pistes, la pochette, la file et le bandeau de lecture. Modifier un panneau, enregistrer la disposition, basculer vers Ember ou une disposition personnalisée et revenir à Contour. Vérifier que la modification est restaurée.
- **Vérification**. Sous Windows, un profil isolé a démarré dans Studio, ouvert Ember puis Contour, indexé 40 pistes de démonstration et affiché la galerie, la pochette et la file. Le changement de taille des vignettes de la file a été enregistré et retrouvé après un aller-retour par Ember. La capture utilise un état de lecture de démonstration.

### U01.04 — Palette commune et mode nuit

- **Référence**. loobar2000 0.4. Les dispositions livrées partagent les couleurs système ou le thème personnalisé choisi. Les thèmes volontairement intégrés à une disposition exportée suivent toujours les options de ce fichier.
- **Reproduction**. Dans un profil neuf, passer de Studio à Contour puis à Ember. Vérifier les couleurs de fond, de texte et de sélection. Choisir un thème personnalisé puis activer **Affichage → Mode nuit**. Basculer entre les dispositions, relancer le lecteur et vérifier que le mode nuit est toujours actif. Désactiver le mode et vérifier le retour du thème sélectionné.
- **Vérification**. Le profil d’essai Windows a comparé les couleurs de fond, de texte et de sélection de Studio, Contour et Ember. Il a activé le mode depuis l’action du menu, basculé de disposition, vérifié le retour d’un thème personnalisé à la désactivation et relancé le lecteur pour confirmer la mémorisation du réglage.

### E02.01 — DSP binaires Windows x86-64

- **Référence**. ABI des composants Windows x64 de la famille foobar2000 v2, via le SDK foobar2000 embarqué par le [worker](https://github.com/cwilliams5/foobar-dsp-host/tree/bb4456b66b3673a7cdeb18cd1a3a570f232706bc). La référence générale du projet reste foobar2000 2.26.5. Le test vérifie les binaires via leurs services DSP et ne compare pas une capture de l’application foobar2000.
- **Vérifié sur loobar2000 0.2 avec Windows x86-64**. Le composant SDK Reference Gain et le binaire x64 officiel de Utility DSP Array 1.3.2 chargent dans la passerelle. Avec Gain / Scale, entrée 6, un préréglage de facteur 0,5 divise exactement par deux les quatre échantillons stéréo à 48 kHz. Vérification sur deux blocs, avec réinitialisation entre les blocs, conservation du nombre de trames, du format et de l’horodatage. Le module absent et l’entrée 0 d’upmix 5.1 laissent passer les échantillons d’origine. [Binaire de référence](https://www.foobar2000.org/components/view/foo_dsp_utility)
- **Reproduction**. Compiler le worker avec `ci/windows-foobar-dsp-worker.ps1`. Configurer le build Windows avec `LOOBAR2000_FOOBAR_DSP_WORKER`, `LOOBAR2000_FOOBAR_DSP_TEST_COMPONENT` et, pour le binaire officiel, `LOOBAR2000_FOOBAR_DSP_TEST_UTILITY`. Compiler `test_foobardsp` puis lancer `ctest -R FoobarDsp --output-on-failure --no-tests=error` dans le dossier du build.
- **Contrat de la préversion**. PCM mono ou stéréo, sans latence déclarée, fréquence, disposition des canaux et nombre de trames inchangés. Le transport convertit vers le flottant 32 bits. Le processus séparé limite les conséquences d’un plantage du composant. Le support des DSP avec mémoire tampon, des services de l’hôte et des autres plateformes reste à qualifier.

### E02.02 — Portage natif BS2B sous Linux x86-64

- **Référence**. Le composant BS2B de foobar2000 repose sur la bibliothèque Bauer de Boris Mikhaylov. Le module loobar2000 utilise cette même bibliothèque en version 3.1.0. Les préréglages Défaut, Chu Moy et Jan Meier correspondent aux paramètres publiés par le projet. [Composant et bibliothèque BS2B](https://bs2b.sourceforge.net/download.html) · [Paramètres de la bibliothèque](https://bs2b.sourceforge.net/bs2b_lib.html)
- **Vérifié**. Sur Ubuntu 24.04 x86-64, le test charge le vrai plugin Qt, choisit Jan Meier dans son dialogue, sérialise ses réglages et alimente la chaîne avec une impulsion stéréo synthétique. Le PCM produit sur deux blocs correspond à un appel direct à `libbs2b` à 48 et 96 kHz. Le test vérifie aussi la réinitialisation du filtre, la stabilité des horodatages et du format, le rejet d’un préréglage invalide et la préservation du PCM mono.
- **Reproduction**. Compiler avec les en-têtes et la bibliothèque de développement `libbs2b`. Exécuter `ctest -R BauerCrossfeedIntegration --output-on-failure --no-tests=error` dans le dossier du build. La comparaison vise le moteur de traitement d’origine. Les écarts éventuels de précision ou de comportement entre hôtes restent à mesurer dans foobar2000.

### E02.03 — Gain PCM natif

- **Référence**. Le composant SDK Reference Gain sert de référence fonctionnelle pour une multiplication du signal. Le DSP natif Gain PCM de loobar2000 utilise un réglage en décibels et est intégré au gestionnaire DSP.
- **Reproduction**. Compiler `test_pcm_gain` et exécuter `ctest -R PcmGainIntegration --output-on-failure --no-tests=error`. Vérifier l'unité à 0 dB et le facteur 0,1 à −20 dB, ainsi que le rejet des valeurs invalides et la conservation du format, du nombre de trames et de l'horodatage.
- **Vérification**. Le test charge le vrai module natif x86-64 et réussit sous Windows et Ubuntu. La validation macOS ARM64 reste ouverte.
