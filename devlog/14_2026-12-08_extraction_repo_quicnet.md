# Devlog #14 — Extraction du dépôt C++ pur `QuicNet` & Intégration en Sous-module (`QuicNetworkGodot` + `Networld`)

| Métadonnées | Détails |
| :--- | :--- |
| **Date** | `2026-12-08` |
| **Heure (Début → Fin)** | `21:30` → `23:30` |
| **Temps passé** | `~2h 00m` |
| **Branche / Commit** | `QuicNet` : `dev` (`926179b` poussé, `ed0570b` local) · `QuicNetworkGodot` : `reinforce-quic` *(backup `backup-pre-quicnet` @ `8da28bf`)* · `Networld` : `project-architecture` *(submodule `thirdparty/QuicNet` ajouté)* |
| **Statut de fin de session** | 🟢 Compilable & Fonctionnel — `QuicNet` créé, `QuicNetworkGodot` migré et validé dans Godot, submodule prêt dans `Networld` |

---

## 1. Contexte & Objectifs de la session
> *Où j'en étais en ouvrant le projet aujourd'hui, et qu'est-ce que je voulais accomplir pendant cette session ?*

À la reprise après le Devlog #13 (découplage C++ pur terminé dans `QuicNetworkGodot`), une question d'architecture clé s'est posée avant de brancher QUIC dans `Networld` : pointer sur un dossier voisin `quic_path=../QuicNetworkGodot` ne rend pas `Networld` autonome (le plugin et ses libs `BoringSSL`/`ngtcp2` ne sont pas dans le dépôt `Networld`).

Après comparaison des options (submodule `QuicNetworkGodot` avec `godot-cpp` en double, copie directe dans `Networld`, ou dépôt léger dédié), le choix s'est porté sur **la création d'un dépôt C++ pur indépendant `QuicNet`**, consommable en sous-module à la fois par `QuicNetworkGodot` et par `Networld`.

- [x] Sauvegarder `QuicNetworkGodot` avant toute modification (branche Git `backup-pre-quicnet` + archive ZIP de sécurité)
- [x] Créer et structurer le dépôt `QuicNet` (branche `dev`) avec les 9 fichiers C++ purs, les submodules `boringssl` et `ngtcp2`, un `SConscript` réutilisable et les scripts de build CMake
- [x] Recompiler proprement `BoringSSL` et `ngtcp2` from scratch dans `QuicNet` (validation du script `scripts/build_deps.ps1`)
- [x] Migrer `QuicNetworkGodot` vers le submodule `thirdparty/QuicNet`, supprimer les doublons et valider la compilation + démo dans Godot
- [x] Ajouter `thirdparty/QuicNet` (`dev`) comme submodule dans `Networld` avec ses sous-modules initialisés

---

## 2. Ce qui a été fait (Résumé des changements)
> *Liste claire des fonctionnalités ajoutées, modifiées ou supprimées.*

### Nouveau dépôt `QuicNet` (branche `dev`)
- `include/quicnet/` : `Socket.h`, `QuicTime.h`, `QuicConnection.h`, `QuicClientCore.h`, `QuicServerCore.h` (includes internes normalisés sur `"quicnet/..."` et `#pragma once`, zéro changement de logique).
- `src/` : `Socket.cpp`, `QuicConnection.cpp`, `QuicClientCore.cpp`, `QuicServerCore.cpp`.
- `thirdparty/` : submodules `boringssl` (`22a0079b1`) et `ngtcp2` (`b9fc4d55`) avec `ignore = untracked` dans `.gitmodules`.
- `SConscript` : script SCons partagé configurant automatiquement `NGTCP2_STATICLIB`, `CPPPATH`, `LIBPATH` et `LIBS` (Windows & Linux) et retournant les 4 `.cpp` compilables dans un `VariantDir`.
- `scripts/build_deps.ps1` & `scripts/build_deps.sh` : scripts CMake pour compiler proprement `ssl`/`crypto` (BoringSSL) et `ngtcp2`/`ngtcp2_crypto_boringssl` en bibliothèques statiques.
- `.gitignore`, `README.md` (en anglais), `LICENSE` (MIT).

### Repo `QuicNetworkGodot` (branche `reinforce-quic`)
- `.gitmodules` : ajout de `thirdparty/QuicNet` (`dev`) et suppression des anciens submodules `thirdparty/boringssl` et `thirdparty/ngtcp2`.
- `src/Quic/QuicClient.h` & `src/Quic/QuicServer.h` : mise à jour des `#include` vers `<quicnet/QuicClientCore.h>` et `<quicnet/QuicServerCore.h>`.
- Suppression des 9 anciens fichiers déplacés (`src/network/Socket.*`, `src/Quic/QuicTime.h`, `QuicConnection.*`, `QuicClientCore.*`, `QuicServerCore.*`).
- `SConstruct` : simplifié de 56 à 20 lignes via `SConscript("thirdparty/QuicNet/SConscript", variant_dir="build/thirdparty/QuicNet", duplicate=0, exports="env")`.
- Recompilation `scons` réussie sans erreur ni warning + démo validée dans Godot.

### Repo `Networld` (branche `project-architecture`)
- `.gitmodules` & `thirdparty/QuicNet` : ajout du submodule `QuicNet` (branche `dev`) et initialisation de ses sous-modules `boringssl` et `ngtcp2`.
- `devlog/ARCHITECTURE_V0_1.md` : mise à jour vers le plan v3 (écosystème à 4 dépôts intégrant `QuicNet`).

---

## 3. Choix Techniques & Architecture (Le "Pourquoi")
> *Pourquoi avoir codé ça de cette manière plutôt qu'une autre ? Quels compromis (performance, lisibilité, découplage) ont été faits ?*

