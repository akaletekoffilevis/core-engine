# CORE ENGINE

[English](README.md) · [Documentation en ligne](https://akaletekoffilevis.github.io/core-engine/) · [Démarrage rapide](docs/QUICKSTART.md) · [Guide de l'ABI C](docs/C_ABI_GUIDE.md) · [Import depuis d'autres langages](docs/LANGUAGE_BINDINGS.md)

**CORE ENGINE** est une bibliothèque native **C++20** modulaire qui fournit les mécanismes génériques d'un système d'exécution — **événements, files, états, ressources, décisions, ordonnancement, exécution et supervision** — afin de construire de vrais produits sur un cœur solide et réutilisable au lieu de réécrire la même logique d'orchestration pour chaque projet.

> Un cœur. De nombreuses surfaces d'intégration. De nombreuses applications indépendantes.

[![Licence : MIT](https://img.shields.io/badge/License-MIT-green.svg)](LICENSE)

**API :** [docs/PUBLIC_API.md](docs/PUBLIC_API.md) · **Architecture :** [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) · **Site de documentation :** [`docs/site/index.html`](docs/site/index.html) (déployé sur GitHub Pages à chaque push sur `main`)

---

## Qu'est-ce que ce projet ?

CORE ENGINE n'est **ni une application, ni un framework, ni lié à un domaine métier**. C'est un **cœur agnostique** : vous modelez votre domaine (un ascenseur, une file de clients, un robot, un workflow, un jeu…), et CORE ENGINE exécute la mécanique (dispatch d'événements, mise en file, gardes de transitions, réservation de ressources, décision, planification, exécution, observation).

Le cœur reste indépendant des clients, de l'interface, des bases de données et du transport. L'API publique est séparée des détails internes.

## Objectifs

- Fournir un **cœur C++20 unique et réutilisable** pour les systèmes d'événements, décisions, ressources et exécution.
- Rester **générique** : aucun code spécifique à un métier dans le cœur.
- Être **déterministe et testable** (horloge manuelle, résultats typés, validation explicite).
- Être **portable** (C++20, STL d'abord, aucune dépendance externe obligatoire).
- Offrir une **façade ABI C stable et versionnée** pour permettre à d'autres langages de s'y brancher sans dépendre des internes C++.
- Garder une **API publique petite, explicite et versionnée**.

## Fonctionnalités clés

- **Événements** — bus/dispatcher synchrone avec gestionnaires typés et registre d'abonnements.
- **Files** — files FIFO, LIFO et de priorité génériques derrière une interface commune.
- **États** — machine à états avec transitions gardées et erreurs explicites.
- **Ressources** — gestionnaire typé avec capacité et réservations tout-ou-rien.
- **Décisions** — moteur de règles/politiques avec arbitrage (première correspondance, meilleur score, …).
- **Ordonnancement** — planification FIFO, par priorité et par dépendances.
- **Exécution** — suivi du cycle de vie d'une tâche (en attente → en cours → terminée/échouée/annulée).
- **Concurrence** — pool de threads, exécuteur asynchrone et primitives de synchronisation.
- **Supervision** — journalisation, métriques et hooks de traçage.
- **Modèle de fiabilité** — `Result`/`VoidResult` et erreurs typées (aucune exception à travers l'API publique).
- **Façade ABI C** — contrat C versionné (`core_engine/core_engine.h`) à poignées opaques ; aucun type C++ ne traverse la frontière.

## Démarrage rapide

### Prérequis

- Un compilateur C++20 (MSVC, GCC ou Clang)
- CMake 3.20+

### Compiler et tester

```sh
cmake --preset dev
cmake --build --preset dev
ctest --preset dev --output-on-failure
```

Sous Windows PowerShell, utilisez `;` au lieu de `&&`.

### Options CMake

| Option | Défaut | Description |
|---|---:|---|
| `CORE_ENGINE_BUILD_TESTS` | `ON` | Tests unitaires / intégration / concurrence / régression / ABI C |
| `CORE_ENGINE_BUILD_EXAMPLES` | `ON` | Petits exemples d'utilisation |
| `CORE_ENGINE_BUILD_BENCHMARKS` | `OFF` | Scénarios de performance |
| `CORE_ENGINE_BUILD_C_ABI` | `ON` | Façade ABI C stable (`core::engine_c`) |
| `CORE_ENGINE_BUILD_SHARED` | `OFF` | Bibliothèques partagées (`OFF` = statique par défaut) |

Compilation partagée :

```sh
cmake -S . -B build/shared -DCORE_ENGINE_BUILD_SHARED=ON
cmake --build build/shared --config Release
ctest --test-dir build/shared -C Release --output-on-failure
```

Voir [docs/QUICKSTART.md](docs/QUICKSTART.md) pour des exemples complets en **C++, C, Python, C#, Rust, Node.js/TypeScript, Go, Java, Dart et PHP**.

## Utilisation (C++)

```cpp
#include "core/core.hpp"
#include <iostream>
#include <memory>
#include <string>

struct OrderCreated { std::string id; };

int main() {
  using namespace core;
  using namespace core::events;

  const auto type = EventType::make("order.created");
  if (!type.has_value()) return 1;

  ManualClock clock;              // temps déterministe
  SequentialIdGenerator ids;
  EventBus bus{clock, ids};

  auto handler = std::make_shared<TypedEventHandler<OrderCreated>>(
      type.value(), [](const OrderCreated& order) {
        std::cout << "commande traitée : " << order.id << '\n';
        return VoidResult::ok({});
      });
  if (!bus.registry().subscribe(type.value(), handler).has_value()) return 1;

  (void)bus.enqueue<OrderCreated>(type.value(), OrderCreated{"order-42"});
  const auto results = bus.flush();
  return (results.has_value() && !results.value().empty()) ? 0 : 1;
}
```

Liez la cible CMake **`core::engine`** :

```cmake
find_package(core_engine CONFIG REQUIRED)
target_link_libraries(my_app PRIVATE core::engine)
```

## Utilisation (ABI C)

```c
#include "core_engine/core_engine.h"
#include <stdio.h>

int main(void) {
  printf("core %s (abi %u)\n", core_engine_version_string(), core_engine_abi_version());

  core_engine_state_machine_t* sm = core_engine_state_machine_create();
  core_engine_state_machine_add_state(sm, 1, "idle");
  core_engine_state_machine_add_state(sm, 2, "running");
  core_engine_state_machine_set_initial(sm, 1);
  core_engine_state_machine_add_transition(sm, 1, 2);
  core_engine_state_machine_transition(sm, 2);
  core_engine_state_machine_destroy(sm);
  return 0;
}
```

Liez **`core::engine_c`**. La façade expose un ABI versionné (`CORE_ENGINE_C_ABI_VERSION = 1`) et **aucun type C++**. Consultez [docs/C_ABI_GUIDE.md](docs/C_ABI_GUIDE.md), [interoperability/README.md](interoperability/README.md) ainsi que [docs/LANGUAGE_BINDINGS.md](docs/LANGUAGE_BINDINGS.md) pour des exemples complets d'importation et d'utilisation en **Python, C#, Rust, Node.js, Go, Java, Dart et PHP**.

## 34+ cas d'usage

Le cœur est agnostique du domaine. Quelques systèmes construisables par-dessus : dispatch d'ascenseurs, files intelligentes, traitement de commandes, workflows de validation, ordonnanceurs de tâches, routage IoT, ingestion de télémétrie, boucle de jeu, routage de messages, notifications, limitation de débit, réservation de ressources, ferme de rendu, transcodage média, ETL, séquencement robotique, coordination du trafic, routage de tickets, réservation de stock, paiement et retry, moteur de simulation, recommandation par règles, feature flags, traitement documentaire, lots backoffice, rendez-vous, préparation entrepôt, domotique, laboratoire réseau, gestion de flotte, triage support, contrôle d'accès, gestionnaire de téléchargements.

Exemples exécutables dans [`examples/`](examples/) (`basic-events`, `fifo-processing`, `resource-management`, `task-scheduling`).

## Structure du projet

```text
include/core/        API C++ publique (contrats)
src/                 implémentation interne (par module)
interoperability/c/  façade ABI C stable (en-tête + implémentation)
tests/               tests unitaires / intégration / concurrence / régression / c_api
benchmarks/          scénarios de performance
examples/            petits exemples indépendants
docs/                documentation, ADR, feuille de route, guide ABI C, site
.github/workflows/   CI (compilation/tests) + déploiement GitHub Pages
```

## Documentation

- [Démarrage rapide multi-langages](docs/QUICKSTART.md)
- [Guide complet de l'ABI C](docs/C_ABI_GUIDE.md)
- [Architecture & exigences](docs/ARCHITECTURE.md)
- [API publique & politique de stabilité](docs/PUBLIC_API.md)
- [Concepts fondamentaux](docs/CORE_CONCEPTS.md) et docs par module dans [`docs/`](docs/)
- [Feuille de route](docs/ROADMAP.md) · [Journal des changements](CHANGELOG.md) · [ADRs](docs/adr/)
- [Politique de support compilateurs/plateformes](docs/SUPPORT.md)

## Contribuer

Les contributions sont bienvenues. Lisez [CONTRIBUTING.md](CONTRIBUTING.md) avant d'ouvrir une PR.

- Le cœur reste indépendant du domaine.
- Aucune exception à travers l'API publique / l'ABI C.
- Chaque changement de comportement vient avec des tests.
- Documentez les choix architecturaux importants dans des ADR.

## Licence

[MIT](LICENSE) © 2026 contributeurs de core-engine.
