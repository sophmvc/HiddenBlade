// the high double kill: player + A (the left blade, A on the left, not mirrored), OAR Dual_air; B played by the DLL (pose_play.inc)
// { stab sound, -, draw out, length, reach, { A x, y start, y end, moves t0, t1, z, its turn }, name }
constexpr KitClip kAirDualClip = { 0.200f, 0.f, 1.267f, 3.167f, 95.8f, { -38.00f, 35.00f, 35.00f, 0.000f, 0.000f, -0.80f, 0.00000f }, "air dual" };
constexpr RE::FormID kAirDualSpellID = 0x8F3;   // HB_KitAirDualSpell (MGEF 0x8F2 HB_KitAirDualFX: OAR Dual_air)
// B's spot in the player's reference frame (the clip's '2_' of air_dual_B.hkx): x right, y ahead, z, its turn
constexpr float kAirDualBSpot[4] = { 38.00f, 35.00f, -0.80f, 0.00000f };
constexpr double kAirDualBKillAt = 2.261;   // with A (the backstab slot's 2_KillActor): knocked down from the pose, then killed
#include "air_dual_B_pose.inc"
