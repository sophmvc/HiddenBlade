// the bridge's look finds - BridgeLookStart - within kRapNear of the feet, the ground kRapMinDrop or more under it): the mark on the lip; LB + RB
// = to the edge, turned with the back to the drop, the rope pinned at the feet, over the edge and down the wall (the feet on it; no wall: hung
// free) to the ground; the rope left hanging there until the next shot (no refs: gone with a load). The player's collision is off from over the
// edge to the ground (the way up's trouble: the engine lands the player on the wall), the fall reset every frame. Its own clips when the anim
// session's pack has them (HB_GR_RAPPEL_CLIPS from gen_clip_refs.py: RappelPin 46 in the stagger slot, RappelOver 50 and RappelSlide 47 / twin 48
// in the fall slot); before that the launch's pin (LaunchFwd 38) and WallL / HangL
constexpr float kRapNear = 160.f;      // the edge this near the feet (flat) at most
constexpr float kRapMinDrop = 300.f;   // the ground this far under the edge at least
constexpr float kRapStandIn = 22.f;    // the feet this far behind the lip for the pin
constexpr float kRapPinAhead = 15.f;   // the rope's tail this far ahead of the feet (in, away from the drop)
constexpr float kRapOff = 38.f;        // on the way down: the feet this far off the wall's face
constexpr float kRapFree = 45.f;       // ... no wall within kProbeIn of the lip's plane: hung this far out from the lip
constexpr float kRapTopDrop = 150.f;   // over the edge: the feet this far under the lip where the way down starts
constexpr float kRapAccel = 700.f;     // the way down: units / s² up to fRappelSpeed
#ifdef HB_GR_RAPPEL_CLIPS
constexpr bool kRapClips = true;
#else
constexpr bool  kRapClips = false;
constexpr float kGrRapPinLen = 1.f, kGrRapPinPinned = 0.56f, kGrRapOverLen = 0.6f;
#endif

struct RapRun   // main thread: the rappel going on (g_run.rappel)
{
	int          phase = 0;   // 1 the pin (on the ground), 2 over the edge, 3 down the wall
	RE::NiPoint3 pin, corner, bottom, from;
	RE::NiPoint3 stand;   // 11-24 QA: where the player stood for the pin (moved off it = off the edge)
	double       t0 = 0.;
	float        pinAt = 0.f, len = 0.f;   // the pin's clip: the tail in the ground at, its end
	bool         full = false, pinned = false;
	float        z = 0.f, v = 0.f, off = 0.f;   // down: the feet's height, its pace, off the lip's plane (eased)
	int          clip = kCNone;
	int          walls = 0;                     // the wall's readings that found it
	bool         neutral = false;               // 11-25 late night review: the input let go once since the rope became the player's (the way back over the top)
	bool         onTop = false;                 // 12-05 the way back over the top: on the top, the player's own (the Vault played out, the landing waited for)
};
RapRun g_rap;
// there: in the air, its facing the way out from the wall
std::atomic<bool>  g_rapAir{ false };
std::atomic<float> g_rapOutX{ 0.f }, g_rapOutY{ 1.f };
bool RappelAirFrom(RE::NiPoint3& a_out)
{
	if (!g_rapAir.load())
		return false;
	a_out = { g_rapOutX.load(), g_rapOutY.load(), 0.f };
	return true;
}
constexpr float kRapClimb = 300.f;
constexpr float kRapEase = 1600.f;    // ... the pace eased to what the stick asks (units / s²: 0.25 s to the full way down)
float RapInput()   // +1 up .. -1 down: the stick (dead zone off), W / S
{
	const float sy = g_stickOurs.load() ? g_stickY.load() : 0.f;
	float       v = std::abs(sy) > kStickDead ? (sy - std::copysign(kStickDead, sy)) / (1.f - kStickDead) : 0.f;
	if (g_kbFwd.load())
		v += 1.f;
	if (g_kbBack.load())
		v -= 1.f;
	return std::clamp(v, -1.f, 1.f);
}
bool RapHangClip()   // the pack has RappelHang (59)
{
	static int have = -1;
	if (have < 0) {
		std::error_code ec;
		have = std::filesystem::exists(R"(Data\meshes\OpenAnimationReplacer\HiddenBladeGrapple\RappelHang\actors\character\animations\mt_jumpfall.hkx)", ec) ? 1 : 0;
		SKSE::log::info("grapple: the rappel's hanging clip {}", have ? "found (RappelHang)" : "NOT found - RappelSlide / WallL / HangL");
	}
	return have == 1;
}
bool RapClimbClip()   // 11-26 night the pack has RappelClimb (63)
{
	static int have = -1;
	if (have < 0) {
		std::error_code ec;
		have = std::filesystem::exists(R"(Data\meshes\OpenAnimationReplacer\HiddenBladeGrapple\RappelClimb\actors\character\animations\mt_jumpfall.hkx)", ec) ? 1 : 0;
		SKSE::log::info("grapple: the rappel's climbing clip {}", have ? "found (RappelClimb)" : "NOT found - Haul");
	}
	return have == 1;
}
struct RapWorld
{
	bool         on = false;
	RE::NiPoint3 pts[3];
};
RapWorld g_rapW;   // the rope left hanging (drawn in g_rapGfx, held still in the world by RopesRepin)

