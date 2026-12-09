/*
 * This file is part of OpenTTD.
 * OpenTTD is free software; you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 2.
 * OpenTTD is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details. You should have received a copy of the GNU General Public License along with OpenTTD. If not, see <https://www.gnu.org/licenses/old-licenses/gpl-2.0>.
 */

/** @file modern_ui_skin.cpp Modern frosted-glass widget skinning implementation. */

#include "stdafx.h"
#include "modern_ui_skin.h"
#include "godot_3d_bridge.h"
#include "blitter/factory.hpp"
#include "company_func.h"
#include "gfx_func.h"
#include "palette_func.h"
#include "strings_func.h"
#include "video/godot_v.h"
#include "window_gui.h"
#include "zoom_func.h"

#include <algorithm>
#include <cmath>

#include "safeguards.h"

bool ModernUISkinActive()
{
	if (!Godot3DIsModernMenuEnabled()) return false;
	if (_cur_dpi == nullptr || _cur_dpi->dst_ptr == nullptr || _cur_dpi->zoom != ZoomLevel::Min) return false;
	Blitter *blitter = BlitterFactory::GetCurrentBlitter();
	return blitter != nullptr && blitter->GetScreenDepth() == 32;
}

namespace {

inline bool IsSubViewportTag(uint8_t a)
{
	return a >= 1 && a <= 6;
}

inline float ModernUIScale()
{
	return std::clamp(Godot3DGetUIScale(), 1.0f, 4.0f);
}

inline Colour *GetPixelPtr(const DrawPixelInfo *dpi, int px, int py)
{
	int lx = px - dpi->left;
	int ly = py - dpi->top;
	if (lx < 0 || ly < 0 || lx >= dpi->width || ly >= dpi->height) return nullptr;
	return reinterpret_cast<Colour *>(dpi->dst_ptr) + static_cast<ptrdiff_t>(ly) * dpi->pitch + lx;
}

inline void ClearAnimForPixel(const Colour *screen_px, VideoDriver_Godot *vd)
{
	if (vd == nullptr || _screen.dst_ptr == nullptr) return;
	uint8_t *anim = vd->GetAnimBuffer();
	int apitch = vd->GetAnimPitch();
	if (anim == nullptr || apitch <= 0) return;
	ptrdiff_t off = reinterpret_cast<const uint32_t *>(screen_px) - reinterpret_cast<const uint32_t *>(_screen.dst_ptr);
	if (off < 0) return;
	ptrdiff_t y = off / _screen.pitch;
	ptrdiff_t x = off % _screen.pitch;
	if (y >= 0 && y < _screen.height && x >= 0 && x < _screen.width) {
		anim[y * apitch + x] = 0;
	}
}

void ClearAnimInClippedRect(int x0, int y0, int w, int h)
{
	const DrawPixelInfo *dpi = _cur_dpi;
	if (dpi == nullptr || w <= 0 || h <= 0) return;
	Blitter *blitter = BlitterFactory::GetCurrentBlitter();
	if (!_screen_disable_anim && blitter != nullptr) {
		void *dst = reinterpret_cast<Colour *>(dpi->dst_ptr) + static_cast<ptrdiff_t>(y0 - dpi->top) * dpi->pitch + (x0 - dpi->left);
		blitter->DrawRect(dst, w, h, PixelColour{0});
	}
	if (auto *vd = dynamic_cast<VideoDriver_Godot *>(VideoDriver::GetInstance()); vd != nullptr) {
		uint8_t *anim = vd->GetAnimBuffer();
		int apitch = vd->GetAnimPitch();
		if (anim != nullptr && apitch > 0 && _screen.dst_ptr != nullptr) {
			Colour *first = reinterpret_cast<Colour *>(dpi->dst_ptr) + static_cast<ptrdiff_t>(y0 - dpi->top) * dpi->pitch + (x0 - dpi->left);
			ptrdiff_t off = reinterpret_cast<const uint32_t *>(first) - reinterpret_cast<const uint32_t *>(_screen.dst_ptr);
			ptrdiff_t sy0 = off / _screen.pitch;
			ptrdiff_t sx0 = off % _screen.pitch;
			if (sx0 >= 0 && sx0 + w <= apitch && sy0 >= 0 && sy0 + h <= _screen.height) {
				for (int dy = 0; dy < h; ++dy) {
					std::fill_n(anim + (sy0 + dy) * apitch + sx0, w, static_cast<uint8_t>(0));
				}
			}
		}
	}
}

inline Colour BlendOver(Colour dst, uint8_t r, uint8_t g, uint8_t b, uint8_t alpha)
{
	uint a = alpha;
	uint ia = 255 - a;
	return Colour(
		static_cast<uint8_t>((r * a + dst.r * ia) / 255),
		static_cast<uint8_t>((g * a + dst.g * ia) / 255),
		static_cast<uint8_t>((b * a + dst.b * ia) / 255),
		std::max(dst.a, alpha)
	);
}

void BlendPixel(int px, int py, uint8_t r, uint8_t g, uint8_t b, uint8_t alpha)
{
	if (alpha == 0) return;
	const DrawPixelInfo *dpi = _cur_dpi;
	Colour *p = GetPixelPtr(dpi, px, py);
	if (p == nullptr || IsSubViewportTag(p->a)) return;
	if (alpha >= 255) {
		*p = Colour(r, g, b, 255);
	} else {
		*p = BlendOver(*p, r, g, b, alpha);
	}
	auto *vd = dynamic_cast<VideoDriver_Godot *>(VideoDriver::GetInstance());
	ClearAnimForPixel(p, vd);
}

void FillRectRGBA(const Rect &r, Colour col)
{
	const DrawPixelInfo *dpi = _cur_dpi;
	if (dpi == nullptr) return;
	int x0 = std::max(r.left, dpi->left);
	int y0 = std::max(r.top, dpi->top);
	int x1 = std::min(r.right, dpi->left + dpi->width - 1);
	int y1 = std::min(r.bottom, dpi->top + dpi->height - 1);
	if (x0 > x1 || y0 > y1) return;

	int w = x1 - x0 + 1;
	int h = y1 - y0 + 1;
	ClearAnimInClippedRect(x0, y0, w, h);

	uint32_t raw = col.data;
	Colour *base = reinterpret_cast<Colour *>(dpi->dst_ptr);
	for (int py = y0; py <= y1; ++py) {
		Colour *row = base + static_cast<ptrdiff_t>(py - dpi->top) * dpi->pitch + (x0 - dpi->left);
		for (int i = 0; i < w; ++i) {
			if (!IsSubViewportTag(row[i].a)) row[i].data = raw;
		}
	}
}

void BlendRectRGBA(const Rect &r, uint8_t cr, uint8_t cg, uint8_t cb, uint8_t alpha)
{
	const DrawPixelInfo *dpi = _cur_dpi;
	if (dpi == nullptr || alpha == 0) return;
	int x0 = std::max(r.left, dpi->left);
	int y0 = std::max(r.top, dpi->top);
	int x1 = std::min(r.right, dpi->left + dpi->width - 1);
	int y1 = std::min(r.bottom, dpi->top + dpi->height - 1);
	if (x0 > x1 || y0 > y1) return;

	Colour *base = reinterpret_cast<Colour *>(dpi->dst_ptr);
	for (int py = y0; py <= y1; ++py) {
		Colour *row = base + static_cast<ptrdiff_t>(py - dpi->top) * dpi->pitch + (x0 - dpi->left);
		for (int i = 0; i <= x1 - x0; ++i) {
			if (!IsSubViewportTag(row[i].a)) {
				row[i] = BlendOver(row[i], cr, cg, cb, alpha);
			}
		}
	}
}

void FillRoundedRect(const Rect &r, float radius, Colour fill, Colour border, bool blend_edges = true)
{
	const DrawPixelInfo *dpi = _cur_dpi;
	if (dpi == nullptr || r.Width() <= 0 || r.Height() <= 0) return;

	int x0 = std::max(r.left, dpi->left);
	int y0 = std::max(r.top, dpi->top);
	int x1 = std::min(r.right, dpi->left + dpi->width - 1);
	int y1 = std::min(r.bottom, dpi->top + dpi->height - 1);
	if (x0 > x1 || y0 > y1) return;

	float half_w = static_cast<float>(r.Width()) * 0.5f;
	float half_h = static_cast<float>(r.Height()) * 0.5f;
	float rad = std::clamp(radius, 0.0f, std::min(half_w, half_h));
	float cx = static_cast<float>(r.left) + half_w;
	float cy = static_cast<float>(r.top) + half_h;
	float bx = half_w - rad;
	float by = half_h - rad;

	ClearAnimInClippedRect(x0, y0, x1 - x0 + 1, y1 - y0 + 1);

	float ui_s = ModernUIScale();
	float border_w = 1.1f * ui_s;
	Colour *base = reinterpret_cast<Colour *>(dpi->dst_ptr);
	for (int py = y0; py <= y1; ++py) {
		Colour *row = base + static_cast<ptrdiff_t>(py - dpi->top) * dpi->pitch + (x0 - dpi->left);
		float dy = std::abs(static_cast<float>(py) + 0.5f - cy) - by;
		for (int px = x0; px <= x1; ++px) {
			Colour &dst = row[px - x0];
			if (IsSubViewportTag(dst.a)) continue;
			float dx = std::abs(static_cast<float>(px) + 0.5f - cx) - bx;
			float qx = std::max(dx, 0.0f);
			float qy = std::max(dy, 0.0f);
			float dist = std::sqrt(qx * qx + qy * qy) + std::min(std::max(dx, dy), 0.0f) - rad;
			if (dist > 0.6f) continue;

			if (dist >= -border_w && border.a > 0) {
				float cov = std::clamp(0.6f - dist, 0.0f, 1.0f);
				if (blend_edges) {
					dst = BlendOver(dst, border.r, border.g, border.b, static_cast<uint8_t>(cov * border.a));
				} else {
					dst = Colour(border.r, border.g, border.b, static_cast<uint8_t>(cov * border.a));
				}
			} else {
				dst = fill;
			}
		}
	}
}

void DrawCircleAA(float cx, float cy, float radius, Colour col)
{
	int x0 = static_cast<int>(std::floor(cx - radius - 1.5f));
	int y0 = static_cast<int>(std::floor(cy - radius - 1.5f));
	int x1 = static_cast<int>(std::ceil(cx + radius + 1.5f));
	int y1 = static_cast<int>(std::ceil(cy + radius + 1.5f));
	for (int py = y0; py <= y1; ++py) {
		for (int px = x0; px <= x1; ++px) {
			float ddx = static_cast<float>(px) + 0.5f - cx;
			float ddy = static_cast<float>(py) + 0.5f - cy;
			float dist = std::sqrt(ddx * ddx + ddy * ddy) - radius;
			if (dist < 0.7f) {
				float cov = std::clamp(0.7f - dist, 0.0f, 1.0f);
				BlendPixel(px, py, col.r, col.g, col.b, static_cast<uint8_t>(cov * col.a));
			}
		}
	}
}

void DrawSegmentAA(float x0, float y0, float x1, float y1, float half_thick, Colour col)
{
	int minx = static_cast<int>(std::floor(std::min(x0, x1) - half_thick - 1.5f));
	int maxx = static_cast<int>(std::ceil(std::max(x0, x1) + half_thick + 1.5f));
	int miny = static_cast<int>(std::floor(std::min(y0, y1) - half_thick - 1.5f));
	int maxy = static_cast<int>(std::ceil(std::max(y0, y1) + half_thick + 1.5f));
	float vx = x1 - x0;
	float vy = y1 - y0;
	float len2 = vx * vx + vy * vy;

	for (int py = miny; py <= maxy; ++py) {
		for (int px = minx; px <= maxx; ++px) {
			float sx = static_cast<float>(px) + 0.5f - x0;
			float sy = static_cast<float>(py) + 0.5f - y0;
			float t = (len2 > 1e-4f) ? std::clamp((sx * vx + sy * vy) / len2, 0.0f, 1.0f) : 0.0f;
			float dx = sx - vx * t;
			float dy = sy - vy * t;
			float dist = std::sqrt(dx * dx + dy * dy) - half_thick;
			if (dist < 0.7f) {
				float cov = std::clamp(0.7f - dist, 0.0f, 1.0f);
				BlendPixel(px, py, col.r, col.g, col.b, static_cast<uint8_t>(cov * col.a));
			}
		}
	}
}

} // namespace

