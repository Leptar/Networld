# Devlog #15 — Intégration de `QuicNetTransport` dans `Networld` (Fin de l'Étape 3A)

| Métadonnées | Détails |
| :--- | :--- |
| **Date** | `2026-12-09` → `2026-12-10` |
| **Heure (Début → Fin)** | `2026-12-09` (`~17:15` → `18:35`) + `2026-12-10` (`~11:20` → `19:00`) |
| **Temps passé** | `~2 sessions` |
| **Branche / Commit** | `Networld` : `dev` (`2d6758b` → `26e9fa6`) · `QuicNet` : `dev` (`0fc13ba`) |
| **Statut de fin de session** | 🟢 Compilable & Fonctionnel — Transport `"QUIC"` intégré, enregistré dans Godot et opérationnel en jeu |

---

## 1. Contexte & Objectifs de la session
> *Où j'en étais en ouvrant le projet aujourd'hui, et qu'est-ce que je voulais accomplir pendant cette session ?*

À l'issue du Devlog #14, le cœur QUIC C++ pur (`QuicNet`) était extrait dans son propre dépôt et ajouté en sous-module `thirdparty/QuicNet` dans `Networld`. Il restait toute la **Partie 2 de l'Étape 3A** pour rendre QUIC réellement utilisable comme transport réseau de `Networld` :

- [x] Finaliser l'ALPN générique dans `QuicNet` (`\x04quic`) et synchroniser le sous-module dans `Networld`
- [x] Moderniser `src/core/net/INetTransport.h` (`namespace networld`, `inline constexpr`, `std::span<const uint8_t>`, `get_max_unreliable_payload()`) et adapter `GodotUdpTransport` ainsi que les rôles Core
- [x] Intégrer `thirdparty/QuicNet/SConscript` dans `Networld/SConstruct` derrière l'option `use_quic=yes/no` (`NETWORLD_USE_QUIC`)
- [x] Implémenter `src/godot/transport/QuicNetTransport.h/.cpp` en adaptant `QuicServerCore` / `QuicClientCore` à `networld::INetTransport`
- [x] Enregistrer `"QUIC"` dans `register_types.cpp`, exposer les chemins de certificats dans `ProjectSettings` et activer QUIC dans `demo/project.godot`
- [x] Tester et corriger les bugs de handshake client en conditions réelles dans Godot

---

## 2. Ce qui a été fait (Résumé des changements)
> *Liste claire des fonctionnalités ajoutées, modifiées ou supprimées.*

### Repo `QuicNet` (branche `dev`)
- `src/QuicConnection.cpp`, `src/QuicServerCore.cpp`, `README.md` (`0fc13ba`) : passage de l'ALPN de `\x0agodot-quic` à `\x04quic` pour refléter la nature agnostique au moteur de `QuicNet`.

### Repo `Networld` (branche `dev`)
- **Sous-module `thirdparty/QuicNet` (`2d6758b`)** : mise à jour vers `0fc13ba` (ALPN `\x04quic` + fix runtime MSVC `/MT`).
- **Modernisation de `INetTransport` (`d584da7`, `d2bd0b1`)** :
  - `src/core/net/INetTransport.h` : encapsulation dans `namespace networld`, passage des constantes en `inline constexpr` (`PEER_NONE`, `PEER_BROADCAST`, `PEER_SERVER`, `MAX_UNRELIABLE_PAYLOAD = 1150`), remplacement de `(const uint8_t*, size_t)` par `std::span<const uint8_t>` dans `send()`, ajout de `virtual size_t get_max_unreliable_payload(uint32_t peer_id) const`.
  - Adaptation de tous les appelants et implémentations : `src/godot/transport/GodotUDPTransport.h/.cpp`, `src/core/roles/ClientRole.cpp`, `src/core/roles/ServerRole.cpp`, `src/godot/Networld.h`.
- **Système de build (`d2bd0b1`)** :
  - `SConstruct` : ajout de l'option `use_quic` (défaut `yes`), ajout du define `NETWORLD_USE_QUIC` et délégation à `SConscript("thirdparty/QuicNet/SConscript", variant_dir="build/thirdparty/QuicNet", duplicate=0, exports="env")`.
- **Nouvel adaptateur `QuicNetTransport` (`4f1db64`, `203efe3`, `26e9fa6`)** :
  - `src/godot/transport/QuicNetTransport.h/.cpp` (protégé `#ifdef NETWORLD_USE_QUIC`) :
    - Struct `QuicConfig { std::string cert_path, key_path; }` injectée au constructeur.
    - Composition directe de `std::unique_ptr<quicnet::QuicServerCore>` et `std::unique_ptr<quicnet::QuicClientCore>` avec machine à états `NET_MODE` (`NONE`, `HOST`, `CLIENT`).
    - Traduction des callbacks `QuicNet` (`peer_connected`/`peer_disconnected`, `on_connected`/`on_disconnected`, `on_packet_received`, `on_log`) vers la file `rx_queue` (`networld::NetPacket`) et la console Godot (`UtilityFunctions::print` / `printerr`).
    - Routage `NetChannel::RELIABLE_EVENTS` → QUIC Streams (`reliable = true`) et `NetChannel::UNRELIABLE_STATE` → QUIC Datagrams (`reliable = false`), support de `PEER_BROADCAST` via `broadcast_packet()`, et surcharge de `get_max_unreliable_payload()`.