void RapDraw(RE::PlayerCharacter* pc, const RE::NiPoint3* a_pts, int a_n)   // the rope from its pinned tail (a hook at the first point only)
{
	DrawPath(g_rapGfx, pc, a_pts, a_n, true);
	if (g_rapGfx.hook)
		g_rapGfx.hook->SetAppCulled(true);   // DrawPath's hook at the last point: none (the hand / the rope's free end)
}

// pin (over the lip's corner) into the left fist, slack from there (sagging 0.3 x their distance, 6 at least) into the right fist at the waist
// (the brake hand), out of it and its tail hanging down to the ground. No fists found: to the hand as before
// with its end 30 under the ground and kept it off the ground (and the wall) in the passes - p moved, q not: a kick of 30 a step up, the
// tail flung ~500 up at every start, then sinking at 233 / s at most (the b damping 0.95 a step) while the fist went down at 380 (the
// preview, sim_rappel_tail.py: up to 102 over the fist, 200 down 24 deg off the plumb line on average, 90 at worst; the kick alone taken out:
// 0.4). Also a new count every 80 of the way (the resample) stopped its swing. Here: put out kept off and still; the points are the rope's
// own, S apart - only the stretch into the fist (top) shortens (a point reaching the fist dropped) or lengthens (up the rope: one put out
// of it), the rope stays where it hangs as the fist slides down it; lighter damping and bend than the main rope's (it swings); what lies on
// the ground held (half its way a step)
constexpr float kTailDamp = 0.985f, kTailBend = 0.05f, kTailGrip = 0.5f;
struct VTail
{
	std::vector<RE::NiPoint3> p, q;   // the points now, a step ago (p[0]: the fist)
	float                     S = 80.f, top = 0.f, l0 = 0.f;   // the points apart, the stretch into the fist, the length then
	double                    at = -1.;   // the last step's g_now
	RE::NiPoint3              a0;
	bool                      on = false;
};
VTail g_vtail;

// a_dt 0: settled on the fist only (RapLate)
void VTailStep(VTail& v, const RE::NiPoint3& a_a, float a_len, float a_seg, int a_max, const Edge* e, float a_floor, float a_dt)
{
	if (!v.on || v.p.size() < 3 || v.a0.GetDistance(a_a) > 300.f) {   // new / jumped: straight down
		const int n = std::clamp(static_cast<int>(std::ceil(a_len / a_seg - 0.5f)), 2, a_max);
		v.S = std::max(a_seg, a_len / static_cast<float>(n));
		v.top = a_len - static_cast<float>(n - 1) * v.S;
		v.p.assign(n + 1, a_a);
		for (int i = 1; i <= n; ++i) {
			v.p[i] = a_a - kUp * (v.top + static_cast<float>(i - 1) * v.S);
			VRopeKeepOff(v.p[i], e, a_floor);
		}
		v.q = v.p;
		v.a0 = a_a;
		v.l0 = a_len;
		v.on = true;
	}
	auto&       p = v.p;
	auto&       q = v.q;
	const float S = v.S;
	const int   ns = a_dt > 0.f ? std::clamp(static_cast<int>(std::ceil(a_dt * 120.f - 1e-4f)), 1, 4) : 0;
	const float h = ns ? a_dt / static_cast<float>(ns) : 0.f;
	for (int k = 1; k <= std::max(ns, 1); ++k) {
		const float f = ns ? static_cast<float>(k) / static_cast<float>(ns) : 1.f;
		v.top = v.l0 + (a_len - v.l0) * f - static_cast<float>(p.size() - 2) * S;
		while (v.top < 0.5f * S && p.size() > 3) {   // the fist slid past a point: in the hand now
			p.erase(p.begin() + 1);
			q.erase(q.begin() + 1);
			v.top += S;
		}
		while (v.top > 1.5f * S && static_cast<int>(p.size()) - 1 < a_max) {   // paid out (up the rope): a point out of the fist, S over the first
			const float u = std::min(S / std::max(p[0].GetDistance(p[1]), 1e-3f), 1.f);
			const auto  np = p[1] + (p[0] - p[1]) * u;
			const auto  vel = p[1] - q[1];
			p.insert(p.begin() + 1, np);
			q.insert(q.begin() + 1, np - vel);
			v.top -= S;
		}
		const int N = static_cast<int>(p.size()) - 1;
		if (ns)
			for (int i = 1; i <= N; ++i) {
				const auto vel = (p[i] - q[i]) * kTailDamp;
				q[i] = p[i];
				p[i] += vel;
				p[i].z -= kRopeGrav * h * h;
			}
		p[0] = v.a0 + (a_a - v.a0) * f;
		if (ns) {   // a little stiff: the kinks eased
			auto prev = p[0];
			for (int i = 1; i < N; ++i) {
				const auto cur = p[i];
				p[i] += ((prev + p[i + 1]) * 0.5f - cur) * kTailBend;
				prev = cur;
			}
		}
		for (int it = 0; it < 40; ++it) {
			const bool back = (it & 1) != 0;
			for (int jj = 0; jj < N; ++jj) {
				const int   j = back ? N - 1 - jj : jj;
				const float rest = j == 0 ? std::max(v.top, 1.f) : S;
				const auto  d = p[j + 1] - p[j];
				const float l = d.Length();
				if (l <= rest || l < 1e-4f)
					continue;
				const float w0 = j == 0 ? 0.f : 1.f;
				const auto  c = d * ((l - rest) / l / (w0 + 1.f));
				p[j] += c * w0;
				p[j + 1] -= c;
			}
			for (int i = 1; i <= N; ++i)
				VRopeKeepOff(p[i], e, a_floor);
		}
		if (ns)
			for (int i = 1; i <= N; ++i)
				if (p[i].z <= a_floor + 0.5f) {   // on the ground: held
					q[i].x = p[i].x - (p[i].x - q[i].x) * kTailGrip;
					q[i].y = p[i].y - (p[i].y - q[i].y) * kTailGrip;
				}
	}
	v.a0 = a_a;
	v.l0 = a_len;
}

