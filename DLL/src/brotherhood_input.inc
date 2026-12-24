	// ---- 11-12 the Brotherhood's button (brotherhood.inc): LT held + Y, or [Brotherhood] iKey on the keyboard. Tapped: a recruit (on the release),
	// held fHoldTime: the arrow storm (BhUpdate, the moment it is reached). Y is swallowed while it is ours (the game's Y is the jump); with RB held
	// or a throwable in the hand it is the throwables' (choosing), with no bracer / a bow drawn it stays the jump
	// game"): the press went out at the silent check below - LT not seen held, or RB / a throw still marked held. Those marks come from the
	// button events; one release lost (a menu opened with the button down takes it) leaves a mark on until a load. The pad's own state
	// (XInput) now settles them when Y comes, and each way out is in the log
	struct PadNow
	{
		bool ok = false, lt = false, rb = false, lb = false;
		WORD buttons = 0;   // 11-22 all of them (the layers on the D-pad)
	};
	PadNow ReadPad()
	{
		struct XS
		{
			DWORD packet;
			WORD  buttons;
			BYTE  lt, rt;
			SHORT lx, ly, rx, ry;
		};
		using Get = DWORD(WINAPI*)(DWORD, XS*);
		static Get get = []() -> Get {
			for (const char* dll : { "xinput1_4.dll", "xinput1_3.dll", "xinput9_1_0.dll" })
				if (auto* m = LoadLibraryA(dll))
					if (auto* f = reinterpret_cast<Get>(GetProcAddress(m, "XInputGetState")))
						return f;
			return nullptr;
		}();
		PadNow r;
		if (!get)
			return r;
		for (DWORD i = 0; i < 4; ++i) {
			XS s{};
			if (get(i, &s) == 0) {
				r.ok = true;
				r.lt = r.lt || s.lt > 30;
				r.rb = r.rb || (s.buttons & 0x0200) != 0;   // XINPUT_GAMEPAD_RIGHT_SHOULDER
				r.lb = r.lb || (s.buttons & 0x0100) != 0;   // 11-21 LEFT_SHOULDER: the tools' layer
				r.buttons |= s.buttons;
			}
		}
		return r;
	}

	void BhPad(RE::ButtonEvent* b)
	{
		using namespace bh;
		if (!b || !g_ready || !cfg.enable)
			return;
		const bool kb = b->GetDevice() == RE::INPUT_DEVICE::kKeyboard;
		if (kb) {
			if (cfg.key <= 0 || b->GetIDCode() != static_cast<std::uint32_t>(cfg.key))
				return;
		} else if (b->GetDevice() != RE::INPUT_DEVICE::kGamepad || static_cast<int>(ThrowPadCode(b->GetIDCode())) != cfg.padButton) {   // [Brotherhood] iPadButton (3.0.1), Y
			return;
		}
		if (b->IsDown()) {
			if (g_held) {
				ThrowNeutralise(b);
				return;
			}
			if (!kb) {
				// the marks against the pad itself: a release that never came (11-21)
				const auto pad = ReadPad();
				if (pad.ok) {
					// 11-21 the layer's button and LT + RB's (RB) apart; 11-22 the layer's by its own bit (the D-pad)
					const auto bitOf = [](int c) { return static_cast<WORD>(PadBit(c)); };
					const bool rbDown = (pad.buttons & bitOf(g_cfg.padUse)) != 0;
					const bool layerUp = !(pad.buttons & bitOf(g_cfg.throwMod));
					if (g_wrHeld && !(pad.buttons & bitOf(g_cfg.wristMod))) {
						g_wrHeld = false;
						g_wrUsed = false;
					}
					if ((layerUp && g_thHeld) || (!rbDown && g_chRB.load())) {
						SKSE::log::info("brotherhood: Y - RB marked held ({}{}) but up on the pad: the mark cleared (a release lost)", g_thHeld ? "layer" : "",
							g_chRB.load() ? " chord" : "");
						g_thHeld = false;
						g_thUsed = false;
						if (g_chRB.exchange(false) && g_chThrowing.exchange(false)) {
							g_thCharging = false;
							g_thAimHeld = false;
						}
					}
					if (pad.lt && !g_ltRaw.load()) {
						SKSE::log::info("brotherhood: Y - LT down on the pad but not marked held: taken as held");
						g_ltRaw = true;
						g_ltSeen = g_now;
					}
				}
				const char* out = !g_ltRaw.load() ? "LT not held" : g_thHeld ? "the tools' layer held (+ Y: the throwing star)" : g_chRB.load() ? "LT + RB chord on" :
				                  g_chThrowing.load() ? "a throw going" : nullptr;
				if (out) {
					if (g_ltRaw.load() || pad.lt)   // plain Y (a jump) is not worth a line
						SKSE::log::info("brotherhood: Y left to the game ({}; pad {}{})", out, pad.ok ? (pad.lt ? "LT down" : "LT up") : "unread",
							pad.ok ? (pad.rb ? ", RB down" : ", RB up") : "");
					return;   // Y as it was
				}
			}
			auto*       pc = RE::PlayerCharacter::GetSingleton();
			const char* why = nullptr;
			if (!pc || Busy(pc, &why)) {
				if (why && std::string_view(why) == "closed") {   // 11-21: not open yet - said, and the press taken (no jump under LT)
					ThrowNeutralise(b);
					Note(Text("closed").c_str());
					return;
				}
				SKSE::log::info("brotherhood: LT + Y left to the game ({})", why ? why : "?");
				return;
			}
			g_held = true;
			g_kbHeld = kb;
			g_used = false;
			g_stormed = false;
			g_downAt = g_now;
			if (!kb)
				g_ltChord = true;   // LT is in a chord now: no blade, no block till it comes up
			ThrowNeutralise(b);
			return;
		}
		if (!g_held || g_kbHeld != kb)
			return;
		// neutralised - neutralising first zeroed the value, so the first held frame read as the release and the hold never reached fHoldTime
		const bool still = b->IsPressed();
		ThrowNeutralise(b);
		if (still)
			return;
		g_held = false;
		if (!g_used)
			g_reqSummon = true;
		g_used = g_stormed = false;
	}
