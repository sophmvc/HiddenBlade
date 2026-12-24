	// ---- the selected throwable's icon and the gun's reticle (11-08): ImGui, as SKSE Menu Framework runs it (RegisterHudElement). Nothing here touches a Scaleform movie ----
	namespace hbui
	{
		struct ImVec2
		{
			float x, y;
		};
		struct ImVec4
		{
			float x, y, z, w;
		};
		struct ImDrawList;
		struct ImFont;
		struct ImGuiIO;
		using ImU32 = std::uint32_t;
#define HBUI_FUNCS(X)                                                                                                                                 \
	X(bool, igBegin, const char*, bool*, int)                                                                                                         \
	X(void, igEnd)                                                                                                                                    \
	X(void, igSetNextWindowPos, ImVec2, int, ImVec2)                                                                                                  \
	X(void, igSetNextWindowSize, ImVec2, int)                                                                                                         \
	X(ImDrawList*, igGetWindowDrawList)                                                                                                               \
	X(ImGuiIO*, igGetIO)                                                                                                                              \
	X(ImFont*, igGetFont)                                                                                                                             \
	X(void, ImDrawList_AddQuadFilled, ImDrawList*, ImVec2, ImVec2, ImVec2, ImVec2, ImU32)                                                             \
	X(void, ImDrawList_AddImage, ImDrawList*, void*, ImVec2, ImVec2, ImVec2, ImVec2, ImU32)                                                           \
	X(void, ImDrawList_AddText_FontPtr, ImDrawList*, ImFont*, float, ImVec2, ImU32, const char*, const char*, float, const ImVec4*)                  \
	X(void, ImDrawList_AddCircleFilled, ImDrawList*, ImVec2, float, ImU32, int)
#define HBUI_DECL(ret, name, ...)          \
	using name##_t = ret (*)(__VA_ARGS__); \
	name##_t name = nullptr;
		HBUI_FUNCS(HBUI_DECL)
#undef HBUI_DECL
		std::uint64_t (*RegisterHudElement)(void (*)()) = nullptr;
		void (*ImDrawList_AddLine)(ImDrawList*, ImVec2, ImVec2, ImU32, float) = nullptr;   // 11-11 the gun's line of the shot; optional (no line without it)
		bool (*IsAnyBlockingWindowOpened)() = nullptr;
		void (*ImDrawList_AddPolyline)(ImDrawList*, const ImVec2*, int, ImU32, int, float) = nullptr;
		void (*ImDrawList_AddConvexPolyFilled)(ImDrawList*, const ImVec2*, int, ImU32) = nullptr;

		bool Load()
		{
			HMODULE m = GetModuleHandleW(L"SKSEMenuFramework.dll");
			if (!m) {
				SKSE::log::info("hud: SKSE Menu Framework is not installed: no icon, HUD messages instead");
				return false;
			}
			bool ok = true;
#define HBUI_GET(ret, name, ...)                                 \
	name = reinterpret_cast<name##_t>(GetProcAddress(m, #name)); \
	if (!name) {                                                 \
		SKSE::log::warn("hud: missing export " #name);           \
		ok = false;                                              \
	}
			HBUI_FUNCS(HBUI_GET)
#undef HBUI_GET
			RegisterHudElement = reinterpret_cast<decltype(RegisterHudElement)>(GetProcAddress(m, "RegisterHudElement"));
			ImDrawList_AddLine = reinterpret_cast<decltype(ImDrawList_AddLine)>(GetProcAddress(m, "ImDrawList_AddLine"));
			if (!ImDrawList_AddLine)
				SKSE::log::warn("hud: no ImDrawList_AddLine - the gun's line of the shot is not drawn");
			IsAnyBlockingWindowOpened = reinterpret_cast<decltype(IsAnyBlockingWindowOpened)>(GetProcAddress(m, "IsAnyBlockingWindowOpened"));
			ImDrawList_AddPolyline = reinterpret_cast<decltype(ImDrawList_AddPolyline)>(GetProcAddress(m, "ImDrawList_AddPolyline"));
			ImDrawList_AddConvexPolyFilled = reinterpret_cast<decltype(ImDrawList_AddConvexPolyFilled)>(GetProcAddress(m, "ImDrawList_AddConvexPolyFilled"));
			if (!ImDrawList_AddPolyline || !ImDrawList_AddConvexPolyFilled)
				SKSE::log::warn("hud: no ImDrawList_AddPolyline / AddConvexPolyFilled - the grapple's mark stays the 3D dot");
			return ok && RegisterHudElement;
		}

		constexpr int         kIcons = 8;   // 11-21 + the throwing star, the crossbow, the gun (the wrist's icon: gun / sleep / frenzy); 11-26 + the parachute
		constexpr const char* kIconFile[kIcons] = { "knife", "smoke", "sleep", "frenzy", "shuriken", "crossbow", "gun", "chute" };
		constexpr int         kGunIcon = 6;
		constexpr int         kChuteIcon = 7;   // the wrist's 6
		REX::W32::ID3D11ShaderResourceView* g_icon[kIcons] = {};
		bool                  g_iconsTried = false;

		struct State
		{
			bool  on = false;       // worn and nothing in the way
			bool  bright = false;   // LT held / just chosen
			int   sel = 0;
			int   wsel = kGunIcon;   // 11-21 the wrist's icon: kGunIcon, 2 sleep, 3 frenzy
			int   count[kIcons] = {};
			int   bullets = -1;     // the gun's bullets carried (HudPoll); -1 = no bullet item (an old ESP): not shown
			bool  recent = true;    // 11-13 in a fight, or out of one / an item used less than kIconHideAfter ago: the dimmed icon stays
			bool  locked[kIcons] = {};   // 11-25 the star / the crossbow not earned yet (the preview greys them); 11-30 the corner's square too
			bool  noCount[kIcons] = {};  // 11-30 no number on it (the parachute with bUpdraftNeedsBomb=0)
		};
		constexpr double kIconHideAfter = 10.0;   // s after the fight ends / the last use of an item out of a fight: the icon and its numbers go
		std::mutex g_mx2;
		State      g_state;
		// 11-12 the Brotherhood's gauge (brotherhood.inc BhUpdate fills it): three slanted red slots above the item icon
		struct BhHud
		{
			bool  on = false;
			bool  bright = false;
			float charge = 0.f;      // 0-3
			float hold = -1.f;       // LT + Y held: 0-1 toward the storm, -1 not held
			float shake = 1e9f;      // s since "not now" (the gauge shakes 0.25 s)
			float flash = 1e9f;      // s since a slot filled
			int   flashSlot = -1;
			float offsetY = 105.f;
		} g_bh;
		float g_bhAlpha = 0.f;
		bool       g_ready = false;
		std::atomic<float> g_pulse{ 0.f };
		std::atomic<float> g_pulseW{ 0.f };
		std::atomic<double> g_polled{ -1e9 };
		std::atomic<bool>   g_grapplePrompt{ false };   // 11-23 grapple.inc: a top over the player's head - LB + RB at the top of the screen
		float               g_grappleA = 0.f;
		struct GrMark
		{
			bool  on = false;
			int   kind = 0;          // what LB + RB does: 0 up, 1 a bridge, 2 a rappel
			bool  pinned = false;    // over the head and off the screen: under the compass, slid to its side
			float x = 0.5f, y = 0.5f;   // on the screen (0 - 1), not pinned
			float side = 0.f;        // pinned: -1 (left) .. 1 (right)
			bool  nearOn = false;    // a bridge's near end on the screen
			float nx = 0.f, ny = 0.f;
			float appear = 1.f;      // 0 - 1 since this edge came (the corner ticks close in, then go)
			float keys = 0.f;        // 0 - 1 the keycaps (after the mark held fKeysAfter)
			bool  lost = false;      // only kept (not found just now; LB + RB still takes it): dashed, dimmer
			float fired = -1.f;      // 0 - 1 the shot (it shrinks, a ring goes out), -1 none
			float size = 15.f;       // [GrappleHud] fMarkSize: half the diamond's width, px at 1440 high
			float alpha = 0.9f;      // fMarkAlpha
		};
		std::mutex g_grMx;
		GrMark     g_gr;
		GrMark     g_grShown;   // the last one on (drawn while it fades out)
		float      g_grA = 0.f;
		bool       MarkReady() { return g_ready && ImDrawList_AddPolyline && ImDrawList_AddConvexPolyFilled; }
		// 11-25 the four-way preview (kb_bars.inc, the input's thread): V / B held on the keyboard, a D-pad layer held on the gamepad
		std::atomic<int>    g_padRope[2] = { 274, 275 };   // 3.0.1 the rope launcher's two buttons (grapple.inc)
		std::atomic<int>    g_pvBar{ -1 };      // -1 none, 0 the wrist's, 1 the tools'
		std::atomic<bool>   g_pvPad{ false };   // the gamepad's: A / B / X / Y on the sides
		std::atomic<double> g_pvSince{ 0. };    // opened at (GetTickCount64, s)
		std::atomic<int>    g_pvDir{ -1 };      // the keyboard's: the side the mouse points at (0 up, 1 right, 2 down, 3 left), -1 not yet
		std::atomic<float>  g_pvSx{ 0.f }, g_pvSy{ 0.f };   // ... the mouse's travel, -1 .. 1 (a dot in the middle)
		std::atomic<int>    g_pvKey{ 0 };       // ... the key's code (its letter in the middle)
		float               g_pvA = 0.f;
		int                 g_pvShownBar = -1;  // what is drawn while it fades out
		bool                g_pvShownPad = false;

		const char* KeyName(int a_code)
		{
			static constexpr const char* kRow1 = "QWERTYUIOP";   // 16-25
			static constexpr const char* kRow2 = "ASDFGHJKL";    // 30-38
			static constexpr const char* kRow3 = "ZXCVBNM";      // 44-50
			static char buf[8];
			buf[1] = 0;
			if (a_code >= 16 && a_code <= 25)
				buf[0] = kRow1[a_code - 16];
			else if (a_code >= 30 && a_code <= 38)
				buf[0] = kRow2[a_code - 30];
			else if (a_code >= 44 && a_code <= 50)
				buf[0] = kRow3[a_code - 44];
			else if (a_code >= 2 && a_code <= 11)
				buf[0] = "1234567890"[a_code - 2];
			else if (a_code >= 59 && a_code <= 68)
				std::snprintf(buf, sizeof(buf), "F%d", a_code - 58);
			else if (a_code >= 256 && a_code < 266)
				std::snprintf(buf, sizeof(buf), "M%d", a_code - 255);   // a mouse button
			else
				return "";
			return buf;
		}

		// a plain 32-bit RGBA .dds: 128 header bytes, then the pixels
		REX::W32::ID3D11ShaderResourceView* LoadIcon(const char* a_name)
		{
			namespace W = REX::W32;
			const std::string path = fmt::format("Data\\Interface\\HiddenBlade\\icons\\{}.dds", a_name);
			std::ifstream     f(path, std::ios::binary);
			if (!f) {
				SKSE::log::warn("hud: {} not found", path);
				return nullptr;
			}
			std::vector<char> d((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
			if (d.size() < 128 || std::memcmp(d.data(), "DDS ", 4) != 0)
				return nullptr;
			std::uint32_t h = 0, w = 0;
			std::memcpy(&h, d.data() + 12, 4);
			std::memcpy(&w, d.data() + 16, 4);
			if (d.size() < 128 + static_cast<std::size_t>(w) * h * 4)
				return nullptr;
			auto* device = RE::BSGraphics::Renderer::GetDevice();
			if (!device)
				return nullptr;
			W::D3D11_TEXTURE2D_DESC desc{};
			desc.width = w;
			desc.height = h;
			desc.mipLevels = 1;
			desc.arraySize = 1;
			desc.format = W::DXGI_FORMAT_R8G8B8A8_UNORM;
			desc.sampleDesc.count = 1;
			desc.usage = W::D3D11_USAGE_IMMUTABLE;
			desc.bindFlags = W::D3D11_BIND_SHADER_RESOURCE;
			W::D3D11_SUBRESOURCE_DATA init{ d.data() + 128, w * 4, 0 };
			W::ID3D11Texture2D*          tex = nullptr;
			W::ID3D11ShaderResourceView* view = nullptr;
			if (device->CreateTexture2D(&desc, &init, &tex) < 0 || !tex)
				return nullptr;
			const auto hr = device->CreateShaderResourceView(tex, nullptr, &view);
			tex->Release();
			return hr >= 0 ? view : nullptr;
		}

		constexpr ImU32 Col(int r, int g, int b, float a)
		{
			return static_cast<ImU32>(r) | (static_cast<ImU32>(g) << 8) | (static_cast<ImU32>(b) << 16) | (static_cast<ImU32>(std::clamp(a, 0.f, 1.f) * 255.f) << 24);
		}

		void Diamond(ImDrawList* dl, ImVec2 c, float r, ImU32 col)
		{
			ImDrawList_AddQuadFilled(dl, { c.x, c.y - r }, { c.x + r, c.y }, { c.x, c.y + r }, { c.x - r, c.y }, col);
		}

		// rappel), LB / RB keycaps beside it; over the head and off the screen: under the compass, slid to the spot's side, a little arrow over it.
		// Ticks close in as it comes; dashed while only kept (LB + RB still takes it); the shot: it shrinks, a ring goes out
		void GrPoly(ImDrawList* dl, const ImVec2* p, int n, ImU32 col, bool closed, float th)
		{
			ImDrawList_AddPolyline(dl, p, n, col, closed ? 1 : 0, th);   // ImDrawFlags_Closed
		}
		void GrDraw(ImDrawList* dl, const ImVec2& disp, float S, const GrMark& m, float A)
		{
			const float  a = A * m.alpha * (m.lost ? 0.5f : 1.f);
			const float  r0 = m.size * S;
			const float  r = m.fired >= 0.f ? r0 * (1.f - 0.6f * m.fired) : r0;
			const ImVec2 c = m.pinned ? ImVec2{ disp.x * 0.5f + m.side * disp.x * 0.16f, 140.f * S } : ImVec2{ m.x * disp.x, m.y * disp.y };
			const ImU32  white = Col(242, 242, 242, a), shade = Col(0, 0, 0, 0.5f * a);
			// a bridge: its near end (the rope pinned there) and a faint dashed line over to the far one
			if (m.nearOn && !m.pinned && m.fired < 0.f) {
				const ImVec2 n{ m.nx * disp.x, m.ny * disp.y };
				const float  rn = r0 * 0.45f;
				const ImVec2 dn[4] = { { n.x, n.y - rn }, { n.x + rn, n.y }, { n.x, n.y + rn }, { n.x - rn, n.y } };
				GrPoly(dl, dn, 4, shade, true, 3.f * S);
				GrPoly(dl, dn, 4, Col(242, 242, 242, 0.75f * a), true, 1.5f * S);
				const float dx = c.x - n.x, dy = c.y - n.y, len = std::hypot(dx, dy);
				const float from = rn * 1.6f, to = len - r0 * 1.3f, dash = 6.f * S;
				if (ImDrawList_AddLine && to > from + dash)
					for (float t = from; t < to; t += 2.f * dash) {
						const float t1 = std::min(t + dash, to);
						ImDrawList_AddLine(dl, { n.x + dx * t / len, n.y + dy * t / len }, { n.x + dx * t1 / len, n.y + dy * t1 / len }, Col(242, 242, 242, 0.35f * a), 1.5f * S);
					}
			}
			const ImVec2 d[4] = { { c.x, c.y - r }, { c.x + r, c.y }, { c.x, c.y + r }, { c.x - r, c.y } };   // clockwise on the screen
			ImDrawList_AddConvexPolyFilled(dl, d, 4, Col(14, 15, 18, 0.35f * a));
			if (m.lost && ImDrawList_AddLine) {   // dashed: two a side
				for (int i = 0; i < 4; ++i) {
					const ImVec2 p = d[i], q = d[(i + 1) % 4];
					const auto   at = [&](float t) { return ImVec2{ p.x + (q.x - p.x) * t, p.y + (q.y - p.y) * t }; };
					ImDrawList_AddLine(dl, at(0.f), at(0.38f), white, 2.f * S);
					ImDrawList_AddLine(dl, at(0.62f), at(1.f), white, 2.f * S);
				}
			} else {
				GrPoly(dl, d, 4, shade, true, 4.5f * S);
				GrPoly(dl, d, 4, white, true, 2.f * S);
			}
			// what LB + RB does
			const float g = r * 0.36f, th = 2.2f * S;
			if (m.kind == 1) {
				const ImVec2 shaft[2] = { { c.x - g, c.y }, { c.x + g, c.y } };
				const ImVec2 head[3] = { { c.x + g * 0.2f, c.y - g * 0.75f }, { c.x + g, c.y }, { c.x + g * 0.2f, c.y + g * 0.75f } };
				GrPoly(dl, shaft, 2, white, false, th);
				GrPoly(dl, head, 3, white, false, th);
			} else {
				const float  s = m.kind == 2 ? -1.f : 1.f;   // v: a rappel
				const ImVec2 v[3] = { { c.x - g, c.y + s * g * 0.5f }, { c.x, c.y - s * g * 0.6f }, { c.x + g, c.y + s * g * 0.5f } };
				GrPoly(dl, v, 3, white, false, th);
			}
			// coming: two corner ticks close in, then go
			if (m.appear < 1.f && m.fired < 0.f) {
				const float  t = m.appear, k = 1.f - std::min(1.f, t / 0.35f);
				const float  off = r * (1.45f + 0.9f * k * k), L = r * 0.75f;
				const float  ta = (t < 0.35f ? t / 0.35f : 1.f - (t - 0.35f) / 0.65f) * 0.6f * a;
				const ImVec2 tl[3] = { { c.x - off, c.y - off + L }, { c.x - off, c.y - off }, { c.x - off + L, c.y - off } };
				const ImVec2 br[3] = { { c.x + off, c.y + off - L }, { c.x + off, c.y + off }, { c.x + off - L, c.y + off } };
				GrPoly(dl, tl, 3, Col(242, 242, 242, ta), false, 1.5f * S);
				GrPoly(dl, br, 3, Col(242, 242, 242, ta), false, 1.5f * S);
			}
			// the shot: a ring goes out
			if (m.fired >= 0.f) {
				const float  R = r0 * (1.f + 1.2f * m.fired);
				const ImVec2 o[4] = { { c.x, c.y - R }, { c.x + R, c.y }, { c.x, c.y + R }, { c.x - R, c.y } };
				GrPoly(dl, o, 4, Col(255, 255, 255, (1.f - m.fired) * A * m.alpha), true, 2.f * S);
			}
			// over the head, off the screen: a little arrow up over it
			if (m.pinned) {
				const ImVec2 up[3] = { { c.x - 6.f * S, c.y - r - 6.f * S }, { c.x, c.y - r - 12.f * S }, { c.x + 6.f * S, c.y - r - 6.f * S } };
				GrPoly(dl, up, 3, Col(242, 242, 242, 0.8f * a), false, 2.f * S);
			}
			// LB / RB: two bumper-shaped keycaps (the outer top corner cut) on the right of it (on its left near the screen's right edge)
			if (m.keys > 0.01f && m.fired < 0.f) {
				const float ka = a * m.keys * 0.85f;
				const float u = S * m.size / 15.f;   // the keycaps grow with fMarkSize
				const float h = 18.f * u, w = 30.f * u, gap = 6.f * u, sl = 5.f * u, fs = 14.f * u;
				const float span = 2.f * w + gap;
				float       x = c.x + r + 10.f * S + (1.f - m.keys) * 6.f * S;
				if (x + span > disp.x - 8.f * S)
					x = c.x - r - 10.f * S - span;
				const float  y = c.y - h * 0.5f, x2 = x + w + gap;
				const ImVec2 lb[5] = { { x + sl, y }, { x + w, y }, { x + w, y + h }, { x, y + h }, { x, y + sl } };
				const ImVec2 rb[5] = { { x2, y }, { x2 + w - sl, y }, { x2 + w, y + sl }, { x2 + w, y + h }, { x2, y + h } };
				auto*        font = igGetFont();
				for (int i = 0; i < 2; ++i) {
					const ImVec2* k = i == 0 ? lb : rb;
					ImDrawList_AddConvexPolyFilled(dl, k, 5, Col(14, 15, 18, 0.6f * ka));
					GrPoly(dl, k, 5, Col(242, 242, 242, 0.7f * ka), true, 1.f * S);
					const char* t = PadShort(i == 0 ? g_padRope[0].load() : g_padRope[1].load());
					const float cx = (i == 0 ? x : x2) + w * 0.5f, tw = fs * 0.55f * static_cast<float>(std::strlen(t));   // about the text's width (no CalcTextSize export used)
					ImDrawList_AddText_FontPtr(dl, font, fs, { cx - tw * 0.5f, y + (h - fs) * 0.5f }, Col(242, 242, 242, ka), t, nullptr, 0.f, nullptr);
				}
			}
		}

		float g_alpha = 0.f;

		void Render()
		{
			State s;
			{
				std::scoped_lock lk(g_mx2);
				s = g_state;
			}
			GunHud gun;
			{
				std::scoped_lock lk(g_gunHudMx);
				gun = g_gunHud;
			}
			if (IsAnyBlockingWindowOpened && IsAnyBlockingWindowOpened())
				return;
			// the game paused (a menu, loading): HudPoll stops, and what it left must not stay on top
			if (std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count() - g_polled.load() > 0.25)
				return;
			if (!g_iconsTried) {
				g_iconsTried = true;
				int n = 0;
				for (int i = 0; i < kIcons; ++i)
					if ((g_icon[i] = LoadIcon(kIconFile[i])) != nullptr)
						++n;
				SKSE::log::info("hud: {} of {} icons loaded", n, kIcons);
			}
			const float want = !s.on ? 0.f : s.bright ? 1.f : (g_cfg.iconAlways && s.recent) ? 0.5f : 0.f;
			g_alpha += (want - g_alpha) * 0.16f;
			BhHud bhs;
			{
				std::scoped_lock lk(g_mx2);
				bhs = g_bh;
			}
			const float bhWant = !bhs.on ? 0.f : (bhs.bright || bhs.hold >= 0.f || bhs.shake < 0.3f) ? 1.f : 0.55f;
			g_bhAlpha += (bhWant - g_bhAlpha) * 0.16f;
			g_grappleA += ((g_grapplePrompt.load() ? 1.f : 0.f) - g_grappleA) * 0.14f;
			{
				GrMark gm;
				{
					std::scoped_lock lk(g_grMx);
					gm = g_gr;
				}
				if (gm.on)
					g_grShown = gm;
				g_grA += ((gm.on ? 1.f : 0.f) - g_grA) * (gm.on ? 0.4f : 0.3f);
			}
			{   // 11-25 the preview: once the key / D-pad has been held fPreviewDelay (a tap shows nothing)
				const int  bar = g_pvBar.load();
				const bool on = g_cfg.previewEnable && bar >= 0 && static_cast<double>(GetTickCount64()) * 0.001 - g_pvSince.load() >= g_cfg.previewDelay;
				if (on) {
					g_pvShownBar = bar;
					g_pvShownPad = g_pvPad.load();
				}
				g_pvA += ((on ? 1.f : 0.f) - g_pvA) * (on ? 0.35f : 0.3f);
			}
			if (g_alpha < 0.01f && !gun.on && g_bhAlpha < 0.01f && g_grappleA < 0.01f && g_pvA < 0.01f && g_grA < 0.01f)
				return;
			auto         io = reinterpret_cast<const char*>(igGetIO());
			const ImVec2 disp = *reinterpret_cast<const ImVec2*>(io + 8);
			igSetNextWindowPos({ 0, 0 }, 1, { 0, 0 });
			igSetNextWindowSize(disp, 1);
			igBegin("##HiddenBladeHud", nullptr, 43 | 4 | 128 | 256 | 196608 | 512 | 4096 | 8192);
			auto*       dl = igGetWindowDrawList();
			const float S = std::max(0.6f, disp.y / 1440.f);
			if (g_alpha >= 0.01f && s.sel >= 0 && s.sel < kIcons) {
				const float a = g_alpha;
				auto*       font = igGetFont();
				const float fs = 26.f * S;
				const float base = g_cfg.iconSize * S;
				// one item's diamond, picture and count (red at none). 11-21: the tool's on the right, the wrist's left of it
				const auto one = [&](int a_icon, float a_cx, float a_pulse) {
					const float size = base * (1.f + 0.18f * a_pulse);
					const float cy = disp.y - g_cfg.iconBottom * S - base * 0.5f;
					const int   n = s.count[a_icon];
					// number (the hot-air bombs': it opens in the air without one)
					const bool  locked = s.locked[a_icon];
					const ImU32 tint = locked ? Col(90, 90, 90, 0.7f * a) : n > 0 || g_cfg.throwFree || a_icon == kChuteIcon ? Col(240, 240, 240, a) : Col(120, 120, 120, a);
					Diamond(dl, { a_cx, cy }, size * 0.72f, Col(10, 10, 14, 0.78f * a));
					if (auto* v = g_icon[a_icon])
						ImDrawList_AddImage(dl, v, { a_cx - size * 0.5f, cy - size * 0.5f }, { a_cx + size * 0.5f, cy + size * 0.5f }, { 0, 0 }, { 1, 1 }, tint);
					if (locked || s.noCount[a_icon])
						return;
					const std::string txt = fmt::format("{}", n);
					const float       tx = a_cx + size * 0.32f, ty = cy + size * 0.28f;
					ImDrawList_AddText_FontPtr(dl, font, fs, { tx + 1, ty + 1 }, Col(0, 0, 0, a), txt.c_str(), nullptr, 0.f, nullptr);
					ImDrawList_AddText_FontPtr(dl, font, fs, { tx, ty }, n > 0 ? Col(255, 255, 255, a) : Col(230, 90, 80, a), txt.c_str(), nullptr, 0.f, nullptr);
				};
				const float cxTool = disp.x - g_cfg.iconRight * S - base * 0.5f;
				one(s.sel, cxTool, g_pulse.load());
				if (s.wsel >= 0 && s.wsel < kIcons)
					one(s.wsel, cxTool - base * 1.55f, g_pulseW.load());
			}
			if (gun.on && ImDrawList_AddLine && gun.lines > 0) {   // the line of the shot (gun.inc GunTraceLines), under the reticle
				const ImU32 lc = Col(255, 255, 255, gun.lineAlpha);
				const float th = (gun.lock >= 1.f ? 2.2f : 1.5f) * S;
				for (int i = 0; i < gun.lines; ++i)
					ImDrawList_AddLine(dl, { gun.line[i][0] * disp.x, gun.line[i][1] * disp.y }, { gun.line[i][2] * disp.x, gun.line[i][3] * disp.y }, lc, th);
			}
			if (gun.on) {
				// four little diamonds closing on the target; red when it is locked, grey out of range
				const ImVec2 c{ gun.target ? gun.x * disp.x : disp.x * 0.5f, gun.target ? gun.y * disp.y : disp.y * 0.5f };
				const float  r = (10.f + 42.f * (1.f - gun.lock)) * S, d = 6.f * S;
				const ImU32  col = gun.tooFar ? Col(150, 150, 150, 0.9f) : gun.lock >= 1.f ? Col(235, 60, 50, 1.f) : Col(245, 245, 245, 0.9f);
				Diamond(dl, { c.x, c.y - r }, d, col);
				Diamond(dl, { c.x + r, c.y }, d, col);
				Diamond(dl, { c.x, c.y + r }, d, col);
				Diamond(dl, { c.x - r, c.y }, d, col);
				ImDrawList_AddCircleFilled(dl, c, 2.f * S, col, 10);
			}
			if (g_bhAlpha >= 0.01f) {
				// right end on the icon's right edge, above its diamond; from the right: slot 3, 2, 1 (filled from the left)
				const float a = g_bhAlpha;
				const float w = 70.f * S, h = 9.f * S, gap = 4.f * S, slant = 4.f * S;
				float       right = disp.x - g_cfg.iconRight * S;
				const float bottom = disp.y - (g_cfg.iconBottom + bhs.offsetY) * S;
				if (bhs.shake < 0.25f)
					right += std::sin(bhs.shake * 70.f) * 5.f * S * (1.f - bhs.shake / 0.25f);
				const float left = right - (3.f * w + 2.f * gap);
				const auto  quad = [&](float x0, float x1, ImU32 c) {   // a slanted cell from x0 to x1 (at its foot)
					ImDrawList_AddQuadFilled(dl, { x0 + slant, bottom - h }, { x1 + slant, bottom - h }, { x1, bottom }, { x0, bottom }, c);
				};
				for (int i = 0; i < 3; ++i) {
					const float x0 = left + i * (w + gap), x1 = x0 + w;
					quad(x0 - 1.f * S, x1 + 1.f * S, Col(235, 235, 235, 0.35f * a));   // a thin light rim
					quad(x0, x1, Col(10, 10, 14, 0.75f * a));
					const float f = std::clamp(bhs.charge - static_cast<float>(i), 0.f, 1.f);
					if (f >= 0.999f)
						quad(x0, x1, Col(200, 30, 30, a));
					else if (f > 0.f)
						quad(x0, x0 + w * f, Col(110, 20, 20, a));
					if (i == bhs.flashSlot && bhs.flash < 0.35f)
						quad(x0, x1, Col(255, 255, 255, a * (1.f - bhs.flash / 0.35f)));
				}
				// the emblem: a red diamond left of the slots
				Diamond(dl, { left - 12.f * S, bottom - h * 0.5f }, 6.f * S, Col(200, 30, 30, a));
				// LT + Y held: a white line over the slots toward the storm
				if (bhs.hold >= 0.f) {
					const float x1 = left + (3.f * w + 2.f * gap) * bhs.hold;
					const ImU32 c = bhs.hold >= 1.f ? Col(255, 255, 255, a) : Col(245, 245, 245, 0.85f * a);
					if (ImDrawList_AddLine)
						ImDrawList_AddLine(dl, { left + slant, bottom - h - 4.f * S }, { x1 + slant, bottom - h - 4.f * S }, c, 2.f * S);
					else
						ImDrawList_AddQuadFilled(dl, { left + slant, bottom - h - 5.f * S }, { x1 + slant, bottom - h - 5.f * S }, { x1 + slant, bottom - h - 3.f * S },
							{ left + slant, bottom - h - 3.f * S }, c);
				}
			}
			if (g_grappleA >= 0.01f) {   // 11-23 the rope launcher: top centre, under the compass - a quiet pill, LB + RB (ASCII: the font has no CJK)
				const float a = g_grappleA;
				auto*       font = igGetFont();
				const float fs = 22.f * S;
				const std::string rope = std::string(PadShort(g_padRope[0].load())) + " + " + PadShort(g_padRope[1].load());
				const char* txt = rope.c_str();
				const float tw = fs * 0.52f * static_cast<float>(rope.size());   // about the text's width (no CalcTextSize export)
				const float cx = disp.x * 0.5f, ty = 118.f * S, padX = 16.f * S, padY = 5.f * S;
				const float x0 = cx - tw * 0.5f - padX, x1 = cx + tw * 0.5f + padX;
				ImDrawList_AddQuadFilled(dl, { x0, ty - padY }, { x1, ty - padY }, { x1, ty + fs + padY }, { x0, ty + fs + padY }, Col(10, 10, 14, 0.42f * a));
				Diamond(dl, { x0 + 7.f * S, ty + fs * 0.5f }, 3.5f * S, Col(235, 235, 235, 0.7f * a));
				ImDrawList_AddText_FontPtr(dl, font, fs, { cx - tw * 0.5f + 1.f, ty + 1.f }, Col(0, 0, 0, 0.7f * a), txt, nullptr, 0.f, nullptr);
				ImDrawList_AddText_FontPtr(dl, font, fs, { cx - tw * 0.5f, ty }, Col(240, 240, 240, 0.85f * a), txt, nullptr, 0.f, nullptr);
			}
			if (g_grA >= 0.01f && MarkReady())
				GrDraw(dl, disp, S, g_grShown, g_grA);
			if (g_pvA >= 0.01f && g_pvShownBar >= 0) {   // 11-25 the four-way preview, in the middle of the screen (kb_bars.inc)
				const float     a = g_pvA;
				const int       pb = g_pvShownBar;
				const bool      pad = g_pvShownPad;
				auto*           font = igGetFont();
				const float     base = g_cfg.iconSize * g_cfg.previewSize * S;
				const float     R = base * 1.32f;
				const ImVec2    c{ disp.x * 0.5f, disp.y * 0.5f };
				constexpr float kDx[4] = { 0.f, 1.f, 0.f, -1.f }, kDy[4] = { -1.f, 0.f, 1.f, 0.f };
				// what each side holds (the ini's iSel* / iWrist*), and which side holds what is chosen now
				const int cur = pb == 0 ? g_wristSel.load() : g_thSel.load();
				int       item[4], icon[4], curSide = -1;
				const auto& keys = pb == 0 ? g_cfg.wristKey : g_cfg.toolKey;
				const auto  sides = PadSides(keys);   // 3.0.1: a button that is no A / B / X / Y takes a side that is left
				for (int d = 0; d < 4; ++d) {
					item[d] = pb == 0 ? kWristOfKey[sides[d]] : kToolOfKey[sides[d]];
					icon[d] = item[d] == -9 ? -1 : item[d] < 0 ? kGunIcon : item[d] == 6 ? kChuteIcon : item[d];
					if (item[d] != -9 && item[d] == cur)
						curSide = d;
				}
				const int pointed = pad ? -1 : g_pvDir.load();
				const int lit = pointed >= 0 ? pointed : curSide;   // the keyboard: where the mouse points; else what is chosen
				ImDrawList_AddCircleFilled(dl, c, R + base * 0.95f, Col(0, 0, 0, 0.30f * a), 48);
				const float fs = 22.f * S;
				for (int d = 0; d < 4; ++d) {
					const bool   on = d == lit;
					const float  size = base * (on ? 1.18f : 0.94f);
					const ImVec2 p{ c.x + kDx[d] * R, c.y + kDy[d] * R };
					const bool   locked = icon[d] >= 0 && s.locked[icon[d]];
					if (on)
						Diamond(dl, p, size * 0.72f + 3.f * S, Col(235, 235, 235, 0.9f * a));   // a light rim
					Diamond(dl, p, size * 0.72f, Col(10, 10, 14, (on ? 0.9f : 0.72f) * a));
					if (icon[d] >= 0) {
						if (auto* v = g_icon[icon[d]])
							ImDrawList_AddImage(dl, v, { p.x - size * 0.5f, p.y - size * 0.5f }, { p.x + size * 0.5f, p.y + size * 0.5f }, { 0, 0 }, { 1, 1 },
								locked ? Col(90, 90, 90, 0.7f * a) : on ? Col(255, 255, 255, a) : Col(205, 205, 205, 0.8f * a));
						if (!locked && !s.noCount[icon[d]]) {   // 11-30 + the parachute's: the hot-air bombs (none with bUpdraftNeedsBomb=0)
							const int         n = s.count[icon[d]];
							const std::string txt = fmt::format("{}", n);
							const float       tx = p.x + size * 0.30f, ty = p.y + size * 0.26f;
							ImDrawList_AddText_FontPtr(dl, font, fs, { tx + 1, ty + 1 }, Col(0, 0, 0, a), txt.c_str(), nullptr, 0.f, nullptr);
							ImDrawList_AddText_FontPtr(dl, font, fs, { tx, ty }, n > 0 || g_cfg.throwFree ? Col(255, 255, 255, a) : Col(230, 90, 80, a), txt.c_str(),
								nullptr, 0.f, nullptr);
						}
					}
					if (d == curSide && d != lit)   // what is chosen now, while the mouse points elsewhere: a small mark on its inner corner
						Diamond(dl, { p.x - kDx[d] * size * 0.86f, p.y - kDy[d] * size * 0.86f }, 4.f * S, Col(235, 235, 235, 0.85f * a));
					if (pad) {   // the face button, on the outer corner
						const int    bc = keys[sides[d]];
						const ImU32  badge = bc == 279 ? Col(225, 180, 40, a) : bc == 277 ? Col(205, 55, 45, a) : bc == 276 ? Col(85, 165, 60, a) : bc == 278 ? Col(55, 115, 210, a) : Col(95, 95, 100, a);
						const ImVec2 q{ p.x + kDx[d] * size * 0.72f, p.y + kDy[d] * size * 0.72f };
						const char*  L = PadShort(bc);
						const auto   len = static_cast<float>(std::strlen(L));
						const float  bfs = (len > 1.f ? 13.f : 19.f) * S;
						ImDrawList_AddCircleFilled(dl, q, (len > 2.f ? 17.f : 12.f) * S, badge, 20);
						ImDrawList_AddText_FontPtr(dl, font, bfs, { q.x - bfs * 0.29f * len, q.y - bfs * 0.52f }, Col(255, 255, 255, a), L, nullptr, 0.f, nullptr);
					}
				}
				// the middle: the key's letter and the mouse's dot (keyboard); a little arrow to the D-pad's side (gamepad)
				Diamond(dl, c, base * 0.30f, Col(10, 10, 14, 0.85f * a));
				if (!pad) {
					if (const char* k = KeyName(g_pvKey.load()); *k) {
						const float kfs = 24.f * S, kw = kfs * 0.55f * static_cast<float>(std::strlen(k));
						ImDrawList_AddText_FontPtr(dl, font, kfs, { c.x - kw * 0.5f, c.y - kfs * 0.52f }, Col(240, 240, 240, 0.9f * a), k, nullptr, 0.f, nullptr);
					}
					const float sx = g_pvSx.load(), sy = g_pvSy.load();
					if (std::hypot(sx, sy) > 0.08f)
						ImDrawList_AddCircleFilled(dl, { c.x + sx * R * 0.62f, c.y + sy * R * 0.62f }, 4.5f * S, Col(255, 255, 255, 0.9f * a), 12);
				} else {
					const float  t = base * 0.15f, dir = pb == 0 ? -1.f : 1.f;
					const ImVec2 tip{ c.x + dir * t, c.y }, up{ c.x - dir * t * 0.6f, c.y - t }, dn{ c.x - dir * t * 0.6f, c.y + t };
					const ImU32  col = Col(240, 240, 240, 0.9f * a);
					if (dir > 0.f)   // (wound as Diamond's)
						ImDrawList_AddQuadFilled(dl, tip, dn, up, tip, col);
					else
						ImDrawList_AddQuadFilled(dl, tip, up, dn, tip, col);
				}
			}
			igEnd();
		}
	}

	void HudInit()
	{
		if (!g_cfg.iconEnable || !hbui::Load())
			return;
		const auto id = hbui::RegisterHudElement(hbui::Render);
		hbui::g_ready = true;
		SKSE::log::info("hud: icon and reticle registered ({})", id);
	}

	bool ToolEarned(int a_item);   // main.cpp, after this file
	void HudPoll(RE::PlayerCharacter* pc, float delta)
	{
		hbui::g_polled = std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
		if (g_selGlobal) {   // 11-21: the tool + 8 x the wrist's (an old save: 0-3, a needle there is the wrist's)
			const int v = std::max(0, static_cast<int>(g_selGlobal->value + 0.5f));
			int       tool = v % 8;
			const int wi = std::clamp(v / 8, 0, 3);   // 11-26 3 = the parachute
			int       w = wi == 1 ? 2 : wi == 2 ? 3 : wi == 3 ? 6 : -1;
			if (tool == 2 || tool == 3) {
				w = tool;
				tool = 0;
			}
			if (tool != 0 && tool != 1 && tool != 4 && tool != 5)
				tool = 0;
			if ((tool == 4 || tool == 5) && !ToolEarned(tool))   // 11-22 QA: a save's star / crossbow not earned here (the global keeps it: back once it is)
				tool = 0;
			if (tool != g_thSel.load())
				g_thSel = tool;
			if (w != g_wristSel.load())
				g_wristSel = w;
		}
		static float acc = 1e9f, pulse = 0.f, pulseW = 0.f;
		const double ping = std::max(g_hudPing.load(), g_hudPingW.load());
		const bool   fresh = g_now - ping < 2.5;
		if (g_now - g_hudPing.load() < 0.05)
			pulse = 1.f;
		if (g_now - g_hudPingW.load() < 0.05)
			pulseW = 1.f;
		pulse = std::max(0.f, pulse - delta / 0.3f);
		pulseW = std::max(0.f, pulseW - delta / 0.3f);
		hbui::g_pulse = pulse;
		hbui::g_pulseW = pulseW;
		if (!hbui::g_ready) {
			if (ping > g_hudSaid) {   // no ImGui: the name goes up as a message
				g_hudSaid = ping;
				constexpr const char* kName[4] = { "Throwing Knife", "Smoke Bomb", "Sleep Needle", "Frenzy Needle" };
				constexpr const char* kName2[4] = { "Throwing Star", "Crossbow", "Hidden Gun", "Parachute" };   // 11-21 the throwing star, the crossbow, the gun; 11-26 the parachute
				const bool wristNow = g_hudPingW.load() >= g_hudPing.load();
				const int  w = g_wristSel.load(), t = g_thSel.load();
				RE::SendHUDMessage::ShowHUDMessage(wristNow ? (w == 2 || w == 3 ? HbTr((w == 0 ? "item_knife" : w == 1 ? "item_smoke" : w == 2 ? "item_sleep" : w == 3 ? "item_frenzy" : w == 4 ? "item_star" : "item_xbow"), kName[w]) : w == 6 ? HbTr("item_chute", kName2[3]) : HbTr("item_gun", kName2[2])) : t <= 3 ? HbTr((t == 0 ? "item_knife" : t == 1 ? "item_smoke" : t == 2 ? "item_sleep" : t == 3 ? "item_frenzy" : t == 4 ? "item_star" : "item_xbow"), kName[t]) : HbTr((t == 0 ? "item_knife" : t == 1 ? "item_smoke" : t == 2 ? "item_sleep" : t == 3 ? "item_frenzy" : t == 4 ? "item_star" : "item_xbow"), kName2[t - 4]));
			}
			return;
		}
		acc += delta;
		const bool wear = WearsBracer(pc);
		hbui::State s;
		{
			std::scoped_lock lk(hbui::g_mx2);
			s = hbui::g_state;
		}
		if (acc >= 0.5f || (fresh && g_now - ping < 0.05)) {
			acc = 0.f;
			for (int i = 0; i < hbui::kIcons; ++i)
				s.count[i] = 0;
			auto inv = pc->GetInventoryCounts([](RE::TESBoundObject& o) { return o.Is(RE::FormType::Misc); });
			for (int i = 0; i < 5; ++i)   // 11-21 + the throwing star (icon 4)
				if (auto it = g_throwMisc[i] ? inv.find(g_throwMisc[i]) : inv.end(); it != inv.end())
					s.count[i] = it->second;
			if (ToolEarned(5))   // 11-22 QA: not looked for while the crossbow is not there
				XbowBolt(pc, &s.count[5]);   // 11-21 the crossbow: its bolts
			for (int i = 0; i < hbui::kIcons; ++i)   // 11-25 the preview greys what is not earned yet
				s.locked[i] = (i == 4 || i == 5) && !ToolEarned(i);
			int chutes = 0;
			if (auto* chute = Chute::Item())
				if (auto it = inv.find(chute); it != inv.end())
					chutes = it->second;
			if (auto* bomb = Chute::Bomb())
				if (auto it = inv.find(bomb); it != inv.end())
					s.count[hbui::kChuteIcon] = it->second;
			s.noCount[hbui::kChuteIcon] = !Chute::NeedBomb();
			s.locked[hbui::kChuteIcon] = chutes <= 0 || !Chute::Earned();
			s.bullets = -1;
			if (g_gunBullet) {
				auto it = inv.find(g_gunBullet);
				s.bullets = it != inv.end() ? it->second : 0;
				s.count[hbui::kGunIcon] = s.bullets;
			}
		}
		s.sel = g_thSel.load();
		{
			const int w = g_wristSel.load();
			s.wsel = w == 2 || w == 3 ? w : w == 6 ? hbui::kChuteIcon : hbui::kGunIcon;
		}
		s.on = wear && g_cfg.throwEnable && HbUnlocked() && ThrowInGame();   // only with the bracer on
		s.bright = fresh || g_ltChord.load() || g_ltRaw.load();
		// 11-13 shown (dimmed) in a fight and kIconHideAfter s past it; out of one only for that long after an item was used / chosen
		static double lastFight = -1e9, lastUse = -1e9;
		if (pc->IsInCombat())
			lastFight = g_now;
		if (s.bright)
			lastUse = g_now;
		s.recent = g_now - lastFight < hbui::kIconHideAfter || g_now - lastUse < hbui::kIconHideAfter;
		std::scoped_lock lk(hbui::g_mx2);
		hbui::g_state = s;
	}
