# État des lieux de foobar2000

Référentiel du 24 décembre 2026. L'audit croise les notes officielles Windows et Mac, la documentation publique, le catalogue de composants et le code disponible de Fooyin 0.16.2. Les points marqués à observer dans la [matrice](PARITE.md) nécessitent une installation de référence et un essai contrôlé.

## Périmètre du produit

| Surface | Référence | Ce qu'elle apporte au cahier des charges |
|---|---|---|
| Lecteur Windows | [foobar2000 2.26.5](https://www.foobar2000.org/windows), [historique](https://www.foobar2000.org/changelog) | Cible principale pour les workflows, l'UI par défaut, le mode portable, les options d'installation, le CD audio et l'écosystème de composants. Versions x86, x64, ARM64. |
| Lecteur macOS | [foobar2000 2.26.5](https://www.foobar2000.org/mac), [historique](https://www.foobar2000.org/changelog-mac) | Deuxième référence desktop. Version Intel et Apple Silicon, interface personnalisable, composants Mac, Audio Units et FFmpeg intégré. |
| Mobile et télévision | [Android](https://www.foobar2000.org/android), [iOS](https://www.foobar2000.org/ios), [actualités](https://www.foobar2000.org/?page=News) | Inventorier les fonctions communes utiles au desktop, dont le contrôle réseau, le renderer et le partage. Les applications mobiles et TV sont des produits distincts du lot desktop demandé. |
| Linux | [Note de l'éditeur](https://www.foobar2000.org/?page=News#2026-02-24) | L'original sous Wine peut servir de référence de comportement en plus de Windows natif. La version Mac sous Darling constitue une expérience de compatibilité séparée, sans résultat de validation à ce stade. |
| Extensions | [Catalogue officiel](https://www.foobar2000.org/components/), [SDK](https://www.foobar2000.org/SDK) | La parité du lecteur, la reproduction des workflows de composants et la réutilisation de leurs binaires sont trois niveaux distincts. |

Le code source du lecteur original n'a pas été trouvé dans les publications officielles. La licence publiée décrit la redistribution des installateurs non modifiés. Le développement local peut donc reprendre Fooyin et spécifier les comportements à partir de la documentation et de mesures sur des exemplaires officiels. Toute demande de portage du code de foobar2000 lui-même dépend d'un accord de son auteur et de l'accès au code qui en découlerait. [Licence de foobar2000](https://www.foobar2000.org/license)

## Fonctions à reprendre

| Domaine | Surface à capturer |
|---|---|
| Lecture | Lecture locale, par dossier ou par URL, file d'attente et playlist active, navigation, seek, répétition, shuffle, lecture aléatoire, arrêt après piste, reprise de session, transitions gapless et gestion des erreurs par piste. Vérifier la priorité de la file et le comportement de la sélection. |
| Formats | MP1/2/3, AAC et ALAC dans M4A, AAC brut, Ogg Vorbis, Opus, Musepack, AC-3, DTS, WMA, FLAC et Ogg FLAC, WavPack, APE, TAK, WAV, Wave64, RF64, AIFF, AU/SND, Matroska/WebM, MPEG-TS. CD audio documenté côté Windows. Le changelog 2.26.5 annonce le retrait du décodeur Speex intégré alors que la liste des formats l'affiche encore. Reprendre le besoin Speex par un décodeur et relever le résultat sur chaque référence. [Formats](https://www.foobar2000.org/formats) · [Changelog](https://www.foobar2000.org/changelog) |
| Sources et sous-pistes | CUE externe et intégré, chapitres, sous-pistes, fichiers joints et lecture d'archives. Mesurer l'identité des sous-pistes, le seek, l'indexage et leur préservation en playlist et en conversion. |
| Sorties et DSP | Choix périphérique et format, buffers, gain, prévention d'écrêtage, chaîne ordonnée de DSP, égalisation, rééchantillonnage, fades, mappage de canaux et diagnostics. Relever les limites Windows/macOS et des extensions WASAPI, VST et Audio Units. [Présentation](https://www.foobar2000.org/) |
| ReplayGain | Lecture des tags piste/album, gain additionnel avec ou sans tags, politique de crêtes, analyse et écriture par lot et par album, analyse et export dans le convertisseur. Distinguer ReplayGain et mesure ITU-R BS.1770. |
| Bibliothèque et playlists | Dossiers suivis, rescan, filtre par chemin/type, arbres de navigation, recherches, playlists dynamiques, tri et colonnes configurables, historique, classement, lecture depuis la bibliothèque et partage par formats de playlists. Mesurer séparément la persistance de la file, des onglets et des éléments hors bibliothèque. |
| Tags et fichiers | Édition unitaire et par lot, valeurs multiples, champs libres, types de tags MP3, remplissage à partir du nom de fichier, pochettes, consultation des propriétés et conversion/normalisation des tags. Opérations sur fichiers selon un modèle, aperçu, collisions, permissions, recherche de métadonnées et gestion des supports indisponibles. [FAQ officielle](https://www.foobar2000.org/FAQ) |
| Conversion | Profils, bascule source/destination, sortie par piste ou jointe, CUE et chapitrage, encodage externe, mise à jour des tags, DSP, ReplayGain, opérations après conversion, inspection des erreurs encodeur, reprise et collision. Référence 2.26 pour les nouveaux presets INI et hooks après conversion. |
| CD et vérification | Énumération des lecteurs, lecture, extraction avec détection d'erreurs, offset, AccurateRip selon les profils/versions, métadonnées, rapport et vérification de l'intégrité audio. Séparer lecture de CD, extraction, intégrité, comparaison PCM et éventuelle gravure. |
| Réseau | Flux HTTP(S), MP3/AAC/Ogg/Opus/HLS, annuaire Radio Browser, accès réseau SMB/WebDAV et rendu UPnP. Distinguer découverte, contrôleur, serveur et renderer UPnP. Prouver chaque rôle et option sur les références. [Historique Windows](https://www.foobar2000.org/changelog) · [Historique Mac](https://www.foobar2000.org/changelog-mac) |
| UI et automatisation | Fenêtre reconfigurable, panneaux, séparateurs, onglets, colonnes et groupes scriptés, raccourcis locaux et globaux, menus, visualisations, couleurs, polices, commandes et automatisation. Capturer les variantes Default UI, Columns UI et panneaux tiers. [Captures officielles](https://www.foobar2000.org/screenshots-retro) · [Columns UI](https://github.com/reupen/columns_ui) |
| Administration | Installation, profil normal et portable selon plateforme, mise à jour, associations, démarrage avec ou sans composants, diagnostic, accessibilité, localisations, backup et restauration. Examiner les différences de profil, d'architecture et de version majeure. |

## Personnalisation à niveau équivalent

| Niveau | Contrat à spécifier |
|---|---|
| Structure | Concevoir son propre layout à partir d'une surface vide. Ajouter, remplacer, déplacer et imbriquer les panneaux. Contrôler leur taille minimale, leur visibilité et leurs onglets. Sauver, dupliquer, importer, exporter et restaurer. |
| Lecture de la collection | Choisir le mode de navigation, les colonnes, leurs formats et tris, les regroupements et leurs images, ainsi que l'action au clic. Conserver des presets par widget et par vue. |
| Expressions | Documenter champs, alias, valeurs absentes, valeurs multiples, fonctions, échappements, variables et vérité d'une expression. Maintenir les contextes affichage, tri, requête, nom de fichier et métadonnées réseau. Tester les résultats de Title Formatting contre les mêmes pistes. |
| Habillage et raccourcis | Thèmes, couleurs et polices locales/globales, lisibilité, barre d'outils, menus/contextes configurables, commandes accessibles au clavier, raccourcis globaux selon le bureau, DPI et styles d'accessibilité. |
| Panneaux scriptés | Événements lecteur, bibliothèque et playlists, hooks de menu, timers, peinture, état persistant, chargement de thèmes, autorisations et diagnostic. Un thème de référence reçoit un guide et un rapport de portage couvrant ses interactions. |
| Composants | Points d'extension pour fichiers, tags, sorties, DSP, conversion, affichage, services et automation. Garantir catalogue, dépendances, diagnostics, versionnement du contrat et chemin de mise à jour. |

## Écosystème et compatibilité

- Inventorier par version, architecture, API et licence. Classer au minimum UI/Columns UI, moteurs JavaScript, visualisations, SACD/DSD, décodeurs spécialisés, paroles, statistiques, DSP, sorties, convertisseurs et accès réseau. Prendre un échantillon de projets maintenus dans chaque famille puis étendre via une file publique de demandes.
- Capturer les workloads avant d'écrire un adaptateur. Pour Columns UI, relever filtres, regroupements, barres d'outils et panneaux. Pour les panneaux JavaScript, relever les API réellement appelées. Pour SACD, distinguer DSF/DFF, image SACD, stéréo/multicanal et sortie PCM/DoP/DSD. Pour les paroles, relever lecture, synchronisation, édition et stockage. [Catalogue](https://www.foobar2000.org/components/) · [OpenLyrics](https://www.foobar2000.org/components/view/foo_openlyrics)
- Suivre séparément la parité de comportement, l'import du format, la compatibilité source et le chargement du binaire. Les binaires propriétaires dépendent de l'API/ABI et du chargeur de leur OS. Une voie de portage ou un équivalent se décide composant par composant, y compris sous Windows.
- Capturer les macros et thèmes à partir de profils autorisés. Garder les références et l'attribution des ressources. Livrer une interface et des habillages originaux.

## Ce que Fooyin apporte déjà

Le checkout contient le moteur, les bibliothèques et playlists, les layouts et thèmes, FooScript, les visualisations, les plugins audio, le convertisseur, les outils de tags et les workflows de build. Les plugins `pipewire`, `alsa`, `wasapi`, `rgscanner`, `cdda` et `radiobrowser` sont présents. Les suites incluent parseurs de playlists et de script, moteur audio, ReplayGain, tags, file d'attente, filtres et extraction. Le README revendique lecture bit-perfect, gapless et lecture de CD Linux. Ces revendications sont des points de départ pour les essais de parité. [README amont](../../README.md) · [Historique](../../CHANGELOG.md) · [SDK amont](../../SDK.md) · [Tests](../../tests)

Les plus gros écarts probables sont la fidélité des imports et expressions, les thèmes et panneaux tiers, les fonctions du convertisseur 2.26, les sorties et le CD hors Linux ainsi que les rôles UPnP. Les écarts marqués à observer dans la matrice ont priorité sur les suppositions.
