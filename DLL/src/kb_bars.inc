	// ---- 11-25 the keyboard's two bars and the four-way preview (main.cpp, after LayerInject) ------------------------------------------------
	// Shift + V uses it. B the same for the right bar. On the gamepad, D-pad left / right held shows the same preview, ABXY choose as before.
	// The Brotherhood keeps its own key."
	// Left bar = the wrist's (the gun, the sleep needle, the frenzy needle: D-pad left), right bar = the tools (smoke bomb, knife, crossbow,
	// throwing star: D-pad right). The four sides are where the gamepad's face buttons sit - up Y, right B, down A, left X - so an item is on the
	// side of its button (iSel* / iWrist*), the same on both.
	// Shift + key = the gamepad's chords: the wrist's as LT + RT (held to aim, let go to fire), the tools' as LT + RB (held to wind up / aim, let
	// go to throw; the star at once, the smoke bomb's tap at the feet). The block button calls either off, as letting go of LT does.
	// A tap of V / B that chose nothing (shorter than fModifierHold) is given to the game as it was - SL Corpse Probe's V, MiniMap's B zoom: a
	// press when it comes up, its release the next poll (LayerTap / LayerInject, on the keyboard)

	constexpr int kPvFace[4] = { 279, 277, 276, 278 };   // the preview's sides: up Y, right B, down A, left X

	// the item on side a_dir of bar a_bar (0 the wrist's, 1 the tools'): the wrist's -1 gun / 2 / 3, a tool 0 / 1 / 4 / 5; -9 nothing there
	int PvItemAt(int a_bar, int a_dir)
	{
		if (a_dir < 0 || a_dir > 3)
			return -9;
		const int code = kPvFace[a_dir];
		if (a_bar == 0) {
			for (int i = 0; i < 4; ++i)
				if (g_cfg.wristKey[i] == code)
					return kWristOfKey[i];
		} else {
			for (int i = 0; i < 4; ++i)
				if (g_cfg.toolKey[i] == code)
					return kToolOfKey[i];
		}
		return -9;
	}

	struct KbBar
	{
		bool     held = false;    // the key is ours as the preview (down with the modifier up)
		bool     use = false;     // ... as the use (the modifier held at the press): its release fires / throws
		bool     owed = false;    // the wrist's use let go before the arm took the press: the release waits for it
		double   owedAt = 0.;
		double   downAt = 0.;     // LayerClock
		float    vx = 0.f, vy = 0.f;   // the mouse's travel since the press, held within a ring (a stick)
		int      dir = -1;        // the side it points at, -1 not yet
		int      missed = 0;      // polls in a row held with no event of the key (its release lost)
		LayerTap tap;
	};
	KbBar g_kb[2];   // 0 the wrist's (iKbWristKey, V), 1 the tools' (iKbToolKey, B)
	constexpr std::uint32_t kKbUseBit[2] = { 0x100u, 0x200u };   // in g_kbSwallow while the use is held: the block button's call-off clears it
	int  g_pvPadBar = -1;    // the gamepad's preview: which layer is held, as last seen

	int KbBarKey(int a_bar) { return a_bar == 0 ? g_cfg.kbWristKey : g_cfg.kbToolKey; }

	// a keyboard modifier and its other side: Shift 42 / 54, Ctrl 29 / 157, Alt 56 / 184
	bool KbModMatch(std::uint32_t a_id, int a_mod)
	{
		if (a_mod <= 0)
			return false;
		const auto m = static_cast<std::uint32_t>(a_mod);
		if (a_id == m)
			return true;
		constexpr std::uint32_t pairs[3][2] = { { 42, 54 }, { 29, 157 }, { 56, 184 } };
		for (auto& p : pairs)
			if ((m == p[0] && a_id == p[1]) || (m == p[1] && a_id == p[0]))
				return true;
		return false;
	}

	void PvPublish(int a_bar, bool a_pad, int a_key)
	{
		if (hbui::g_pvBar.load() != a_bar || hbui::g_pvPad.load() != a_pad) {
			hbui::g_pvSince = LayerClock();
			hbui::g_pvDir = -1;
			hbui::g_pvSx = 0.f;
			hbui::g_pvSy = 0.f;
		}
		hbui::g_pvKey = a_key;
		hbui::g_pvPad = a_pad;
		hbui::g_pvBar = a_bar;
	}

	void KbLetGo(int a_bar, const char* a_why)
	{
		auto& k = g_kb[a_bar];
		if (k.use && (g_kbSwallow & kKbUseBit[a_bar])) {   // the use called off (nothing fired / thrown)
			g_kbSwallow &= ~kKbUseBit[a_bar];
			g_throwCancel = true;
			g_thCharging = false;
			g_thAimHeld = false;
			if (a_bar == 0) {
				g_gunCancelReq = true;
				g_rtNeedleHeld = false;
			}
		}
		if (k.held || k.use)
			SKSE::log::info("kb: the {} bar's key let go - {}", a_bar == 0 ? "wrist's" : "tools'", a_why);
		k.held = k.use = false;
		k.dir = -1;
		k.missed = 0;
	}

	// the use's release (V / B up with the modifier held at the press)
	void KbUseRelease(int a_bar)
	{
		auto& k = g_kb[a_bar];
		const bool live = (g_kbSwallow & kKbUseBit[a_bar]) != 0;   // not called off by the block button
		g_kbSwallow &= ~kKbUseBit[a_bar];
		k.use = false;
		if (!live)
			return;
		if (a_bar == 1) {   // as RB let go: thrown / shot (the wind-up's end)
			g_thCharging = false;
			g_thAimHeld = false;
			return;
		}
		// as RT let go. The arm not up yet (a quick tap: the press is still waiting in g_gunWant): the release waits for it, up to 0.4 s
		if (g_gunWant) {
			k.owed = true;
			k.owedAt = LayerClock();
			return;
		}
		g_rtNeedleHeld = false;   // a needle: goes once it has been on the aim fNeedleAimTime
		g_gunFireReq = true;      // the gun
	}

	// each poll: a release owed to the wrist's use
	void KbOwedTick()
	{
		auto& k = g_kb[0];
		if (!k.owed)
			return;
		if (!g_gunWant) {   // the arm took it (or it clicked dry / was called off: the fire then does nothing)
			k.owed = false;
			g_rtNeedleHeld = false;
			g_gunFireReq = true;
		} else if (LayerClock() - k.owedAt > 0.4) {   // the arm was not free: nothing
			k.owed = false;
			g_gunWant = false;
			g_rtNeedleHeld = false;
			SKSE::log::info("kb: the wrist's use let go before the arm was free - nothing fired");
		}
	}

	// the modifier + the key went down: the use. Ours whenever the bracer layer is (the key never reaches the game then)
	void KbUsePress(int a_bar)
	{
		auto& k = g_kb[a_bar];
		auto* pc = RE::PlayerCharacter::GetSingleton();
		k.use = true;
		k.owed = false;
		if (a_bar == 1) {
			const int item = g_thSel.load();
			if (!ThrowLayerReady(false)) {   // a two-hander / bow / staff in the right hand (as the keyboard's item keys)
				RE::PlaySound("UIMenuCancel");
				SKSE::log::info("kb: Shift + tools' key - not with this weapon in the right hand");
				return;
			}
			if (!ToolReady(item)) {
				g_hudPing = g_now;
				RE::PlaySound("UIMenuCancel");
				SKSE::log::info("kb: Shift + tools' key, tool {} not there yet", item);
				return;
			}
			g_kbSwallow |= kKbUseBit[1];
			g_throwReq = item;
			g_thCharging = item != 4;   // the throwing star: no wind-up
			g_thAimHeld = item == 1;
			g_hudPing = g_now;
			SKSE::log::info("kb: Shift + tools' key, throwable {}", item);
			return;
		}
		const int  w = g_wristSel.load();
		if (w == 6 || (pc && pc->IsInMidair() && ChuteOwned())) {   // 11-26 the parachute: open / fold / the updraft (as LT + RT; 11-26 g in the air whatever is chosen)
			if (pc && Chute::Ask(pc)) {
				g_kbSwallow |= kKbUseBit[0];
				g_hudPingW = g_now;
				SKSE::log::info("kb: Shift + wrist's key - the parachute");
			} else
				RE::PlaySound("UIMenuCancel");
			return;
		}
		const bool needleSel = w == 2 || w == 3;
		if (!needleSel && !g_cfg.gunEnable) {
			RE::PlaySound("UIMenuCancel");
			SKSE::log::info("kb: Shift + wrist's key - the gun is off ([Gun] bEnable)");
			return;
		}
		if (!pc || pc->IsInMidair() || !GunNeedleAllowed(pc)) {   // as LT + RT: the left hand empty (said so), not in the air
			RE::PlaySound("UIMenuCancel");
			SKSE::log::info("kb: Shift + wrist's key - not now ({})", pc && pc->IsInMidair() ? "in the air" : "the left hand");
			return;
		}
		g_kbSwallow |= kKbUseBit[0];
		g_gunReqItem = needleSel ? w : -1;
		g_rtNeedleHeld = needleSel;
		g_gunWant = true;
		g_hudPingW = g_now;
		SKSE::log::info("kb: Shift + wrist's key ({})", needleSel ? (w == 2 ? "sleep needle" : "frenzy needle") : "gun");
	}

	// the preview's release: the side pointed at is chosen; nothing pointed at and short = a tap, the game's
	void KbPreviewRelease(int a_bar, RE::ButtonEvent* b)
	{
		auto& k = g_kb[a_bar];
		const int dir = k.dir;
		k.held = false;
		k.dir = -1;
		if (dir >= 0 && ThrowInGame()) {
			const int item = PvItemAt(a_bar, dir);
			if (item == -9) {
				RE::PlaySound("UIMenuCancel");
				SKSE::log::info("kb: the {} bar's side {}: nothing on it", a_bar == 0 ? "wrist's" : "tools'", dir);
			} else if (a_bar == 0 && item == 6 && !Chute::Earned()) {   // 11-30 as the pad's D-pad left + Y: a locked parachute not chosen, no note
				RE::PlaySound("UIMenuCancel");
				SKSE::log::info("kb: the wrist's side {}: the parachute - locked ({} recruit(s))", dir, g_bhRecruits.load());
			} else if (a_bar == 0 && item == 6 && !ChuteOwned()) {   // 11-30 ... and none on the player (the pad's note)
				RE::PlaySound("UIMenuCancel");
				RE::SendHUDMessage::ShowHUDMessage(HbTr("chute_none", "No parachute on you"));
				SKSE::log::info("kb: the wrist's side {}: the parachute - none on the player", dir);
			} else if (a_bar == 0) {
				WristSelect(item);
				SKSE::log::info("kb: the wrist's is now {}", item < 0 ? "the gun" : item == 2 ? "the sleep needle" : "the frenzy needle");
			} else {
				ThrowSelect(item);
				SKSE::log::info("kb: the tool is now {}", g_thSel.load());
			}
			ThrowNeutralise(b);
			return;
		}
		if (dir < 0 && LayerClock() - k.downAt < g_cfg.modPass && ThrowInGame()) {   // a tap: this release becomes its press, the release next poll
			k.tap.ev = b->GetUserEvent();
			k.tap.id = b->GetIDCode();
			k.tap.dev = b->GetDevice();
			b->GetRuntimeData().value = 1.f;
			b->GetRuntimeData().heldDownSecs = 0.f;
			k.tap.pendUp = true;
			HB_DEBUG("kb: a tap of key {} chose nothing - the game's", k.tap.id);
			return;
		}
		ThrowNeutralise(b);
	}

	// ThrowFilter, before its own loop: V / B and the mouse while a preview is open. What it takes is code 0 to the rest
	void KbBarsFilter(RE::InputEvent* const* a_events)
	{
		KbOwedTick();
		if (g_cfg.kbWristKey <= 0 && g_cfg.kbToolKey <= 0) {
			for (int i = 0; i < 2; ++i)
				if (g_kb[i].held || g_kb[i].use)
					KbLetGo(i, "no key in the ini");
			return;
		}
		// the MCM's key codes: the keyboard's as they come, a mouse button + 256
		const auto kbCode = [](RE::InputEvent* e) -> std::uint32_t {
			if (e->GetEventType() != RE::INPUT_EVENT_TYPE::kButton)
				return 0;
			const auto id = e->AsButtonEvent()->GetIDCode();
			return e->GetDevice() == RE::INPUT_DEVICE::kKeyboard ? id : e->GetDevice() == RE::INPUT_DEVICE::kMouse && id < 16 ? id + 256 : 0;
		};
		// the modifier: held now if any of its events this poll says so (a key that is down sends one every poll)
		bool modHeld = false;
		for (auto* e = *a_events; e; e = e->next)
			if (const auto code = kbCode(e); code && KbModMatch(code, g_cfg.kbUseMod) && e->AsButtonEvent()->IsPressed())
				modHeld = true;
		bool saw[2] = { false, false };
		for (auto* e = *a_events; e; e = e->next) {
			if (e->GetEventType() == RE::INPUT_EVENT_TYPE::kMouseMove) {
				const int open = g_kb[0].held ? 0 : g_kb[1].held ? 1 : -1;
				if (open < 0)
					continue;
				auto* m = static_cast<RE::MouseMoveEvent*>(e);
				auto& k = g_kb[open];
				// the camera holds still while the preview is open; the travel points at a side (down is +, as the poser's cursor)
				k.vx += static_cast<float>(m->mouseInputX);
				k.vy += static_cast<float>(m->mouseInputY);
				m->mouseInputX = 0;
				m->mouseInputY = 0;
				const float sel = g_cfg.kbMouseSelect, ring = sel * 1.6f;
				float       len = std::hypot(k.vx, k.vy);
				if (len > ring) {
					k.vx *= ring / len;
					k.vy *= ring / len;
					len = ring;
				}
				if (len >= sel) {
					const int d = std::fabs(k.vx) > std::fabs(k.vy) ? (k.vx > 0.f ? 1 : 3) : (k.vy > 0.f ? 2 : 0);
					if (d != k.dir) {
						k.dir = d;
						RE::PlaySound("UIMenuFocus");
					}
				}
				hbui::g_pvDir = k.dir;
				hbui::g_pvSx = k.vx / ring;
				hbui::g_pvSy = k.vy / ring;
				continue;
			}
			const auto code = kbCode(e);
			if (!code)
				continue;
			auto* b = e->AsButtonEvent();
			int   bar = -1;
			for (int i = 0; i < 2; ++i)
				if (KbBarKey(i) > 0 && code == static_cast<std::uint32_t>(KbBarKey(i)))
					bar = i;
			if (bar < 0)
				continue;
			saw[bar] = true;
			auto& k = g_kb[bar];
			k.missed = 0;
			if (b->IsDown()) {
				auto* cm = RE::ControlMap::GetSingleton();
				const bool typing = cm && cm->GetRuntimeData().textEntryCount > 0;   // a text box takes the keys
				const bool other = g_kb[bar ^ 1].held || g_kb[bar ^ 1].use;
				k.held = k.use = false;
				k.dir = -1;
				if (typing || !ThrowLayerReady(true, false))
					continue;   // not ours: the game's key
				ThrowNeutralise(b);
				if (other) {   // the other bar's key is held: this one is nobody's until it is up
					k.use = true;   // (its release: nothing to fire - no use bit)
					continue;
				}
				k.downAt = LayerClock();
				if (modHeld) {
					KbUsePress(bar);
				} else {
					k.held = true;
					k.vx = k.vy = 0.f;
					PvPublish(bar, false, KbBarKey(bar));
				}
				continue;
			}
			if (!k.held && !k.use)
				continue;   // a press that was the game's
			if (b->IsPressed()) {   // held
				if (k.held && !ThrowInGame()) {   // a menu came: the preview closes, nothing chosen
					KbLetGo(bar, "a menu");
				}
				ThrowNeutralise(b);
				continue;
			}
			// released
			if (k.use) {
				KbUseRelease(bar);
				ThrowNeutralise(b);
			} else
				KbPreviewRelease(bar, b);
		}
		for (int i = 0; i < 2; ++i) {   // the release lost (a menu took it, the window lost the focus): let go, nothing chosen
			auto& k = g_kb[i];
			if (saw[i] || (!k.held && !k.use))
				continue;
			if (++k.missed >= 6)
				KbLetGo(i, "no release came");
		}
		if (hbui::g_pvBar.load() >= 0 && !hbui::g_pvPad.load() && !g_kb[0].held && !g_kb[1].held)
			hbui::g_pvBar = -1;   // the keyboard's preview is over
	}

	// ThrowFilter, at its end: the gamepad's preview follows its layers (held = shown, after fPreviewDelay - a tap shows nothing)
	void KbPadPreview()
	{
		if (g_kb[0].held || g_kb[1].held)
			return;   // the keyboard's is open
		const int bar = g_wrHeld ? 0 : g_thHeld ? 1 : -1;
		if (bar == g_pvPadBar && (bar < 0 || hbui::g_pvPad.load()))
			return;
		g_pvPadBar = bar;
		if (bar < 0) {
			if (hbui::g_pvPad.load())
				hbui::g_pvBar = -1;
			return;
		}
		PvPublish(bar, true, 0);
	}
