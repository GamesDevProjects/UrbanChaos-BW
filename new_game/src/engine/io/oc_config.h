#ifndef ENGINE_IO_OC_CONFIG_H
#define ENGINE_IO_OC_CONFIG_H

#include <cfloat> // FLT_MAX
#include <climits> // INT_MIN / INT_MAX
#include <string>
#include <vector>

// OpenChaos config system.
// Reads/writes OpenChaos.config.json (next to the exe / working directory).
// On first run: creates the file with ALL known options populated from
// hardcoded defaults. On subsequent runs: loads whatever is in the file;
// missing keys silently use hardcoded defaults and are NOT re-added on save.
// All ENV_get_value_number / ENV_set_value_number calls delegate here.
//
// CLAMPING: the read functions take optional [lo, hi] bounds and clamp the
// returned value into that range. This guards against a user hand-editing
// the config with an out-of-range (but right-type) value — it is trimmed
// to the nearest valid bound instead of breaking the game. For a 0..1
// fraction pass (0.0f, 1.0f); for an unbounded value omit the bounds.

// Load config on startup. ini_path is the legacy config.ini path used for one-time migration.
void OC_CONFIG_load(const char* ini_path);

// Enable/disable writing the config to disk (default: enabled). Set to false
// before OC_CONFIG_load when the game data is missing, so the "files not found"
// startup path does not create or rewrite OpenChaos.config.json — the game
// never really started, so it must leave no trace. Values still resolve from
// in-memory defaults while disabled.
void OC_CONFIG_set_persistence(bool enabled);

// Read an integer value, clamped to [lo, hi]. Returns def (clamped) if the key is not present.
int OC_CONFIG_get_int(const char* section, const char* key, int def,
    int lo = INT_MIN, int hi = INT_MAX);

// Read a float value, clamped to [lo, hi]. Returns def (clamped) if the key is not present.
float OC_CONFIG_get_float(const char* section, const char* key, float def,
    float lo = -FLT_MAX, float hi = FLT_MAX);

// Read a string value. Returns def if the key is not present; a value of
// another type is reset to def and saved.
std::string OC_CONFIG_get_string(const char* section, const char* key, const char* def);

// Read a string array value. Returns true and populates `out` if the key
// exists and is a JSON array whose elements are all strings. Returns false
// without mutating `out` otherwise.
bool OC_CONFIG_get_string_list(const char* section, const char* key, std::vector<std::string>& out);

// Write a boolean value (as JSON true/false) and immediately flush to disk.
void OC_CONFIG_set_bool(const char* section, const char* key, bool value);

// Write an integer value and immediately flush to disk.
void OC_CONFIG_set_int(const char* section, const char* key, int value);

// Write a float value and immediately flush to disk.
void OC_CONFIG_set_float(const char* section, const char* key, float value);

// Write a string value and immediately flush to disk.
void OC_CONFIG_set_string(const char* section, const char* key, const char* value);

// Write a string array value and immediately flush to disk.
void OC_CONFIG_set_string_list(const char* section, const char* key, const std::vector<std::string>& values);

// Remove a key from a section if present and immediately flush to disk.
// Returns true if the key was removed, false if the section or key was absent.
bool OC_CONFIG_remove_key(const char* section, const char* key);

#endif // ENGINE_IO_OC_CONFIG_H
