/*
 * This file is part of OpenTTD.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 * OpenTTD is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details. You should have received a copy of the GNU General Public License along with OpenTTD. If not, see <https://www.gnu.org/licenses/old-licenses/gpl-2.0>.
 */

/** @file modern_ui_skin.h Modern frosted-glass widget skinning for Godot 3D port. */

#ifndef MODERN_UI_SKIN_H
#define MODERN_UI_SKIN_H

#ifdef WITH_GODOT

#include "company_type.h"
#include "core/geometry_type.hpp"
#include "gfx_type.h"
#include "window_gui.h"
#include "window_type.h"

enum class ModernChromeIcon : uint8_t {
	Close,
	ShadeUp,
	ShadeDown,
	StickyOff,
	StickyOn,
	DefSize,
	Debug,
	ResizeLeft,
	ResizeRight,
};

enum class ModernArrowDir : uint8_t {
	Up,
	Down,
	Left,
	Right,
};

bool ModernUISkinActive();

void ModernDrawPanel(const Rect &r, Colours colour, FrameFlags flags);
void ModernDrawButton(const Rect &r, Colours colour, bool lowered);
void ModernDrawDisabledOverlay(const Rect &r);
void ModernDrawCaption(const Rect &r, Colours colour, Owner owner);
void ModernDrawChromeButton(const Rect &r, ModernChromeIcon icon, bool active);
void ModernDrawCloseGlyph(const Rect &r);
void ModernDrawArrowGlyph(const Rect &r, ModernArrowDir dir, uint8_t shade = 255);
void ModernDrawScrollbar(const Rect &r, bool horizontal, bool up_clicked, bool bar_dragged, bool down_clicked, int thumb_start, int thumb_end, int btn_size);
void ModernDrawFrame(const Rect &r, int text_left, int text_right, bool has_text);
void ModernDrawDropdownButton(const Rect &r, Colours colour, bool btn_clicked, bool dd_clicked, int dd_width, bool rtl);
void ModernDrawToggleSwitch(const Rect &r, bool state, bool clickable);
void ModernDrawTooltipBg(const Rect &r);
void ModernDrawListHighlight(const Rect &r);
void ModernDrawMatrixLines(const Rect &r, int num_columns, int num_rows, int col_width, int row_height);
void ModernDrawEditBoxBg(const Rect &r, bool focused);
void ModernRoundWindowCorners(const Window *w);

#endif /* WITH_GODOT */

#endif /* MODERN_UI_SKIN_H */