struct RapLast
{
	double at = -1.;   // 11-30 RapDrawHands' this frame (g_now): RapLate draws it again after the camera
	bool   corner = false, tail = false;
};
RapLast g_rapLast;
void RapDrawHands(RE::PlayerCharacter* pc, const RE::NiPoint3& a_hand, bool a_corner, bool a_tail)
{
	if (!g_ropeLateNow)
		g_rapLast = { g_now, a_corner, a_tail };   // 11-30 RapLate
	const auto& a = g_rap;
	RE::NiPoint3 p[16];
	int          n = 0;
	p[n++] = a.pin;
	if (a_corner)
		p[n++] = a.corner;
	RE::NiPoint3 lf, lax, rf, rax;
	if (!FistOf(pc, true, lf, &lax) || !FistOf(pc, false, rf, &rax)) {
		p[n++] = a_hand;
		RapDraw(pc, p, n);
		return;
	}
	if (rf.z > lf.z) {
		std::swap(lf, rf);
		std::swap(lax, rax);
	}
	auto lIn = lf - lax * 3.6f, lOut = lf + lax * 3.6f;   // through the left fist: in on the pin's side
	if (lIn.GetDistance(p[n - 1]) > lOut.GetDistance(p[n - 1]))
		std::swap(lIn, lOut);
	p[n++] = lIn;
	p[n++] = lOut;
	auto rIn = rf - rax * 3.6f, rOut = rf + rax * 3.6f;   // ... the right one: in on the left fist's side
	if (rIn.GetDistance(lOut) > rOut.GetDistance(lOut))
		std::swap(rIn, rOut);
	const float d = lOut.GetDistance(rIn);
	const float sag = std::max(6.f, 0.3f * d);
	// the sag's way (11-25 night, the animation session's check of RappelSlide: straight down it went into the right thigh every frame, 7.4 deep
	// - leaning back, the thighs up, the line between the fists runs along the body's front): half down, half away from the pelvis, both square
	// to the line between the fists (0 of 85 frames into the body, at most 1.3)
	auto ln = rIn - lOut;
	if (ln.Unitize() < 1e-3f)
		ln = { 0.f, 0.f, 1.f };
	RE::NiPoint3 away{ 0.f, 0.f, 0.f };
	if (auto* r3 = pc->Get3D(false))
		if (auto* pel = r3->GetObjectByName("NPC Pelvis [Pelv]")) {
			away = (lOut + rIn) * 0.5f - pel->world.translate;
			away = away - ln * away.Dot(ln);
			if (away.Unitize() < 1e-3f)
				away = { 0.f, 0.f, 0.f };
		}
	RE::NiPoint3 v = RE::NiPoint3{ 0.f, 0.f, -1.f } * 0.5f + away * 0.5f;
	v = v - ln * v.Dot(ln);
	if (v.Unitize() < 1e-3f)
		v = { 0.f, 0.f, -1.f };
	for (int i = 1; i <= 5; ++i) {
		const float f = static_cast<float>(i) / 6.f;
		p[n++] = lOut + (rIn - lOut) * f + v * (sag * 4.f * f * (1.f - f));
	}
	p[n++] = rIn;
	p[n++] = rOut;
	const float floorZ = std::max(a.bottom.z + 2.f, rOut.z - 4000.f);
	if (a_tail && g_gc.ropePhys && rOut.z - floorZ > 40.f) {
		float dt = 0.f;
		if (!g_ropeLateNow) {
			dt = g_vtail.at < 0. ? 0.f : std::clamp(static_cast<float>(g_now - g_vtail.at), 0.f, 1.f / 30.f);
			g_vtail.at = g_now;
		}
		const float toGround = rOut.z - floorZ + 30.f;
		if (g_gc.rapTailLen > 0.f)
			VTailStep(g_vtail, rOut, std::min(g_gc.rapTailLen, toGround), 40.f, 24, &g_run.e, floorZ, dt);
		else
			VTailStep(g_vtail, rOut, toGround, 80.f, 24, &g_run.e, floorZ, dt);   // 12-07 (was VRopeStep)
		std::vector<RE::NiPoint3> all(p, p + n);
		VRopeSmooth(g_vtail.p, all);
		RapDraw(pc, all.data(), static_cast<int>(all.size()));
		return;
	}
	if (!g_ropeLateNow)
		g_vtail = {};
	if (a_tail)   // (11-25 night review: only on the way down - over the top it went through the roof)
		p[n++] = RE::NiPoint3{ rOut.x, rOut.y, std::min(rOut.z - 5.f, g_gc.rapTailLen > 0.f ? std::max(rOut.z - g_gc.rapTailLen, floorZ) : floorZ) };   // the tail down to the ground (12-07 b: fRappelTailLen)
	RapDraw(pc, p, n);
}

