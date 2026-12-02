# Devlog #10 — Réorganisation de `src/`, Interface `INetPhysics` (2A) & `GodotPhysicsBridge` (2B)

| Métadonnées | Détails |
| :--- | :--- |
| **Date** | `2026-12-01` |
| **Heure (Début → Fin)** | `15:11` → `19:31` |
| **Temps passé** | `~4h 20m` |
| **Branche / Commit** | `integrate-physics-(step-2)` (`5e8ab58`) |
| **Statut de fin de session** | 🟡 En cours (WIP Étape 2 — 2A et `GodotPhysicsBridge` terminés ; intégration `NetWorld`, `DemoMovementSim` & `test_networld.gd` à finir) |

---

## 1. Contexte & Objectifs de la session
> *Où j'en étais en ouvrant le projet aujourd'hui, et qu'est-ce que je voulais accomplir pendant cette session ?*

L'**Étape 1** était entièrement terminée et validée (commit `6a70415`). Avant d'attaquer l'**Étape 2** (physique cinématique), l'objectif était d'abord de réorganiser proprement les dossiers sous `src/core/` et `src/godot/` par domaine métier, puis d'implémenter le contrat `INetPhysics` + son fallback `DefaultKinematicsPhysics` (**2A**), de câbler `NetWorldCore` et les rôles, et d'écrire `GodotPhysicsBridge` sur `PhysicsServer3D` (**2B**).

- [x] Réorganiser `src/core/` (`ecs/`, `roles/`, `net/`, `serialization/`, `physics/`) et `src/godot/` (`transport/`, `physics/`, `demo/`) + `SConstruct` récursif (`4c8e8e1`)
- [x] Implémenter **2A** : `INetPhysics` (avec `std::variant`), `DefaultKinematicsPhysics`, `PhysicsBody`, `SimContext` + câblage dans `NetWorldCore`, `ClientRole` et `ServerRole` (`d5b00d4` → `74a3a32`)
- [x] Implémenter `GodotPhysicsBridge` sur `PhysicsServer3D` (`5e8ab58`)
- [ ] Brancher `GodotPhysicsBridge` dans `NetWorld`, mettre à jour `DemoMovementSim.h` (gravité + saut + *move-and-slide*) et valider dans `demo/test_networld.gd` (**2C**)

---

## 2. Ce qui a été fait (Résumé des changements)
> *Liste claire des fonctionnalités ajoutées, modifiées ou supprimées.*

### Fichiers touchés
- **Réorganisation projet (`4c8e8e1`) :**
  - `src/core/` découpé en `ecs/` (`NetComponent.h`, `NetRegistry.h`), `roles/` (`INetRole.h`, `ServerRole`, `ClientRole`), `net/` (`INetTransport.h`, `NetMessage.h`, `PacketDispatcher`), `serialization/` (`NetStream.h`, `StreamWriter`, `StreamReader`, `NetBatch.h`, `serialization`, `deserialization`), avec `NetworldCore.h/.cpp` à la racine.
  - `src/godot/` découpé en `transport/` (`GodotUDPTransport`), `demo/` (`DemoMovementSim.h`), avec `Networld.h/.cpp` et `register_types.h/.cpp` à la racine.
  - `SConstruct` : ajout de `collect_cpp_sources()` (`os.walk`) pour compiler récursivement tous les `.cpp` sous `src/`.
  - Uniformisation des `#include` (relatifs à `src/core/` et `src/godot/`) et correction de deux écarts de casse (`Networld.h`, `GodotUDPTransport.h`).
- **`src/core/ecs/NetComponent.h` (`b7e296d`) :**
  - Ajout des helpers mathématiques sur `Vec3` (`dot`, `length_squared`, `length`, `normalized`), du composant `PhysicsBody { uint64_t handle = 0; }`, et de la référence `INetPhysics& physics` dans `SimContext`.
- **`src/core/physics/INetPhysics.h` (`d5b00d4`, `7a09d93`, `379ac1c`, `ce3b81a`) :**
  - Définition des formes via `std::variant<BoxShape, SphereShape, CapsuleShape>` (`PhysicsShapeDesc`), des structures `MotionResult` et `RaycastHit`, et de l'interface `INetPhysics` (`create_body`, `destroy_body`, `test_motion`, `raycast`, `shapecast`).
