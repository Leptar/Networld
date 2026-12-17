# Architecture & Plan Directeur — Networld v0.1.0

> **Date :** `2026-11-21` *(mis à jour le `2026-12-16`)*  
> **Statut :** 📐 Plan v4 — Étapes 1, 2 & 3A terminées ; Étape 3B presque bouclée (`NetLogger` + 4 sinks + Doxygen 1.18.0 validés, reste passe C++20 `src/core/`), prêt pour Étape 3C (`NetRPC`)  
> **Point d'avancement :** Post-session #17 ([17_2026-12-16_finalisation_netlogger_et_doxygen.md](./17_2026-12-16_finalisation_netlogger_et_doxygen.md))  
> **Objectif :** Poser les frontières propres entre la librairie C++ (`Networld`), son plugin Godot (`GodotNetworld`), le cœur QUIC C++ pur (`QuicNet`) et son wrapper Godot (`QuicNetworkGodot`) avant d'empiler QUIC, RPC et Gameplay Framework.

---

## 1. Vision & Écosystème Cible (Les 4 Dépôts Publics)

Le projet vise un écosystème open-source découpé en **4 dépôts indépendants** avec des responsabilités strictes :

1. **`Networld`** *(actuellement `src/core/`)*  
   Librairie C++20 pure, orientée données (Flecs ECS + SoA), **100 % indépendante de Godot** et **sans logique gameplay**. Réutilisable hors Godot ou portable sur un autre moteur.
