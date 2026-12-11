// the push double kill: the dual throat stab (both blades into both necks), held in, both pressed down onto a knee, off the blades onto their faces
// { stab, second stab, draw out, length, reach, { A x, y start, y end, moves t0, t1, z, its turn }, name }
constexpr KitClip kDualPushClip = { 0.700f, 0.000f, 1.700f, 2.567f, 115.1f, { -45.00f, 97.50f, 97.50f, 0.000f, 0.000f, 0.00f, 0.00000f }, "dual push" };
constexpr RE::FormID kDualPushSpellID = 0x939;   // HB_KitDualPushSpell (MGEF 0x938: OAR Dual_push)
constexpr float kDualPushBX = 45.0f;          // B to the right of the player (A at minus this)
constexpr float kDualPushBY = 97.5f;          // B (and A) ahead of the player
constexpr float kDualPushBYaw = 0.f;        // B heading relative to the player (A: the same)
constexpr float kDualPushPopAt = 0.600f;       // the blades spring out: the punch starts here (in at 0.800)
constexpr double kDualPushBKillAt = 2.200;      // the DLL kills B (lying still from 2.10 s)
// B plays its own clip through its own graph: cast kDualPushBMarkerID on B, send it staggerStart at A's KillMoveStart (clip f0);
// OAR Dual_B_push_back swaps every stagger clip for it (and the four ragdoll pose-match clips for its pose at kDualPushBKillAt)
constexpr RE::FormID kDualPushBMarkerID = 0x93D;   // SPEL (MGEF 0x93C)
constexpr float kDualPushBClipLen = 2.833f;     // B's clip length (s): its last pose held
constexpr double kDualPushShoveAt = 1.067;      // the press starts: the weight onto the blades (sound: NPCKillShove)
constexpr double kDualPushFallAtA = 1.933;      // A's body hits the ground (NPCKillBodyfall)
constexpr double kDualPushFallAtB = 2.000;      // B's body hits the ground (NPCKillBodyfall)
constexpr bool kDualPushAnnotSounds = true;   // the clips carry those three as SoundPlay annotations (track 0): shove + A's fall in the paired clip, B's fall in B's clip

// the push double kill from the front: the dual throat stab (both blades into both necks), held in, both pressed down onto a knee, off the blades onto their backs
// { stab, second stab, draw out, length, reach, { A x, y start, y end, moves t0, t1, z, its turn }, name }
constexpr KitClip kDualPushClipF = { 0.700f, 0.000f, 2.000f, 2.667f, 175.5f, { -45.00f, 64.00f, 64.00f, 0.000f, 0.000f, 0.00f, 3.14159f }, "dual push front" };
constexpr RE::FormID kDualPushSpellIDF = 0x93B;   // HB_KitDualPushFrontSpell (MGEF 0x93A: OAR Dual_push_front)
constexpr float kDualPushBXF = 45.0f;          // B to the right of the player (A at minus this)
constexpr float kDualPushBYF = 64.0f;          // B (and A) ahead of the player
constexpr float kDualPushBYawF = 3.14159265f;        // B heading relative to the player (A: the same)
constexpr float kDualPushPopAtF = 0.600f;       // the blades spring out: the punch starts here (in at 0.800)
constexpr double kDualPushBKillAtF = 2.660;      // the DLL kills B (lying still from 2.60 s)
// B plays its own clip through its own graph: cast kDualPushBMarkerIDF on B, send it staggerStart at A's KillMoveStart (clip f0);
// OAR Dual_B_push_front swaps every stagger clip for it (and the four ragdoll pose-match clips for its pose at kDualPushBKillAtF)
constexpr RE::FormID kDualPushBMarkerIDF = 0x93F;   // SPEL (MGEF 0x93E)
constexpr float kDualPushBClipLenF = 3.133f;     // B's clip length (s): its last pose held
constexpr double kDualPushShoveAtF = 1.067;      // the press starts: the weight onto the blades (sound: NPCKillShove)
constexpr double kDualPushFallAtAF = 2.067;      // A's body hits the ground (NPCKillBodyfall)
constexpr double kDualPushFallAtBF = 2.300;      // B's body hits the ground (NPCKillBodyfall)
constexpr bool kDualPushAnnotSoundsF = true;   // the clips carry those three as SoundPlay annotations (track 0): shove + A's fall in the paired clip, B's fall in B's clip