- **`src/core/physics/DefaultKinematicsPhysics.h/.cpp` (`d5b00d4`, `1f7f23e`, `ce3b81a`) :**
  - Implémentation neutre (*Null Object*) permettant à `NetWorldCore` de fonctionner et d'être testé en C++ pur sans dépendance moteur.
- **`src/core/NetworldCore.h/.cpp` (`b01c1cd`) & `src/core/roles/ClientRole.cpp`, `ServerRole.cpp` (`74a3a32`) :**
  - Ajout de `std::unique_ptr<INetPhysics> physics_` (déclaré **avant** `ecs_`), initialisé avec `DefaultKinematicsPhysics`, méthodes `set_physics()` / `get_physics()`, et observer Flecs `OnRemove` sur `PhysicsBody` pour libérer automatiquement les corps physiques à la destruction des entités.
  - Mise à jour des 4 instanciations de `SimContext` dans `ClientRole` et `ServerRole` pour injecter `core.get_physics()`.
- **`src/godot/physics/GodotPhysicsBridge.h/.cpp` (`5e8ab58`) :**
  - Implémentation de `INetPhysics` sur `PhysicsServer3D` et `PhysicsDirectSpaceState3D` :
    - Création des formes via `std::visit` + `overloaded` sur `PhysicsShapeDesc`.
    - Gestion du `space_rid_` via `set_space()` (mise à jour des corps existants) et libération des `RID` (`body_rid` + `shape_rid`) dans `destroy_body()` et `~GodotPhysicsBridge()`.
    - Réutilisation des `Ref<PhysicsTestMotionParameters3D>`, `Ref<PhysicsTestMotionResult3D>`, `Ref<PhysicsRayQueryParameters3D>` et `Ref<PhysicsShapeQueryParameters3D>` (0 allocation par tick).
    - Implémentation complète de `test_motion` (`body_test_motion`), `raycast` (`intersect_ray`) et `shapecast` (`cast_motion` + `get_rest_info`).

### Explication du fonctionnement
- **Physique cinématique stateless pour le replay :** `INetPhysics::test_motion()` prend explicitement `from_pos`, `from_rot` et `motion`. Pendant une réconciliation client, `ClientRole` peut ainsi rejouer `N` inputs d'affilée dans une même frame sur l'entité locale sans toucher à l'état global du monde physique Godot.
- **Découplage total `Core` / `Godot` :** `src/core/` ne manipule que des handles `uint64_t` opaques via `PhysicsBody`, tandis que `GodotPhysicsBridge` gère la correspondance vers les `RID` Godot et le `World3D`.

---

## 3. Choix Techniques & Architecture (Le "Pourquoi")
> *Pourquoi avoir codé ça de cette manière plutôt qu'une autre ? Quels compromis (performance, lisibilité, découplage) ont été faits ?*

- **Décision 1 : `std::variant<BoxShape, SphereShape, CapsuleShape>` pour `PhysicsShapeDesc`**
  - *Alternative envisagée :* Une struct plate avec `enum PhysicsShapeType` + tous les champs (`half_extents`, `radius`, `height`), ou une hiérarchie virtuelle sur le tas.
  - *Raison du choix :* Zéro allocation dynamique (stockage sur la pile), *type-safety* stricte (chaque forme ne porte que ses propres champs), et vérification d'exhaustivité à la compilation via `std::visit` + `overloaded` dans `GodotPhysicsBridge`.
- **Décision 2 : Garder `DefaultKinematicsPhysics` comme *Null Object* (sans embarquer de moteur physique dans `src/core/`)**
  - *Alternative envisagée :* Intégrer Jolt/Bullet par défaut dans `Networld`.
  - *Raison du choix :* Préserve la légèreté de `Networld` (STL + Flecs uniquement), garantit que `SimContext::physics` est une référence jamais nulle, et laisse la porte ouverte à un adaptateur optionnel `JoltPhysicsBridge` pour un futur DGS C++ standalone post-v0.1.0.
