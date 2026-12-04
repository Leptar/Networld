# Devlog #12 — Audit `QuicNetworkGodot`, Plan Étape 3A & Découplage `QuicConnection` (WIP)

| Métadonnées | Détails |
| :--- | :--- |
| **Date** | `2026-12-03` |
| **Heure (Début → Fin)** | `09:00` → `16:45` *(pause 12:00 → 14:30)* |
| **Temps passé** | `5h 15m` |
| **Branche / Commit** | `project-architecture` (`8938d35`) |
| **Statut de fin de session** | 🟡 En cours (WIP) — Plan Étape 3A validé, découplage `QuicNetworkGodot` entamé (session écourtée) |

---

## 1. Contexte & Objectifs de la session
> *Où j'en étais en ouvrant le projet aujourd'hui, et qu'est-ce que je voulais accomplir pendant cette session ?*

L'Étape 2 (`integrate-physics-(step-2)`) venait d'être mergée sur `project-architecture`. L'objectif du jour était de faire le point sur l'architecture (normes C++20, doc Doxygen, idée de système de logs/monitoring dans Godot), d'auditer `QuicNetworkGodot` pour préparer sa consommation comme librairie C++ pure dans `Networld`, de mettre à jour `ARCHITECTURE_V0_1.md` et de démarrer le découplage de `QuicNetworkGodot` (Étape 3A).

- [x] Merger l'Étape 2 (`integrate-physics-(step-2)`) sur `project-architecture`
- [x] Faire un point architecture : doc Doxygen (`INetPhysics.h`), axes C++20 moderne et design du futur logger (`INetLogger` + `EditorDebuggerPlugin`)
- [x] Auditer le dépôt `QuicNetworkGodot` (`SConstruct`, `Socket`, `QuicConnection`, `QuicClient`, `QuicServer`)
- [x] Mettre à jour `devlog/ARCHITECTURE_V0_1.md` (v2 : Étapes 1 & 2 cochées, découpage **3A / 3B / 3C**, section 3.6 `INetLogger`, section 7 Contrats Validés Étape 3A)
- [ ] Terminer le découplage C++ pur de `QuicNetworkGodot` (`QuicConnection` + `QuicServerCore` + `QuicClientCore` + wrappers Godot) *(entamé sur `QuicConnection`, session écourtée)*
- [ ] Faire évoluer `INetTransport.h`, implémenter `QuicNetTransport` et brancher `use_quic=yes/no` dans `SConstruct`

---

## 2. Ce qui a été fait (Résumé des changements)
> *Liste claire des fonctionnalités ajoutées, modifiées ou supprimées.*

### Fichiers touchés
- **`Networld` — `devlog/ARCHITECTURE_V0_1.md` (`8938d35`) :**
  - Synchronisation de l'avancement (Étapes 1 et 2 cochées, chemins `src/core/roles/`, `src/core/net/`, `src/core/physics/` actualisés).
  - Ajout de la **section 3.6** (*Observabilité, Logging `INetLogger` & Outils de Debug Godot*).
  - Redécoupage de l'Étape 3 pour prioriser l'intégration QUIC : **3A (QUIC)** → **3B (`INetLogger`, passe C++20 & doc Doxygen)** → **3C (`NetRPC` & briques Godot)**.
  - Ajout de la **section 7 — Contrats Validés pour l'Étape 3A (QUIC & `QuicNetworkGodot`)**.
- **`QuicNetworkGodot` (travail en cours côté repo QUIC) :**
  - Audit complet de `SConstruct`, `src/network/Socket.h`, `src/Quic/QuicConnection.h/.cpp`, `src/Quic/QuicClient.h/.cpp` et `src/Quic/QuicServer.h/.cpp`.
  - Début de la migration de `QuicConnection` vers `namespace quicnet` (0 dépendance Godot, `LogCallback` optionnel, framing stream *length-prefixed*, file sortante sur congestion, PMTU datagrammes).

### Explication du fonctionnement (Contrats actés aujourd'hui)
- **`QuicNetworkGodot` en double usage (Plugin standalone + Lib C++ pure) :**
  - `Socket` est déjà 100 % C++ pur ; `QuicConnection` ne dépendait de Godot que pour 4 appels `UtilityFunctions::print/printerr`.
  - La logique pure de `QuicClient` / `QuicServer` sera extraite dans `QuicClientCore` / `QuicServerCore` (`namespace quicnet`, horloge `std::chrono::steady_clock`), laissant les nœuds Godot `QuicClient` / `QuicServer` comme de fins wrappers GDExtension.
  - `GodotNetworld` pourra ainsi linker directement `quic_core` + les libs statiques précompilées (`ngtcp2`, `ngtcp2_crypto_boringssl`, `ssl`, `crypto`) via `use_quic=yes quic_path=../QuicNetworkGodot`.
