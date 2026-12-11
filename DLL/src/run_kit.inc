// the running kills, from kKitRunShoveFront: { the shove / the dive (NPCKillShove), the body on the ground (NPCKillBodyfall),
// the player stands (the rest x3), room ahead along the facing (bodies + the move), the move ahead at the end, frames }
// release (11-22 c): the kill ends there, the player still running (0: stands at stood, the rest x3)
struct RunKitInfo
{
	float push, slam, stood, room, ahead;
	int   frames;
	float release;
};
constexpr int kRunKitCount = 4;
constexpr int kRunFrameMax = 72;
constexpr RunKitInfo kRunInfo[kRunKitCount] = {
	{ 0.333f, 0.000f, 1.133f, 357.8f, 334.0f, 72, 1.133f },   // run_shove_front
	{ 0.333f, 0.000f, 1.133f, 357.8f, 334.0f, 72, 1.133f },   // run_shove_back
	{ 0.800f, 1.233f, 2.033f, 266.7f, 259.8f, 72, 2.033f },   // run_carry_front
	{ 0.800f, 1.233f, 2.033f, 278.6f, 268.5f, 72, 2.033f },   // run_carry_back
};
// where the right-blade clip leaves the player's body off its reference (x right, y ahead): the DLL's one move at the end
constexpr float kRunEnd[kRunKitCount][2] = {
	{ 30.00f, 334.00f },   // run_shove_front
	{ 30.00f, 334.00f },   // run_shove_back
	{ 0.01f, 259.76f },   // run_carry_front
	{ 0.01f, 268.54f },   // run_carry_back
};
