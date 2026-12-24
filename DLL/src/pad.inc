	// ---- 3.0.1: the gamepad buttons - SKSE's codes (the ini's and the menu's), the XInput bits, the names ------------------------------
	constexpr int kPadFirst = 266;   // D-pad up
	constexpr int kPadCodes = 14;    // .. 279 Y (the triggers are the game's Left / Right Attack: bound in its own Controls)

	// the event's id (the XInput bit) of a code, 0 none
	std::uint32_t PadBit(int a_code)
	{
		constexpr std::uint32_t bits[kPadCodes] = { 0x0001, 0x0002, 0x0004, 0x0008, 0x0010, 0x0020, 0x0040, 0x0080, 0x0100, 0x0200, 0x1000, 0x2000, 0x4000, 0x8000 };
		return a_code >= kPadFirst && a_code < kPadFirst + kPadCodes ? bits[a_code - kPadFirst] : 0;
	}
	std::uint32_t ThrowPadCode(std::uint32_t a_xinput)
	{
		for (int c = kPadFirst; c < kPadFirst + kPadCodes; ++c)
			if (PadBit(c) == a_xinput)
				return static_cast<std::uint32_t>(c);
		return 0;
	}
	int PadOr(int a_code, int a_def) { return PadBit(a_code) ? a_code : a_def; }

	const char* PadShort(int a_code)   // on the HUD
	{
		constexpr const char* names[kPadCodes] = { "Up", "Dn", "Lt", "Rt", "Start", "Back", "LS", "RS", "LB", "RB", "A", "B", "X", "Y" };
		return PadBit(a_code) ? names[a_code - kPadFirst] : "";
	}
	const char* PadName(int a_code)   // in the menu
	{
		constexpr const char* names[kPadCodes] = { "D-pad up", "D-pad down", "D-pad left", "D-pad right", "Start / Options", "Back / Share", "Left stick click (L3)",
			"Right stick click (R3)", "LB / L1", "RB / R1", "A / Cross", "B / Circle", "X / Square", "Y / Triangle" };
		return PadBit(a_code) ? names[a_code - kPadFirst] : "?";
	}

	// the four-way preview: which of the four items (the index in toolKey / wristKey) is on each side - 0 up, 1 right, 2 down, 3 left. An item on
	// Y / B / A / X (or the D-pad's own four) sits where its button does; the others take the sides that are left
	std::array<int, 4> PadSides(const int (&a_keys)[4])
	{
		constexpr int      face[4] = { 279, 277, 276, 278 }, dpad[4] = { 266, 269, 267, 268 };
		std::array<int, 4> at{ -1, -1, -1, -1 };
		bool               put[4] = {};
		for (const auto& order : { face, dpad })
			for (int d = 0; d < 4; ++d)
				for (int i = 0; i < 4 && at[d] < 0; ++i)
					if (!put[i] && a_keys[i] == order[d]) {
						at[d] = i;
						put[i] = true;
					}
		for (int d = 0; d < 4; ++d)
			for (int i = 0; i < 4 && at[d] < 0; ++i)
				if (!put[i]) {
					at[d] = i;
					put[i] = true;
				}
		return at;
	}