- **Décision 1 : Extraire un 4e dépôt léger `QuicNet` plutôt que de consommer `QuicNetworkGodot` en submodule**
  - *Alternatives envisagées :* (1) Ajouter `QuicNetworkGodot` en submodule dans `Networld` ; (2) Copier les fichiers C++ dans `Networld`.
  - *Raison du choix :* L'option 1 embarquait `godot-cpp` en double (submodule imbriqué inutile) et l'option 2 dupliquait le code entre deux repos. Un dépôt `QuicNet` pur C++ garantit **une seule source de vérité**, zéro `godot-cpp` en double, et rend `Networld` 100 % autonome.
- **Décision 2 : Exposer un `SConscript` réutilisable dans `QuicNet`**
  - *Raison du choix :* Évite de dupliquer `NGTCP2_STATICLIB`, les chemins `build_win`/`build_linux` et les bibliothèques OS (`ws2_32`, `advapi32`, `crypt32`, `pthread`) dans `QuicNetworkGodot/SConstruct` et `Networld/SConstruct`.
- **Décision 3 : Rebuild CMake complet plutôt que copie des anciens `build_win`**
  - *Raison du choix :* A permis de valider `scripts/build_deps.ps1` en conditions réelles dès le premier jour — et d'attraper immédiatement le mismatch de runtime MSVC `/MD` vs `/MT` !

---

## 4. Problèmes rencontrés & Solutions (Debugging)
> *Qu'est-ce qui a posé problème ou fait perdre du temps aujourd'hui, et comment ça a été résolu ?*

- **Problème 1 : Coupure HTTPS lors du clonage complet de `boringssl` depuis GitHub (`curl 56 schannel: server closed abruptly`)**
  - *Cause :* L'historique complet de BoringSSL est très volumineux et la connexion HTTPS a coupé après ~7 min.
  - *Solution :* Clone local avec `git clone --no-hardlinks` depuis le clone existant, réassignation de `origin` sur l'URL GitHub officielle, checkout du commit exact (`22a0079b1`), puis enregistrement via `git submodule add` / `absorbgitdirs` (quelques secondes, 100 % indépendant).
- **Problème 2 : Erreur CMake sur `ngtcp2` (`Cannot find source file: munit/munit.c`)**
  - *Cause :* `BUILD_TESTING` était `ON` par défaut dans `ngtcp2`, qui attend le sous-module de test `tests/munit`.
  - *Solution :* Ajout de `-DBUILD_TESTING=OFF` dans `scripts/build_deps.ps1` et `scripts/build_deps.sh`.
- **Problème 3 : Erreur de linkage MSVC `LNK2038` (`MD_DynamicRelease` vs `MT_StaticRelease`) lors du build `scons` de `QuicNetworkGodot`**
  - *Cause :* `godot-cpp` compile avec le runtime statique `/MT`, alors que CMake compilait BoringSSL et ngtcp2 par défaut en `/MD`.
  - *Solution :* Ajout de `-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded` dans `scripts/build_deps.ps1` et rebuild propre de BoringSSL + ngtcp2 → linkage `scons` passé sans aucune erreur ni warning (commit `ed0570b` sur `QuicNet`).

---

## 5. Où j'en suis & Prochaine Session (Reprise rapide)
> *LA section à relire en premier la prochaine fois que j'ouvre le projet !*

- **État exact des 3 repos en quittant :**
  - **`QuicNet`** (`dev`) : `926179b` poussé sur GitHub + commit local **`ed0570b`** (fix `/MT` dans `scripts/build_deps.ps1`) à pousser depuis `QuicNetworkGodot/thirdparty/QuicNet`.
  - **`QuicNetworkGodot`** (`reinforce-quic`) : migré sur `thirdparty/QuicNet`, anciens submodules supprimés, `scons` OK et démo validée dans Godot (changements prêts à être commités après push de `ed0570b`).
  - **`Networld`** (`project-architecture`) : submodule `thirdparty/QuicNet` (`dev`) ajouté avec `boringssl` et `ngtcp2` initialisés.
- **Prochaines étapes immédiates (TODO de reprise — Étape 3A Partie 2 côté `Networld`) :**
  1. [ ] Pousser `ed0570b` sur `QuicNet` (`dev`), commiter `QuicNetworkGodot`, puis dans `Networld` faire `git submodule update --remote thirdparty/QuicNet` et lancer `thirdparty/QuicNet/scripts/build_deps.ps1`.
  2. [ ] **Étape 7 :** Faire évoluer `src/core/net/INetTransport.h` (`namespace networld`, `inline constexpr`, `std::span<const uint8_t>`, `get_max_unreliable_payload()`) + adapter `GodotUdpTransport` et les appelants (`ClientRole.cpp` / `ServerRole.cpp`).
  3. [ ] **Étape 8 :** Implémenter `src/godot/transport/QuicNetTransport.h/.cpp` (protégé `#ifdef NETWORLD_USE_QUIC`, struct `QuicConfig`, composition `QuicServerCore`/`QuicClientCore`, traduction callbacks → `NetPacket`).
  4. [ ] **Étape 9 :** Enregistrer `"QUIC"` dans `NetWorld::register_transport` (`register_types.cpp`) + `ProjectSettings` (`quic_cert_path`, `quic_key_path`, `default_transport`).
  5. [ ] **Étape 10 :** Ajouter `use_quic=yes/no` dans `Networld/SConstruct` en appelant `SConscript("thirdparty/QuicNet/SConscript", ...)`, puis valider Dedicated (`--headless`) + Listen-Server + 2 Clients sur QUIC.
