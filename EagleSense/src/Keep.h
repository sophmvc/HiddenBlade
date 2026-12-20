// Hidden Blade - Eagle Sense (HiddenBladeEagle.dll)
// Copyright (C) 2026 stonicat
//
// This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public
// License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any
// later version.
//
// This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied
// warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License along with this program (LICENSE.txt). If not,
// see <https://www.gnu.org/licenses/>.
//
// Additional permission under GNU GPL version 3 section 7: the Modding Exception and the GPL-3.0 Linking Exception of
// CommonLibSSE-NG (see licenses/CommonLibSSE-NG_EXCEPTIONS.md) also apply to this program.

#pragma once
// Keeping the eagle colours through Scavenger Sense's full-screen grade.
//
// Scavenger Sense (postProcess = true) grades the finished frame from a callback on ImGui's background draw list, through
// SKSE Menu Framework. Its grade is one affine map of each pixel's colour. A callback of ours on the foreground draw list -
// which always runs after the background one - copies the frame and, inside the screen rectangles of the gold / red / blue
// people only, works the grade backwards; a pixel whose colour before the grade was that person's eagle colour gets that
// colour back. Everything else is left as Scavenger Sense made it.
//
// Nothing of Scavenger Sense is written to: the parameters of its grade are only read, from the copy its own pass keeps.
#include <cstdint>
#include <vector>

namespace Keep
{
	struct Rect
	{
		float x0, y0, x1, y1;   // 0..1 of the screen, origin top left
		int   kind;             // 1 gold, 2 red, 3 blue
		float ax = 0.f, ay = 0.f, az = 0.f;   // the person's feet, world units
		float height = 0.f;
		bool  whole = false;    // partly behind the camera: the rectangle is the whole screen (by depth only)
	};

	struct Config
	{
		bool          enable = true;
		bool          debug = false;       // matched pixels in flat magenta
		bool          depth = true;        // 1.0.7: find the people by the depth buffer (hue only when there is none)
		float         hueTolerance = 10.f; // degrees either side of the colour's hue
		float         minSaturation = 0.6f;
		float         minBrightness = 0.08f;
		float         gamut = 0.06f;       // how far outside 0..1 a worked-back colour may fall and still count
		std::uint32_t colour[4] = {};      // RRGGBB by kind
	};

	void Install();                           // once, data loaded: finds SKSE Menu Framework and registers the HUD element
	void Configure(const Config& a_config);   // main thread, any time
	void SetTargets(std::vector<Rect>&& a_rects, double a_now);   // main thread, each frame of a sweep
	void Clear();
}