void ModernDrawPanel(const Rect &r, Colours colour, FrameFlags flags)
{
	float ui_s = ModernUIScale();
	int rim_w = std::max(1, static_cast<int>(std::lround(ui_s)));
	if (flags.Test(FrameFlag::Transparent)) {
		BlendRectRGBA(r, 8, 14, 24, 152);
		return;
	}
	if (flags.Test(FrameFlag::BorderOnly)) {
		Rect top{r.left, r.top, r.right, std::min(r.bottom, r.top + rim_w - 1)};
		Rect bot{r.left, std::max(r.top, r.bottom - rim_w + 1), r.right, r.bottom};
		Rect lft{r.left, r.top, std::min(r.right, r.left + rim_w - 1), r.bottom};
		Rect rgt{std::max(r.left, r.right - rim_w + 1), r.top, r.right, r.bottom};
		Colour bc(58, 82, 112, 245);
		FillRectRGBA(top, bc);
		FillRectRGBA(bot, bc);
		FillRectRGBA(lft, bc);
		FillRectRGBA(rgt, bc);
		return;
	}
	if (flags.Test(FrameFlag::Lowered) && flags.Test(FrameFlag::Darkened)) {
		FillRoundedRect(r, 6.0f * ui_s, Colour(9, 15, 25, 244), Colour(48, 68, 96, 250));
		return;
	}
	if (flags.Test(FrameFlag::Lowered)) {
		Colour bg(16, 26, 40, 240);
		if (colour == Colours::Green) bg = Colour(16, 86, 60, 244);
		FillRoundedRect(r, 5.0f * ui_s, bg, Colour(54, 78, 108, 248));
		return;
	}
	FillRectRGBA(r, Colour(14, 22, 34, 234));
	Colour rim(42, 60, 84, 240);
	FillRectRGBA({r.left, r.top, r.right, std::min(r.bottom, r.top + rim_w - 1)}, rim);
	FillRectRGBA({r.left, std::max(r.top, r.bottom - rim_w + 1), r.right, r.bottom}, rim);
	FillRectRGBA({r.left, r.top, std::min(r.right, r.left + rim_w - 1), r.bottom}, rim);
	FillRectRGBA({std::max(r.left, r.right - rim_w + 1), r.top, r.right, r.bottom}, rim);
}

