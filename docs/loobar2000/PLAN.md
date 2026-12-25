# Plan de développement de loobar2000

Objectif de livraison : Linux x86-64, Windows x86-64 et macOS ARM64. Le périmètre fonctionnel est piloté par la [matrice de parité](PARITE.md), l'audio par le [protocole Hi-Fi](ARCHITECTURE.md). Les phases organisent les dépendances. Les travaux clairement indépendants peuvent avancer en parallèle après P0.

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
- [ ] Activer et exécuter CTest sur Mac dans le banc de référence. Le workflow Mac épinglé construit un DMG mais ne lance pas une étape CTest.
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
- Étendre la passerelle DSP expérimentale à partir des cas vérifiés de la [matrice](PARITE.md). Relever les services réellement utilisés par les décodeurs, les panneaux et les intégrations avant d’implémenter leurs adaptateurs. Qualifier les variantes Windows x86-64, Linux x86-64 et macOS ARM64 séparément.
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
- Les dates de livraison seront estimées après P0, à partir de la capacité réelle de build, de l'inventaire mesuré et des écarts. La priorité est P0 puis P1, avec les essais matériels P2 et l'inventaire détaillé P3/P4 lancés dès que leurs environnements sont disponibles.
