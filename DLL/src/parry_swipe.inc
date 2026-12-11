// On a parry the left arm sweeps up and out to the left - the bracer knocking the blow aside - and back: kSwipeUp up, kSwipeHold there,
// kSwipeDown back (0.26 s). Drawn on top of whatever the arm has (the graph, the block pose): world-space turns about the body's axes, as
// turned out, the wrist flicked. The left arm's bones only, nothing held or waited on: a kill (the riposte), the gun, a left-arm throw take
// the arm at once. Under g_mx (PoseFingersPass), both skeletons
constexpr double kSwipeUp = 0.08, kSwipeHold = 0.04, kSwipeDown = 0.14;
// bones) wrung the wrist: gone. The wrist is turned over instead - about the forearm's own line, 110 deg (the block pose holds the inside of
// the wrist to the face; at the top of the sweep the blade faces ahead, at the blow) - shared down the forearm as the game's clips do it:
// ForearmTwist1 a third, ForearmTwist2 two thirds, the hand all of it
constexpr float  kSwipeDeg[5] = { 40.f, 30.f, 30.f, -45.f, 110.f };   // parry_swipe.py ANG: upper arm (right, forward, up), forearm (forward), the wrist's turn

float ParrySwipeWeight()
{
	const double t = g_now - g_swipeAt.load();
	if (t < 0. || t >= kSwipeUp + kSwipeHold + kSwipeDown)
		return 0.f;
	if (t < kSwipeUp)
		return Smooth01(static_cast<float>(t / kSwipeUp));
	if (t < kSwipeUp + kSwipeHold)
		return 1.f;
	return 1.f - Smooth01(static_cast<float>((t - kSwipeUp - kSwipeHold) / kSwipeDown));
}

// 110 with Twist1 only 37 swung the bent-back hand (BendWrist, the blade out with LT held) into it - and BendWrist, after us, put the hand back
// under the forearm anyway, leaving the twist bones turned without it. Now: the forearm itself takes half the turn (Twist1 / Twist2 / the hand
// with it); the other half goes on Twist1 and Twist2 (ParrySwipeTwist) and on the hand inside BendWrist's own target (ParrySwipeHandTurn) -
// the blade and the bent-back hand both turned the whole way, as they sit with any blade out. With no blade out (no BendWrist) the hand
// takes its half in ParrySwipeTwist. PoseFingersPass may run twice a frame: the twist bones' half only with the arm's (g_swipeTwistDue), the
// hand's inside BendWrist (which redoes it from the bind pose every time)
RE::NiPoint3 g_swipeLine[2]{};       // [3rd / 1st person] the forearm's line this frame (elbow to wrist)
float        g_swipeExtra[2]{};      // ... the turn still to give the twist bones and the hand about it (rad)
bool         g_swipeTwistDue[2]{};   // the arm was posed in this pass: the twist bones' half due

RE::NiMatrix3 ParrySwipeHandTurn(int r)
{
	return std::abs(g_swipeExtra[r]) > 1e-5f ? GunAxisAngle(g_swipeLine[r], g_swipeExtra[r]) : RE::NiMatrix3{};
}

void ParrySwipeTwist(int r, bool a_hand)
{
	if (!g_swipeTwistDue[r])
		return;
	g_swipeTwistDue[r] = false;
	RotateWorld(r == 0 ? g_nodes.block3P[5].get() : g_nodes.guard[5].get(), g_swipeLine[r], g_swipeExtra[r]);
	RotateWorld(r == 0 ? g_nodes.block3P[6].get() : g_nodes.guard[6].get(), g_swipeLine[r], g_swipeExtra[r]);
	if (a_hand)
		RotateWorld(r == 0 ? g_nodes.block3P[7].get() : g_nodes.guard[7].get(), g_swipeLine[r], g_swipeExtra[r]);
}

void ParrySwipePose()
{
	static RE::NiMatrix3 lastOut[2]{};
	const auto off = [] {
		g_swipeExtra[0] = g_swipeExtra[1] = 0.f;
		g_swipeTwistDue[0] = g_swipeTwistDue[1] = false;
	};
	if (!g_cfg.parrySwipe)
		return off();
	float w = ParrySwipeWeight() * g_cfg.parrySwipeScale;
	if (w < 0.001f)
		return off();
	if (g_killActive || g_flickGunOn || g_gun.state != 0 || (g_throw.clip >= 0 && (g_throw.clip == kClipFlickL || g_throw.flick)))
		return off();   // the arm is something else's now
	auto* pc = RE::PlayerCharacter::GetSingleton();
	if (!pc)
		return;
	for (int r = 0; r < 2; ++r) {
		auto* ua = r == 0 ? g_nodes.block3P[1].get() : g_nodes.guard[1].get();
		auto* fa = r == 0 ? g_nodes.block3P[4].get() : g_nodes.guard[4].get();
		auto* hd = r == 0 ? g_nodes.block3P[7].get() : g_nodes.guard[7].get();
		if (!ua || !fa || !hd || !ua->parent)
			continue;
		if (std::memcmp(&ua->local.rotate, &lastOut[r], sizeof(RE::NiMatrix3)) == 0)
			continue;   // already done since the graph last wrote the bones
		RE::NiPoint3 f;
		if (r == 0) {
			auto* root = g_nodes.npcRoot.get();
			if (!root)
				continue;
			f = { root->world.rotate.entry[0][1], root->world.rotate.entry[1][1], 0.f };
		} else {
			const float h = pc->GetAngleZ();
			f = { std::sin(h), std::cos(h), 0.f };
		}
		if (f.Length() < 0.1f)
			continue;
		f = f / f.Length();
		const RE::NiPoint3 rt{ f.y, -f.x, 0.f }, up{ 0.f, 0.f, 1.f };
		RotateWorld(ua, rt, kSwipeDeg[0] * kDeg * w);
		RotateWorld(ua, f, kSwipeDeg[1] * kDeg * w);
		RotateWorld(ua, up, kSwipeDeg[2] * kDeg * w);
		RotateWorld(fa, f, kSwipeDeg[3] * kDeg * w);
		const float roll = kSwipeDeg[4] * kDeg * w;
		auto line = hd->world.translate - fa->world.translate;   // the forearm's line, elbow to wrist
		g_swipeExtra[r] = 0.f;
		if (line.Length() > 1.f) {
			line = line / line.Length();
			RotateWorld(fa, line, roll * 0.5f);   // half the turn on the forearm: the blade (Twist1) and the hand with it
			g_swipeLine[r] = line;
			g_swipeExtra[r] = roll * 0.5f;        // the other half: ParrySwipeTwist / BendWrist
			g_swipeTwistDue[r] = true;
		}
		lastOut[r] = ua->local.rotate;
	}
}