void ModernDrawButton(const Rect &r, Colours colour, bool lowered)
{
	float ui_s = ModernUIScale();
	Rect br = (r.Width() >= 10 && r.Height() >= 10) ? r.Shrink(ScaleGUITrad(1)) : r;
	float rad = std::clamp(static_cast<float>(std::min(br.Width(), br.Height())) * 0.28f, 3.0f * ui_s, 7.0f * ui_s);

	Colour fill(29, 43, 63, 255);
	Colour border(74, 102, 138, 255);

	if (colour == Colours::Green || colour == Colours::DarkGreen) {
		fill = lowered ? Colour(24, 152, 104, 255) : Colour(18, 122, 84, 255);
		border = lowered ? Colour(115, 240, 190, 255) : Colour(68, 212, 154, 255);
	} else if (colour == Colours::Red) {
		fill = lowered ? Colour(192, 48, 62, 255) : Colour(156, 40, 52, 255);
		border = Colour(244, 114, 124, 255);
	} else if (lowered) {
		fill = Colour(16, 112, 184, 255);
		border = Colour(96, 204, 255, 255);
	} else if (colour == Colours::White) {
		fill = Colour(36, 52, 76, 255);
		border = Colour(92, 124, 164, 255);
	}

	FillRoundedRect(br, rad, fill, border);
}

