# Journal de Développement (Devlog) — Networld

Bienvenue dans le dossier **Devlog** de **Networld**. Ce dossier te permet de garder une trace claire de toute l'architecture du projet et de savoir exactement où tu t'es arrêté à chaque session de code.

---

## 📌 Point de Reprise Rapide (À mettre à jour en fin de session)

- **Dernière mise à jour :** `2026-12-16` (`Networld` : `dev` `b177c0a` · `QuicNet` : `dev` `0fc13ba`)
- **État actuel :** **Étape 3A (QUIC) terminée** ; **Étape 3B presque bouclée** sur `dev` (`b177c0a`) : `NetLogger` + 4 sinks (`Stdout`, `File`, `RingBuffer`, `Godot`) validés en jeu avec suivi automatique du tick, et toute la codebase (`src/core/` + `src/godot/`) documentée en Doxygen (`Doxyfile`, 0 warning/erreur) avec commentaires anglais.
- **À faire immédiatement à la reprise (fin Étape 3B → Étape 3C) :**
  1. [ ] **Passe de modernisation C++20 sur `src/core/`** (`requires` sur `InputPayload`, `constexpr`/`noexcept` sur `Vec3`/`Quat`, `[[nodiscard]]`, `std::string_view`, uniformisation gardes d'inclusion) + validation `scons target=template_release` (shipping 0-log).
  2. [ ] **Étape 3C — Implémenter `NetRPC`** : `PacketId::RPC` / `RpcMsg`, `RpcRegistry`, routage `ServerRole` / `ClientRole` (ownership + `HostMode::LISTEN` + traduction d'IDs) et pont Godot (`var_to_bytes` / `bytes_to_var`) + validation en jeu dans `demo/`.
  3. [ ] **Suite Étape 3C — Briques Godot C++** : `NetSpawner`, `NetEntity`, `NetSynchronizer`.

---

## 📚 Index des Documents

| Fichier | Description |
| :--- | :--- |
| **[00_ARCHITECTURE_COMPLETE.md](./00_ARCHITECTURE_COMPLETE.md)** | **Bilan complet du projet (2 Nov → 12 Nov 2026)** : Architecture `Core` vs `Godot`, explication détaillée de chaque fichier, schémas Mermaid (Flux, Sérialisation SoA, Boucle `step`), et choix techniques. |
| **[ARCHITECTURE_V0_1.md](./ARCHITECTURE_V0_1.md)** | **Plan Directeur v0.1.0 (mis à jour le 16 Déc 2026)** : Écosystème 4 dépôts (`Networld`, `GodotNetworld`, `QuicNet`, `QuicNetworkGodot`), architecture 3 couches, QUIC, `INetPhysics`, `NetLogger`, contrats `NetRPC` et feuille de route en 4 étapes. |
| **[01_2026-11-13_transport_multi_clients.md](./01_2026-11-13_transport_multi_clients.md)** | **Session #01 (13 Nov 2026)** : Transport UDP multi-clients par `peer_id`, broadcast, timeouts et événements `NetEvent` sur `network-logic`. |
| **[02_2026-11-14_stream_et_packet_dispatcher.md](./02_2026-11-14_stream_et_packet_dispatcher.md)** | **Session #02 (14 Nov 2026)** : Migration C++20 (`SConstruct`), concepts (`NetStream.h`), `StreamWriter`/`StreamReader` et `PacketDispatcher`. |
| **[03_2026-11-16_netmessage_et_sync_entites.md](./03_2026-11-16_netmessage_et_sync_entites.md)** | **Session #03 (16 Nov 2026)** : Messages `NetMessage.h`, câblage `PacketDispatcher`/`NetEvent` dans `NetWorldCore`, mapping d'IDs Flecs et signaux Godot (`entity_spawned`/`entity_despawned`). |
| **[04_2026-11-17_keepalive_nettoyage_et_inputs.md](./04_2026-11-17_keepalive_nettoyage_et_inputs.md)** | **Session #04 (17 Nov 2026)** : Keepalive UDP (`KnockMsg`), nettoyage technique `Core`/`Godot`, et inputs joueur autoritaires (`InputMsg`) jusqu'à GDScript. |
| **[05_2026-11-18_propriete_locale_et_separation_roles.md](./05_2026-11-18_propriete_locale_et_separation_roles.md)** | **Session #05 (18 Nov 2026)** : Propriété locale (`is_owner` / `is_local` + caméra), interface `INetRole`, extraction `ServerRole`/`ClientRole` et séparation de la simulation Flecs. |
| **[06_2026-11-19_interpolation_rotation_et_prediction.md](./06_2026-11-19_interpolation_rotation_et_prediction.md)** | **Session #06 (19 Nov 2026)** : Cadence sync 20 Hz, interpolation client (`InterpolationState`), rotation en quaternions (`Quat`/`nlerp`), prédiction & réconciliation (`MovementSim.h`, `ack_input_seq`) et mode Host (Listen-Server). |
| **[07_2026-11-21_architecture_v0_1_et_core_generique.md](./07_2026-11-21_architecture_v0_1_et_core_generique.md)** | **Session #07 (21 Nov 2026)** : Architecture v0.1.0, contrats 1A (`Peer`/`Ownership`, `WelcomeMsg`, `InputPayload`, `INetRole`) et refonte `NetWorldCore` 1B (2 pipelines Flecs, registre de simulateurs). |
| **[08_2026-11-24_server_role_et_client_role.md](./08_2026-11-24_server_role_et_client_role.md)** | **Session #08 (24 Nov 2026)** : Refonte `ServerRole` 1C (Dedicated/Listen, file anti-speedhack + ownership) et `ClientRole` 1D (`WelcomeMsg`, garde-fou UDP, mapping bidirectionnel, replay générique). |
| **[09_2026-11-26_networld_godot_et_fin_etape_1.md](./09_2026-11-26_networld_godot_et_fin_etape_1.md)** | **Session #09 (25-26 Nov 2026)** : Correctifs `ClientRole` 1D, sortie de `DemoMovementSim.h`, refonte `NetWorld` 1E (API + 4 signaux + 2 boucles) et validation complète Étape 1 (`test_networld.gd`). |
| **[10_2026-12-01_reorg_et_physique_inetphysics.md](./10_2026-12-01_reorg_et_physique_inetphysics.md)** | **Session #10 (1 Déc 2026)** : Réorganisation `src/core/` & `src/godot/` + `SConstruct` récursif, `INetPhysics` (`std::variant`), `DefaultKinematicsPhysics`, câblage `Core`/Rôles et `GodotPhysicsBridge`. |
| **[11_2026-12-02_integration_physique_et_arene.md](./11_2026-12-02_integration_physique_et_arene.md)** | **Session #11 (2 Déc 2026)** : Intégration 2C — `GodotPhysicsBridge` dans `NetWorld`, *move-and-slide* + gravité + saut dans `DemoMovementSim.h` et arène de test dans `test_networld.gd`. |
| **[12_2026-12-03_audit_quic_et_plan_etape_3.md](./12_2026-12-03_audit_quic_et_plan_etape_3.md)** | **Session #12 (3 Déc 2026)** : Audit `QuicNetworkGodot`, mise à jour `ARCHITECTURE_V0_1.md` (v2 : 3A/3B/3C, `INetLogger`, contrats QUIC) et début découplage `QuicConnection` (WIP). |
| **[13_2026-12-07_decouplage_quic_core.md](./13_2026-12-07_decouplage_quic_core.md)** | **Session #13 (6–7 Déc 2026)** : Durcissement `QuicConnection` (PMTU, framing *length-prefixed*, `pending_streams`), `QuicTime`/`QuicClientCore`/`QuicServerCore` C++ purs, fins wrappers Godot et validation 2 clients. |
| **[14_2026-12-08_extraction_repo_quicnet.md](./14_2026-12-08_extraction_repo_quicnet.md)** | **Session #14 (8 Déc 2026)** : Extraction du cœur QUIC C++ pur dans le dépôt autonome `QuicNet` (`SConscript`, scripts CMake `/MT`), migration & validation `QuicNetworkGodot`, et ajout du submodule `thirdparty/QuicNet` dans `Networld`. |
| **[15_2026-12-10_integration_quic_net_transport.md](./15_2026-12-10_integration_quic_net_transport.md)** | **Session #15 (9–10 Déc 2026)** : Fin de l'Étape 3A — modernisation `INetTransport` (`std::span`), option SCons `use_quic`, `QuicNetTransport`, enregistrement `"QUIC"` + certificats `ProjectSettings` et validation en jeu. |
| **[16_2026-12-15_systeme_logging_netlogger.md](./16_2026-12-15_systeme_logging_netlogger.md)** | **Session #16 (15 Déc 2026)** : Début Étape 3B — `NetLogger` + `ILogSink` (`StdoutSink`, `FileSink`, `RingBufferSink`, `GodotSink`), switch shipping `NETWORLD_ENABLE_LOGGING` et câblage `Core`/`NetWorld`/Transports (WIP). |
| **[17_2026-12-16_finalisation_netlogger_et_doxygen.md](./17_2026-12-16_finalisation_netlogger_et_doxygen.md)** | **Session #17 (16 Déc 2026)** : Finalisation `NetLogger` (macros MSVC, tick atomique, flush `FileSink`), documentation Doxygen complète (`src/core/` + `src/godot/`, `Doxyfile`, commentaires anglais) et contrats `NetRPC`. |
| **[TEMPLATE_DEVLOG.md](./TEMPLATE_DEVLOG.md)** | **Modèle de session** à copier-coller à chaque nouvelle session de code (`01_YYYY-MM-DD_sujet.md`, `02_...`). |

---

## 🗂️ Historique des Sessions

| Session | Date | Durée | Sujet principal | Statut |
| :--- | :--- | :--- | :--- | :--- |
| **[#00](./00_ARCHITECTURE_COMPLETE.md)** | `2026-11-02` → `2026-11-12` | ~10 jours | Fondations GDExtension + Flecs, Sérialisation SoA (`NetBatch`), Découplage `NetWorldCore`, Singleton & `ProjectSettings` | 🟢 Terminé (nettoyage final fait en `ae905f5`) |
| **[#01](./01_2026-11-13_transport_multi_clients.md)** | `2026-11-13` | `3h 30m` | Transport UDP multi-clients (`peer_id`, broadcast, timeout, `NetEvent`) sur `network-logic` | 🟡 En cours (dispatcher / sync / spawn à faire) |
| **[#02](./02_2026-11-14_stream_et_packet_dispatcher.md)** | `2026-11-14` | `7h 47m` | Migration C++20, `NetStream` (concepts), `StreamWriter`/`StreamReader` et `PacketDispatcher` | 🟡 En cours (câblage dans `NetWorldCore` à faire) |
| **[#03](./03_2026-11-16_netmessage_et_sync_entites.md)** | `2026-11-16` | `4h 07m` | `NetMessage.h`, routage `PacketDispatcher` & `NetEvent` dans `NetWorldCore`, mapping d'IDs Flecs et signaux Godot | 🟡 En cours (keepalive client / despawn à stabiliser) |
| **[#04](./04_2026-11-17_keepalive_nettoyage_et_inputs.md)** | `2026-11-17` | `5h 24m` | Keepalive UDP, nettoyage Core/Godot, et inputs joueur autoritaires (`InputMsg`) jusqu'à GDScript | 🟢 Terminé (commit `c6e3a33`) |
| **[#05](./05_2026-11-18_propriete_locale_et_separation_roles.md)** | `2026-11-18` | `~6h 25m` | Propriété locale (`is_local`, suivi caméra) et séparation `INetRole` (`ServerRole` / `ClientRole`) | 🟢 Terminé (commit `786fdd2`) |
| **[#06](./06_2026-11-19_interpolation_rotation_et_prediction.md)** | `2026-11-19` | `~7h 30m` | Sync 20 Hz, interpolation client, rotation (`Quat`), prédiction/réconciliation (`MovementSim.h`) & Host jouable | 🟢 Terminé (commit `fea16ea`) |
| **[#07](./07_2026-11-21_architecture_v0_1_et_core_generique.md)** | `2026-11-21` | `~7h 55m` | Plan directeur v0.1.0, contrats 1A & refonte `NetWorldCore` 1B (2 pipelines Flecs, registre de simulateurs) | 🟡 WIP Étape 1 (commit `e1f49f1`) |
| **[#08](./08_2026-11-24_server_role_et_client_role.md)** | `2026-11-24` | `~3h 05m` | Refonte `ServerRole` (1C) & `ClientRole` (1D) découplés de tout gameplay | 🟡 WIP Étape 1 (commit `47b0c11`, 3 fixes 1D + 1E/1F à suivre) |
| **[#09](./09_2026-11-26_networld_godot_et_fin_etape_1.md)** | `2026-11-26` | `~2h 30m` | Correctifs `ClientRole` (1D), `DemoMovementSim.h`, refonte `NetWorld` (1E) & validation `test_networld.gd` (1F) | 🟢 Terminé — Étape 1 complète (commit `9a655bf`) |
| **[#10](./10_2026-12-01_reorg_et_physique_inetphysics.md)** | `2026-12-01` | `~4h 20m` | Réorganisation `src/`, `INetPhysics` (`std::variant`), `DefaultKinematicsPhysics`, câblage `Core`/Rôles & `GodotPhysicsBridge` | 🟡 WIP Étape 2 (commit `5e8ab58`, intégration `NetWorld`/`Demo` à suivre) |
| **[#11](./11_2026-12-02_integration_physique_et_arene.md)** | `2026-12-02` | `~2h 30m` | Intégration 2C : `GodotPhysicsBridge` dans `NetWorld`, *move-and-slide*/gravité/saut (`DemoMovementSim.h`) & arène (`test_networld.gd`) | 🟢 Terminé — Étape 2 complète et validée (commit `269f548`) |
| **[#12](./12_2026-12-03_audit_quic_et_plan_etape_3.md)** | `2026-12-03` | `5h 15m` | Audit `QuicNetworkGodot`, mise à jour `ARCHITECTURE_V0_1.md` (contrats 3A QUIC + `INetLogger`) & début découplage `QuicConnection` | 🟡 WIP Étape 3A (commit `8938d35`, session écourtée — reprise 3A à suivre) |
| **[#13](./13_2026-12-07_decouplage_quic_core.md)** | `2026-12-07` | `~5h 20m` | Durcissement `QuicConnection` (PMTU, framing, congestion), `QuicClientCore`/`QuicServerCore` C++ purs & wrappers Godot validés à 2 clients | 🟢 Terminé — Étape 3A Partie 1 validée (`QuicNetworkGodot` `8da28bf`) |
| **[#14](./14_2026-12-08_extraction_repo_quicnet.md)** | `2026-12-08` | `~2h 00m` | Extraction du dépôt C++ pur `QuicNet` (`SConscript`, `build_deps.ps1` `/MT`), migration `QuicNetworkGodot` validée & ajout submodule dans `Networld` | 🟢 Terminé — `QuicNet` prêt dans les 2 repos (`dev` `926179b`/`ed0570b`) |
| **[#15](./15_2026-12-10_integration_quic_net_transport.md)** | `2026-12-09` → `2026-12-10` | `~2 sessions` | Modernisation `INetTransport` (`std::span`), build `use_quic`, `QuicNetTransport` & certificats `ProjectSettings` validés en jeu | 🟢 Terminé — Étape 3A complète (`dev` `26e9fa6`) |
| **[#16](./16_2026-12-15_systeme_logging_netlogger.md)** | `2026-12-15` | `~6h 30m` | Système de logging `NetLogger` + `ILogSink` (`Stdout`, `File`, `RingBuffer`, `Godot`), switch shipping `NETWORLD_ENABLE_LOGGING` & intégration | 🟡 WIP Étape 3B (`implement-logger` `f5c27da` local — 4D/4E à finaliser) |
| **[#17](./17_2026-12-16_finalisation_netlogger_et_doxygen.md)** | `2026-12-16` | `~6h 20m` | Finalisation `NetLogger` (tick auto, `FileSink`, MSVC), doc Doxygen complète + commentaires anglais (`Doxyfile`) & contrats `NetRPC` | 🟢 Terminé (`dev` `b177c0a` — reste passe C++20 Core puis `NetRPC`) |
| *#18* | *À venir* | *—* | *Copier `TEMPLATE_DEVLOG.md` vers `18_YYYY-MM-DD_titre.md`* | *—* |

---

## 💡 Comment utiliser ce Devlog au quotidien ?

1. **Avant de coder (2 min) :**
   - Ouvre ce [README.md](./README.md) ou la section **« 5. Où j'en suis & Prochaine Session »** de ton dernier devlog pour te remettre immédiatement dans le bain.
2. **Pendant que tu codes :**
   - Duplique [TEMPLATE_DEVLOG.md](./TEMPLATE_DEVLOG.md) en le nommant par exemple `01_2026-11-13_spawn_entites.md` et note ton heure de début.
3. **En fin de session (5-10 min) :**
   - Note l'heure de fin et le temps passé.
   - Remplis ce que tu as fait, **pourquoi** tu as fait ces choix techniques, et surtout la section **« 5. Où j'en suis & Prochaine Session »**.
   - Mets à jour le bloc **📌 Point de Reprise Rapide** et le tableau **🗂️ Historique des Sessions** dans ce `README.md`.
