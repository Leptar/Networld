# Devlog #13 — Durcissement `QuicConnection` & Découplage C++ pur de `QuicNetworkGodot` (Étape 3A — Partie 1)

| Métadonnées | Détails |
| :--- | :--- |
| **Date** | `2026-12-07` *(+ reprise/planification rapide le `2026-12-06` soir)* |
| **Heure (Début → Fin)** | `13:45` → `19:05` |
| **Temps passé** | `~5h 20m` |
| **Branche / Commit** | `Networld` : `project-architecture` (`acf96ed`) · `QuicNetworkGodot` : `reinforce-quic` (`8da28bf`) |
| **Statut de fin de session** | 🟢 Compilable & Fonctionnel — Partie 1 de l'Étape 3A validée (`QuicNetworkGodot` 100 % découplé & testé à 2 clients) |

---

## 1. Contexte & Objectifs de la session
> *Où j'en étais en ouvrant le projet aujourd'hui, et qu'est-ce que je voulais accomplir pendant cette session ?*

Suite au Devlog #12 (plan Étape 3A validé, début de migration de `QuicConnection` vers `namespace quicnet`) et au récapitulatif rapide d'hier soir (`2026-12-06`), l'objectif du jour était de boucler toute la **Partie 1 de l'Étape 3A** côté `QuicNetworkGodot` : rendre `QuicConnection` robuste, extraire toute la logique réseau/TLS dans des classes C++ pures (`QuicClientCore` / `QuicServerCore`) sans aucune dépendance `godot-cpp`, convertir les nœuds Godot en fins wrappers, et valider en conditions réelles dans la scène de démo.

- [x] Faire le point rapide sur la reprise (6 déc.) et vérifier la compilation de base de `QuicNetworkGodot`
- [x] Durcir `QuicConnection` : cohérence PMTU datagrammes, framing *length-prefixed* sur les QUIC Streams (`reliable = true`) et file sortante `pending_streams` anti-congestion
- [x] Créer `QuicTime.h` (`now_ns()` via `std::chrono::steady_clock`), `QuicClientCore` et `QuicServerCore` dans `namespace quicnet` (0 dépendance Godot)
- [x] Convertir `QuicClient` et `QuicServer` (`namespace godot`) en fins wrappers GDExtension
- [x] Valider la compilation `scons` et tester une session serveur + 2 clients dans Godot

---

## 2. Ce qui a été fait (Résumé des changements)
> *Liste claire des fonctionnalités ajoutées, modifiées ou supprimées.*