void RapLate(RE::PlayerCharacter* pc)   // 11-30 RopeLate (after the camera): the rope through the fists from this frame's hands
{
	// then ended (g_rap cleared): was drawn again from (0 0 0) through the fists and left so
	if (g_rapLast.at == g_now && g_rapGfx.root && g_run.rappel && g_rap.pinned)
		RapDrawHands(pc, HandPos(pc), g_rapLast.corner, g_rapLast.tail);
}

void RapDestroy()   // a new rope fired / a game loading
{
	g_vtail = {};
	DropGfx(g_rapGfx);
	g_rapW = {};
}

// the feet off the lip's plane at a height on the way down: the wall's face (the body's height over it) + kRapOff; no wall: kRapFree
float RapOffAt(const Edge& e, float z)
{
	float m = -kProbeIn;
	for (float h = z + 10.f; h <= z + 150.f; h += 20.f)
		m = std::max(m, WallOffAt(e, h));
	return m <= -kProbeIn + 1.f ? kRapFree : m + kRapOff;
}

bool RapWallAt(const Edge& e, float z)   // the feet's wall there (WallL), not hung free (HangL)
{
	return WallOffAt(e, z + 46.f) > -kProbeIn + 1.f;
}

// round the feet (12 ways, half of them each look; not the camera's way only, no looking down needed) within kRapNear2, the ground kRapMinDrop
// or more under it; the nearest (the camera's way a little first). Was: the near edge along the camera's way within 160, looking down 15 deg
constexpr float kRapNear2 = 260.f;
bool RappelEdgeAlong(RE::PlayerCharacter* pc, const RE::NiPoint3& feet, const RE::NiPoint3& d, RE::NiPoint3& a_lip, RE::NiPoint3& a_out)
{
	Hit          t;
	float        good = 0.f, bad = -1.f, topZ = feet.z;
	RE::NiPoint3 prev = feet;
	for (float s = 16.f; s <= kRapNear2; s += 32.f) {   // on: ground near the last one's height; the edge: nothing within kBrDrop under it (11-25 night review: 32 steps, then the bisect)
		const auto q = feet + d * s;
		if (Ray(pc, RE::NiPoint3{ prev.x, prev.y, topZ + 50.f }, RE::NiPoint3{ q.x, q.y, topZ + 50.f }, t))
			return false;   // a wall / a parapet on the way (a down ray starting in it would not see it - the review)
		prev = q;
		if (!Ray(pc, RE::NiPoint3{ q.x, q.y, topZ + 60.f }, RE::NiPoint3{ q.x, q.y, topZ - kBrDrop }, t)) {
			bad = s;
			break;
		}
		if (t.actor || std::abs(t.p.z - topZ) > 30.f || t.n.z < 0.6f)
			return false;   // someone, a wall, a step: no edge this way
		good = s;
		topZ = t.p.z;
	}
	if (bad < 0.f)
		return false;
	for (int i = 0; i < 4; ++i) {   // the lip a little nearer
		const float m = 0.5f * (good + bad);
		const auto  q = feet + d * m;
		if (Ray(pc, RE::NiPoint3{ q.x, q.y, topZ + 60.f }, RE::NiPoint3{ q.x, q.y, topZ - kBrDrop }, t) && !t.actor && std::abs(t.p.z - topZ) <= 30.f)
			good = m;
		else
			bad = m;
	}
	a_lip = feet + d * good;
	a_lip.z = topZ;
	a_out = d;
	if (Ray(pc, a_lip + d * 40.f - kUp * 30.f, a_lip - d * 30.f - kUp * 30.f, t) && std::abs(t.n.z) < 0.5f && Flat(t.n).Dot(d) > 0.5f)
		a_out = Flat(t.n);   // the wall under it: its own facing
	return true;
}