- **3 points critiques identifiés dans `QuicConnection.cpp` :**
  1. **Framing sur QUIC Streams (`reliable = true`) :** encadrement `[uint32_t body_len][uint8_t channel_id][payload]` + buffer de réassemblage par `stream_id` (gère coalescence et fragmentation).
  2. **File sortante sur Stream :** tampon `pending_streams_` purgé dans `write_packets(ts)` pour ne plus perdre d'octets fiables si la fenêtre de congestion `ngtcp2` sature.
  3. **Cohérence PMTU Datagrammes :** alignement de `max_datagram_frame_size = 65535` (RFC 9221) et exposition de `get_max_datagram_payload()` (`1150` octets).

---

## 3. Choix Techniques & Architecture (Le "Pourquoi")
> *Pourquoi avoir codé ça de cette manière plutôt qu'une autre ? Quels compromis (performance, lisibilité, découplage) ont été faits ?*

- **Décision 1 : Prioriser QUIC (3A) avant la passe globale C++20 / Doxygen / `INetLogger` (3B)**
  - *Alternative envisagée :* Faire la revue C++20, la doc Doxygen et l'intégration du logger sur tout le codebase avant d'attaquer QUIC.
  - *Raison du choix :* Une passe globale prendrait trop de temps et retarderait l'objectif d'intégrer QUIC avant la semaine prochaine. Faire la 3B juste après 3A permet de documenter, moderniser et migrer les logs d'un seul coup sur une base déjà dotée du transport QUIC.
- **Décision 2 : Interface maison `INetLogger` dans `src/core/` plutôt qu'une lib tierce (`spdlog` / `quill`)**
  - *Alternative envisagée :* Intégrer `spdlog` directement dans `NetWorldCore`.
  - *Raison du choix :* Garde `Networld` (Repo 1) léger et sans dépendance transitive, évite tout formatage inutile en hot path (filtre `level` + bitmask `category` avant `std::format`), se branche nativement sur Godot (`GodotLogger` + `EditorDebuggerPlugin` + `Performance` monitors), tout en laissant libre de brancher `spdlog` côté serveur dédié.

---

## 4. Problèmes rencontrés & Solutions (Debugging)
> *Qu'est-ce qui a posé problème ou fait perdre du temps aujourd'hui, et comment ça a été résolu ?*

- **Problème 1 : Erreurs de compilation MSVC dans `QuicNetworkGodot` après migration de `QuicConnection` vers `namespace quicnet`**
  - *Cause :*
    1. `QuicConnection.cpp(331)` : `"[QUIC]..." + ngtcp2_strerror(rv)` tentait d'additionner deux `const char*` (`error C2110`).
    2. `QuicClient.h/.cpp` et `QuicServer.h/.cpp` (dans `namespace godot`) référençaient encore `QuicConnection` sans préfixe `quicnet::` (`error C2065`).
  - *Solution :* Wrapper le premier littéral avec `std::string(...)` ligne 331, et préfixer `quicnet::QuicConnection` aux 4 occurrences dans `QuicClient` / `QuicServer`.

---

## 5. Où j'en suis & Prochaine Session (Reprise rapide)
> *LA section à relire en premier la prochaine fois que j'ouvre le projet !*

- **État exact du code en quittant :**
  - **`Networld` :** branche `project-architecture`, commit `8938d35` (`Update ARCHITECTURE_V0_1.md`). Code C++ inchangé depuis le merge de l'Étape 2, compilable et fonctionnel.
  - **`QuicNetworkGodot` :** migration de `QuicConnection` vers `namespace quicnet` en cours (session écourtée, 2 petits correctifs de compilation identifiés ci-dessus à finir d'appliquer).
- **Prochaines étapes immédiates (TODO de reprise — terminer ce qui était prévu aujourd'hui pour l'Étape 3A) :**
  1. [ ] Appliquer les 2 correctifs de compilation dans `QuicNetworkGodot` (`std::string(...)` ligne 331 de `QuicConnection.cpp` + préfixe `quicnet::QuicConnection` dans `QuicClient`/`QuicServer`) et vérifier que `scons` compile vert.
  2. [ ] Finir le découplage de `QuicNetworkGodot` : créer `QuicClientCore` et `QuicServerCore` (horloge `std::chrono::steady_clock`, 0 `godot-cpp`), puis convertir `QuicClient`/`QuicServer` en fins wrappers GDExtension et valider `NetworkTest.tscn`.
  3. [ ] Côté `Networld` : mettre à jour `src/core/net/INetTransport.h` (`namespace networld`, `std::span`, `get_max_unreliable_payload`) + adapter `GodotUDPTransport`.
  4. [ ] Côté `Networld` : implémenter `QuicNetTransport` (`src/godot/transport/`), ajouter `use_quic=yes/no` + `quic_path=...` dans `SConstruct`, et tester Dedicated (`--headless`) + Listen-Server + 2 Clients sur QUIC.
- **Idées / Questions mises de côté pour plus tard :**
  - **Étape 3B (juste après QUIC) :** `INetLogger` + `GodotLogger`, passe C++20 moderne sur `src/core/`, et documentation Doxygen des headers publics.
  - **Étape 4 :** `NetStats` + `Performance::add_custom_monitor` + panneau `EditorDebuggerPlugin` dans l'éditeur Godot.
