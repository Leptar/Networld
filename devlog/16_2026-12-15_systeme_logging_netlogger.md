# Devlog #16 — Système de Logging `NetLogger` & Sinks (Début Étape 3B)

| Métadonnées | Détails |
| :--- | :--- |
| **Date** | `2026-12-15` |
| **Heure (Début → Fin)** | `12:25` → `18:56` |
| **Temps passé** | `~6h 30m` |
| **Branche / Commit** | `implement-logger` (`f41b767` → `f5c27da`, commits locaux non poussés) |
| **Statut de fin de session** | 🟡 En cours (WIP) — Architecture & intégration codées ; reste fin de migration (4D) + résolution erreurs de compilation & tests Debug/Shipping (4E) |

---

## 1. Contexte & Objectifs de la session
> *Où j'en étais en ouvrant le projet aujourd'hui, et qu'est-ce que je voulais accomplir pendant cette session ?*

À l'issue du [Devlog #15](./15_2026-12-10_integration_quic_net_transport.md), l'**Étape 3A (QUIC)** était terminée et validée. Aujourd'hui on attaque le **Bloc 1 de l'Étape 3B : Observabilité & Logging**, avec un système extensible (compatible futurs moteurs / serveurs dédiés C++ purs), capable d'écrire dans des fichiers/dossiers et de s'effacer totalement en build *shipping* (façon `UE_LOG` d'Unreal) :

- [x] Mini-fix hérité du Devlog #15 : initialiser `client_connected_ = false` dans `QuicNetTransport.h`
- [x] Ajouter l'option SCons `logging=auto|yes|no` et le define `NETWORLD_ENABLE_LOGGING` dans `SConstruct`
- [x] Implémenter le cœur `NetLogger` + interface `ILogSink` + macros `NW_LOG*` dans `src/core/log/`
- [x] Implémenter les 3 sinks C++ purs (`StdoutSink`, `FileSink`, `RingBufferSink`) et l'adaptateur Godot (`GodotSink`)
- [x] Intégrer `NetLogger` dans `NetWorldCore`, `INetTransport`, `NetWorld` (avec `ProjectSettings`) et migrer les transports (`GodotUdpTransport`, `QuicNetTransport`)
- [ ] Terminer la migration des derniers logs (`NetworldCore.cpp`, `Networld.cpp`) — **4D**
- [ ] Corriger les erreurs de compilation, valider les builds `template_debug` (console + fichier) & `template_release` (shipping 0 log) et push — **4E**

---

## 2. Ce qui a été fait (Résumé des changements)
> *Liste claire des fonctionnalités ajoutées, modifiées ou supprimées.*

### Fichiers touchés (branche locale `implement-logger`)
- **Mini-fix & Build (`f41b767`, `b1498ec`) :**
  - `src/godot/transport/QuicNetTransport.h` : initialisation in-class `bool client_connected_ = false;`.
  - `SConstruct` : ajout de l'argument `logging=auto|yes|no` (`auto` actif en `template_debug`, désactivé en `template_release`) injectant `NETWORLD_ENABLE_LOGGING=1/0`.
- **Couche Core Logging — C++20 pur (`5927931`, `5f8a712`, `97fb169`, `e965fd0`) :**
  - `src/core/log/NetLogger.h/.cpp` : `LogLevel` (`Trace` → `Off`), `LogCategory` bitmask (`Core`, `Transport`, `Quic`, `Sim`, `Physics`, `Reconcile`, `Rpc`, `All`) + opérateurs `constexpr` (`|`, `&`), `LogEntry`, interface `ILogSink` (`write`, `flush`), classe `NetLogger` (filtrage lock-free `std::atomic`, dispatch thread-safe `std::mutex`, formatage paresseux C++20 `std::format_string`, `format_entry`), et macros compile-time `NW_LOG`, `NW_LOG_RAW`, `NW_LOG_INFO/TRACE/DEBUG/WARN/ERROR`.
  - `src/core/log/StdoutSink.h/.cpp` : sink fallback C++ pur (`std::cerr` à partir de `Warning`, `std::cout` sinon).
  - `src/core/log/FileSink.h/.cpp` : création de dossier (`std::filesystem::create_directories`), nom de fichier horodaté + PID cross-platform (évite les conflits serveur/clients en parallèle), flush automatique sur `Warning`/`Error` et à la destruction.
  - `src/core/log/RingBufferSink.h` : tampon circulaire borné (`std::deque<LogEntry>`, thread-safe) prêt pour le futur panneau `EditorDebuggerPlugin` de l'Étape 4.
- **Couche Godot & Intégration (`538333c`, `8f39f41`, `f5c27da`) :**
  - `src/godot/log/GodotSink.h/.cpp` : routage vers `UtilityFunctions::print` (`Trace`/`Debug`/`Info`), `WARN_PRINT` (`Warning`) et `ERR_PRINT` (`Error`).
  - `src/core/net/INetTransport.h` : ajout de la méthode virtuelle optionnelle `virtual void set_logger(NetLogger*) {}`.
  - `src/core/NetworldCore.h/.cpp` : ajout de `NetLogger logger_` (avec `StdoutSink` par défaut sous `NETWORLD_ENABLE_LOGGING`), câblage automatique `transport_->set_logger(&logger_)` dans `set_transport()`, et `logger_.flush()` dans `~NetWorldCore()`.
  - `src/godot/transport/GodotUDPTransport.h/.cpp` & `src/godot/transport/QuicNetTransport.h/.cpp` : surcharge de `set_logger()`, migration des logs vers `NW_LOG` / `NW_LOG_RAW` (y compris les callbacks `cb.on_log` de `QuicNet` sous `#if NETWORLD_ENABLE_LOGGING`) et suppression des anciens includes `utility_functions.hpp`.
  - `src/godot/Networld.h/.cpp` : enregistrement des `ProjectSettings` `network/networld/log_to_file` et `network/networld/log_dir`, branchement de `GodotSink`, `RingBufferSink` et `FileSink` (uniquement en runtime hors éditeur) sous `#if NETWORLD_ENABLE_LOGGING`, et `flush()` dans `~NetWorld()`.

### Explication du fonctionnement
```mermaid
flowchart LR
    CALL["Code Core / Transports\nNW_LOG_* / NW_LOG_RAW"] -->|"Shipping = 0 → ((void)0)"| NL["NetLogger\nFiltre atomic + std::format"]
    NL --> S1["StdoutSink\n(défaut C++ pur)"]
    NL --> S2["GodotSink\n(console / Debugger Godot)"]
    NL --> S3["FileSink\n(user://logs/*.log, runtime)"]
    NL --> S4["RingBufferSink\n(historique futur UI debug)"]
```

---

## 3. Choix Techniques & Architecture (Le "Pourquoi")
> *Pourquoi avoir codé ça de cette manière plutôt qu'une autre ? Quels compromis (performance, lisibilité, découplage) ont été faits ?*

- **Décision 1 : Garder le logger intégré dans `src/core/log/` plutôt que d'extraire un 5ᵉ repo (type `QuicNet`)**
  - *Alternative envisagée :* Créer un mini-repo générique autonome importé en sous-module Git.
  - *Raison du choix :* Contrairement à `QuicNet` (dépendances lourdes `ngtcp2`/`BoringSSL`, partagé entre 2 projets), le logger fait ~300 lignes de C++20 pur sans dépendance externe et embarque des concepts propres à Networld (`tick`, `LogCategory::Quic/Reconcile/Rpc`). L'interface `ILogSink` suffit pour rester 100 % extensible vers d'autres moteurs ou vers `spdlog`.
- **Décision 2 : Architecture `NetLogger` + `ILogSink` (façon `spdlog`)**
  - *Alternative envisagée :* Hériter directement d'un `INetLogger` unique (`GodotLogger`, `StdoutLogger`).
  - *Raison du choix :* Permet de combiner plusieurs sorties simultanément (`GodotSink` + `RingBufferSink` + `FileSink`) avec un filtrage et un formatage centralisés.
- **Décision 3 : Switch compile-time `NETWORLD_ENABLE_LOGGING` + macros C++20 (`__VA_OPT__`)**
  - *Alternative envisagée :* Filtrage uniquement au runtime (`LogLevel::Off`).
  - *Raison du choix :* En build *shipping* (`template_release`), tous les appels deviennent `((void)0)` : 0 coût CPU, 0 évaluation d'arguments, 0 chaîne de format dans le binaire final, et 0 dossier/fichier de log créé chez le joueur.
- **Décision 4 : `std::atomic` pour `min_level_` / `enabled_categories_` + `std::mutex` uniquement sur `sinks_`**
  - *Raison du choix :* `should_log()` reste lock-free et sans risque de deadlock lorsqu'il est appelé avant de verrouiller `mtx_` dans `log_raw()`.

---

## 4. Problèmes rencontrés & Solutions (Debugging)
> *Qu'est-ce qui a posé problème ou fait perdre du temps aujourd'hui, et comment ça a été résolu ?*

- **Point en suspens en fin de session :**
  - Des erreurs de compilation restent présentes suite à l'intégration de `NetLogger` dans les différents fichiers (pas encore compilé/validé faute de temps). Les commits sont donc volontairement conservés en local sur `implement-logger` sans `git push`.

---

## 5. Où j'en suis & Prochaine Session (Reprise rapide)
> *LA section à relire en premier la prochaine fois que j'ouvre le projet !*

- **État exact du code en quittant :**
  - Branche **`implement-logger`** (`f5c27da`), **non poussée** sur le remote.
  - Tout le système `NetLogger` + 4 sinks (`StdoutSink`, `FileSink`, `RingBufferSink`, `GodotSink`) + câblage `NetWorldCore` / `INetTransport` / `NetWorld` / `GodotUdpTransport` / `QuicNetTransport` est écrit et commité localement.
- **Prochaines étapes immédiates (TODO de reprise — fin du Bloc 1 Étape 3B) :**
  1. [ ] **4D (fin de migration)** : remplacer les 3 derniers logs restants :
     - `src/core/NetworldCore.cpp` (lignes ~159 et ~163 : les 2 `printf` → `NW_LOG_WARN` + retirer `#include <cstdio>` si inutilisé).
     - `src/godot/Networld.cpp` (ligne ~42 : `ERR_PRINT` sur transport introuvable → `NW_LOG_ERROR`).
     - *(Optionnel)* Micro-nettoyage ligne 34 de `src/core/log/NetLogger.cpp` (`static_cast<uint32_t>(min_level)` → `uint8_t`).
  2. [ ] **4E (compilation & validation)** :
     - Lancer `scons target=template_debug` et corriger les erreurs de compilation restantes.
     - Tester en jeu dans Godot (Listen-Server + Client) : vérifier le format `[T:00000][INFO][Quic]` dans la console et la création des fichiers `.log` dans `user://logs/` avec `log_to_file = true`.
     - Lancer `scons target=template_release` (shipping) : vérifier que ça compile sans erreur ni warning (`unused variable`).
  3. [ ] Pousser la branche `implement-logger` (et merger dans `dev` une fois validé).
  4. [ ] Enchaîner sur le **Bloc 2 de l'Étape 3B** : passe de nettoyage C++20 moderne sur `src/core/` + documentation Doxygen des interfaces publiques.
- **Idées / Questions mises de côté pour plus tard :**
  - Outillage éditeur Godot (`NetEntity`, `NetSpawner`, `NetSynchronizer` + gestion des objets pré-placés dans `.tscn` via ID déterministe de scène) prévu à l'**Étape 3C**.