void ModernDrawDisabledOverlay(const Rect &r)
{
	BlendRectRGBA(r, 8, 12, 20, 135);
}

void ModernDrawCaption(const Rect &r, Colours, Owner owner)
{
	int rim_w = std::max(1, static_cast<int>(std::lround(ModernUIScale())));
	FillRectRGBA(r, Colour(20, 32, 49, 246));
	FillRectRGBA({r.left, std::max(r.top, r.bottom - rim_w + 1), r.right, r.bottom}, Colour(56, 80, 112, 250));
	if (owner < MAX_COMPANIES) {
		PixelColour pc = GetColourGradient(_company_colours[owner], Shade::Normal);
		Colour c = _cur_palette.palette[pc.p];
		int bar_w = std::max(3, ScaleGUITrad(4));
		FillRectRGBA({r.left, r.top, std::min(r.right, r.left + bar_w), std::max(r.top, r.bottom - rim_w)}, Colour(c.r, c.g, c.b, 255));
	}
}

void ModernDrawChromeButton(const Rect &r, ModernChromeIcon icon, bool active)
{
	float ui_s = ModernUIScale();
	int rim_w = std::max(1, static_cast<int>(std::lround(ui_s)));
	FillRectRGBA(r, Colour(20, 32, 49, 246));
	FillRectRGBA({r.left, std::max(r.top, r.bottom - rim_w + 1), r.right, r.bottom}, Colour(56, 80, 112, 250));
	if (active) {
		Rect pill = r.Shrink(ScaleGUITrad(2));
		FillRoundedRect(pill, 4.0f * ui_s, Colour(16, 112, 184, 255), Colour(96, 204, 255, 255));
	}

	float cx = static_cast<float>(r.left + r.right + 1) * 0.5f;
	float cy = static_cast<float>(r.top + r.bottom + 1) * 0.5f;
	float s = std::clamp(static_cast<float>(std::min(r.Width(), r.Height())) * 0.25f, 3.0f * ui_s, 6.5f * ui_s);
	float lw = std::clamp(s * 0.22f, 0.75f * ui_s, 1.35f * ui_s);
	Colour fg(218, 232, 248, 245);
	if (active) fg = Colour(255, 255, 255, 255);

	switch (icon) {
		case ModernChromeIcon::Close:
			DrawSegmentAA(cx - s, cy - s, cx + s, cy + s, lw, fg);
			DrawSegmentAA(cx + s, cy - s, cx - s, cy + s, lw, fg);
			break;
		case ModernChromeIcon::ShadeUp:
			DrawSegmentAA(cx - s, cy + s * 0.4f, cx, cy - s * 0.6f, lw, fg);
			DrawSegmentAA(cx, cy - s * 0.6f, cx + s, cy + s * 0.4f, lw, fg);
			break;
		case ModernChromeIcon::ShadeDown:
			DrawSegmentAA(cx - s, cy - s * 0.4f, cx, cy + s * 0.6f, lw, fg);
			DrawSegmentAA(cx, cy + s * 0.6f, cx + s, cy - s * 0.4f, lw, fg);
			break;
		case ModernChromeIcon::StickyOff:
		case ModernChromeIcon::StickyOn:
			DrawCircleAA(cx, cy, s * 0.72f, active ? fg : Colour(96, 130, 168, 220));
			if (!active) DrawCircleAA(cx, cy, s * 0.34f, Colour(20, 32, 49, 255));
			break;
		case ModernChromeIcon::DefSize: {
			Rect box = {static_cast<int>(cx - s), static_cast<int>(cy - s), static_cast<int>(cx + s), static_cast<int>(cy + s)};
			FillRoundedRect(box, 2.0f, Colour(0, 0, 0, 0), fg);
			break;
		}
		case ModernChromeIcon::Debug:
			DrawCircleAA(cx - s * 0.55f, cy, s * 0.26f, fg);
			DrawCircleAA(cx + s * 0.55f, cy, s * 0.26f, fg);
			break;
		case ModernChromeIcon::ResizeRight:
			DrawSegmentAA(cx - s * 0.3f, cy + s * 0.9f, cx + s * 0.9f, cy - s * 0.3f, lw * 0.85f, Colour(145, 178, 214, 215));
			DrawSegmentAA(cx + s * 0.25f, cy + s * 0.9f, cx + s * 0.9f, cy + s * 0.25f, lw * 0.85f, Colour(145, 178, 214, 215));
			break;
		case ModernChromeIcon::ResizeLeft:
			DrawSegmentAA(cx + s * 0.3f, cy + s * 0.9f, cx - s * 0.9f, cy - s * 0.3f, lw * 0.85f, Colour(145, 178, 214, 215));
			DrawSegmentAA(cx - s * 0.25f, cy + s * 0.9f, cx - s * 0.9f, cy + s * 0.25f, lw * 0.85f, Colour(145, 178, 214, 215));
			break;
	}
}

