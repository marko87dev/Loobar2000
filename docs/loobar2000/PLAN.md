# Plan de développement de loobar2000

Objectif de livraison : Linux x86-64, Windows x86-64 et macOS ARM64. Le périmètre fonctionnel est piloté par la [matrice de parité](PARITE.md), l'audio par le [protocole Hi-Fi](ARCHITECTURE.md). Les phases organisent les dépendances. Les travaux clairement indépendants peuvent avancer en parallèle après P0.

## Feuille de route 0.5

La 0.4 sert de référence pour les régressions. La 0.5 est le jalon visé pour les travaux ci-dessous. Chaque étape doit pouvoir être intégrée et testée séparément.

| Ordre | Chantier | Dépendance | Cas de parité |
|---|---|---|---|
| En parallèle dès le départ | Valider le build macOS natif et préparer le banc de capture sur les trois systèmes | Exécuteur Apple Silicon pour le build et matériel de capture pour les mesures | A04.03, R04 |
| En parallèle | Informer l'utilisateur des mises à jour | Release stable publiée sur GitHub | R04 |
| 1 | Inspecteur du trajet audio | État temps réel et indicateur PCM présents en 0.4 | A04.05, A12 |
| 2 | Test de sortie et reprise après incident | Modèle de diagnostic de l'étape 1 | A03, A04.02, A12 |
| 3 | Assistant de migration foobar2000 | Importeurs et jeux de référence foobar2000 | D06, D07, U04 |
| 4 | Profils portables et retour arrière | Format de bilan, aperçu et sauvegarde éprouvés à l'étape 3 | U02, R02 |
| 5 | Comparaison PCM, ABX et premiers portages natifs | Comparateur PCM avant ABX. Matrice de portage pour chaque composant | T07, T08, E01, E02 |

### 1. Inspecteur du trajet audio

- Réutiliser `PlaybackOutputInfo`, l'état d'exécution de `AudioPipeline` et les règles de `PcmPathState`. Remonter un instantané cohérent du décodage, des traitements actifs et de la sortie ouverte. Actualiser le diagnostic à l'ouverture, au changement de piste ou de périphérique et lorsqu'un réglage modifie le trajet.
- Ouvrir l'inspecteur via l'indicateur PCM de la barre d'état et depuis les réglages de sortie. Afficher la fréquence, le nombre de canaux et la profondeur aux étapes pertinentes. Présenter DSP, ReplayGain, volume, tramage et rééchantillonnage, avec la cause précise d'une perte de transparence. Rendre explicite le transport 24 bits dans un conteneur 32 bits.
- Distinguer les formats demandés, négociés et confirmés par le backend. Pour une sortie partagée ou une donnée indisponible, afficher le niveau de confirmation. Le statut applicatif décrit le trajet jusqu'au backend. Une capture physique fournit une preuve distincte.
- **Terminé quand**. Les tests couvrent un trajet direct inchangé, `S24_LE` vers `S32_LE`, une sortie partagée, un traitement actif et un changement de périphérique pendant la lecture. Le panneau se met à jour sans redémarrage, se lit au clavier et affiche les libellés complets en français et en anglais.

### 2. Test de sortie et reprise après incident

- Transformer la sonde ALSA existante en une expérience commune, avec les capacités réellement exposées par ALSA, PipeWire, WASAPI, ASIO, WDM/KS et Core Audio. Afficher séparément ce que le pilote annonce et ce que le test a pu ouvrir. Commencer par vérifier l'ouverture sans lecture, puis proposer un signal synthétique à niveau contrôlé sur action explicite.
- Distinguer périphérique occupé, déconnecté, format ou canaux refusés et réservation impossible. Présenter les formats compatibles sur le périphérique choisi et permettre à l'utilisateur de sélectionner un repli. La sortie exclusive conserve l'intention de lecture tant que l'utilisateur n'a pas choisi un autre mode.
- Ajouter un rapport exportable avec versions, backend, formats, réglages pertinents et erreurs. Afficher son contenu avant export et masquer par défaut les chemins personnels et identifiants sensibles.
- **Terminé quand**. Les cas de contention, `S24_LE` refusé, reprise après déconnexion USB et changement de fréquence sont reproductibles. Sur le banc Linux, comparer à nouveau les captures synthétiques, puis vérifier les transitions gapless et la libération de la sortie. Sur Windows et macOS, séparer les résultats simulés des mesures réalisées sur pilotes et DAC physiques.

