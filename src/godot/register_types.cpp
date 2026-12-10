#include "register_types.h"

#include <gdextension_interface.h>
#include <godot_cpp/core/defs.hpp>
#include <godot_cpp/godot.hpp>

#include "transport/GodotUDPTransport.h"
#include "Networld.h"
#include "godot_cpp/classes/engine.hpp"
#include "godot_cpp/classes/project_settings.hpp"
#include "transport/QuicNetTransport.h"

using namespace godot;

static NetWorld* networld_instance = nullptr;

void initialize_networld_module(ModuleInitializationLevel p_level) {
    if (p_level != MODULE_INITIALIZATION_LEVEL_SCENE) {
        return;
    }

    ClassDB::register_class<NetWorld>();
    NetWorld::register_transport("Godot UDP", []() {
            return std::make_unique<GodotUdpTransport>();
        });

#ifdef NETWORLD_USE_QUIC
    NetWorld::register_transport("QUIC", []() {
        ProjectSettings *ps = ProjectSettings::get_singleton();
        QuicConfig config;

        if (ps->has_setting("network/networld/quic_cert_path")) {
            String cert = ps->globalize_path(ps->get_setting("network/networld/quic_cert_path"));
            config.cert_path = cert.utf8().get_data();
        }
        if (ps->has_setting("network/networld/quic_key_path")) {
            String key = ps->globalize_path(ps->get_setting("network/networld/quic_key_path"));
            config.key_path = key.utf8().get_data();
        }

        return std::make_unique<QuicNetTransport>(config);
    });
#endif

    networld_instance = memnew(NetWorld);
    Engine::get_singleton()->register_singleton("Networld",NetWorld::get_networld());


}

void uninitialize_networld_module(ModuleInitializationLevel p_level) {
    if (p_level != MODULE_INITIALIZATION_LEVEL_SCENE) {
        return;
    }
    Engine::get_singleton()->unregister_singleton("Networld");
    memdelete(networld_instance);
    networld_instance = nullptr;
}

extern "C" {
// Initialization.
GDExtensionBool GDE_EXPORT Networld(GDExtensionInterfaceGetProcAddress p_get_proc_address, const GDExtensionClassLibraryPtr p_library, GDExtensionInitialization *r_initialization) {
    godot::GDExtensionBinding::InitObject init_obj(p_get_proc_address, p_library, r_initialization);

    init_obj.register_initializer(initialize_networld_module);
    init_obj.register_terminator(uninitialize_networld_module);
    init_obj.set_minimum_library_initialization_level(MODULE_INITIALIZATION_LEVEL_SCENE);

    return init_obj.init();
}
}