2. **`GodotNetworld`** *(actuellement `src/godot/`)*  
   Plugin GDExtension pour Godot 4 intégrant `Networld` : briques réseau bas niveau, pont physique `PhysicsServer3D`, adaptateur `QuicNetTransport`, et **Gameplay Framework C++** (utilisable depuis GDScript, C# et C++).
3. **`QuicNet`** *(dépôt C++ pur autonome : `ngtcp2` + `BoringSSL` + socket dual-stack + `SConscript`)*  
   Librairie C++ pure (`namespace quicnet`, 0 dépendance Godot) fournissant `Socket`, `QuicTime`, `QuicConnection`, `QuicClientCore` et `QuicServerCore`. Consommée en sous-module Git (`thirdparty/QuicNet`) à la fois par `Networld`/`GodotNetworld` et par `QuicNetworkGodot`.
4. **`QuicNetworkGodot`** *(dépôt plugin Godot standalone)*  
   Fin wrapper GDExtension (`QuicClient`, `QuicServer`) autour du sous-module `QuicNet`, utilisable seul dans Godot sans `Networld`.

```mermaid
flowchart LR
    subgraph R1["Repo 1 : Networld (Lib C++20 pure)"]
        NW["NetWorldCore + Flecs ECS\nSoA NetBatch / NetRegistry\nINetRole, INetTransport, INetPhysics\n(0 Godot, 0 Gameplay)"]
    end

    subgraph R3["Repo 3 : QuicNet (Lib C++ pure)"]
        QC["namespace quicnet\nSocket, QuicTime, QuicConnection\nQuicClientCore, QuicServerCore\n(ngtcp2 + BoringSSL + SConscript)"]
    end

    subgraph R4["Repo 4 : QuicNetworkGodot (Plugin Godot)"]
        QG["Fins wrappers GDExtension\nQuicClient / QuicServer\n(utilisable sans Networld)"]
    end

    subgraph R2["Repo 2 : GodotNetworld (Plugin Godot)"]
        GNW["Briques Reseau + GodotPhysicsBridge\nGameplay Framework C++ (GDVIRTUAL)\nAdaptateur QuicNetTransport (optionnel)"]
    end

    QG -- "submodule thirdparty/QuicNet" --> QC
    GNW --> NW
    GNW -. "submodule thirdparty/QuicNet (use_quic)" .-> QC
```

### Règles de frontière dès aujourd'hui (avant le split `Networld` / `GodotNetworld`)
- **`src/core/`** ne doit **jamais** inclure de header `godot-cpp` ni de header `QuicNet` — uniquement la STL C++20, Flecs et ses propres interfaces abstraites.
- **`QuicNet`** reste en **C++ pur sans dépendance Godot** (`include/quicnet/`, `src/`, `SConscript`, `scripts/build_deps.ps1/.sh`), consommé en sous-module Git (`thirdparty/QuicNet`) : zéro `godot-cpp` en double, zéro copie `Variant`/`PackedByteArray` entre deux DLL GDExtension, et activable via `use_quic=yes/no` dans `Networld/SConstruct` pour ne pas imposer `BoringSSL` aux utilisateurs qui préfèrent un autre transport.

---

## 2. Architecture en 3 Couches

Pour concilier **zéro gameplay dans le Core** et **prise en main guidée façon Unreal Engine** dans Godot, l'architecture repose sur 3 couches empilées :

```mermaid
flowchart TD
    subgraph L3["Couche 3 : Networld Gameplay Framework (C++ GDExtension - Optionnel)"]
        GF["NetGameMode / NetGameState / NetPlayerState\nNetPlayerController / NetPawn / NetCharacter\n(Extensible en GDScript, C# et C++ via GDVIRTUAL)"]
    end

    subgraph L2["Couche 2 : Pont Moteur & Briques Bas Niveau (src/godot - GDExtension)"]
        BR["Session & Nodes : NetWorld, NetSpawner, NetEntity, NetSynchronizer, NetRPC\nTransports : GodotUDPTransport, QuicNetTransport\nPhysique : GodotPhysicsBridge (PhysicsServer3D)\nBoucle : _physics_process (Sim/Reseau) vs _process (Interpolation/Visuel)"]
    end

    subgraph L1["Couche 1 : NetWorldCore (src/core - Lib C++20 pure + Flecs)"]
        CORE["Roles : INetRole -> ServerRole (DGS + Listen) / ClientRole / futur MeshRole\nECS Flecs : Composants POD + dynamiques, Peers en entites, Phases Net\nPipeline : Inputs generiques, Step unitaire rejouable, SoA NetBatch\nInterfaces : INetTransport (obligatoire), INetPhysics (optionnelle + fallback)"]
    end

    L3 --> L2 --> L1
```

### Répartition stricte des responsabilités

| Couche | Ce qu'elle FAIT | Ce qu'elle NE FAIT PAS |
| :--- | :--- | :--- |
| **Couche 1 — `NetWorldCore`** | Transport abstrait, rôles, ownership/authority, horloge fixe, buffer d'inputs générique, réconciliation/replay, interpolation, réplication SoA (`NetBatch`), routage RPC/événements. | Aucun spawn automatique de joueur, aucune vitesse/mouvement codé en dur (`MovementSim`), aucune référence à Godot ou à un genre de jeu. |
| **Couche 2 — Briques Godot** | Lier `PackedScene` ↔ entités réseau (`NetSpawner`), exposer propriétés/composants synchronisés (`NetSynchronizer`), RPC, `GodotPhysicsBridge` (`PhysicsServer3D`), synchronisation `Node3D`, `ProjectSettings`. | N'impose pas de structure `GameMode`/`Pawn` : un jeu de cartes, un RTS ou un outil peut s'arrêter à la Couche 2. |
| **Couche 3 — Gameplay Framework** | Fournir une structure clé-en-main documentée à la Unreal (`NetGameMode`, `NetGameState`, `NetPlayerState`, `NetPlayerController`, `NetPawn`/`NetCharacter`), écrite en C++ et surchargeable via `GDVIRTUAL`. | Ne contourne jamais la Couche 2 : elle est entièrement bâtie *par-dessus* les briques de base et reste 100 % optionnelle. |

---

## 3. Piliers Techniques Détaillés

### 3.1 Topologies, Rôles & Ownership (`INetRole`)
- **v0.1.0 : Serveur Dédié (DGS) et Listen-Server (Host autoritaire).**
- Une fois le gameplay retiré de [ServerRole.cpp](../src/core/roles/ServerRole.cpp), DGS et Listen-Server partagent **le même `ServerRole`** :
  - `NetWorldCore` introduit deux concepts génériques par entité : **Authority** (qui valide l'état) et **Ownership** (`owner_peer_id`, quel pair envoie les inputs).
  - Le serveur ne spawn rien automatiquement : il notifie la couche supérieure (`peer_connected(peer_id)` / `peer_disconnected(peer_id)`), qui décide quoi spawner et à quel `peer_id` attribuer l'ownership.
  - En **Dedicated Server** : aucun pair local (`has_local_peer = false`), tourne en **Godot `--headless`**.
  - En **Listen-Server (Host)** : un `LOCAL_PEER_ID` est enregistré localement sur `ServerRole` (un seul monde Flecs, zéro duplication mémoire, zéro latence réseau pour le Host).
- **Porte ouverte au P2P Mesh (post-v0.1.0) :** comme la topologie est encapsulée derrière [INetRole.h](../src/core/roles/INetRole.h) et que l'autorité est portée au niveau de l'entité (plutôt que supposée exclusivement serveur), un futur `MeshPeerRole` pourra être ajouté sans refondre la réplication SoA.

### 3.2 Place de Flecs & Contrainte du « Step Unitaire Rejouable »
- **Où Flecs apporte de la valeur dans `NetWorldCore` :**
  - Stockage contigu SoA des composants répliqués (`Position3D`, `Rotation3D`, `Velocity3D`, composants custom C++ via `register_component<T>`, et composants dynamiques enregistrés au runtime pour les propriétés GDScript/C#).
  - **Phases Flecs** pour structurer proprement la boucle (`NetIngress` → `NetReconcile` → `FixedSim` → `NetInterpolate` → `NetExtract` → `CollectViews`).
  - **Peers représentés comme entités Flecs** (ex. `Peer { peer_id, rtt, last_ack_seq }`) avec des **relations** `(OwnedBy, peer_entity)` pour l'ownership et le nettoyage automatique à la déconnexion.
  - Systèmes d'interpolation (`InterpolateViews`), d'extraction SoA (`NetExtract`) et de collecte des vues (`CollectViews`).
- **Ce qui reste hors systèmes `ecs_.progress()` (en C++ direct) :**
  - Couche I/O réseau, framing binaire, `StreamWriter`/`StreamReader`, `PacketDispatcher`.
  - **Simulation prédictible et réconciliation :** lors d'une réconciliation client, il faut rejouer `N` inputs en attente d'affilée dans une seule frame **uniquement sur l'entité locale prédite** (sans faire avancer tout le reste du monde `N` fois). La simulation prédictible doit donc passer par un **step unitaire rejouable** (interface/callback `(entity_id, input_payload, fixed_dt, physics_bridge)`), appelé `1×` par tick fixe normal et `N×` lors d'un replay.
- **Inputs génériques :** remplacer le `Vec3 direction` figé de `InputMsg` ([NetMessage.h](../src/core/net/NetMessage.h)) par un payload d'input générique (flux d'octets ou structure définie par l'utilisateur / le Framework), toujours accompagné de son numéro de séquence `seq` pour l'acquittement (`ack_input_seq`).

### 3.3 Interface Physique (`INetPhysics`), `PhysicsServer3D` & Séparation de la Boucle
- **Constat technique vérifié sur `godot-cpp`** ([physics_server3d.hpp](../godot-cpp/gen/include/godot_cpp/classes/physics_server3d.hpp#L267-L445)) :
  - `PhysicsServer3D` **n'expose pas** de méthode publique `step()` / `space_step()` ni de sauvegarde/restauration d'état interne Jolt (`StateRecorder`) appelable depuis GDExtension.
  - En revanche, il expose directement les **requêtes et mouvements cinématiques sans état global** : `body_test_motion()`, `body_set_state()`/`body_get_state()`, et `PhysicsDirectSpaceState3D` (`intersect_ray`, `cast_motion`, `intersect_shape`, `get_rest_info`).
- **Choix retenu pour la v0.1.0 — Physique Cinématique (Niveau 1) :**
  - `NetWorldCore` définit une interface **optionnelle** `INetPhysics` (primitives : `test_motion` / `move_and_slide`, `raycast`, `shapecast`, lecture/écriture transform & vélocité via un `uint64_t physics_handle` opaque).
  - Si aucun moteur physique n'est injecté, `NetWorldCore` utilise un fallback intégré `DefaultKinematicPhysics` (intégration mathématique pure en C++ : le Core reste autonome).
  - Côté Godot, `GodotPhysicsBridge` implémente `INetPhysics` sur `PhysicsServer3D` (utilisant les `RID` et le `Space` du `World3D` Godot).
  - **Double avantage avec Godot `--headless` :** les développeurs construisent leurs niveaux normalement dans l'éditeur Godot (`StaticBody3D`, `CollisionShape3D`), et serveur headless comme clients interrogent exactement la même géométrie de collision via `PhysicsServer3D` en C++ natif (compatible Godot-Jolt comme GodotPhysics).
- **Séparation obligatoire de la boucle dans `NetWorld`** ([Networld.cpp](../src/godot/Networld.cpp#L152)) :

```mermaid
sequenceDiagram
    participant Engine as Godot MainLoop
    participant NW as NetWorld (GDExtension)
    participant Core as NetWorldCore
    participant Phys as PhysicsServer3D (GodotPhysicsBridge)
    participant Scene as SceneTree (Node3D)

    Note over Engine,Scene: 1. Boucle fixe (_physics_process - ex. 60 Hz)
    Engine->>NW: _physics_process(fixed_dt)
    NW->>Core: step_simulation(fixed_dt)
    Core->>Core: Ingress reseau (transport->poll / dispatch)
    Core->>Phys: Reconciliation replay & FixedSim (body_test_motion / raycasts)
    Core->>Core: Egress reseau (InputMsg 60 Hz / StateSyncMsg 20 Hz)

    Note over Engine,Scene: 2. Boucle rendu (_process - ex. 60-240 Hz)
    Engine->>NW: _process(delta)
    NW->>Core: step_visual(delta)
    Core->>Core: InterpolateViews + CollectViews
    NW->>Scene: Maj transforms fluides sur les Node3D (ExternalView)
```

> Appeler `PhysicsServer3D` / `PhysicsDirectSpaceState3D` dans `_physics_process` garantit la sûreté thread-safe avec Godot (y compris si la physique tourne sur un thread dédié), tout en gardant un rendu interpolé fluide à la fréquence de l'écran dans `_process`.

### 3.4 Transport Réseau & Intégration QUIC (`INetTransport`)
- **Stratégie fiabilité v0.1.0 :** utiliser **QUIC (`QuicNet` en sous-module `thirdparty/QuicNet` : `ngtcp2` + `BoringSSL` + socket dual-stack)** comme transport de production, évitant de réinventer une couche ACK/resend complète sur UDP brut (`GodotUdpTransport` reste utile en transport minimal LAN/debug).
- **Correspondance naturelle avec QUIC :**
  - `NetChannel::RELIABLE_EVENTS` → **QUIC Streams** (spawn, despawn, RPC fiables, ordonnancement + chiffrement TLS 1.3 natif).
  - `NetChannel::UNRELIABLE_STATE` → **QUIC Datagrams (RFC 9221)** (snapshots `StateSyncMsg`, `InputMsg`, sans *head-of-line blocking*).
- **Évolutions légères à prévoir sur [INetTransport.h](../src/core/net/INetTransport.h) :**
  - Exposer `virtual size_t get_max_unreliable_payload(uint32_t peer_id) const` pour respecter la PMTU des QUIC Datagrams (~1150–1200 octets) lors du découpage des gros `StateSyncMsg`.
  - Garder la configuration TLS/certificats/ALPN hors de `INetTransport` (dans `QuicConfig`, piloté côté Godot via `ProjectSettings`).
  - Le futur **NAT Traversal** restera 100 % encapsulé dans `QuicNet` sans impacter `NetWorldCore`.

### 3.5 Double Public (C++ / GDScript / C#) & Gameplay Framework C++
- **Toutes les classes de la Couche 2 et de la Couche 3 sont écrites en C++ (GDExtension)** afin d'être nativement accessibles depuis **GDScript, C# et C++**.
- **Extensibilité :** utilisation des macros **`GDVIRTUAL`** de `godot-cpp` pour les hooks gameplay (`_on_peer_connected`, `_collect_input`, `_simulate_step`, etc.), permettant au dev GDScript/C# de surcharger le comportement comme `_ready()` ou `_physics_process()`.
- **Noyau du Gameplay Framework (Couche 3, inspiré Unreal Engine) :**
  - `NetGameMode` *(Autorité uniquement)* : règles de la partie, politique de spawn sur `peer_connected`, respawn, conditions de victoire.
  - `NetGameState` *(Répliqué à tous)* : état global partagé de la partie (phase, timer, scores d'équipe).
  - `NetPlayerState` *(1 par pair, répliqué)* : métadonnées publiques d'un joueur (pseudo, équipe, score, ping).
  - `NetPlayerController` *(Autorité + Owner)* : collecte des inputs locaux, possession d'un `NetPawn`, gestion de la caméra locale.
  - `NetPawn` / `NetCharacter` *(Contrôleur cinématique C++ prêt à l'emploi)* : mouvement + gravité + collisions via `INetPhysics` / `GodotPhysicsBridge`, rejouable 100 % en C++ lors de la réconciliation et paramétrable depuis l'Inspecteur Godot.

### 3.6 Observabilité, Logging (`INetLogger`) & Outils de Debug Godot
- **Dans `src/core/` (zéro dépendance externe) :** interface abstraite `INetLogger` (niveaux `Trace`/`Debug`/`Info`/`Warn`/`Error`, catégories filtrables par bitmask `Core`, `Transport`, `Quic`, `Sim`, `Physics`, `Reconcile`, `Rpc`, avec le `tick` courant attaché). Le filtre `(level, category)` est évalué **avant** tout formatage (`std::format`) pour un coût nul quand désactivé. Fallback intégré `StdoutLogger` pour les builds C++ pur ; libre aux utilisateurs d'y brancher `spdlog`/`quill` côté DGS.
- **Côté Godot (`src/godot/`) :** `GodotLogger : public INetLogger` (sortie console Godot + *ring buffer* structuré), exposition d'une struct `NetStats` (RTT, paquets/s, octets/s, nb peers, corrections de prédiction) vers `Performance::add_custom_monitor(...)`, et panneau éditeur dédié via `EditorDebuggerPlugin` (multi-instances Serveur + Clients, complémentaire à **Flecs Explorer**).

---

## 4. Périmètre v0.1.0 vs Post-v0.1.0

| Sujet | Inclus en **v0.1.0** | Gardé ouvert pour **Post-v0.1.0** |
| :--- | :--- | :--- |
| **Topologies** | Dedicated Server (`--headless`) + Listen-Server (Host) | P2P Mesh / Autorité distribuée / Migration d'hôte |
| **Physique prédite** | Cinématique (`body_test_motion`, gravité, pentes, raycasts) | Rollback complet `RigidBody3D` dynamiques |
| **Transport** | `GodotUdpTransport` + `QuicNetTransport` (WAN, dual-stack) | NAT Traversal (STUN/ICE/hole-punching), ENet, SteamSockets |
| **Réplication** | SoA `NetBatch` (POD C++ + propriétés custom Godot) + `NetRPC` | Delta compression avancée, Interest Management spatial |
| **Lissage client** | Interpolation entités distantes + Prédiction/Réconciliation | Buffer de snapshots anti-jitter + *error smoothing* sur correction |
| **Serveur C++ pur** | `NetWorldCore` compilable sans Godot (tests unitaires) | DGS standalone C++ complet avec backend physique hors-Godot |

---

## 5. Feuille de Route Incrémentale — v0.1.0

Chaque étape doit laisser le projet **compilable, testable et fonctionnel** :

### Étape 1 — Purge du Gameplay dans `NetWorldCore`, Ownership, Simulation Générique & 2 Pipelines ✅
- [x] Corriger les 2 micro-bugs de la session #06 (`if (pos && rot)` dans [ClientRole.cpp](../src/core/roles/ClientRole.cpp), aligner les 4 arguments du signal `entity_spawned` dans [Networld.cpp](../src/godot/Networld.cpp)).
- [x] Retirer `"ServerPlayer"`, l'auto-spawn et `MovementSim.h` de `src/core/` (déplacé dans [DemoMovementSim.h](../src/godot/demo/DemoMovementSim.h)).
- [x] Implémenter **Contrat 1** : `PEER_NONE = 0` / `PEER_SERVER = 1` / clients `>= 2`, composant POD `NetOwnership`, `HostMode` (`Dedicated` vs `Listen`), événements `peer_connected` / `peer_disconnected` et helper `destroy_entities_owned_by(peer_id)`.
- [x] Implémenter **Contrat 2** : `WelcomeMsg { assigned_peer_id, server_tick }`, `SpawnParams` + `SpawnEntityMsg { entity_id, type_id, owner_peer_id, position, rotation, predicted }` et spawn/despawn piloté par l'extérieur (`spawn_networked_entity` / `despawn_networked_entity`).
- [x] Implémenter **Contrat 3** : `InputPayload` inline fixe (`64 octets`, 0 allocation), `InputMsg { seq, target_entity_id, payload }` vérifié par ownership, file d'inputs bornée côté serveur (anti-speedhack) et `register_entity_simulator(type_id, callback)` avec `SimContext`.
- [x] Implémenter **Contrat 4** : supprimer `ApplyGravity`/`ApplyMovement` de démo du Core, séparer `step_simulation(fixed_dt)` (`_physics_process` → `sim_pipeline_` / phase `NetFixedSim`) et `step_visual(delta)` (`_process` → `ecs_.progress(delta)` avec `NetInterpolate` → `NetCollectViews` + `CollectDirectViews .without<InterpolationState>()`), tout en conservant Flecs Explorer (`flecs::Rest`) actif.

### Étape 2 — Interface Physique `INetPhysics` (Cinématique) & `GodotPhysicsBridge` ✅
- [x] Concevoir [INetPhysics.h](../src/core/physics/INetPhysics.h) + [DefaultKinematicsPhysics.h](../src/core/physics/DefaultKinematicsPhysics.h) dans `src/core/physics/` et injecter `INetPhysics&` dans `SimContext`.
- [x] Implémenter [GodotPhysicsBridge.h](../src/godot/physics/GodotPhysicsBridge.h) sur `PhysicsServer3D` (`body_test_motion`, `PhysicsDirectSpaceState3D`) dans `src/godot/physics/`.
- [x] Valider prédiction + réconciliation avec un vrai sol, des murs (`StaticBody3D`), plateforme et gravité/saut dans `demo/` (Listen-Server + Dedicated `--headless`).

### Étape 3A — Intégration QUIC (`QuicNet` → `QuicNetTransport`) ✅
- [x] Découpler le cœur QUIC en C++ pur réutilisable (`Socket`, `QuicTime`, `QuicConnection`, `QuicServerCore`, `QuicClientCore`, 0 `godot-cpp`) et convertir `QuicServer`/`QuicClient` de `QuicNetworkGodot` en fins wrappers GDExtension.
- [x] Corriger les 3 points critiques de `QuicConnection` : framing *length-prefixed* sur QUIC Streams, file d'attente sortante `pending_streams` sur congestion/flow-control, cohérence `max_datagram_frame_size` + `get_max_datagram_payload()`.
- [x] Extraire ce cœur dans le dépôt autonome **`QuicNet`** (`include/quicnet/`, `src/`, `SConscript`, `scripts/build_deps.ps1/.sh` en `/MT`), migrer/valider `QuicNetworkGodot` dessus et ajouter `thirdparty/QuicNet` en sous-module dans `Networld`.
- [x] Moderniser [INetTransport.h](../src/core/net/INetTransport.h) (`namespace networld`, `std::span`, `get_max_unreliable_payload`, cycle `CONNECTED`/`DISCONNECTED`).
- [x] Implémenter [QuicNetTransport](../src/godot/transport/QuicNetTransport.h) dans `src/godot/transport/` + option de build `use_quic=yes/no` dans [SConstruct](../SConstruct) via `SConscript("thirdparty/QuicNet/SConscript", ...)`.
- [x] Valider Dedicated (`--headless`) + Listen-Server + Clients sur QUIC (avec `ProjectSettings` certificats et fix handshake `client_connected_`).

### Étape 3B — Observabilité (`NetLogger`), Passe C++20 Moderne & Documentation Doxygen
- [x] Implémenter `NetLogger` + `ILogSink` (`StdoutSink`, `FileSink`, `RingBufferSink`) dans `src/core/log/` et `GodotSink` dans `src/godot/log/`, switch compile-time shipping `NETWORLD_ENABLE_LOGGING`, suivi atomique du tick, et migrer les logs existants.
- [ ] Passe de nettoyage C++20 moderne sur `src/core/` (`requires` sur `InputPayload`, `constexpr`/`noexcept`/`operator== = default` sur `Vec3`/`Quat`, `std::span` dans `deserialize_buffer`, `std::string_view`, `[[nodiscard]]`, uniformisation gardes `NETWORLD_*` & placement de `NetRegistry`/`NetBatch`/`serialize_batch`/`deserialize_buffer` dans `namespace networld`) + validation `template_release`.
- [x] Documenter toutes les interfaces publiques (`src/core/` + `src/godot/`) au format Doxygen, traduire les commentaires en anglais et configurer `Doxyfile` (génération validée à 0 warning/erreur).

### Étape 3C — `NetRPC` & Briques Godot (Couche 2)
- [ ] Implémenter `NetRPC` (format wire `PacketId::RPC`, routage `Server` / `Owner` / `Multicast`, contrôle d'ownership, fiable via QUIC Streams ou non fiable via Datagrams).
- [ ] Créer les briques Godot C++ : `NetSpawner` (`type_id ↔ PackedScene`), `NetEntity`, `NetSynchronizer` (composants C++ + propriétés custom GDScript/C#).

### Étape 4 — Gameplay Framework C++ (Couche 3), Outils Éditeur, Documentation & Split v0.1.0
- [ ] Implémenter en C++ (`GDVIRTUAL`) : `NetGameMode`, `NetGameState`, `NetPlayerState`, `NetPlayerController`, `NetPawn` / `NetCharacter`.
- [ ] Ajouter `NetStats`, moniteurs custom Godot (`Performance::add_custom_monitor`) et panneau `EditorDebuggerPlugin` (logs filtrables + métriques multi-instances).
- [ ] Construire une scène démo v0.1.0 propre, jouable en **Listen-Server** et en **Dedicated Server (`godot --headless`)**.
- [ ] Générer/rédiger la documentation d'architecture & guide de démarrage du Gameplay Framework (depuis Doxygen + guides).
- [ ] Finaliser le découpage physique en 4 dépôts publics (`Networld`, `GodotNetworld`, `QuicNet` déjà extrait en sous-module, et `QuicNetworkGodot`).

---

## 6. Contrats Validés pour l'Étape 1

Les 4 contrats suivants sont figés et prêts pour l'implémentation de l'Étape 1 :

1. **Contrat `Peer`, `HostMode` & `Ownership` :**
   - IDs : `PEER_NONE = 0` *(ownership monde/serveur ; `PEER_BROADCAST = 0` sur `send()`)*, `PEER_SERVER = 1` *(pair local en `HostMode::Listen`)*, clients distants `>= 2`.
   - Ownership stocké en composant POD `NetOwnership { uint32_t owner_peer_id = PEER_NONE; }` (zéro fragmentation d'archétype SoA, sérialisable nativement).
   - `HostMode::Listen` émet `peer_connected(PEER_SERVER, is_local = true)` au démarrage ; `HostMode::Dedicated` n'émet rien tant qu'aucun client ne se connecte.
   - Sur `peer_disconnected(peer_id)`, le Core laisse le jeu décider et fournit `destroy_entities_owned_by(peer_id)`.
2. **Contrat de Spawn & `WelcomeMsg` :**
   - `WelcomeMsg { uint32_t assigned_peer_id; uint32_t server_tick; }` envoyé dès la connexion d'un client.
   - `SpawnParams` / `SpawnEntityMsg` portent `{ entity_id, type_id, owner_peer_id, position, rotation, predicted }` ; `SpawnEntityMsg` est identique pour tous les pairs.
   - `NetWorldCore::spawn_networked_entity(params)` / `despawn_networked_entity(id)` pilotés de l'extérieur.
3. **Contrat d'Input Générique & Step Unitaire Rejouable :**
   - `InputPayload { static constexpr size_t MAX_SIZE = 64; uint8_t size; std::array<uint8_t, 64> data; }` (inline, 0 allocation heap).
   - `InputMsg { uint64_t seq; uint64_t target_entity_id; InputPayload payload; }` avec vérification d'ownership côté serveur et file d'inputs bornée consommée à `FIXED_DT` (anti-speedhack).
   - `register_entity_simulator(uint32_t type_id, EntitySimCallback)` avec `SimContext { NetWorldCore& core; float dt; uint64_t input_seq; bool is_replay; }`.
4. **Contrat Pipelines Flecs (`step_simulation` vs `step_visual`) :**
   - `step_simulation(fixed_dt)` (dans `_physics_process`) : Ingress C++ + Replay unitaire → exécution des simulateurs + `ecs_.run_pipeline(sim_pipeline_, fixed_dt)` (`NetFixedSim`) → Egress C++.
   - `step_visual(delta)` (dans `_process`) : `ecs_.progress(delta)` sur le pipeline visuel (`NetInterpolate` → `NetCollectViews`) afin de garder **Flecs Explorer (`flecs::Rest`)** actif.
   - Collecte des vues simplifiée en 2 systèmes toujours actifs : `CollectInterpolatedViews` et `CollectDirectViews` (`.without<InterpolationState>()`), supprimant `set_simulation_systems_enabled` / `set_interpolation_systems_enabled` ainsi que `ApplyGravity`/`ApplyMovement` de démo.

---

## 7. Contrats Validés pour l'Étape 3A (QUIC & `QuicNet`)

Basés sur l'audit de `QuicNetworkGodot` et l'extraction du dépôt autonome **`QuicNet`**, les 4 contrats suivants cadrent l'intégration QUIC dans l'écosystème à 4 dépôts :

1. **Contrat de Découplage (`QuicNet` en dépôt C++ pur autonome) ✅ :**
   - `Socket`, `QuicTime`, `QuicConnection`, `QuicServerCore` et `QuicClientCore` (`namespace quicnet`, 0 dépendance Godot) vivent dans le dépôt indépendant **`QuicNet`** (`include/quicnet/`, `src/`).
   - Les nœuds GDExtension `QuicServer` / `QuicClient` dans `QuicNetworkGodot` consomment `thirdparty/QuicNet` comme fins wrappers (~60 lignes) ; `QuicNetTransport` dans `Networld` consomme directement `QuicServerCore` / `QuicClientCore` depuis son propre sous-module `thirdparty/QuicNet` (zéro `Node`, zéro marshaling `PackedByteArray`).

2. **Contrat Protocole & Fiabilité dans `QuicConnection` ✅ :**
   - **Framing sur QUIC Streams (`reliable = true`) :** chaque message fiable est encadré en `[uint32_t length (LE)][uint8_t channel_id][payload]` avec un buffer de réassemblage par `stream_id` dans `cb_recv_stream_data` (gère la coalescence et la fragmentation inhérentes aux streams).
   - **File d'attente sortante sur Stream :** si `ngtcp2_conn_writev_stream` renvoie `nwrite <= 0` ou un écrit partiel (`pdatalen < vec.len`) sous contrôle de congestion, les octets restants sont mis en file `pending_streams` par stream et purgés lors des appels suivants à `write_packets(ts)`.
   - **PMTU & QUIC Datagrams (`reliable = false`, RFC 9221) :** alignement de `params.max_datagram_frame_size = 65535` côté réception et exposition de `MAX_DATAGRAM_PAYLOAD = 1150` / `size_t get_max_datagram_payload() const` dans `QuicConnection`.

3. **Contrat d'Évolution de [INetTransport.h](../src/core/net/INetTransport.h) ✅ :**
   - Placement dans `namespace networld` avec constantes `inline constexpr` (`PEER_NONE`, `PEER_BROADCAST`, `PEER_SERVER`).
   - Passage de `send()` sur `std::span<const uint8_t>` : `virtual bool send(uint32_t target_peer_id, NetChannel channel, std::span<const uint8_t> data) = 0;`.
   - Ajout de `virtual size_t get_max_unreliable_payload(uint32_t peer_id) const` (valeur par défaut prudente `1150` octets, surchargée par `QuicNetTransport` via `get_max_datagram_payload()`).
   - **Cycle de vie connexion :** `QuicNetTransport` émet `NetEvent::CONNECTED` sur `HandshakeCompletedCallback` et `NetEvent::DISCONNECTED` sur `CONNECTION_CLOSE` / idle timeout (`is_closed()`).

4. **Contrat Build SCons & Configuration TLS ✅ :**
   - Sous-module `thirdparty/QuicNet` dans `Networld` exposant son propre `SConscript` partagé + scripts de build CMake `scripts/build_deps.ps1` (runtime MSVC `/MT` pour compatibilité `godot-cpp`) et `scripts/build_deps.sh` (`-fPIC` sous Linux).
   - Option SCons dans [SConstruct](../SConstruct) : `use_quic=yes/no` (avec `SConscript("thirdparty/QuicNet/SConscript", variant_dir="build/thirdparty/QuicNet", duplicate=0, exports="env")` + define `NETWORLD_USE_QUIC`).
   - Configuration TLS (`cert_path`, `key_path`, `alpn`, `verify_peer` pour dev vs prod) encapsulée dans `QuicConfig` côté `QuicNetTransport` / Godot — jamais exposée dans `INetTransport`.

---

## 8. Contrats Préparés pour l'Étape 3C (`NetRPC`)

Pour garder `NetWorldCore` 100 % indépendant de Godot tout en offrant une API RPC ergonomique côté GDScript/C#/C++, le système `NetRPC` s'appuie sur les 4 contrats suivants :

1. **Contrat Wire (`PacketId::RPC = 7` dans [NetMessage.h](../src/core/net/NetMessage.h)) :**
   - `enum class RpcTarget : uint8_t { SERVER = 0, OWNER = 1, MULTICAST = 2, PEER = 3 };`
   - `enum class RpcPermission : uint8_t { OWNER_ONLY = 0, ANY_PEER = 1, SERVER_ONLY = 2 };`
   - `struct RpcMsg { uint64_t target_entity_id = 0; uint16_t rpc_id = 0; RpcTarget target = RpcTarget::SERVER; std::vector<uint8_t> payload; };`
   - `target_entity_id == 0` désigne un RPC global (session/world) ; sinon il porte l'ID **serveur** de l'entité ciblée (`ClientRole` traduit automatiquement `local_entity_id ↔ server_entity_id` via ses tables de mapping).

2. **Contrat Sécurité, Canal & `HostMode::LISTEN` :**
   - Chaque RPC enregistré déclare `{ RpcTarget target, NetChannel channel, RpcPermission permission }`.
   - Côté `ServerRole`, un RPC `SERVER` avec `OWNER_ONLY` vérifie `NetOwnership::owner_peer_id == sender_peer_id` avant exécution (anti-cheat) ; un RPC rejeté est logué via `NW_LOG_WARN(..., LogCategory::Rpc, ...)`.
   - Canal au choix par RPC : `NetChannel::RELIABLE_EVENTS` (QUIC Stream, défaut pour actions critiques) ou `NetChannel::UNRELIABLE_STATE` (QUIC Datagram, effets cosmétiques).
   - En `HostMode::LISTEN`, tout RPC destiné à `PEER_SERVER` (ou un `MULTICAST` incluant l'hôte) s'exécute directement en local sans sérialisation réseau inutile.

3. **Contrat Registre Core (`RpcRegistry` + `NetWorldCore` + `INetRole`) :**
   - `struct RpcContext { NetWorldCore& core; uint32_t sender_peer_id; uint64_t entity_id; };`
   - Enregistrement : `core.register_rpc(uint16_t rpc_id, RpcConfig cfg, RpcHandler handler)`.
   - Envoi : `core.send_rpc(uint64_t entity_id, uint16_t rpc_id, std::span<const uint8_t> payload)` et `core.send_rpc_to_peer(uint32_t target_peer_id, uint64_t entity_id, uint16_t rpc_id, std::span<const uint8_t> payload)`.
   - Routage intégré dans `ServerRole` et `ClientRole` via `PacketDispatcher::register_handler<RpcMsg>(...)`.

4. **Contrat Pont Godot (`NetWorld`) :**
   - Exposition GDScript/C# via `register_rpc(...)` / `send_rpc(entity_id, rpc_id, args: Array)` (ou signal `rpc_received`).
   - Sérialisation des arguments `Variant` entièrement encapsulée côté Godot (`UtilityFunctions::var_to_bytes` / `bytes_to_var`), `NetWorldCore` ne manipulant que des octets bruts.