void ModernDrawCloseGlyph(const Rect &r)
{
	float ui_s = ModernUIScale();
	float cx = static_cast<float>(r.left + r.right + 1) * 0.5f;
	float cy = static_cast<float>(r.top + r.bottom + 1) * 0.5f;
	float s = std::clamp(static_cast<float>(std::min(r.Width(), r.Height())) * 0.24f, 2.8f * ui_s, 6.0f * ui_s);
	float lw = std::clamp(s * 0.22f, 0.75f * ui_s, 1.3f * ui_s);
	Colour fg(218, 232, 248, 245);
	DrawSegmentAA(cx - s, cy - s, cx + s, cy + s, lw, fg);
	DrawSegmentAA(cx + s, cy - s, cx - s, cy + s, lw, fg);
}

void ModernDrawArrowGlyph(const Rect &r, ModernArrowDir dir, uint8_t shade)
{
	float ui_s = ModernUIScale();
	float cx = static_cast<float>(r.left + r.right + 1) * 0.5f;
	float cy = static_cast<float>(r.top + r.bottom + 1) * 0.5f;
	float s = std::clamp(static_cast<float>(std::min(r.Width(), r.Height())) * 0.24f, 2.8f * ui_s, 5.5f * ui_s);
	float lw = std::clamp(s * 0.26f, 0.75f * ui_s, 1.3f * ui_s);
	Colour col(shade, std::min<uint8_t>(255, shade), 255, 245);
	switch (dir) {
		case ModernArrowDir::Up:
			DrawSegmentAA(cx - s, cy + s * 0.45f, cx, cy - s * 0.55f, lw, col);
			DrawSegmentAA(cx, cy - s * 0.55f, cx + s, cy + s * 0.45f, lw, col);
			break;
		case ModernArrowDir::Down:
			DrawSegmentAA(cx - s, cy - s * 0.45f, cx, cy + s * 0.55f, lw, col);
			DrawSegmentAA(cx, cy + s * 0.55f, cx + s, cy - s * 0.45f, lw, col);
			break;
		case ModernArrowDir::Left:
			DrawSegmentAA(cx + s * 0.45f, cy - s, cx - s * 0.55f, cy, lw, col);
			DrawSegmentAA(cx - s * 0.55f, cy, cx + s * 0.45f, cy + s, lw, col);
			break;
		case ModernArrowDir::Right:
			DrawSegmentAA(cx - s * 0.45f, cy - s, cx + s * 0.55f, cy, lw, col);
			DrawSegmentAA(cx + s * 0.55f, cy, cx - s * 0.45f, cy + s, lw, col);
			break;
	}
}

