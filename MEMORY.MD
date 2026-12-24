# Mémoire de loobar2000

## Objectif

Créer un lecteur Hi-Fi natif et extensible avec la profondeur fonctionnelle et la liberté de personnalisation de foobar2000. Le dépôt est un fork de Fooyin. foobar2000 Windows et macOS servent de références pour spécifier les comportements observables et la migration. L'identité visuelle de loobar2000 sera originale.

## État au 24 décembre 2026

- Dossier local : `F:\foobar2000`.
- Branche locale : `loobar2000`. Distant amont : `upstream`, pointant vers https://github.com/fooyin/fooyin.git.
- Base : Fooyin `v0.16.2`, commit `c7596b2ac1f511df8411b7d7026e2582b455732d`. Conserver l'historique, les crédits et les en-têtes existants. Voir [COPYING](COPYING) et les notices par fichier.
- Référence initiale de parité : foobar2000 2.26.5 sur Windows et macOS, options et composants versionnés séparément.
- Cibles de livraison confirmées : Linux x86-64, Windows x86-64, macOS Apple Silicon ARM64. Les configurations Linux ARM64 et Windows ARM64 sont des acquis amont à préserver lorsqu'elles ne ralentissent pas le périmètre. Mobile, Apple TV et Mac Intel sont hors du premier cycle desktop.
- Pile retenue : C++23, Qt 6 Widgets, CMake, FFmpeg, TagLib, SQLite et les sorties audio natives. On conserve le moteur, le SDK et les widgets de Fooyin comme point de départ.
- Au démarrage, le checkout est encore sous l'identité Fooyin. Les livrables présents sont le dépôt local et la documentation. Aucun build, test d'écoute, passage comparatif de l'original ni publication n'a été exécuté. WSL et CMake ne sont pas disponibles dans le terminal hôte utilisé au démarrage.

## Documents de travail

- [Audit de foobar2000](docs/loobar2000/ETAT-DES-LIEUX.md)
- [Matrice de parité](docs/loobar2000/PARITE.md)
- [Architecture et validation Hi-Fi](docs/loobar2000/ARCHITECTURE.md)
- [Plan de développement et de livraison](docs/loobar2000/PLAN.md)

## Reprise

1. Partir de la phase P0 du plan. Capturer l'amont propre sur les trois cibles 64 bits et établir le banc de référence.
2. Consigner les versions, options, rapports et erreurs reproductibles. Remplacer les hypothèses uniquement après observation.
3. Tenir la matrice à jour avec l'identifiant, la plateforme, la fixture, le résultat et la version. Les fonctionnalités héritées sont des candidats à la validation.
4. Livrer par tranches utilisables, conserver le comportement des utilisateurs existants et maintenir les migrateurs sur des copies de profils de test.

Mettre ce fichier à jour lorsque la base amont, les contrats techniques, le prochain jalon ou les blocages changent. Les résultats détaillés de validation ont leur place dans les rapports ou à côté des tests concernés.