- **Décision 3 : Déclarer `physics_` avant `ecs_` dans `NetWorldCore` + observer Flecs `OnRemove`**
  - *Alternative envisagée :* Détruire les corps physiques manuellement dans chaque méthode de despawn.
  - *Raison du choix :* L'observer `OnRemove` garantit zéro fuite de `RID` quel que soit le chemin de destruction d'une entité, et l'ordre de déclaration (`physics_` avant `ecs_`) assure que `ecs_` est détruit *avant* `physics_` lors de `~NetWorldCore()`.

### Schéma d'architecture Physique (Étape 2)
```mermaid
flowchart LR
    SIM["DemoMovementSim / Simulateur"] --> CTX["SimContext (INetPhysics&)"]
    CTX --> CORE["NetWorldCore (unique_ptr<INetPhysics>)"]
    CORE -. "par défaut (0 Godot)" .-> DEF["DefaultKinematicsPhysics"]
    CORE --> BRIDGE["GodotPhysicsBridge (src/godot/physics)"]
    BRIDGE --> PS["PhysicsServer3D / PhysicsDirectSpaceState3D"]
```

---

## 4. Problèmes rencontrés & Solutions (Debugging)
> *Qu'est-ce qui a posé problème ou fait perdre du temps aujourd'hui, et comment ça a été résolu ?*

- **Problème 1 : `__resharper_unknown_type` généré par CLion dans `GodotPhysicsBridge.h`**
  - *Cause :* `compile_commands.json` n'était pas encore à jour après la réorganisation des dossiers et la création des nouveaux fichiers, empêchant CLion de résoudre `#include "ecs/NetComponent.h"` depuis `INetPhysics.h`.
  - *Solution :* Signatures corrigées manuellement (`networld::Vec3` / `networld::Quat`) et retrait de `using namespace networld;` dans le header.
- **Problème 2 : Checks `!data` / `!result` / `!rest` et fuites de `RID` repérés à la relecture de `GodotPhysicsBridge.cpp`**
  - *Cause :* `Dictionary` et `PackedFloat32Array` sont des types valeur en `godot-cpp` (pas d'opérateur `!`), et deux `return false` anticipés dans `shapecast()` quittaient avant `ps->free_rid(temp_shape_rid)`.
  - *Solution :* Remplacés par `.is_empty()`, réinitialisation systématique de `hit`/`out_result` en début de fonction, et libération garantie de `temp_shape_rid` sur tous les chemins de sortie avant le commit `5e8ab58`.

---

## 5. Où j'en suis & Prochaine Session (Reprise rapide)
> *LA section à relire en premier la prochaine fois que j'ouvre le projet !*

- **État exact du code en quittant :**
  - Branche `integrate-physics-(step-2)`, commit `5e8ab58` (`ADD GodotPhysicsBridge`).
  - Réorganisation de `src/` validée, **2A** complète (`INetPhysics`, `DefaultKinematicsPhysics`, `NetWorldCore`, `ClientRole`, `ServerRole`) et `GodotPhysicsBridge` implémenté et relu.
- **Prochaines étapes immédiates (Fin de l'Étape 2, ~1h15–1h45) :**
  1. [ ] Brancher `GodotPhysicsBridge` dans `src/godot/Networld.h/.cpp` (`core_.set_physics(...)`, `_notification` sur `NOTIFICATION_ENTER_TREE` / `EXIT_TREE` pour `set_space`, et paramètre `bool jump = false` sur `set_local_move_input`).
  2. [ ] Mettre à jour `src/godot/demo/DemoMovementSim.h` (`uint8_t jump = 0` dans `DemoMoveInput`, création paresseuse du `PhysicsBody`, gravité sur `Velocity3D`, boucle *move-and-slide* sur `sim.physics.test_motion`, et saut si `on_floor`).
  3. [ ] Enrichir `demo/test_networld.gd` (arène `StaticBody3D` sol + murs + plateforme dans `_ready()`, spawn à `y = 3.0`, envoi d'input à chaque `_physics_process` sans le `if dir.length_squared() > 0.0`).
  4. [ ] Compiler (`scons -j8` + regénérer `compile_commands.json`) et valider chute, murs et sauts en **Listen-Server + Client** et **Dedicated Server (`--headless`) + 2 Clients**.
- **Idées / Questions mises de côté pour plus tard :**
  - Post-v0.1.0 : un éventuel adaptateur optionnel `JoltPhysicsBridge : public INetPhysics` pour un Dedicated Server C++ standalone hors Godot.