void ModernDrawScrollbar(const Rect &r, bool horizontal, bool up_clicked, bool bar_dragged, bool down_clicked, int thumb_start, int thumb_end, int btn_size)
{
	FillRectRGBA(r, Colour(10, 16, 26, 238));
	if (horizontal) {
		Rect b1 = r.WithWidth(btn_size, false);
		Rect b2 = r.WithWidth(btn_size, true);
		if (up_clicked) FillRoundedRect(b1.Shrink(1), 4.0f, Colour(16, 112, 184, 255), Colour(96, 204, 255, 255));
		if (down_clicked) FillRoundedRect(b2.Shrink(1), 4.0f, Colour(16, 112, 184, 255), Colour(96, 204, 255, 255));
		ModernDrawArrowGlyph(b1, ModernArrowDir::Left, 205);
		ModernDrawArrowGlyph(b2, ModernArrowDir::Right, 205);

		Rect thumb = {thumb_start, r.top + 2, thumb_end, r.bottom - 2};
		if (thumb.Width() > 2 && thumb.Height() > 2) {
			FillRoundedRect(thumb, static_cast<float>(thumb.Height()) * 0.5f,
				bar_dragged ? Colour(48, 158, 230, 255) : Colour(76, 102, 136, 255),
				bar_dragged ? Colour(125, 220, 255, 255) : Colour(110, 142, 180, 220));
		}
	} else {
		Rect b1 = r.WithHeight(btn_size, false);
		Rect b2 = r.WithHeight(btn_size, true);
		if (up_clicked) FillRoundedRect(b1.Shrink(1), 4.0f, Colour(16, 112, 184, 255), Colour(96, 204, 255, 255));
		if (down_clicked) FillRoundedRect(b2.Shrink(1), 4.0f, Colour(16, 112, 184, 255), Colour(96, 204, 255, 255));
		ModernDrawArrowGlyph(b1, ModernArrowDir::Up, 205);
		ModernDrawArrowGlyph(b2, ModernArrowDir::Down, 205);

		Rect thumb = {r.left + 2, thumb_start, r.right - 2, thumb_end};
		if (thumb.Width() > 2 && thumb.Height() > 2) {
			FillRoundedRect(thumb, static_cast<float>(thumb.Width()) * 0.5f,
				bar_dragged ? Colour(48, 158, 230, 255) : Colour(76, 102, 136, 255),
				bar_dragged ? Colour(125, 220, 255, 255) : Colour(110, 142, 180, 220));
		}
	}
}

