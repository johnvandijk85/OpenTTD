#ifndef OPENTTD_GODOT_REGISTER_TYPES_H
#define OPENTTD_GODOT_REGISTER_TYPES_H

#include <godot_cpp/core/class_db.hpp>

void initialize_openttd_module(godot::ModuleInitializationLevel p_level);
void uninitialize_openttd_module(godot::ModuleInitializationLevel p_level);

#endif /* OPENTTD_GODOT_REGISTER_TYPES_H */
