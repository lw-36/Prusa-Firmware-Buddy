/// @file
#pragma once

#include <cstdint>
#include <tool_index.hpp>

/// Lets a user-set nozzle target temperature (Tune menu) survive a toolchange back to that tool,
/// while still respecting a genuine change in what the gcode asks for that tool.
///
/// Only gcode requests that the slicer explicitly marks as the tool's target (M104/M109 `U`) are
/// subject to the override. Each marked request is compared against the one from the tool's
/// previous visit: the same value (or no previous visit) keeps the override, a different one drops
/// it. Unmarked requests
/// always pass through unchanged, so gcode without the marker behaves as if there was no override
/// mechanism at all.
namespace hotend_temp_override {

/// Call when a user directly sets @p tool's target temperature (e.g. from the Tune menu).
void note_user_override(PhysicalToolIndex tool, int16_t temp);

/// Call from gcode-driven temperature setters (M104/M109's S/R) with the value they were given,
/// instead of using that value directly.
/// @param is_tool_target whether gcode marked the request as the tool's target (M104/M109 `U`)
/// @return requested_temp, or an active override for @p tool that's still in effect (see above).
int16_t resolve_gcode_target_temp(PhysicalToolIndex tool, int16_t requested_temp, bool is_tool_target);

/// Forgets all overrides and gcode-request history. Call once at the start of every print.
void reset();

} // namespace hotend_temp_override
