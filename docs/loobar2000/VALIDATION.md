# Validation locale de loobar2000

Campagne du 24 décembre 2026 pour loobar2000 0.2, créé par marko8787dev. Les binaires et fichiers JUnit sont générés sous `build/artifacts`. Les sources et le plan sont versionnés sur la branche `loobar2000`.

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

## Écarts et conditions de validation

- Un test de migration a échoué lors d'un passage Linux sous forte concurrence. Il est passé isolément et lors du passage complet suivant avec trois tâches CTest en parallèle. Le cas M3U qui avait échoué utilisait un répertoire de base inexistant. Le test utilise désormais un répertoire temporaire réel.
- Sous Windows, les tests Qt hors écran nécessitaient le répertoire des plugins de la version Qt du build, dont QSQLITE. Les cas M3U acceptent maintenant les fins de ligne natives. Les tests de syntaxe échappée ont conservé les mêmes expressions en déplaçant les littéraux hors des macros qui posaient problème à MSVC.
- La campagne logicielle exerce des cas de décodage, conversion PCM, ReplayGain, DSP et transitions. Elle ne contient pas de capture numérique de sortie matérielle. La qualification Hi-Fi sur DAC, la validation macOS du fork et les cas encore ouverts de la [matrice de parité](PARITE.md) restent à faire.
- Le paquet Debian correspond à Ubuntu 24.04 amd64. La version minimale de Windows et la compatibilité avec d'autres distributions Linux demandent une campagne de livraison séparée.
- Pour la VM qui avait installé la préversion étiquetée 0.16.2, APT a traité l'installation de 0.2 comme un retour de version. La campagne a exercé cette installation avec `--allow-downgrades`.

## Fichiers de la campagne

- `build/artifacts/loobar2000_0.2-noble_amd64.deb`
- `build/artifacts/loobar2000-0.2-windows-x64-portable.zip`
- `build/artifacts/loobar2000-0.2-windows-x64.exe`
- `build/artifacts/linux-ctest-0.2.xml`, `build/artifacts/windows-ctest-0.2.xml` et `build/artifacts/SHA256SUMS-0.2.txt`
