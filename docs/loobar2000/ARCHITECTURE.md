# Architecture et validation Hi-Fi

## Langage et dépendances

**C++23** pour le moteur, les outils et le SDK. C'est le langage de Fooyin et il donne un accès direct aux API audio natives, au contrôle des allocations et aux conversions PCM explicites. Le choix conserve les décodeurs, DSP, widgets et tests existants. La précision dépend du signal, des algorithmes et du périphérique négocié. Un moteur Rust imposerait de réécrire ces chemins ou de multiplier les frontières FFI. C reste disponible via les bibliothèques liées et les API système. L'écriture d'un backend macOS peut utiliser Objective-C++ derrière une interface C++ si une API Apple l'exige.

| Couche | Décision |
|---|---|
| UI | Qt 6 Widgets pour conserver l'arborescence de panneaux, les modèles et les plugins. Thèmes, identité graphique et profils de layout propres au produit. |
| Moteur | Conserver `src/core/engine` et les abstractions audio. Contrats explicites sur les frames, le temps, le format, la précision, les canaux, le seek et les transitions. |
| Décodage / conteneurs | Conserver FFmpeg et les décodeurs spécialisés existants. Faire diverger un décodeur seulement si le corpus prouve un écart. Vérifier la configuration FFmpeg distribuée et les notices des modules. [Licence FFmpeg](https://ffmpeg.org/legal.html) |
| Métadonnées / stockage | Conserver TagLib, les lecteurs spécialisés et le stockage SQLite. Évoluer par migrations versionnées et testées sur des copies de bases et de fichiers. |
| DSP | Réutiliser les DSP et versions de bibliothèques amont. Float 32 ou 64 selon le contrat du DSP, avec double précision là où les mesures le justifient. Garder le trajet PCM entier pour la transmission transparente. |
| SDK | Réutiliser les interfaces Fooyin avant d'introduire une extension. Documenter versions, IID, compatibilité de profils et dépendances par build. Tenir les frontières ABI distinctes pour le binaire et les scripts. [SDK amont](../../SDK.md) |
| Build | CMake, Ninja, CTest, versions de toolchain enregistrées. Réutiliser les scripts CI et les configurations existantes. |

## Chemin audio

```text
Fichier, sous-piste, CD ou flux
  -> entrée + décodeur + horodatage + format/canaux
  -> prélecture + cache borné + ordonnanceur de transitions
  -> chemin transparent OU ReplayGain/DSP/mixage/resample configurés
  -> conversion de sortie explicite si requise
  -> tampon temps réel -> API native -> périphérique
```

- **Transparent**. Volume unité, ReplayGain, DSP, fondus et resample désactivés. Préserver les valeurs PCM entières, la profondeur utile, la fréquence et l'ordre des canaux lorsqu'ils sont acceptés par le périphérique. Distinguer valid bits, largeur de conteneur, alignement, endian et interleave. Un périphérique incompatible entraîne une erreur claire ou un choix explicite de mode traité. Réserver toute mention « bit-perfect » au point de capture effectivement vérifié.
- **Traité**. Déclarer avant lecture la chaîne activée, le gain, le format de sortie et la politique d'écrêtage. Utiliser un rééchantillonneur qualifié avec des profils mesurés. Appliquer le dither à la réduction de profondeur en sortie entière lorsqu'il est activé. Négocier explicitement downmix, upmix et resampling. Le mode CD, DSD et DoP possède des règles dédiées de débit, canaux et bascule.
- **Temps réel**. Le callback lit ou écrit un tampon borné et préalloué. Le décodage, l'I/O, le stockage, le réseau, les logs et l'UI sont sur des threads de travail. Les changements de périphérique ou de format passent par une machine d'état. Tester pause, seek, arrêt, réouverture et unplug en présence de commandes simultanées. Rendre visibles pertes de frames, défauts de buffer et format effectif.
- **Gapless**. Précharger la suite, appliquer les offsets de priming/padding documentés, respecter les limites de sous-pistes et conserver les positions en frames. Mesurer les transitions d'un même format. Pour deux formats incompatibles, enregistrer le temps de renégociation ou décrire la conversion que le mode traité a choisie.
- **DSD**. Auditer en premier la lecture actuelle et le format réellement transmis. En mode conversion, relever le PCM effectif et le filtre. Pour DoP/ASIO/ALSA natif, qualifier le DAC, l'enveloppe, les transitions DSD→PCM et la coupure de la sortie en cas de perte de synchronisation.

### Contrat PCM 24 bits

Dans le moteur, un échantillon PCM 24 bits signé occupe les bits de poids fort d’un mot de 32 bits. Une conversion vers cette profondeur met l’octet de poids faible à zéro. Depuis le flottant, elle arrondit et sature aux bornes sur 24 bits. Le tramage triangulaire optionnel s’applique à la réduction vers 24 bits depuis le flottant ou le PCM entier 32 bits. Les échantillons déjà en 24 bits conservent leurs valeurs.

Le backend ALSA adapte cet alignement à l’écriture. Il place l’échantillon dans les trois octets de poids faible du conteneur ALSA de 32 bits ou l’écrit sur trois octets pour le PCM 24 bits compact. Un format de repli qui conserve la précision reste préféré quand le périphérique le propose. Le tampon temporaire est alloué pendant la négociation. [Formats PCM ALSA](https://alsa.alsa-project.org/alsa-doc/alsa-lib/pcm.html)

### Réglages du périphérique ALSA

Chaque profil ALSA conserve la fréquence de sortie, le nombre de canaux exigé, le tampon, la période et la politique de négociation. Les anciens réglages globaux de tampon et de période servent de valeurs initiales. Une fréquence explicite est demandée telle quelle au pilote. La chaîne DSP doit fournir le nombre de canaux choisi.

Le relevé des capacités teste les formats PCM et les fréquences pour le nombre de canaux sélectionné. Les plages de tampon et de période sont celles annoncées par ALSA après cette contrainte de canaux. Le type PCM affiché permet d’identifier une sortie matérielle ou une sortie intermédiaire. Les durées souhaitées sont exprimées en millisecondes et le pilote choisit les durées disponibles lors de l’ouverture. Le moteur utilise ensuite le nombre de trames négocié. [Paramètres PCM ALSA](https://alsa-project.org/alsa-doc/alsa-lib/group___p_c_m.html)

Le mode matériel exact exige un PCM matériel. Il refuse les combinaisons incompatibles et désactive les conversions automatiques ainsi que le volume logiciel d’ALSA. Le rééchantillonnage du moteur loobar2000 est un réglage distinct. Le tramage, la profondeur de sortie et la chaîne DSP restent configurables dans les profils de sortie existants.

### Comparaison avec Rox

Rox est un lecteur indépendant inspiré de foobar2000. Il s’appuie sur Rust et GPUI et couvre notamment les bibliothèques locales et les dispositions à panneaux. Les deux projets accordent une place importante aux paramètres de sortie et à l’affichage du format accepté. [Présentation de Rox](https://github.com/zealsprince/rox/blob/a172f1da9ef884bbd9a11ec35cf826a0af003cf4/README.md)

Le parcours audio de Rox expose une fréquence demandée, un format, un réglage de tampon et un état de sortie négocié. Dans son backend ALSA, la négociation choisit une fréquence et un nombre de canaux proches de ceux demandés. Son contrôleur de sortie conserve une raison de repli quand l’ouverture exclusive échoue. [Réglages audio de Rox](https://github.com/zealsprince/rox/blob/a172f1da9ef884bbd9a11ec35cf826a0af003cf4/crates/rox/src/settings/window/audio_page.rs) · [Backend ALSA de Rox](https://github.com/zealsprince/rox/blob/a172f1da9ef884bbd9a11ec35cf826a0af003cf4/crates/rox-playback/src/output/alsa.rs) · [Négociation de sortie de Rox](https://github.com/zealsprince/rox/blob/a172f1da9ef884bbd9a11ec35cf826a0af003cf4/crates/rox-playback/src/output.rs)

loobar2000 expose maintenant le format négocié dans la page de sortie, à côté du périphérique choisi et de la profondeur demandée. La valeur vient de l’état publié par le moteur pendant la lecture. Elle contient la fréquence, la profondeur, le nombre de canaux et, lorsqu’il est disponible, le tampon du périphérique.

## Backends par système

| Système | Chemin quotidien | Chemin direct à qualifier | Validation |
|---|---|---|---|
| Linux x86-64 | PipeWire, options amont ALSA/JACK/PulseAudio/SDL selon les paquets | Plugin ALSA avec un périphérique `hw:` et des paramètres stricts. Pour PipeWire, relever le format du stream, du graphe et du sink. | Capture logicielle et boucle numérique physique par DAC, changement de fréquence et rebranchement. [PipeWire](https://docs.pipewire.org/page_man_pipewire-props_7.html) |
| Windows x86-64 | WASAPI partagé, vérifier les modes de sortie hérités | Audit WASAPI exclusif/event-driven et format natif, option ASIO évaluée selon demande, SDK et distribution. | Endpoints multiples, fréquences partagées/exclusives, périphérique occupé et résolution utile. [WASAPI](https://learn.microsoft.com/en-us/windows/win32/coreaudio/wasapi) |
| macOS ARM64 | Mesurer la sortie actuelle et identifier le backend distribué | Implémenter ou compléter un backend Core Audio HAL avec négociation de fréquence et politique d'accès exclusif si supportée. Évaluer Audio Units séparément. | Matériel Apple Silicon, DAC USB, repreneur d'horloge, déconnexion et vérification numérique. [Core Audio](https://developer.apple.com/documentation/coreaudio) |

## Campagne de mesure

1. Employer des fixtures à provenance documentée, profils fictifs et vecteurs numériques non musicaux, par exemple silence, valeurs extrêmes et signaux d'impulsion. Définir les sorties attendues en nombres de frames et valeurs d'échantillons. Les essais manuels avec la discothèque restent sur bibliothèque autorisée.
2. Construire un corpus lossless PCM 16/24/32 bits, 44,1/48/88,2/96/176,4/192 kHz et stéréo/multicanal quand le matériel le permet. Ajouter des codecs lossy avec délai de décodage, des chapitres, conversions, tags, fichiers tronqués, archives et source distante interrompue.
3. Vérifier l'égalité des échantillons entre décodeur, sortie moteur et boucle numérique lorsque le mode et le matériel le permettent. Pour le lossy, mesurer les limites de pistes et l'écart permis par le décodeur de référence. Pour les traitements, documenter erreur, clipping, niveau, phase et comportement aux changements de format.
4. Fixer des objectifs initiaux de validation. Zéro frame perdue ou dupliquée pour les transitions PCM de même format du corpus et zéro underrun lors d'un test d'une heure sur chaque configuration de référence au repos. Fixer les budgets CPU, RAM et latence après mesure du checkout amont. Injecter une charge CPU/IO, puis consigner la récupération et les limites observées.
5. Journaliser pour chaque run les versions OS, application, bibliothèque, backend et pilote, le modèle et la fréquence du DAC, les réglages, le point de capture et le verdict. Garder les tests matériels distincts de CTest afin qu'un runner virtuel ne valide pas à tort la sortie matérielle.

## Personnalisation et migration

Faire évoluer les widgets et le moteur FooScript existants. Introduire au besoin un dialecte explicite Title Formatting avec le même corpus de tests dans l'affichage, les requêtes et la conversion. Maintenir une version de schéma du layout, la définition des propriétés des widgets, des valeurs par défaut et des migrateurs. Les profils exportés contiennent uniquement les réglages et ressources sélectionnés. Les plugins manquants restent représentés par un emplacement réparable.

Traiter les formats importés par lecteurs bornés puis par un plan d'import révisable. Copier les entrées en lecture seule, conserver ordre et doublons, présenter les chemins non résolus, simuler les changements, puis appliquer en transaction. Les scripts tiers sont des programmes. Prévoir des permissions explicites et une frontière de processus pour les nouveaux panneaux tiers qui exigent un accès au système, au réseau ou à des ressources lourdes. Les callbacks audio restent isolés de la logique des panneaux.