void ModernDrawFrame(const Rect &r, int text_left, int text_right, bool has_text)
{
	Rect inner = r.Shrink(ScaleGUITrad(1));
	if (has_text) inner.top = r.top + GetCharacterHeight(FontSize::Normal) / 2;
	Colour c(58, 82, 114, 240);
	if (has_text) {
		if (text_left > inner.left) FillRectRGBA({inner.left, inner.top, text_left - 2, inner.top}, c);
		if (text_right < inner.right) FillRectRGBA({text_right + 2, inner.top, inner.right, inner.top}, c);
	} else {
		FillRectRGBA({inner.left, inner.top, inner.right, inner.top}, c);
	}
	FillRectRGBA({inner.left, inner.bottom, inner.right, inner.bottom}, c);
	FillRectRGBA({inner.left, inner.top, inner.left, inner.bottom}, c);
	FillRectRGBA({inner.right, inner.top, inner.right, inner.bottom}, c);
}

void ModernDrawDropdownButton(const Rect &r, Colours, bool btn_clicked, bool dd_clicked, int dd_width, bool rtl)
{
	float ui_s = ModernUIScale();
	Rect br = (r.Width() >= 10 && r.Height() >= 10) ? r.Shrink(ScaleGUITrad(1)) : r;
	bool active = btn_clicked || dd_clicked;
	FillRoundedRect(br, 6.0f * ui_s,
		active ? Colour(16, 106, 174, 255) : Colour(24, 36, 54, 255),
		active ? Colour(96, 204, 255, 255) : Colour(74, 104, 142, 255));
	int div_x = rtl ? (br.left + dd_width) : (br.right - dd_width);
	FillRectRGBA({div_x, br.top + 3, div_x, br.bottom - 3}, Colour(66, 94, 130, 220));
	Rect arrow_r = rtl ? Rect{br.left, br.top, div_x, br.bottom} : Rect{div_x, br.top, br.right, br.bottom};
	ModernDrawArrowGlyph(arrow_r, ModernArrowDir::Down, 225);
}

void ModernDrawToggleSwitch(const Rect &r, bool state, bool clickable)
{
	float rad = static_cast<float>(r.Height()) * 0.5f;
	Colour track = state ? Colour(22, 148, 98, 255) : Colour(36, 52, 74, 255);
	Colour border = state ? Colour(72, 214, 156, 255) : Colour(82, 112, 148, 255);
	FillRoundedRect(r, rad, track, border);

	float knob_r = std::max(2.5f, rad - 3.0f);
	bool on_right = state ^ (_current_text_dir == TD_RTL);
	float kx = on_right ? (static_cast<float>(r.right) - rad + 0.5f) : (static_cast<float>(r.left) + rad - 0.5f);
	float ky = static_cast<float>(r.top + r.bottom + 1) * 0.5f;
	DrawCircleAA(kx, ky, knob_r, Colour(242, 248, 255, clickable ? 255 : 150));

	if (!clickable) {
		BlendRectRGBA(r, 10, 15, 24, 120);
	}
}

void ModernDrawTooltipBg(const Rect &r)
{
	FillRoundedRect(r, 7.0f * ModernUIScale(), Colour(14, 22, 35, 244), Colour(110, 178, 236, 235));
}

void ModernDrawListHighlight(const Rect &r)
{
	FillRoundedRect(r.Shrink(1, 0), 5.0f * ModernUIScale(), Colour(18, 108, 178, 248), Colour(96, 204, 255, 230));
}