- **Intégration Godot & Sécurité certificats (`41209aa`, `9ccf4a8`)** :
  - `src/godot/Networld.cpp` : déclaration des `ProjectSettings` (`network/networld/quic_cert_path`, `network/networld/quic_key_path`) avec filtre de fichiers `*.pem,*.crt` / `*.pem,*.key`.
  - `src/godot/register_types.cpp` : enregistrement de la factory `"QUIC"` dans `NetWorld::register_transport` résolvant les chemins `res://` via `ProjectSettings::globalize_path(...)`.
  - `demo/project.godot` : passage de `network/networld/default_transport` à `"QUIC"` avec certificats locaux `res://certs/server.crt` et `res://certs/server.key`.
  - `.gitignore` : ajout de `/demo/certs` pour ne jamais commiter les clés privées/certificats TLS locaux.

---

## 3. Choix Techniques & Architecture (Le "Pourquoi")
> *Pourquoi avoir codé ça de cette manière plutôt qu'une autre ? Quels compromis (performance, lisibilité, découplage) ont été faits ?*

- **Décision 1 : Garder `QuicConfig` et les `ProjectSettings` totalement hors de `INetTransport`**
  - *Raison du choix :* `src/core/` reste 100 % agnostique vis-à-vis de QUIC, TLS et Godot. La factory enregistrée dans `register_types.cpp` lit `ProjectSettings` au moment d'instancier `QuicNetTransport(config)`, ce qui garde `INetTransport` minimal et propre pour d'autres transports futurs (UDP, ENet, Steam).
- **Décision 2 : Rendre QUIC optionnel à la compilation via `use_quic=yes/no` (`NETWORLD_USE_QUIC`)**
  - *Raison du choix :* Permet de compiler `Networld` sans `BoringSSL`/`ngtcp2` si un projet cible un autre transport ou veut un build léger, tout en l'activant par défaut pour la démo et la v0.1.0.
- **Décision 3 : Remplacer `(const uint8_t* data, size_t len)` par `std::span<const uint8_t>` sur `INetTransport::send()`**
  - *Raison du choix :* Signature C++20 idiomatique, zéro coût à l'exécution, élimine les risques d'inversion ou de désynchronisation pointeur/taille chez les appelants (`ClientRole`, `ServerRole`).

---

## 4. Problèmes rencontrés & Solutions (Debugging)
> *Qu'est-ce qui a posé problème ou fait perdre du temps aujourd'hui, et comment ça a été résolu ?*

- **Problème 1 : Envoi de paquets client (knock / inputs) avant la fin du handshake QUIC**
  - *Cause :* Dès que `open_as_client()` retournait `true`, `ClientRole` commençait à appeler `send()` (message de knock / connexion) alors que le handshake TLS 1.3 / QUIC était encore en cours dans `QuicClientCore`.
  - *Solution (`26e9fa6`) :* Ajout du booléen `client_connected_` dans `QuicNetTransport`, basculé à `true` uniquement dans le callback `cb.on_connected` (et remis à `false` dans `cb.on_disconnected` et `close()`). Tant que `!client_connected_`, `send()` côté client retourne `false` proprement.

---

## 5. Où j'en suis & Prochaine Session (Reprise rapide)
> *LA section à relire en premier la prochaine fois que j'ouvre le projet !*

- **État exact des repos :**
  - **`Networld`** (`dev` @ `26e9fa6`) : **Étape 3A terminée** — `QuicNetTransport` compile, s'enregistre dans Godot et fonctionne avec la démo.
  - **`QuicNet`** (`dev` @ `0fc13ba`) : à jour avec l'ALPN `\x04quic` et le build `/MT`.
  - **`QuicNetworkGodot`** (`reinforce-quic`) : sous-module `thirdparty/QuicNet` avancé localement sur `0fc13ba` (à commiter à l'occasion).
- **Petit point de finition repéré (à nettoyer en passant) :**
  - Initialiser `bool client_connected_ = false;` directement à la déclaration dans `src/godot/transport/QuicNetTransport.h`.
- **Prochaines étapes immédiates — Étape 3B (Observabilité, Passe C++20 & Doxygen) :**
  1. [ ] Implémenter `INetLogger` + `StdoutLogger` dans `src/core/` et `GodotLogger` dans `src/godot/`, puis migrer les logs existants (dont les callbacks `on_log` de `QuicNetTransport`).
  2. [ ] Faire une passe de nettoyage C++20 moderne sur `src/core/` (`requires` sur `InputPayload`, `std::string_view`, `constexpr`/`noexcept` sur `Vec3`/`Quat`, `[[nodiscard]]`, uniformisation nommage & gardes d'inclusion).
  3. [ ] Documenter les interfaces publiques du Core au format Doxygen (sur le modèle de `INetPhysics.h`).