bool RappelLook(RE::PlayerCharacter* pc, Edge& a_out)   // the last of the looks (Tick)
{
	if (pc->IsInMidair())
		return false;
	// camera only picks among them); half of the ways looked along again each time (the feet moved 20, or 0.5 s on: each half every 0.2 s at
	// most - the rays' cost as before); the pick from all 12 by the crosshair, the last pick kept unless another is clearly nearer it
	// (kRapStick, its cone kRapConeKeep). Was: the two halves' finds kept apart, both dropped whenever the camera turned 5 deg - each look then
	// saw one half only: the two halves' best by turns (an edge straight out, one at the next way 30 deg off - farther)
	constexpr float kRapCone = 0.2618f, kRapConeKeep = 0.3491f;   // 15 deg (as before); the last pick kept to 20
	constexpr float kRapStick = 60.f;                              // its score's start (400 a radian off the crosshair + the way to it)
	struct Way
	{
		Edge e;
		bool ok = false;
	};
	static Way          way[12];
	static double       halfAt[2] = { -10., -10. };
	static RE::NiPoint3 halfFeet[2] = { { 1e9f, 0.f, 0.f }, { 1e9f, 0.f, 0.f } };
	static int          half = 0;
	static RE::NiPoint3 lastLip{ 1e9f, 0.f, 0.f };
	static double       lastPick = -10.;
	static int          gen = -1;
	if (gen != g_lookGen) {   // 12-06 review: a load / a new game - the ways looked along afresh
		gen = g_lookGen;
		for (auto& w : way)
			w = {};
		halfAt[0] = halfAt[1] = -10.;
		halfFeet[0] = halfFeet[1] = { 1e9f, 0.f, 0.f };
		half = 0;
		lastLip = { 1e9f, 0.f, 0.f };
		lastPick = -10.;
	}
	const auto          feet = pc->GetPosition();
	half ^= 1;
	if (g_now - halfAt[half] >= 0.5 || FlatDist(feet, halfFeet[half]) >= 20.f || std::abs(feet.z - halfFeet[half].z) >= 20.f) {
		halfAt[half] = g_now;
		halfFeet[half] = feet;
		for (int k = half; k < 12; k += 2) {
			way[k].ok = false;
			const float        az = static_cast<float>(k) * 0.523599f;
			const RE::NiPoint3 d{ std::sin(az), std::cos(az), 0.f };
			RE::NiPoint3       lip, out;
			if (!RappelEdgeAlong(pc, feet, d, lip, out))
				continue;
			Hit        t;
			const auto o = lip + out * kRapFree;
			if (!Ray(pc, o + kUp * 10.f, o - kUp * 4000.f, t) || t.actor || lip.z - t.p.z < kRapMinDrop)
				continue;
			Edge e;
			e.rappel = true;
			e.lip = lip;
			e.out = out;
			e.rapBottom = t.p;
			e.rise = t.p.z - lip.z;
			e.flat = FlatDist(feet, lip);
			e.from = feet;
			e.feet = feet;
			e.layer = t.layer;
			e.ok = true;
			way[k] = { e, true };
		}
	}
	auto* cam = RE::PlayerCamera::GetSingleton();
	if (!cam || !cam->cameraRoot)
		return false;
	const auto eye = cam->cameraRoot->world.translate;
	const auto camF = cam->cameraRoot->world.rotate * RE::NiPoint3{ 0.f, 1.f, 0.f };
	if (g_now - lastPick > 1.0)
		lastLip = { 1e9f, 0.f, 0.f };   // (not shown for a while: a fresh pick)
	int   best = -1;
	float bestS = 1e9f;
	for (int k = 0; k < 12; ++k) {
		const auto& w = way[k];
		if (!w.ok || g_now - halfAt[k & 1] > 0.6 || w.e.feet.GetDistance(feet) >= 40.f)
			continue;   // (looked along from too far off)
		auto toLip = w.e.lip - eye;
		if (toLip.Unitize() < 1.f)
			continue;
		const float aimOff = std::acos(std::clamp(toLip.Dot(camF), -1.f, 1.f));
		const bool  last = w.e.lip.GetDistance(lastLip) < 30.f;
		if (aimOff > (last ? kRapConeKeep : kRapCone))
			continue;   // not near the crosshair
		const float score = aimOff * 400.f + FlatDist(feet, w.e.lip) - (last ? kRapStick : 0.f);
		if (score < bestS) {
			bestS = score;
			best = k;
		}
	}
	if (best < 0)
		return false;
	lastLip = way[best].e.lip;
	lastPick = g_now;
	a_out = way[best].e;
	a_out.at = g_now;
	return true;
}