### 3. Assistant de migration foobar2000

- Partir des parseurs M3U/M3U8 et CUE et du registre Title Formatting. Préparer des exports autorisés de foobar2000 2.26.5 sur Windows et macOS. Qualifier PLS, puis FPL et statistiques à partir d'échantillons versionnés. Proposer un export intermédiaire documenté pour les versions et formats encore inconnus.
- Construire un aperçu en lecture seule avec le nombre d'éléments reconnus, les chemins à corriger, les fichiers hors ligne, les doublons, les sous-pistes et les fonctions de scripts inconnues. Associer les préfixes Windows, UNC et POSIX avant application. Montrer les conflits et conserver leur contexte pour le rapport.
- Appliquer l'import après confirmation dans un espace temporaire ou une transaction. Préserver l'ordre des pistes, les doublons volontaires, les sous-pistes et les scripts d'origine. Produire un bilan par élément et permettre une annulation si l'import est interrompu ou rejeté.
- **Terminé quand**. Un utilisateur peut transformer un export de référence en playlists et scripts exploitables. Les tests couvrent Unicode, chemins relatifs et chemins réseau, CUE avec sous-pistes, fichier manquant, réimport et interruption en cours d'application. L'aperçu et le bilan concordent.

### 4. Profils portables, sauvegarde et restauration

- Réutiliser l'export de dispositions, le registre de thèmes, le stockage DSP et `OutputProfileManager`. Définir un format de profil versionné. Inclure les dispositions personnalisées, thèmes, raccourcis, réglages audio et préréglages DSP. Préserver les données de profil non sélectionnées lors de la restauration et inventorier les plugins requis dans le manifeste.
- À l'import, afficher les changements et l'appartenance de chaque réglage à la machine source. Proposer de réassocier les sorties locales, les chemins et les plugins. Conserver un emplacement récupérable pour un panneau absent. Limiter l'écriture au profil choisi et créer un point de restauration avant application.
- **Terminé quand**. Les profils font l'aller-retour Windows, Linux et macOS avec thèmes et dispositions identiques après réassociation. Vérifier la restauration après import interrompu, fichier incomplet, version inconnue et composant absent, ainsi que l'isolement des profils portables et installés.

### 5. Comparaison PCM, ABX et portages natifs

- Étendre le vérificateur audio existant. Comparer les échantillons décodés et rapporter format, longueur, première différence et écart mesuré. Comparer directement les données compatibles. Présenter tout alignement ou traitement facultatif appliqué au test et le consigner dans le rapport.
- Ajouter un comparateur ABX intégré. Préparer deux sources synchronisées, permettre l'écoute du même passage et masquer l'identité de X. Enregistrer les réponses, le nombre d'essais et le résultat statistique à la fin de la session. Utiliser le [composant ABX de foobar2000](https://www.foobar2000.org/components/view/foo_abx) comme référence fonctionnelle.
- Établir une liste versionnée des prochains composants à porter, classés selon l'usage, la licence et la capacité de validation. Réutiliser le SDK existant et le portage Bauer Crossfeed comme précédents. Garder la passerelle DSP Windows et les portages natifs dans des parcours de test identifiables. Publier, par composant, les plateformes et capacités effectivement vérifiées.
- **Terminé quand**. Le comparateur détecte une différence d'un échantillon et distingue incompatibilité, fichier tronqué et égalité exacte. L'ABX conserve les réponses sans révéler X avant le résultat et donne le même résultat statistique sur les trois cibles. Chaque portage livré a un cas de validation natif documenté.

### Qualification de la 0.5

La vérification des mises à jour consulte la dernière release stable du dépôt GitHub. Prévoir une vérification automatique réglable et une commande manuelle dans **Aide**. Le lecteur signale une nouvelle version et ouvre la page de téléchargement sur demande. Tester la même version, une version plus récente, un échec réseau et l'activation ou désactivation du contrôle automatique.

| Cible | À vérifier sur le paquet |
|---|---|
| Linux x86-64 | AppImage sur Ubuntu, Debian, Fedora, Arch et openSUSE. Paquets natifs Ubuntu et Arch. Relancer la matrice ALSA virtuelle et PipeWire partagé, puis qualifier un DAC USB réel avec comparaison PCM. |
| Windows x86-64 | Installateur et portable. WASAPI partagé/exclusif, pilotes ASIO et WDM/KS selon le banc disponible. Vérifier la restauration d'un profil portable, l'ABX et les rapports d'erreur. |
| macOS ARM64 | Compiler, exécuter CTest et installer le DMG sur Apple Silicon. Vérifier Core Audio partagé et exclusif, les transitions, la sortie après reconnexion et le transfert de profil. Suivre la compilation indépendante du matériel de capture. |

