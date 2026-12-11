// the double kill: player + A (left blade, A on the left, not mirrored); B plays the vanilla sneak throat slit victim half
// { stab, second stab, draw out, length, reach, { A x, y start, y end, moves t0, t1, z, its turn }, name }
constexpr KitClip kDualClip = { 0.700f, 0.000f, 1.400f, 2.500f, 107.5f, { -45.00f, 90.00f, 90.00f, 0.000f, 0.000f, 0.00f, 0.00000f }, "dual throat" };
constexpr RE::FormID kDualSpellID = 0x8F1;   // HB_KitDualThroatSpell (MGEF 0x8F0: OAR Dual_throat)
constexpr float kDualBX = 45.0f;          // B to the right of the player (A at minus this)
constexpr float kDualBY = 90.0f;          // B (and A) ahead of the player
constexpr float kDualBYaw = 0.f;        // B heading relative to the player (A: the same)
constexpr float kDualPopAt = 0.600f;       // the blades spring out: the punch starts here (the blade is in at 0.800)
constexpr const char* kDualBEvent = "KillMoveSneakBackA";   // Skyrim.esm IDLE 0x0F4679 pa_1HMSneakKillBackA, ENAM pa_KillMoveSneakBackA
constexpr double kDualBKillAt = 2.700;      // the DLL kills B (vanilla collapse from 1.467 s; its own 2_KillActor at 1.833)
// B plays its own clip through its own graph: cast kDualBMarkerID on B, send it staggerStart at A's KillMoveStart (clip f0);
// OAR Dual_B_back swaps every stagger clip for it (no motion: AMR annotations); kill B at kDualBKillAt, before its clip ends
constexpr RE::FormID kDualBMarkerID = 0x8F7;   // SPEL (MGEF 0x8F6), proposed: the ESP is not regenerated yet
constexpr float kDualBClipLen = 3.167f;     // B's clip length (s): its last pose held from 2.80 s
// no outward shift any more (in the table): all zeros, kept so the old code still builds
constexpr int kDualBShiftCount = 76;
constexpr float kDualBShift[kDualBShiftCount] = {
	0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f,
	0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f,
	0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f,
	0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f,
	0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f,
	0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f,
	0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f,
	0.f, 0.f, 0.f, 0.f, 0.f, 0.f,
};



// the double kill from the front: player + A (left blade, A on the left, not mirrored); B plays the vanilla sneak throat slit victim half, turned to face the player
// { stab, second stab, draw out, length, reach, { A x, y start, y end, moves t0, t1, z, its turn }, name }
constexpr KitClip kDualClipF = { 0.700f, 0.000f, 1.400f, 2.500f, 68.2f, { -45.00f, 58.00f, 58.00f, 0.000f, 0.000f, 0.00f, 3.14159f }, "dual throat front" };
constexpr RE::FormID kDualSpellIDF = 0x8F5;   // HB_KitDualThroatFrontSpell (MGEF 0x8F4: OAR Dual_throat_front)
constexpr float kDualBXF = 45.0f;          // B to the right of the player (A at minus this)
constexpr float kDualBYF = 58.0f;          // B (and A) ahead of the player
constexpr float kDualBYawF = 3.14159265f;        // B heading relative to the player (A: the same)
constexpr float kDualPopAtF = 0.600f;       // the blades spring out: the punch starts here (the blade is in at 0.800)
constexpr const char* kDualBEventF = "KillMoveSneakBackA";   // Skyrim.esm IDLE 0x0F4679 pa_1HMSneakKillBackA, ENAM pa_KillMoveSneakBackA
constexpr double kDualBKillAtF = 2.700;      // the DLL kills B (vanilla collapse from 1.467 s; its own 2_KillActor at 1.833)
// B plays its own clip through its own graph: cast kDualBMarkerIDF on B, send it staggerStart at A's KillMoveStart (clip f0);
// OAR Dual_B_front swaps every stagger clip for it (no motion: AMR annotations); kill B at kDualBKillAtF, before its clip ends
constexpr RE::FormID kDualBMarkerIDF = 0x8F9;   // SPEL (MGEF 0x8F8), proposed: the ESP is not regenerated yet
constexpr float kDualBClipLenF = 3.167f;     // B's clip length (s): its last pose held from 2.80 s
// no outward shift any more (in the table): all zeros, kept so the old code still builds
constexpr int kDualBShiftCountF = 76;
constexpr float kDualBShiftF[kDualBShiftCountF] = {
	0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f,
	0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f,
	0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f,
	0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f,
	0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f,
	0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f,
	0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f,
	0.f, 0.f, 0.f, 0.f, 0.f, 0.f,
};