// Fired: g_run reset, r.e the rappel's edge. The wall under the lip read down to the ground (as the way up's reading), then to the edge
void RappelBegin(RE::PlayerCharacter* pc)
{
	auto& r = g_run;
	auto& e = r.e;
	auto& a = g_rap;
	a = {};
	Hit t;
	e.profN = 0;
	e.ledgeOut = 0.f;
	for (float z = e.lip.z - 20.f; z >= e.rapBottom.z + 10.f && e.profN < static_cast<int>(e.prof.size()); z -= 20.f) {
		RE::NiPoint3 c = e.lip;
		c.z = z;
		float off = -kProbeIn;
		if (Ray(pc, c + e.out * 90.f, c - e.out * kProbeIn, t) && !t.actor) {
			off = (t.p - c).Dot(e.out);
			++a.walls;
		}
		e.prof[e.profN++] = off;
		e.ledgeOut = std::max(e.ledgeOut, off);
	}
	a.corner = e.lip + e.out * 3.f + kUp * 2.f;
	a.bottom = e.rapBottom;
	r.rappel = true;
	r.heading = std::atan2(-e.out.x, -e.out.y);   // the back to the drop
	const auto feet = pc->GetPosition();
	auto       stand = e.lip - e.out * kRapStandIn;
	stand.z = feet.z;
	const float away = FlatDist(stand, feet);
	SKSE::log::info("grapple: LB + RB - a rappel from the edge at ({:.0f} {:.0f} {:.0f}) down {:.0f} to the ground ({} of {} readings found a wall under it)",
		e.lip.x, e.lip.y, e.lip.z, e.lip.z - e.rapBottom.z, a.walls, e.profN);
	FollowersHold(true);   // not after the player down the drop
	if (away > 25.f) {
		r.st = St::kWalk;
		r.walkTo = stand;
		r.t0 = g_now;
		r.walkBest = away;
		r.walkCheckAt = g_now + 0.3;
		SKSE::log::info("grapple: a rappel - walking {:.0f} to the edge first", away);
		return;
	}
	r.st = St::kTurn;
	r.t0 = g_now;
}

// kTurn done (the back to the drop): the rope's tail into the ground just ahead of the feet
void RapPin(RE::PlayerCharacter* pc)
{
	auto& r = g_run;
	auto& a = g_rap;
	r.st = St::kRappel;
	a.phase = 1;
	a.t0 = g_now;
	const auto         feet = pc->GetPosition();
	a.stand = feet;
	const RE::NiPoint3 in{ -r.e.out.x, -r.e.out.y, 0.f };
	a.pin = feet + in * kRapPinAhead;
	Hit t;
	if (Ray(pc, a.pin + kUp * 40.f, a.pin - kUp * 60.f, t) && !t.actor)
		a.pin = t.p;
	a.full = false;
	if (AnimFaction() && (kRapClips || kGrHaveJumpOff)) {
		SetClip(pc, kRapClips ? kCRapPin : kCLaunchFwd);
		a.full = pc->NotifyAnimationGraph("staggerStart");
		if (!a.full) {
			SKSE::log::info("grapple: the graph turned staggerStart down - the rappel's pin without its clip");
			SetClip(pc, kCNone);
		}
	}
	a.pinAt = a.full ? (kRapClips ? kGrRapPinPinned : kGrLaunchFwdGrip) : 0.25f;
	a.len = a.full ? (kRapClips ? kGrRapPinLen : kGrLaunchFwdLen) : 0.45f;
	SKSE::log::info("grapple: a rappel - pinning the rope at the feet{}", a.full ? (kRapClips ? " (RappelPin)" : " (LaunchFwd's pin for now)") : " (no clip)");
}

void RapLeave(RE::PlayerCharacter* pc)   // the run over with the rope pinned: left hanging from its tail over the lip to the ground
{
	auto& a = g_rap;
	if (!a.pinned || !pc)
		return;
	const auto& e = g_run.e;
	g_rapW.on = true;
	g_rapW.pts[0] = a.pin;
	g_rapW.pts[1] = a.corner;
	auto end = a.corner + e.out * (std::max(0.f, e.ledgeOut) + 4.f);
	end.z = a.bottom.z + 3.f;
	g_rapW.pts[2] = end;
	RapDraw(pc, g_rapW.pts, 3);
}