Pour chaque lot, exécuter CTest et les scénarios utiles sur les paquets finaux. Consigner séparément les tests logiciels, les essais fonctionnels sur appareils et les mesures de capture. Les tests utilisent des signaux synthétiques ou des jeux autorisés. Inclure les instructions FR/EN, le compte rendu de migration et le résultat par plateforme dans les notes de livraison. Reporter explicitement dans la [validation](VALIDATION.md) les scénarios physiques restés sans matériel.

## Plateformes de livraison

| Cible | Base technique | Paquet et critères d'acceptation |
|---|---|---|
| Linux x86-64 | CI Linux et dépendances amont, GCC/Clang et Qt 6. Démarrer avec Ubuntu 24.04 comme environnement de référence upstream SDK. Qualifier également une distribution actuelle différente. | Paquet de développement, puis AppImage et/ou Flatpak selon accès PipeWire, ALSA, CD, plugins et fichiers. Vérifier Wayland et X11, desktop files, MPRIS, permissions et cohabitation. Documenter les différences sous sandbox. |
| Windows x86-64 | MSVC, Qt 6 x64 et triplet vcpkg amont. Déterminer la version Windows minimale après build et qualification. | Archive portable et installeur amont adapté. Tester profil portable, associations et installation parallèle, WASAPI, médias système, capture de diagnostic et désinstallation. |
| macOS ARM64 | CI Apple Silicon et Xcode/Clang, Qt 6 ARM64 et dépendances empaquetées natives. Le script amont cible macOS 14.0. Qualifier ce seuil avec le bundle final. | Bundle `.app`, DMG et qualification Core Audio. Vérifier Finder, chemins de fichiers, médias système, validation des bibliothèques et lancement sur machine neuve. La distribution publique signée dépend des certificats et de la notarisation. |

Conserver la possibilité de reprendre des mises à jour upstream. Le projet peut garder les workflows ARM64 additionnels amont tant que leur maintenance reste compatible avec ces trois engagements. Mobile et téléviseurs restent recensés dans l'audit afin que leurs fonctions réseau utiles soient détectées.

## P0 — Figer le socle et produire un banc reproductible

- [x] Cloner Fooyin sur le tag `v0.16.2`, conserver le distant `upstream` et créer la branche `loobar2000`.
- [x] Fixer les références desktop et établir audit, registre de parité et architecture.
- [ ] Reprendre les workflows amont, exécuter un build non modifié par OS, avec un journal et un manifeste des plugins effectivement compilés.
- [x] Compiler et tester le socle sous Ubuntu 24.04 x86-64. Qualifier le build du fork sous Linux et Windows x86-64. Voir les [preuves de validation](VALIDATION.md) et l'écart de compilation MSVC de la base non modifiée.
- [ ] Valider l'exécution native de CTest sur Mac dans le banc de référence. Le workflow dédié prévoit la compilation, CTest et la création du DMG. L'attribution d'un exécuteur Apple Silicon reste à confirmer.
- [ ] Relever les binaires de comparaison officiels, leur version, leur empreinte et les composants sélectionnés. Créer des profils de test vierges, puis des profils personnalisés. Garder les exécutables et les profils personnels hors de Git.
- [ ] Capturer les menus, préférences, exports et comportements avec un jeu de pistes reproductible. Échantillonner une installation par défaut et une étendue sur les deux OS de référence. Noter les écarts entre notes officielles et comportements.
- [ ] Établir la licence des fichiers modifiés et des dépendances empaquetées, la liste des composants distribuables et le périmètre de leurs notices. Conserver les crédits Fooyin et la provenance des corpus.
- **Sortie**. Trois builds de base, rapports CTest, inventaire de plugins par OS, corpus et premières preuves de référence. Aucune régression amont connue ne passe sous silence.

Construction de base sur Linux avec les dépendances de [BUILD.md](../../BUILD.md), ou adapter le preset et la toolchain de la CI concernée.

```sh
cmake -S . -B build/loobar-dev -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo -DBUILD_TESTING=ON
cmake --build build/loobar-dev
ctest --test-dir build/loobar-dev --output-on-failure
```