### Fichiers touchés (Repo `QuicNetworkGodot` — branche `reinforce-quic`)
- `src/Quic/QuicTime.h` *(nouveau)* : helper `quicnet::now_ns()` basé sur `std::chrono::steady_clock` retournant un `ngtcp2_tstamp` monotone en nanosecondes (remplace `godot::Time`).
- `src/Quic/QuicConnection.h/.cpp` :
  - Alignement PMTU datagrammes : `params.max_datagram_frame_size = 65535` (RFC 9221), exposition de `MAX_DATAGRAM_PAYLOAD = 1150` et `get_max_datagram_payload() const`.
  - Framing *length-prefixed* sur les QUIC Streams : encadrement `[uint32_t body_len LE][uint8_t channel_id][payload]` à l'envoi et réassemblage par `stream_id` dans `recv_stream_buffers` côté `cb_recv_stream_data`.
  - File sortante `pending_streams` par `stream_id` : `send_packet` empile la trame encadrée, et `write_packets(ts)` la purge dans `ngtcp2_conn_writev_stream` (gère les écritures partielles et la fenêtre de congestion sans perte d'octets).
- `src/Quic/QuicClientCore.h/.cpp` *(nouveau)* : extraction 100 % C++ pur de toute la logique client (`Socket`, `SSL_CTX*`, `QuicConnection`, `connect`, `disconnect`, `send_packet`, `poll`, `get_max_datagram_payload`, `QuicClientCallbacks`).
- `src/Quic/QuicServerCore.h/.cpp` *(nouveau)* : extraction 100 % C++ pur de toute la logique serveur (`Socket`, `SSL_CTX*` + `SSL_CTX_free` dans le destructeur, routage `peers`/`cid_to_peer`, `start`, `stop`, `send_packet`, `broadcast_packet`, `poll`, `remove_peer`, `QuicServerCallbacks`).
- `src/Quic/QuicClient.h/.cpp` & `src/Quic/QuicServer.h/.cpp` : convertis en fins wrappers GDExtension déléguant à `quicnet::QuicClientCore` / `quicnet::QuicServerCore` (conversion `PackedByteArray`/`String`, `emit_signal`, `UtilityFunctions`, et `ProjectSettings::globalize_path` gardé côté wrapper serveur).

### Explication du fonctionnement
`QuicNetworkGodot` dispose désormais d'une séparation nette en deux couches :
- **Couche C++ pure (`namespace quicnet`)** : `Socket`, `QuicTime`, `QuicConnection`, `QuicClientCore`, `QuicServerCore` — aucune référence à `godot-cpp`, prête à être compilée et linkée directement par `Networld` (`use_quic=yes`).
- **Couche Plugin Godot (`namespace godot`)** : `QuicClient` et `QuicServer` conservent exactement la même API GDScript et les mêmes signaux, tout en ne contenant plus aucune logique protocole.

---

## 3. Choix Techniques & Architecture (Le "Pourquoi")
> *Pourquoi avoir codé ça de cette manière plutôt qu'une autre ? Quels compromis (performance, lisibilité, découplage) ont été faits ?*

- **Décision 1 : Signature `send_packet(..., const uint8_t* data, size_t len, bool reliable)` dans les Cores**
  - *Alternative envisagée :* Prendre `const std::vector<uint8_t>&`.
  - *Raison du choix :* Zéro copie et zéro allocation intermédiaire aussi bien depuis le wrapper Godot (`PackedByteArray::ptr()`) que depuis `Networld` (`std::span<const uint8_t>::data()`).
- **Décision 2 : Garder `ProjectSettings::globalize_path` dans le wrapper `QuicServer` plutôt que dans `QuicServerCore`**
  - *Alternative envisagée :* Résoudre `res://` dans le Core.
  - *Raison du choix :* Garde `QuicServerCore` 100 % agnostique du moteur (reçoit des chemins OS standard `std::string`) tout en préservant l'ergonomie `res://` pour les utilisateurs du plugin Godot.
- **Décision 3 : Déclencher `callbacks.on_disconnected()` après `socket.close()` dans `QuicClientCore::disconnect()`**
  - *Alternative envisagée :* Le déclencher uniquement dans `if (!connection->is_closed())`.
  - *Raison du choix :* En cas de timeout ou de fermeture initiée par le serveur, `poll()` appelle `disconnect()` alors que `connection->is_closed()` est déjà `true`. Le placer hors du `if` garantit la notification dans tous les scénarios.

---

## 4. Problèmes rencontrés & Solutions (Debugging)
> *Qu'est-ce qui a posé problème ou fait perdre du temps aujourd'hui, et comment ça a été résolu ?*

- **Problème 1 : Bug d'unité d'horloge (`* 1000` en trop) dans `QuicClientCore`**
  - *Cause :* Reprise machinale du `* 1000` utilisé avec `Time::get_ticks_usec()` (microsecondes) alors que `now_ns()` renvoie déjà des nanosecondes.
  - *Solution :* Remplacement partout par `ngtcp2_tstamp ts = now_ns();`.
- **Problème 2 : ALPN serveur `"quic"` vs client `"godot-quic"` dans `QuicServerCore`**
  - *Cause :* Chaîne ALPN différente dans `alpn_select_cb` par rapport à `QuicConnection.cpp`.
  - *Solution :* Réalignement sur `"godot-quic"` avant test pour éviter un rejet du Handshake TLS 1.3.
- **Problème 3 : Peer IDs corrompus (`0` et `16777216`) + caméras/inputs cassés à la connexion du 2e joueur**
  - *Cause :* Dans `QuicConnection::cb_recv_stream_data`, deux anciennes lignes (`const uint8_t *payload = data + 1; size_t payload_len = datalen - 1;`) lisaient encore le buffer brut `data` au lieu du buffer de réassemblage après l'en-tête de 5 octets → les clients lisaient `[0x00, 0x00, 0x00, channel_id]` (`0` ou `0x01000000 = 16777216`) comme Peer ID.
  - *Solution :* Correction sur `buffer.data() + offset_read + 5` et `body_len - 1`. Après recompilation, les 2 clients reçoivent bien `Peer ID = 2` et `Peer ID = 3` et la session fonctionne parfaitement.

---

## 5. Où j'en suis & Prochaine Session (Reprise rapide)
> *LA section à relire en premier la prochaine fois que j'ouvre le projet !*

- **État exact du code en quittant :**
  - **`QuicNetworkGodot`** (`reinforce-quic`, `8da28bf`) : Compilable et validé (serveur + 2 clients connectés, framing + congestion + découplage C++ pur 100 % opérationnels). Pense à commiter les derniers changements si ce n'est pas encore fait.
  - **`Networld`** (`project-architecture`, `acf96ed`) : Prêt à accueillir la **Partie 2 de l'Étape 3A** (branchement de QUIC).
- **Prochaines étapes immédiates (TODO de reprise — Étape 3A Partie 2 côté `Networld`) :**
  1. [ ] **Étape 7 :** Faire évoluer `src/core/net/INetTransport.h` (`namespace networld`, `inline constexpr`, `std::span<const uint8_t>`, `get_max_unreliable_payload()`) + adapter `GodotUdpTransport` et les appelants (`ClientRole.cpp` / `ServerRole.cpp`).
  2. [ ] **Étape 8 :** Implémenter `src/godot/transport/QuicNetTransport.h/.cpp` (protégé `#ifdef NETWORLD_USE_QUIC`, struct `QuicConfig`, composition `QuicServerCore`/`QuicClientCore`, traduction callbacks → `NetPacket`).
  3. [ ] **Étape 9 :** Enregistrer `"QUIC"` dans `NetWorld::register_transport` (`register_types.cpp`) + `ProjectSettings` (`quic_cert_path`, `quic_key_path`, `default_transport`).
  4. [ ] **Étape 10 :** Ajouter `use_quic=yes/no` et `quic_path=../QuicNetworkGodot` dans `SConstruct` (`VariantDir` sur les 4 `.cpp` purs + linkage libs statiques BoringSSL/ngtcp2), puis valider Dedicated (`--headless`) + Listen-Server + 2 Clients sur QUIC.
- **Idées / Questions mises de côté pour plus tard :**
  - **Étape 3B (juste après QUIC) :** `INetLogger` + `GodotLogger`, passe C++20 moderne sur `src/core/`, et documentation Doxygen des headers publics.
  - **Étape 4 :** `NetStats` + `Performance::add_custom_monitor` + panneau `EditorDebuggerPlugin`.