void RappelUpdate(RE::PlayerCharacter* pc, float dt)
{
	auto&       r = g_run;
	auto&       a = g_rap;
	auto&       e = r.e;
	const auto  hand = HandPos(pc);
	const float tau = static_cast<float>(g_now - a.t0);
	if (g_reHold) {   // 11-24 QA: the followers let go for a save - held again (BridgeUpdate does it for the bridge only)
		g_reHold = false;
		FollowersHold(true);
	}
	if (a.phase == 1) {   // on the ground, the pin's clip: held turned to the wall
		if (pc->IsInMidair() || FlatDist(pc->GetPosition(), a.stand) > 40.f) {   // 11-24 QA: the back to the drop - stepped / pushed off it
			End(pc, "moved off the spot at the pin (off the edge?)");
			return;
		}
		float dh = r.heading - pc->GetAngleZ();
		while (dh > 3.14159265f) dh -= 6.2831853f;
		while (dh < -3.14159265f) dh += 6.2831853f;
		pc->SetHeading(pc->GetAngleZ() + dh * std::min(1.f, dt * 10.f));
		if (tau >= a.pinAt) {
			if (!a.pinned)
				GrBite(pc, a.pin);   // 11-24 the tail pinned into the ground
			a.pinned = true;
			const RE::NiPoint3 pts[2] = { a.pin, hand };
			RapDraw(pc, pts, 2);
		}
		if (tau < a.len)
			return;
		a.phase = 2;   // over the edge: in the fall state, the collision off (AscentColTick)
		a.t0 = g_now;
		a.pinned = true;
		a.from = pc->GetPosition();
		if (a.full) {
			// +0.15 s): out of the pin's stagger straight into the fall - JumpFall is a root wildcard; SetClip's staggerStop took the graph
			// through the idle first. The flags off here, so SetClip sends none
			pc->AsActorState()->actorState2.staggered = 0;
			pc->SetGraphVariableBool("IsStaggering", false);
			SKSE::log::info("grapple: a rappel - the pin's stagger left by the fall (no staggerStop)");
		}
		a.clip = kRapClips ? kCRapOver : kCWallL;
		SetClip(pc, a.clip);
		if (!pc->IsInMidair())
			pc->NotifyAnimationGraph("JumpFall");
		r.lifted = true;
		r.lastSet = a.from;
		a.z = std::max(e.lip.z - kRapTopDrop, a.bottom.z + 1.f);
		a.off = RapOffAt(e, a.z);
		SKSE::log::info("grapple: a rappel - over the edge ({} the way down)", a.walls ? "a wall on" : "hung free");
		return;
	}
	if (pc->GetPosition().GetDistance(r.lastSet) > 80.f) {
		End(pc, "moved off the way down");
		return;
	}
	if (a.phase == 2) {   // the heels to the lip, then down to the top of the way down
		const float T = kRapClips ? kGrRapOverLen : 0.6f;
		const float s = Smooth(std::clamp(tau / T, 0.f, 1.f));
		const auto  P1 = e.lip + e.out * 8.f + kUp * 6.f;
		auto        P2 = e.lip + e.out * a.off;
		P2.z = a.z;
		const auto q0 = a.from + (P1 - a.from) * s;
		const auto q1 = P1 + (P2 - P1) * s;
		Place(pc, r, q0 + (q1 - q0) * s, dt);
		RapDrawHands(pc, hand, hand.z <= a.corner.z - 5.f, false);   // 11-25 night through both fists
		if (tau >= T) {
			a.phase = 3;
			a.t0 = g_now;
			a.v = 0.f;
			StickOn();   // 11-25 late night the stick / W-S the rope's
			a.neutral = false;
			GrappleNote(HbTr("gr_rappel_hint", "Rope launcher: left stick (W / S) up and down, LB + RB to hook up high"));
		}
		return;
	}
	if (a.phase == 4) {   // 11-25 late night up at the rope's top and still up: back over the edge onto where it began (the vault's clip)
		// Vault: its clip cut there, the rank off still in the fall state - the fall slot's own clip, the arms out, till the engine landed her):
		// over the edge in the Vault's own time (on the top at kVaultLanded, as the way up), handed over there, the clip on to its end, done
		// once landed (out of the fall state) - kRapTopWait more at most
		g_rapAir = false;
		constexpr float kRapTopWait = 0.4f;
		const float     T = kVaultLanded;   // (was 0.9)
		RapDrawHands(pc, hand, hand.z <= a.corner.z - 5.f, false);
		if (!a.onTop) {
			const float s = Smooth(std::clamp(tau / T, 0.f, 1.f));
			const auto  P1 = e.lip + e.out * 6.f + kUp * 30.f;
			const auto  q0 = a.from + (P1 - a.from) * s;
			const auto  q1 = P1 + (a.stand - P1) * s;
			Place(pc, r, q0 + (q1 - q0) * s, dt);
			if (tau >= T) {
				Place(pc, r, a.stand, dt);
				ZeroVel(pc, false);
				g_holdXYUntil = g_now + 0.25;
				ColOn(pc);
				ResetFall(pc, a.stand.z);
				r.lifted = false;
				a.onTop = true;
			}
			return;
		}
		const bool air = pc->IsInMidair();
		if (tau >= kGrRefVaultLen && (!air || tau >= kGrRefVaultLen + kRapTopWait)) {
			SKSE::log::info("grapple: a rappel - back on the top, the Vault played out at {:.2f} s{}", tau, air ? " (still not landed: done anyway)" : "");
			End(pc, "climbed back up the rope");
		}
		return;
	}
	// there; up at the top: back over the edge (phase 4). Was: down to the ground in one go. The feet off the wall's face as it goes
	g_rapAir = true;
	g_rapOutX = e.out.x;
	g_rapOutY = e.out.y;
	const float in = RapInput();
	if (std::abs(in) < 0.2f)
		a.neutral = true;
	const float want = in < 0.f ? g_gc.rappelSpeed * -in : in > 0.f ? -kRapClimb * in : 0.f;   // + down
	a.v += std::clamp(want - a.v, -kRapEase * dt, kRapEase * dt);
	const float top = std::max(e.lip.z - kRapTopDrop, a.bottom.z + 1.f);
	if (a.v < 0.f && a.z >= top - 0.5f) {   // at the top going up
		a.v = 0.f;
		if (in > 0.5f && a.neutral) {   // (review: not with up still held from over the edge)
			a.phase = 4;
			a.t0 = g_now;
			a.from = pc->GetPosition();
			StickOff();
			SetClip(pc, kCVault);
			SKSE::log::info("grapple: a rappel - up at the rope's top: back over the edge");
			return;
		}
	}
	float dz = a.v * dt;   // + down
	if (a.z - dz > top)
		dz = a.z - top;
	a.off += std::clamp(RapOffAt(e, a.z - dz) - a.off, -150.f * dt, 150.f * dt);
	auto pos = e.lip + e.out * a.off;
	pos.z = a.z;
	Hit  t;
	const bool ground = dz > 0.f && Ray(pc, pos + kUp * 30.f, pos - kUp * (dz + 2.f), t) && !t.actor && t.n.z > 0.2f;   // 11-24 QA: a steep slope is ground too (was 0.5: slid into it)   // the ground (or a ledge) reached
	if (ground || (dz > 0.f && a.z - dz <= a.bottom.z + 1.f)) {
		pos.z = ground ? t.p.z + 1.f : a.bottom.z + 1.f;
		Place(pc, r, pos, dt);
		ColOn(pc);
		ResetFall(pc, pos.z);
		r.lifted = false;
		GrLoopFinish(pc, kGrSSlide, kGrSSlideEnd, g_gc.sndSlide);   // 11-24 the rope's end: the slide's sound ends here
		End(pc, "rappelled down");
		return;
	}
	a.z -= dz;
	pos.z = a.z;
	const int clip = a.v < -5.f ? (RapClimbClip() ? kCRapClimb : kCHaul) :
					 RapHangClip() ? kCRapHang :                             // down / hanging: the legs loose (the pack's RappelHang)
					 a.v > 5.f && kRapClips ? kCRapSlide : (RapWallAt(e, a.z) ? kCWallL : kCHangL);
	if (clip != a.clip) {
		a.clip = clip;
		SetClip(pc, clip);
	}
	Place(pc, r, pos, dt);
	RapDrawHands(pc, hand, true, true);   // 11-25 night through both fists, slack between, the tail down
}

void RappelOnEnd(RE::PlayerCharacter* pc)   // End (g_run still as it was)
{
	g_rapLast = {};     // 12-05 no RapLate after the end (the rope left hanging as RapLeave drew it)
	g_rapAir = false;   // 11-25 late night
	if (!g_run.rappel)
		return;
	FollowersHold(false);
	RapLeave(pc);
	g_rap = {};
}

void RappelIdleTick(RE::PlayerCharacter* pc)   // no hook out: the rope left hanging - drawn again when its parent changed (a cell), hidden far off
{
	if (!g_rapW.on)
		return;
	if (!g_rapGfx.root || g_rapGfx.root->parent != WorldParent(pc))
		RapDraw(pc, g_rapW.pts, 3);
	if (g_rapGfx.root)
		g_rapGfx.root->SetAppCulled(pc->GetPosition().GetDistance(g_rapW.pts[1]) > 8000.f);
}
