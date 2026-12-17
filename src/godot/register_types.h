#ifndef REGISTER_TYPES_H
#define REGISTER_TYPES_H

#include <godot_cpp/core/class_db.hpp>

using namespace godot;

/** @brief Registers NetWorld classes, transports, and the engine singleton at SCENE initialization level. */
void initialize_networld_module(ModuleInitializationLevel p_level);
/** @brief Unregisters the NetWorld singleton and frees its instance on module shutdown. */
void uninitialize_networld_module(ModuleInitializationLevel p_level);

#endif // REGISTER_TYPES_H