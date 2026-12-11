// { stab, second stab, draw out, length, { victim x (right-blade clip), y start, y end, moves t0, t1, z, its turn }, name }
constexpr KitClip kKitClips[kKitCount] = {
	{ 0.600f, 1.133f, 1.733f, 2.833f, 120.2f, { -0.51f, 43.30f, 43.30f, 0.000f, 0.000f, 0.00f, 0.00000f }, "double_back" },
	{ 0.267f, 0.800f, 1.400f, 2.667f, 91.7f, { -8.23f, 77.42f, 69.43f, 0.933f, 1.333f, 0.00f, 3.14159f }, "double_front" },
	{ 0.567f, 0.000f, 0.933f, 2.400f, 96.4f, { -7.63f, 78.95f, 78.95f, 0.000f, 0.000f, 0.00f, 0.00000f }, "throat_back" },
	{ 0.600f, 0.000f, 0.967f, 2.533f, 75.7f, { 0.00f, 62.42f, 62.42f, 0.000f, 0.000f, 0.00f, 3.14159f }, "throat_front" },
	{ 0.933f, 0.000f, 1.800f, 3.033f, 126.1f, { 1.98f, 55.85f, 55.85f, 0.000f, 0.000f, -0.78f, 0.00000f }, "tackle_back" },
	{ 0.933f, 0.000f, 1.800f, 3.033f, 122.3f, { 1.98f, 55.85f, 55.85f, 0.000f, 0.000f, -0.78f, 3.14159f }, "tackle_front" },
	{ 0.917f, 0.000f, 1.827f, 3.133f, 85.1f, { 0.00f, 50.00f, 50.00f, 0.000f, 0.000f, 0.00f, 0.00000f }, "turn_std_away" },
	{ 0.800f, 1.333f, 1.867f, 3.133f, 84.4f, { 0.00f, 50.00f, 50.00f, 0.000f, 0.000f, 0.00f, 0.00000f }, "turn_double_away" },
	{ 1.000f, 0.000f, 1.367f, 2.933f, 75.1f, { 0.00f, 50.00f, 50.00f, 0.000f, 0.000f, 0.00f, 0.00000f }, "turn_throat_away" },
	{ 1.133f, 0.000f, 2.200f, 3.300f, 119.7f, { 0.00f, 50.00f, 50.00f, 0.000f, 0.000f, 0.00f, 3.14159f }, "turn_std_face" },
	{ 0.967f, 1.500f, 2.000f, 3.100f, 119.3f, { 0.00f, 50.00f, 50.00f, 0.000f, 0.000f, 0.00f, 3.14159f }, "turn_double_face" },
	{ 0.967f, 0.000f, 1.333f, 2.800f, 96.4f, { 0.00f, 50.00f, 50.00f, 0.000f, 0.000f, 0.00f, 3.14159f }, "turn_throat_face" },
	{ 0.400f, 0.000f, 0.700f, 1.833f, 88.2f, { 0.00f, 58.00f, 58.00f, 0.000f, 0.000f, 0.00f, 3.14159f }, "quick_throat_front", 1 },
	{ 0.400f, 0.000f, 0.700f, 1.833f, 86.5f, { -10.00f, 47.00f, 47.00f, 0.000f, 0.000f, 0.00f, 0.00000f }, "quick_throat_back", 1 },
	{ 0.633f, 0.000f, 1.100f, 2.667f, 77.7f, { 0.00f, 64.42f, 64.42f, 0.000f, 0.000f, 0.00f, 3.14159f }, "dualrip_jaw_front", 0 },
	{ 0.267f, 0.433f, 1.367f, 2.467f, 78.6f, { 0.00f, 65.42f, 65.42f, 0.000f, 0.000f, 0.00f, 3.14159f }, "dualrip_chest_front", 0 },
	{ 0.167f, 0.000f, 0.333f, 2.367f, 174.6f, { 1.98f, 116.00f, 116.00f, 0.000f, 0.000f, -0.78f, 3.14159f }, "run_shove_front", 0 },
	{ 0.167f, 0.000f, 0.333f, 2.367f, 220.9f, { 1.98f, 140.00f, 140.00f, 0.000f, 0.000f, -0.78f, 0.00000f }, "run_shove_back", 0 },
	{ 0.167f, 0.000f, 1.533f, 2.367f, 258.3f, { 1.98f, 104.28f, 104.28f, 0.000f, 0.000f, -0.78f, 3.14159f }, "run_carry_front", 0 },
	{ 0.167f, 0.000f, 1.533f, 2.367f, 273.9f, { 1.98f, 116.28f, 116.28f, 0.000f, 0.000f, -0.78f, 0.00000f }, "run_carry_back", 0 },
};
// draugr front, back; falmer front, back
constexpr KitClip kCreatureClips[4] = {
	{ 0.400f, 0.f, 0.733f, 1.300f, 123.6f, { 0.41f, 99.39f, 99.39f, 0.f, 0.f, 0.83f, 3.14159f }, "draugr front" },
	{ 0.400f, 0.f, 0.733f, 1.300f, 145.3f, { 7.06f, 119.48f, 119.48f, 0.f, 0.f, 0.83f, 0.00000f }, "draugr back" },
	{ 0.933f, 0.f, 1.467f, 2.333f, 92.4f, { -0.04f, 67.09f, 67.09f, 0.f, 0.f, 0.00f, 3.14159f }, "falmer front" },
	{ 0.933f, 0.f, 1.467f, 2.333f, 103.8f, { -8.85f, 52.20f, 52.20f, 0.f, 0.f, 0.00f, 0.00000f }, "falmer back" },
};
// the plain stabs (back, front): their room
constexpr float kPlainReach[2] = { 120.3f, 91.7f };
// the both-blade riposte sets (build_dualrip.py), from kKitDualRipJaw: the other blade springs out, every blade-in sound and its hand (0 L, 1 R, 2 both)
constexpr int   kDualRipCount = 2;
constexpr float kDualRipPop[kDualRipCount] = { 0.400f, 0.033f };   // 11-21 the chest set quicker (1.233 s -> the four stabs by 0.767 s)
constexpr float kDualRipSounds[kDualRipCount][4] = { { 0.633f, 0.000f, 0.000f, 0.000f }, { 0.267f, 0.433f, 0.600f, 0.767f } };
constexpr int   kDualRipHand[kDualRipCount][4] = { { 2, 2, 2, 2 }, { 0, 1, 0, 1 } };
