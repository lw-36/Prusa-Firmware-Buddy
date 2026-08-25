#include "hotend_temp_override.hpp"

#include <optional>
#include <marlin_server.hpp>
#include <utils/storage/strong_index_array.hpp>

namespace hotend_temp_override {

namespace {
    using OptionalTemps = StrongIndexArray<std::optional<int16_t>, PhysicalToolIndex::count, PhysicalToolIndex, PhysicalToolIndex::to_raw_static>;

    // RAM-only: per-print bookkeeping, not worth persisting across resets.

    // Active user override per tool, if any.
    OptionalTemps user_override {};

    // The tool's target, as last requested by a marked M104/M109.
    OptionalTemps tool_target_of_last_visit {};
} // namespace

void note_user_override(PhysicalToolIndex tool, int16_t temp) {
    user_override[tool] = temp;
}

int16_t resolve_gcode_target_temp(PhysicalToolIndex tool, int16_t requested_temp, bool is_tool_target) {
    if (!is_tool_target) {
        return requested_temp;
    }

    if (tool_target_of_last_visit[tool].has_value() && tool_target_of_last_visit[tool] != requested_temp) {
        // Gcode's own intent for this tool changed; the override no longer applies.
        user_override[tool] = std::nullopt;
    }
    tool_target_of_last_visit[tool] = requested_temp;

    // Restrict actually substituting the override to normal, unpaused printing. Preheat, filament
    // load/unload, calibration, nozzle-cleaning recovery, etc. all route their own M104/M109
    // requests through this same code, but they're deliberate, in-the-moment temperature choices
    // that a leftover print override must never silently clobber.
    const bool override_may_apply = marlin_server::is_printing() && !marlin_server::printer_paused_extended();

    if (override_may_apply && user_override[tool].has_value()) {
        return *user_override[tool];
    }
    return requested_temp;
}

void reset() {
    user_override.fill(std::nullopt);
    tool_target_of_last_visit.fill(std::nullopt);
}

} // namespace hotend_temp_override
