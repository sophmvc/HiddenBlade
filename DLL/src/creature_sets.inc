// the kill sets on creatures: [kind 0 draugr, 1 falmer][set], the same fields as kKitClips (stab = when it is heard)
constexpr RE::FormID kCreatureSetIdleID[2] = { 0xF4662, 0xF4668 };
constexpr int kCreatureSetCount = 18;
constexpr int kCreatureSetPlain = 14;   // [this] the plain stab from the front, [this + 1] from behind: the old creature kill's markers
constexpr int kCreatureSetAir = 16;     // [this] the air kill landing in front, [this + 1] behind: the air kill's markers
constexpr KitClip kCreatureSetClips[2][kCreatureSetCount] = {
	{
		{ 0.600f, 1.133f, 1.733f, 2.833f, 116.8f, { -0.51f, 43.30f, 43.30f, 0.000f, 0.000f, 0.00f, 0.00000f }, "double_back draugr" },
		{ 0.267f, 0.800f, 1.400f, 2.667f, 100.6f, { -8.23f, 77.42f, 69.43f, 0.933f, 1.333f, 0.00f, 3.14159f }, "double_front draugr" },
		{ 0.567f, 0.000f, 0.933f, 2.400f, 91.4f, { -7.63f, 78.95f, 78.95f, 0.000f, 0.000f, 0.00f, 0.00000f }, "throat_back draugr" },
		{ 0.600f, 0.000f, 0.967f, 2.533f, 75.2f, { 0.00f, 62.42f, 62.42f, 0.000f, 0.000f, 0.00f, 3.14159f }, "throat_front draugr" },
		{ 0.933f, 0.000f, 1.800f, 3.033f, 126.0f, { 1.98f, 55.85f, 55.85f, 0.000f, 0.000f, -0.78f, 0.00000f }, "tackle_back draugr" },
		{ 0.933f, 0.000f, 1.800f, 3.033f, 120.9f, { 1.98f, 55.85f, 55.85f, 0.000f, 0.000f, -0.78f, 3.14159f }, "tackle_front draugr" },
		{ 0.917f, 0.000f, 1.827f, 3.133f, 87.3f, { 0.00f, 50.00f, 50.00f, 0.000f, 0.000f, 0.00f, 0.00000f }, "turn_std_away draugr" },
		{ 0.800f, 1.333f, 1.867f, 3.133f, 87.3f, { 0.00f, 50.00f, 50.00f, 0.000f, 0.000f, 0.00f, 0.00000f }, "turn_double_away draugr" },
		{ 1.000f, 0.000f, 1.367f, 2.933f, 75.8f, { 0.00f, 50.00f, 50.00f, 0.000f, 0.000f, 0.00f, 0.00000f }, "turn_throat_away draugr" },
		{ 1.133f, 0.000f, 2.200f, 3.300f, 113.9f, { 0.00f, 50.00f, 50.00f, 0.000f, 0.000f, 0.00f, 3.14159f }, "turn_std_face draugr" },
		{ 0.967f, 1.500f, 2.000f, 3.100f, 113.6f, { 0.00f, 50.00f, 50.00f, 0.000f, 0.000f, 0.00f, 3.14159f }, "turn_double_face draugr" },
		{ 0.967f, 0.000f, 1.333f, 2.800f, 91.4f, { 0.00f, 50.00f, 50.00f, 0.000f, 0.000f, 0.00f, 3.14159f }, "turn_throat_face draugr" },
		{ 0.400f, 0.000f, 0.700f, 1.333f, 87.5f, { 0.00f, 58.00f, 58.00f, 0.000f, 0.000f, 0.00f, 3.14159f }, "quick_throat_front draugr" },
		{ 0.400f, 0.000f, 0.700f, 1.333f, 85.5f, { -10.00f, 47.00f, 47.00f, 0.000f, 0.000f, 0.00f, 0.00000f }, "quick_throat_back draugr" },
		{ 0.450f, 0.000f, 1.360f, 2.667f, 100.6f, { -8.23f, 77.42f, 69.43f, 1.000f, 1.333f, 0.00f, 3.14159f }, "plain_front draugr" },
		{ 0.817f, 0.000f, 2.024f, 3.133f, 115.8f, { -0.51f, 43.30f, 43.30f, 0.000f, 0.000f, 0.00f, 0.00000f }, "plain_back draugr" },
		{ 0.230f, 0.000f, 1.470f, 2.467f, 92.3f, { 1.98f, -0.15f, -0.15f, 0.000f, 0.000f, -0.78f, 3.14159f }, "air_front draugr" },
		{ 0.670f, 0.000f, 1.470f, 2.467f, 96.4f, { 1.98f, -0.15f, -0.15f, 0.000f, 0.000f, -0.78f, 0.00000f }, "air_back draugr" },
	},
	{
		{ 0.600f, 1.133f, 1.733f, 2.467f, 133.0f, { -0.51f, 43.30f, 43.30f, 0.000f, 0.000f, 0.00f, 0.00000f }, "double_back falmer" },
		{ 0.300f, 0.800f, 1.400f, 2.467f, 84.9f, { -8.23f, 77.42f, 69.43f, 0.933f, 1.333f, 0.00f, 3.14159f }, "double_front falmer" },
		{ 0.567f, 0.000f, 0.933f, 2.400f, 104.8f, { -7.63f, 78.95f, 78.95f, 0.000f, 0.000f, 0.00f, 0.00000f }, "throat_back falmer" },
		{ 0.600f, 0.000f, 0.967f, 2.467f, 75.8f, { 0.00f, 62.42f, 62.42f, 0.000f, 0.000f, 0.00f, 3.14159f }, "throat_front falmer" },
		{ 0.933f, 0.000f, 1.800f, 2.467f, 121.6f, { 1.98f, 55.85f, 55.85f, 0.000f, 0.000f, -0.78f, 0.00000f }, "tackle_back falmer" },
		{ 0.933f, 0.000f, 1.800f, 2.467f, 114.6f, { 1.98f, 55.85f, 55.85f, 0.000f, 0.000f, -0.78f, 3.14159f }, "tackle_front falmer" },
		{ 0.917f, 0.000f, 1.827f, 2.467f, 96.2f, { 0.00f, 50.00f, 50.00f, 0.000f, 0.000f, 0.00f, 0.00000f }, "turn_std_away falmer" },
		{ 0.833f, 1.367f, 1.867f, 2.467f, 95.8f, { 0.00f, 50.00f, 50.00f, 0.000f, 0.000f, 0.00f, 0.00000f }, "turn_double_away falmer" },
		{ 1.000f, 0.000f, 1.367f, 2.467f, 83.6f, { 0.00f, 50.00f, 50.00f, 0.000f, 0.000f, 0.00f, 0.00000f }, "turn_throat_away falmer" },
		{ 0.881f, 0.000f, 1.711f, 2.467f, 133.1f, { 0.00f, 50.00f, 50.00f, 0.000f, 0.000f, 0.00f, 3.14159f }, "turn_std_face falmer" },
		{ 0.820f, 1.273f, 1.697f, 2.467f, 132.7f, { 0.00f, 50.00f, 50.00f, 0.000f, 0.000f, 0.00f, 3.14159f }, "turn_double_face falmer" },
		{ 0.967f, 0.000f, 1.333f, 2.467f, 104.5f, { 0.00f, 50.00f, 50.00f, 0.000f, 0.000f, 0.00f, 3.14159f }, "turn_throat_face falmer" },
		{ 0.400f, 0.000f, 0.700f, 1.333f, 71.3f, { 0.00f, 58.00f, 58.00f, 0.000f, 0.000f, 0.00f, 3.14159f }, "quick_throat_front falmer" },
		{ 0.400f, 0.000f, 0.700f, 1.333f, 82.5f, { -10.00f, 47.00f, 47.00f, 0.000f, 0.000f, 0.00f, 0.00000f }, "quick_throat_back falmer" },
		{ 0.450f, 0.000f, 1.360f, 2.467f, 84.9f, { -8.23f, 77.42f, 69.43f, 1.000f, 1.333f, 0.00f, 3.14159f }, "plain_front falmer" },
		{ 0.683f, 0.000f, 1.692f, 2.467f, 133.1f, { -0.51f, 43.30f, 43.30f, 0.000f, 0.000f, 0.00f, 0.00000f }, "plain_back falmer" },
		{ 0.230f, 0.000f, 1.470f, 2.467f, 90.8f, { 1.98f, -0.15f, -0.15f, 0.000f, 0.000f, -0.78f, 3.14159f }, "air_front falmer" },
		{ 0.670f, 0.000f, 1.470f, 2.467f, 90.2f, { 1.98f, -0.15f, -0.15f, 0.000f, 0.000f, -0.78f, 0.00000f }, "air_back falmer" },
	},
};