Le dossier de build doit rester hors des livrables suivis. Pour Windows et Mac, partir des [workflows épinglés dans le checkout](../../.github/workflows) et enregistrer tout écart de toolchain. Pour les vérifications Qt sans affichage, reprendre les modalités des scripts CI avant de modifier des tests.

## P1 — Première application loobar2000 lançable

- Choisir les identifiants package, exécutables, bundle, MPRIS et IPC. Recenser les chaînes de compatibilité de presets, thèmes, SDK et plugins avant tout renommage.
- Introduire le nom, les ressources originales, les chemins de profil et l'identité système au point d'entrée de l'application. Préserver les données de l'installation Fooyin existante en utilisant des chemins distincts et un import explicite.
- Adapter CI et empaquetage sur les trois cibles. Créer des builds internes installables et isolés. Tester fichier ouvert par argument, instance unique, profil neuf, package installé à côté de l'amont et erreurs de chargement.
- Ajouter un inventaire de build consultable dans l'application ou la sortie diagnostic. Relever formats, plugins, sorties, migrations et versions.
- **Sortie**. Première préversion qui se lance, importe une bibliothèque locale, lit un fichier compatible et cohabite avec Fooyin sur les trois cibles.

La préversion a été empaquetée en Debian amd64 et en archive portable/installeur Windows x64. La ligne macOS reste ouverte sur la révision du fork.

## P2 — Moteur et sortie Hi-Fi

- Établir la carte decodeur → format interne → DSP → sortie et retrouver les chemins déjà présents. Capturer les limites en 24/32 bits, canaux et formats de chaque backend.
- Qualifier PCM transparent, ReplayGain, DSP, conversions format/rate, transitions et contrôle de volume. Corriger les écarts isolés avec les tests moteur existants.
- Vérifier le gapless avec tags de délai, CUE et changement de fréquence. Tester les périphériques occupés, les déconnexions, le redémarrage du serveur audio et les underruns.
- Qualifier ALSA direct et PipeWire, WASAPI partagé/exclusif, Core Audio et son comportement au changement de DAC. Ajouter un backend uniquement lorsque l'amont manque ou que le trajet actuel masque un comportement requis.
- Exposer l'information source, traitement, négociation et périphérique. Qualifier DSD/DoP à partir d'une campagne séparée et publier les DAC vérifiés.
- **Sortie**. Chaque OS a un trajet quotidien vérifié, un trajet direct évalué et des limites reproductibles. Les affirmations audio sont rattachées à un point de capture.

## P3 — Interface et personnalisation

- Dresser le catalogue de panneaux, propriétés, actions, menus et événements. Inventorier ce qui existe dans le socle avec des cas par fonctionnalité Default UI et Columns UI.
- Construire trois profils originaux de validation. Un lecteur compact au clavier. Une collection à filtres et regroupements multiples. Un espace avec panneaux scriptés, visuels, historique, paroles et commandes personnalisées.
- Faire évoluer le modèle de layout pour les besoins constatés. Tester déplacement, copie, resize, imbrication, sauvegarde, annulation et restauration avec un plugin absent.
- Établir le corpus Title Formatting et requêtes pour les deux références. Implémenter les fonctions et la sémantique manquantes, versionner le dialecte, documenter les incompatibilités de contexte et isoler les scripts tiers.
- Qualifier thème, éditeur, raccourcis, clavier, accessibilité et DPI sur chaque OS. Prévoir des mappings concrets pour macros et interactions de thèmes tiers.
- **Sortie**. Les trois profils sont constructibles par le mode édition et exportables. Les scripts pris en charge passent le corpus de référence, avec rapport sur les fonctions hors contrat.

## P4 — Bibliothèque et migration

- Geler un schéma versionné et tester la migration depuis Fooyin. Importer d'abord M3U/M3U8, PLS, CUE, données tabulaires et usages natifs avérés.
- Étudier FPL, exports de statistiques, réglages, layouts et presets de foobar2000 à partir d'échantillons autorisés. Définir les versions identifiables, l'import direct vérifié et les chemins intermédiaires documentés.
- Mapper chemins Windows/POSIX/UNC, profils portables, fichiers hors ligne, noms Unicode, doublons, sous-pistes et ordre des playlists. Ajouter une simulation et un récapitulatif des omissions avant application.
- Valider autoplaylists, tri, historique, notes et file d'attente. Tester gros volumes, watcher, changement de montage, pause et reprise d'import, rollback et reconstructions d'index.
- **Sortie**. Un utilisateur peut migrer une bibliothèque et obtenir un bilan par élément. Aucune donnée irrécupérable ne disparaît silencieusement.