void ModernDrawMatrixLines(const Rect &r, int num_columns, int num_rows, int col_width, int row_height)
{
	Colour lc(44, 62, 86, 240);
	int x = r.left;
	for (int ctr = num_columns; ctr > 1; ctr--) {
		x += col_width;
		FillRectRGBA({x, r.top + 2, x, r.bottom - 2}, lc);
	}
	int y = r.top;
	for (int ctr = num_rows; ctr > 1; ctr--) {
		y += row_height;
		FillRectRGBA({r.left + 2, y, r.right - 2, y}, lc);
	}
}

void ModernDrawEditBoxBg(const Rect &r, bool focused)
{
	FillRoundedRect(r.Shrink(ScaleGUITrad(1)), 6.0f * ModernUIScale(), Colour(9, 15, 25, 248),
		focused ? Colour(96, 204, 255, 255) : Colour(64, 90, 124, 245));
}

void ModernRoundWindowCorners(const Window *w)
{
	if (w == nullptr || w->window_class == WindowClass::MainWindow) return;
	const DrawPixelInfo *dpi = _cur_dpi;
	if (dpi == nullptr || dpi->dst_ptr == nullptr) return;
	if (w->width < 8 || w->height < 8) return;

	float ui_s = ModernUIScale();
	float rad = ((w->window_class == WindowClass::ToolTips || w->window_class == WindowClass::DropdownMenu) ? 7.0f : 10.0f) * ui_s;
	float half_w = static_cast<float>(w->width) * 0.5f;
	float half_h = static_cast<float>(w->height) * 0.5f;
	rad = std::min(rad, std::min(half_w, half_h));
	float bx = half_w - rad;
	float by = half_h - rad;

	int x0 = std::max(0, dpi->left);
	int y0 = std::max(0, dpi->top);
	int x1 = std::min(w->width - 1, dpi->left + dpi->width - 1);
	int y1 = std::min(w->height - 1, dpi->top + dpi->height - 1);
	if (x0 > x1 || y0 > y1) return;

	float rim_w = 1.3f * ui_s;
	int irad = static_cast<int>(std::ceil(rad)) + static_cast<int>(std::ceil(ui_s)) + 1;
	int skip_band = std::max(2, static_cast<int>(std::ceil(rim_w)) + 1);
	Colour *base = reinterpret_cast<Colour *>(dpi->dst_ptr);
	auto *vd = dynamic_cast<VideoDriver_Godot *>(VideoDriver::GetInstance());

	for (int py = y0; py <= y1; ++py) {
		bool in_top_bot_band = (py < irad) || (py > w->height - 1 - irad);
		Colour *row = base + static_cast<ptrdiff_t>(py - dpi->top) * dpi->pitch + (x0 - dpi->left);
		float dy = std::abs(static_cast<float>(py) + 0.5f - half_h) - by;

		for (int px = x0; px <= x1; ++px) {
			if (!in_top_bot_band && px >= skip_band && px <= w->width - 1 - skip_band) {
				px = w->width - 1 - skip_band;
				continue;
			}
			Colour &dst = row[px - x0];
			if (IsSubViewportTag(dst.a)) continue;

			float dx = std::abs(static_cast<float>(px) + 0.5f - half_w) - bx;
			float qx = std::max(dx, 0.0f);
			float qy = std::max(dy, 0.0f);
			float dist = std::sqrt(qx * qx + qy * qy) + std::min(std::max(dx, dy), 0.0f) - rad;

			if (dist > 0.5f) {
				dst.data = 0U;
				ClearAnimForPixel(&dst, vd);
			} else if (dist > -rim_w) {
				float cov = std::clamp(0.5f - dist, 0.0f, 1.0f);
				Colour rim = BlendOver(dst, 176, 214, 255, 68);
				uint8_t out_a = std::clamp<uint8_t>(static_cast<uint8_t>(std::round(cov * static_cast<float>(rim.a))), 7, 179);
				if (dist <= -0.35f) out_a = std::max<uint8_t>(out_a, rim.a);
				dst = Colour(rim.r, rim.g, rim.b, out_a);
				ClearAnimForPixel(&dst, vd);
			}
		}
	}
}