## P5 — Tags, conversion et CD

- Couvrir les tags et les fichiers par format. Vérifier la préservation des champs hors sélection, des images et de l'audio. Tester collisions et erreurs d'écriture sur des copies.
- Qualifier les jobs du convertisseur, réglages en lot, modèles de nommage, encodage externe et étapes post-conversion. Capturer les formats supportés par paquet.
- Étendre ou encapsuler les outils de vérification et de comparaison. Tester l'extraction CD avec lecteurs USB sur les trois cibles. Relever offset, erreurs, retries, métadonnées et AccurateRip.
- **Sortie**. Les workflows de tagging, conversion et extraction ont des preuves par format et OS. Les limites matérielles apparaissent dans le rapport de livraison.

## P6 — Réseau, extensions et thèmes tiers

- Qualifier radio/HTTP/HLS existants. Planifier SMB/WebDAV et UPnP par rôle, avec captures de référence et validations d'interopérabilité. Prévoir une liste d'appareils autorisés, découverte bornée et diagnostics.
- Versionner le SDK de loobar2000, ses interfaces et les manifests. Tester au moins un plugin externe par famille significative sur chaque OS. Ajouter démarrage sécurisé côté application, désactivation ciblée et retour au dernier ensemble de plugins stable lorsque l'installation échoue.
- Prioriser les composants de foobar2000 selon l'impact sur les workflows, la licence et la capacité de portage. Ajouter d'abord des équivalents fonctionnels puis des adaptateurs source où nécessaire. La compatibilité avec chaque binaire existant requiert sa propre preuve.
- Développer les portages Linux natifs à partir des composants dont les sources ou la bibliothèque de traitement sont disponibles sous une licence compatible. Pour Windows, étendre la passerelle DSP à partir des cas de la [matrice](PARITE.md). Qualifier séparément les modules par famille et plateforme.
- Maintenir une matrice des dépendances de thèmes et panneaux, du scripting, des DSP externes et des intégrations. Qualifier un thème lourd et les performances de son rendu.
- **Sortie**. Catalogue de compatibilité, SDK avec exemples, fonctions réseau qualifiées et verdict par workflow tiers prioritaire.

## P7 — Sortie publique et suivi de parité

- Sur les trois OS, exécuter CTest, le corpus de comparaison, les tests de rotation de profils, les scénarios matériels, les mesures de performance et les tests paquet sur machine neuve.
- Publication conditionnée aux certificats si applicables. Générer archives, checksums, notices, inventaire des dépendances et notes de version par architecture.
- Produire une documentation FR/EN pour usage normal, migration, plugins, audio transparent, formats, accès réseau et dépannage. Expliquer comment exporter un diagnostic reproductible.
- Revoir toutes les lignes de parité et leur résultat. Les éléments bloqués sont visibles avec l'impact, les plateformes et le contournement s'il existe. Une préversion permet des essais sans prétendre à la parité complète.
- **Sortie**. Trois paquets installables, rapports disponibles, historique de mise à jour et restauration vérifié, liste de parité et engagements de compatibilité versionnés.

## Règles d'exécution

- Travailler par changements vérifiables et réduire l'écart avec l'amont. Regrouper les imports upstream en changements propres avec notes de régression. Proposer les corrections génériques à l'amont lorsque c'est pertinent et autorisé.
- Pour chaque cas de parité, joindre la fixture, les entrées, la sortie attendue et le résultat. Préférer un test paramétré dans la suite existante. Réserver les tests manuels à l'interface, au matériel ou aux comportements qui demandent un service externe.
- Aucun profil personnel ou fichier audio protégé n'entre dans le dépôt. Les tests de migration utilisent des copies locales et des sources autorisées.
- Les trois paquets sont une exigence de livraison. Les certifications ou les versions minimales de systèmes sont déterminées à partir des dépendances réellement empaquetées et du matériel de validation.
- Estimer les dates à partir de la capacité réelle de build et des écarts mesurés. Utiliser la feuille de route 0.5 pour l'ordre d'exécution courant. P0 à P7 restent la carte des dépendances du projet.
