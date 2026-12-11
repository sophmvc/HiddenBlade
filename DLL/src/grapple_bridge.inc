// fixed where it was shot from and where it bit; under it the player swings back and forth, both hands on it"; "up onto it from under it
// did not go (no key?)" - X.
// Aimed (LookFor -> FindBridgeAt): the player at an edge (a drop of kBrDrop or more within kBrNearSearch the way the camera looks), the
// crosshair on a far edge fBridgeMin - fBridgeMax off and from 600 under to 20 deg over, the rope's line and the hanging body's way open.
// Pressed: walked to kBrStandBack behind the near edge, LaunchFwd (the hook out; at its grip the rope's tail pinned into the near lip),
// Enter (off the edge, swung under it on both hands). Under it: settling (BSwing, once) / still (BHang2) / slid along (Zip - the bracer's
// winch: the stick, along the rope as the camera sees it; the other way = turned round first); at either end up onto its top (the vault,
// as the way up's). X: FlipUp onto it - invisible treads (HiddenBlade.esp 0xE01 HB_GrappleTread, tread.nif: a box on the stair helpers'
// layer, the character's only) laid along the unloaded rope, the player sneaking on them, the stick only along it; X again: FlipDown under
// it; Y: off it sideways (falls). The rope stays up fBridgeKeep s after, drawn only (not in a save)
// right under the feet (at the near lip when the rope's line from the feet is blocked), the aim wider (the edge within 600, 300 - 5000 off,
// down to 1500 under); the bridge left in the world (two hook refs, the treads, the rope drawn world-fixed) until the next rope is fired,
// found again after a load, walked onto from a platform = on it; followers told to wait while the player is on it; the feet on the rope
constexpr float kBrNearSearch = 600.f;
constexpr float kBrDrop = 250.f;         // ... a drop at least this deep past it
constexpr float kBrStandBack = 22.f;     // Enter: made for the rope's end 22 ahead of the feet, 10 over the ground
constexpr float kBrPinUp = 5.f;
constexpr float kBrSag = 0.02f;          // unloaded: the middle this much of the span under the chord
constexpr float kBrDip = 0.04f;          // loaded (a V at the hands): the middle this much at most ...
constexpr float kBrDipMax = 150.f;       // ... and no more than this
constexpr float kBrEndOff = 35.f;        // the hands this far off an end's lip plane: up onto it
constexpr float kTreadLen = 100.f;       // tread.nif: a box 100 long (Y), 16 wide, 4 thick, about its middle
constexpr float kTreadHalfT = 2.f;
constexpr float kTreadTop = 1.5f;        // the treads' top over the rope's middle (FlipUp ends with the feet there)
// hand takes the body on along it (inertia, speeding up); the other way: turned round first, then back"; "onto it not by crouching and
// hanging on - a jump ahead, the hands catch it and it slides on a way; reaching the far side that way it goes straight over"
constexpr float kBrG = 900.f;            // along the rope: gravity's share (u.z of it), units / s²
constexpr float kBrFric = 300.f;         // ... the hands' / the bracer's friction, units / s² (11-24: 180 -> 300, "slides out too far")
constexpr float kZipKick = 250.f;        // ZipStart's go: off with this pace
constexpr float kEnterAssist = 900.f;    // after the jump onto it: the bracer's winch pushes on along it (units / s²) ...
constexpr float kEnterAssistTime = 0.3f; // ... this long, up to kEnterAssistMax (11-24 less: a coast of some 3 - 4 m then)
constexpr float kEnterAssistMax = 400.f;

inline float BrSag(float L, float s)
{
	const float f = std::clamp(s / std::max(L, 1.f), 0.f, 1.f);
	return 4.f * kBrSag * L * f * (1.f - f);
}
inline float BrDip(float L, float s)
{
	const float f = std::clamp(s / std::max(L, 1.f), 0.f, 1.f);
	return std::min(kBrDipMax, 4.f * kBrDip * L * f * (1.f - f));
}

struct BridgeRun   // main thread: the player on a bridge now (its geometry; a walk-on copies g_wb's)
{
	RE::NiPoint3 A, B, u, uf;   // the ends (near: pinned at the feet / the near lip; far: the bite), A -> B, flat
	float        L = 0.f;
	Edge         farE, nearE;   // the ends' tops to go up onto (lip, out toward the rope)
	bool         ends = false;  // ... known (not for a bridge found again after a load)
	float        sA = 0.f, sB = 0.f;     // the hands' way along it at which an end is reached
	float        sT0 = 0.f, sT1 = 0.f;   // 11-24 the treads along it: from just past the near lip to the far lip
	RE::NiPoint3 jumpAt;                 // 11-24 where the jump off the edge goes from (kBrStandBack behind the near lip)
	RE::NiPoint3 hopFrom, hopTo;
	float        hopH = 40.f;            // ... the arc's height over the straight way (over what is in the way + 25)
	RE::NiPoint3 SB;                     // 11-25 the far end's stake: the rope over the far lip's corner into the ground there (zero: none)
	bool         pinned = false;
	float        bs = 0.f, bv = 0.f;   // the hands along A -> B (s), its pace (+ = toward B)
	int          dir = 1;              // facing: +1 toward B
	double       turnUntil = 0.;
	int          hang = 2;             // 0 sliding (Zip), 1 settling (BSwing), 2 still (BHang2)
	double       hangAt = 0.;
	float        dip = 0.f;            // the V's depth at the hands now (eased)
	bool         flipQueued = false;   // X while sliding: up onto it once stopped
	bool         starting = false;     // 11-23 e ZipStart playing (the slide from its go)
	bool         turning = false;      // ... BTurn playing (the heading turned at its end)
	double       actAt = 0.;
	double       assistUntil = -1.;   // 11-23 e: the jump's push on along it until then
	RE::NiPoint3 from, fix;            // a clip's start ref; where its end has to be (eased onto over it)
	double       t0 = 0.;
	int          tries[2] = { 0, 0 };  // the ways up onto the near / far end tried (fell back)
	int          topEnd = 0;           // up onto: +1 the far end, -1 the near
	bool         sneakWas = false, sneakForced = false, standing = false;
	double       offAt = -1.;
	double       noteAt = -10.;
	float        lastZ = 0.f;        // 11-25 night the feet's height last frame (a jump on it: coming down)
	bool         airSneak = false;   // ... sneaking as the jump went up
};
BridgeRun g_br;
double    g_bridgeOffAt = -10.;   // 11-25 night off a bridge last (not caught onto it again at once)
// as it is until the next rope is fired: its two hooks (refs of HB_GrappleAnchor 0xE02 - they come back with a save: the bridge found again
// between them), its treads (HB_GrappleTread refs, from past the near lip to the far lip), its rope (hung under the player's root, held still in
// the world each pose pass: RopesRepin - drawn again only when its shape changes)
struct WorldBridge
{
	bool                             on = false;
	RE::NiPoint3                     A, B, u, uf;
	float                            L = 0.f;
	bool                             ends = false;
	Edge                             farE, nearE;
	float                            sA = 0.f, sB = 0.f, sT0 = 0.f, sT1 = 0.f;
	RE::ObjectRefHandle              anchA, anchB;
	RE::NiPoint3                     SB;               // 11-25 the far stake (B the lip's corner)
	bool                             haveSB = false;
	std::vector<RE::ObjectRefHandle> treads;
	double                           treadCheckAt = -1.;
	RopeGfx                          gfx;
	bool                             dirty = true;   // the rest shape to be drawn (again)
};
WorldBridge g_wb;
std::vector<RE::ActorHandle> g_held;
bool                         g_reHold = false;   // ... let go for a save: held again after it

inline RE::NiPoint3 BrRest(const RE::NiPoint3& A, const RE::NiPoint3& u, float L, float s) { return A + u * s - kUp * BrSag(L, s); }

void CamFlat(RE::PlayerCharacter* pc, RE::NiPoint3& cf, RE::NiPoint3& cr)   // the camera's flat ahead / right
{
	auto* cam = RE::PlayerCamera::GetSingleton();
	auto* root = cam ? cam->cameraRoot.get() : nullptr;
	cf = root ? Flat(root->world.rotate * RE::NiPoint3{ 0.f, 1.f, 0.f }) : RE::NiPoint3{};
	if (cf.SqrLength() < 0.5f)
		cf = { std::sin(pc->GetAngleZ()), std::cos(pc->GetAngleZ()), 0.f };
	cr = { cf.y, -cf.x, 0.f };
}

template <std::size_t N>
RE::NiPoint3 GripAt(const float (&a_g)[N][4], float a_t, bool* a_on = nullptr)   // a clip's fists' middle (over its ref) at a time
{
	const float at = std::clamp(a_t * kGrRefFps, 0.f, static_cast<float>(N - 1));
	const auto  i = std::min(static_cast<std::size_t>(at), N - 2);
	const float f = at - static_cast<float>(i);
	if (a_on)
		*a_on = (f < 0.5f ? a_g[i][3] : a_g[i + 1][3]) > 0.5f;
	return { a_g[i][0] + (a_g[i + 1][0] - a_g[i][0]) * f, a_g[i][1] + (a_g[i + 1][1] - a_g[i][1]) * f, a_g[i][2] + (a_g[i + 1][2] - a_g[i][2]) * f };
}
inline RE::NiPoint3 V3(const float (&a)[3]) { return { a[0], a[1], a[2] }; }

// a clip's frame (x right, y ahead, z up) in the world, facing a_fwd (flat)
inline RE::NiPoint3 InFrame(const RE::NiPoint3& a_fwd, const RE::NiPoint3& v)
{
	const RE::NiPoint3 right{ a_fwd.y, -a_fwd.x, 0.f };
	return right * v.x + a_fwd * v.y + kUp * v.z;
}

// ---- the rope's look along a line of points (hooks drawn: the bite's at the last, the pinned tail's at the first) --------------------------
void DropGfx(RopeGfx& g)
{
	if (g.root && g.root->parent)
		g.root->parent->DetachChild(g.root.get());
	const bool w = g.warned;
	g = {};
	g.warned = w;
}

void DrawPath(RopeGfx& g, RE::PlayerCharacter* pc, const RE::NiPoint3* a_pts, int a_n, bool a_hooks)
{
	auto* parent = WorldParent(pc);
	if (!parent || a_n < 2) {
		DropGfx(g);
		return;
	}
	if (!g.root || g.root->parent != parent) {
		DropGfx(g);
		auto* root = RE::NiNode::Create(0);
		if (!root)
			return;
		root->name = "HiddenBlade_GrappleBridge";
		parent->AttachChild(root, true);
		g.root.reset(root);
	}
	g.root->SetAppCulled(false);
	if (a_hooks)
		for (auto* h : { &g.hook, &g.hook2 })
			if (!*h)
				if (auto* m = LoadModel(kHookNif)) {
					g.root->AttachChild(m, true);
					h->reset(m);
				}
	float total = 0.f;
	for (int i = 1; i < a_n; ++i)
		total += a_pts[i].GetDistance(a_pts[i - 1]);
	const int n = std::clamp(static_cast<int>(std::round(total / kRopeSeg)), a_n - 1, 150);
	while (static_cast<int>(g.segs.size()) < n) {
		auto* sg = LoadModel(kRopeNif);
		if (!sg)
			break;
		g.root->AttachChild(sg, true);
		g.segs.emplace_back(sg);
	}
	PlaceWorld(g.root.get(), { 0.f, 0.f, 0.f }, RE::NiMatrix3{}, 1.f);
	int k = 0;
	for (int i = 1; i < a_n && k < static_cast<int>(g.segs.size()); ++i) {
		const auto  a = a_pts[i - 1], d = a_pts[i] - a_pts[i - 1];
		const float l = d.Length();
		const int   m = i == a_n - 1 ? std::max(1, n - k) : std::max(1, static_cast<int>(std::round(l / std::max(total, 1.f) * static_cast<float>(n))));
		for (int j = 0; j < m && k < static_cast<int>(g.segs.size()); ++j, ++k) {
			auto* seg = g.segs[k].get();
			seg->SetAppCulled(false);
			PlaceSeg(seg, a + d * (static_cast<float>(j) / static_cast<float>(m)), d, std::max(l / static_cast<float>(m), 0.5f) / kRopeSeg);   // 11-25 late night (its thickness kept)
		}
	}
	for (; k < static_cast<int>(g.segs.size()); ++k)
		g.segs[k]->SetAppCulled(true);
	if (a_hooks && g.hook)
		PlaceWorld(g.hook.get(), a_pts[a_n - 1], AlongY(a_pts[a_n - 1] - a_pts[a_n - 2]), 1.f);
	if (a_hooks && g.hook2)
		PlaceWorld(g.hook2.get(), a_pts[0], AlongY(a_pts[0] - a_pts[1]), 1.f);
	RE::NiUpdateData ud{};
	g.root->Update(ud);
}

void DrawRest(RE::PlayerCharacter* pc)   // nobody on it: a gentle sag (the world bridge's)
{
	auto&        w = g_wb;
	RE::NiPoint3 pts[18];
	for (int i = 0; i <= 16; ++i)
		pts[i] = BrRest(w.A, w.u, w.L, w.L * static_cast<float>(i) / 16.f);
	pts[17] = w.SB;   // 11-25 on over the far lip into the ground
	DrawPath(w.gfx, pc, pts, w.haveSB ? 18 : 17, false);
	w.dirty = false;
}

void DrawThrough(RE::PlayerCharacter* pc, const RE::NiPoint3& P)   // pulled down at P (the fists)
{
	const RE::NiPoint3 pts[4] = { g_wb.A, P, g_wb.B, g_wb.SB };
	DrawPath(g_wb.gfx, pc, pts, g_wb.haveSB ? 4 : 3, false);   // 11-25 the far stake
	g_wb.dirty = true;
}

void EnsureRest(RE::PlayerCharacter* pc)   // the rest shape, drawn only when it is not there as it is
{
	if (g_wb.on && (g_wb.dirty || !g_wb.gfx.root || g_wb.gfx.root->parent != WorldParent(pc)))
		DrawRest(pc);
}

// kTop / kCheck: the rope at the top (a bridge's stays up)
void TopRope(RE::PlayerCharacter* pc, const RE::NiPoint3& hand, bool held)
{
	auto& r = g_run;
	if (!r.bridge) {
		if (held)
			DrawRope(pc, hand, r.bite, 0.f);
		else
			DropRope();
		return;
	}
	if (held)
		DrawThrough(pc, hand);
	else
		EnsureRest(pc);
}

// the pose pass (under g_mx, after the animation: the player's root is where it is this frame): the ropes hung under it held still in the
void RopesRepin(RE::PlayerCharacter* pc)
{
	auto* parent = pc ? WorldParent(pc) : nullptr;
	if (!parent)
		return;
	for (RopeGfx* g : { &g_gfx, &g_wb.gfx, &g_rapGfx }) {   // 11-24 the rappel's too
		if (!g->root || g->root->parent != parent)
			continue;
		PlaceWorld(g->root.get(), { 0.f, 0.f, 0.f }, RE::NiMatrix3{}, 1.f);
		RE::NiUpdateData ud{};
		g->root->Update(ud);
	}
}

// rope's line (still and walking; 20 deg at most). Once per animation write (the thigh's local as we left it = done this frame)
void FeetOnRope(RE::PlayerCharacter* pc)
{
	auto& w = g_wb;
	auto* r3 = pc->Get3D(false);
	if (!w.on || !r3)
		return;
	static constexpr const char* kThigh[2] = { "NPC L Thigh [LThg]", "NPC R Thigh [RThg]" };
	static constexpr const char* kFoot[2] = { "NPC L Foot [Lft ]", "NPC R Foot [Rft ]" };
	static RE::NiMatrix3 last[2];
	static bool          have[2] = { false, false };
	const RE::NiPoint3   side{ w.uf.y, -w.uf.x, 0.f };
	for (int i = 0; i < 2; ++i) {
		auto* th = r3->GetObjectByName(kThigh[i]);
		auto* ft = r3->GetObjectByName(kFoot[i]);
		if (!th || !ft || !th->parent)
			continue;
		if (have[i] && std::memcmp(&th->local.rotate, &last[i], sizeof(RE::NiMatrix3)) == 0)
			continue;
		const auto  f = ft->world.translate;
		const float s = (f - w.A).Dot(w.u);
		const float d = (f - (w.A + w.u * s)).Dot(side);   // off the rope's line, sideways
		const float len = std::max(40.f, th->world.translate.z - f.z);
		const float ang = std::clamp(std::atan2(d, len), -0.35f, 0.35f);   // about the rope's way: the foot moves by -ang x len sideways
		if (std::abs(ang) < 0.003f) {
			have[i] = false;
			continue;
		}
		GunTurnBone(th, GunAxisAngle(w.uf, ang));
		smpg::PoseUpdate(th);
		last[i] = th->local.rotate;
		have[i] = true;
	}
}

// ---- the treads, the hooks ----------------------------------------------------------------------------------------------------------
RE::TESObjectSTAT* StatOf(RE::FormID a_id, const char* a_name, bool& a_looked, RE::TESObjectSTAT*& a_base)
{
	if (!a_looked) {
		a_looked = true;
		auto* dh = RE::TESDataHandler::GetSingleton();
		a_base = dh ? dh->LookupForm<RE::TESObjectSTAT>(a_id, "HiddenBlade.esp") : nullptr;
		SKSE::log::info("grapple: {} {}", a_name, a_base ? "found" : "NOT found (an older HiddenBlade.esp)");
	}
	return a_base;
}
RE::TESObjectSTAT* TreadBase()
{
	static bool               looked = false;
	static RE::TESObjectSTAT* base = nullptr;
	return StatOf(0xE01, "HB_GrappleTread", looked, base);
}
RE::TESObjectSTAT* AnchorBase()
{
	static bool               looked = false;
	static RE::TESObjectSTAT* base = nullptr;
	return StatOf(0xE02, "HB_GrappleAnchor", looked, base);
}
RE::TESObjectSTAT* StakeBase()
{
	static bool               looked = false;
	static RE::TESObjectSTAT* base = nullptr;
	return StatOf(0xE03, "HB_GrappleStake", looked, base);
}

// a ref's angle (x, y, z) that turns its +Y onto a_fwd, its +X onto a_right (made square to a_fwd). 11-24 the treads' log: the engine builds a ref's
// 3D rotation as Rx(x) Ry(y) Rz(z) in its own terms - each the standard rotation by the negative angle - so the pitch goes about the world's X
// after the heading (a tread put in as "x = its front down" on a rope going -0.07 along -X came out 0.02 up). M = Rx(a) Ry(b) Rz(c) standard,
// its columns right / ahead / up: b = asin(up.x), a = atan2(-up.y, up.z), c = atan2(-ahead.x, right.x); the angle is (-a, -b, -c)
RE::NiPoint3 RefAngles(RE::NiPoint3 a_fwd, RE::NiPoint3 a_right)
{
	if (a_fwd.Unitize() < 1e-4f)
		a_fwd = { 0.f, 1.f, 0.f };
	a_right = a_right - a_fwd * a_right.Dot(a_fwd);
	if (a_right.Unitize() < 1e-4f) {
		a_right = RE::NiPoint3{ a_fwd.y, -a_fwd.x, 0.f };
		if (a_right.Unitize() < 1e-4f)
			a_right = { 1.f, 0.f, 0.f };
	}
	const auto  up = a_right.Cross(a_fwd);
	const float b = std::asin(std::clamp(up.x, -1.f, 1.f));
	const float a = std::atan2(-up.y, up.z);
	const float c = std::atan2(-a_fwd.x, a_right.x);
	return { -a, -b, -c };
}

RE::ObjectRefHandle PlaceStat(RE::PlayerCharacter* pc, RE::TESObjectSTAT* a_base, const RE::NiPoint3& a_pos, const RE::NiPoint3& a_angle)
{
	auto* dh = RE::TESDataHandler::GetSingleton();
	auto* cell = pc->GetParentCell();
	if (!a_base || !dh || !cell)
		return {};
	return dh->CreateReferenceAtLocation(a_base, a_pos, a_angle, cell, pc->GetWorldspace(), nullptr, nullptr, RE::ObjectRefHandle(), false, true);
}

void DeleteRef(RE::ObjectRefHandle& h)
{
	if (auto ref = h.get()) {
		ref->Disable();
		ref->SetDelete(true);
	}
	h = {};
}

bool TreadsMake(RE::PlayerCharacter* pc)
{
	auto& w = g_wb;
	if (!w.treads.empty())
		return true;
	auto*       base = TreadBase();
	const float span = w.sT1 - w.sT0;
	if (!base || span < 20.f)
		return false;
	const int   n = std::max(1, static_cast<int>(std::ceil(span / kTreadLen)));
	const float seg = span / static_cast<float>(n);
	for (int k = 0; k < n; ++k) {
		const auto  p0 = BrRest(w.A, w.u, w.L, w.sT0 + seg * static_cast<float>(k)) + kUp * kTreadTop;
		const auto  p1 = BrRest(w.A, w.u, w.L, w.sT0 + seg * static_cast<float>(k + 1)) + kUp * kTreadTop;
		const auto  d = p1 - p0;
		auto        h = PlaceStat(pc, base, (p0 + p1) * 0.5f - kUp * kTreadHalfT, RefAngles(d, RE::NiPoint3{ d.y, -d.x, 0.f }));   // 11-24 the engine's order
		if (h.get())
			w.treads.push_back(h);
	}
	w.treadCheckAt = g_now + 0.5;
	SKSE::log::info("grapple: {} of {} tread(s) laid along the bridge ({:.0f} each, {:.0f} - {:.0f} along it)", w.treads.size(), n, seg, w.sT0, w.sT1);
	return !w.treads.empty();
}

void TreadsCheck()   // once, a moment after they were laid: their slope the right way round (a ref's x angle's sign)
{
	auto& w = g_wb;
	if (w.treadCheckAt < 0. || g_now < w.treadCheckAt || w.treads.empty())
		return;
	w.treadCheckAt = -1.;
	auto  ref = w.treads.front().get();
	auto* o = ref ? ref->Get3D() : nullptr;
	if (!o) {
		SKSE::log::info("grapple: the first tread has no 3D yet");
		return;
	}
	const auto f = o->world.rotate * RE::NiPoint3{ 0.f, 1.f, 0.f };
	SKSE::log::info("grapple: the first tread's way ({:.2f} {:.2f} {:.2f}), the rope's ({:.2f} {:.2f} {:.2f}){}", f.x, f.y, f.z, w.u.x, w.u.y, w.u.z,
		f.z * w.u.z < 0.f && std::abs(w.u.z) > 0.05f ? " - THE SLOPE IS THE WRONG WAY ROUND" : "");
}

void WorldBuild(RE::PlayerCharacter* pc)   // at the pin: the bridge into the world (the hooks, the treads), as g_br has it
{
	auto& w = g_wb;
	auto& b = g_br;
	w = {};
	w.on = true;
	w.A = b.A;
	w.B = b.B;
	w.u = b.u;
	w.uf = b.uf;
	w.L = b.L;
	w.ends = b.ends;
	w.farE = b.farE;
	w.nearE = b.nearE;
	w.sA = b.sA;
	w.sB = b.sB;
	w.sT0 = b.sT0;
	w.sT1 = b.sT1;
	w.SB = b.SB;   // 11-25
	w.haveSB = b.SB.SqrLength() > 1.f;
	const RE::NiPoint3 right{ w.uf.y, -w.uf.x, 0.f };
	if (auto* sk = StakeBase(); sk && w.haveSB) {
		// ring; both upright, both facing the far way (WorldSweep tells the near one so: the one behind). The shot (the stake flying) hidden
		w.anchA = PlaceStat(pc, sk, w.A, RefAngles(w.uf, right));
		w.anchB = PlaceStat(pc, sk, w.SB, RefAngles(w.uf, right));
		if (g_gfx.hook)
			g_gfx.hook->SetAppCulled(true);
	} else {
	w.anchA = PlaceStat(pc, AnchorBase(), w.A, RefAngles(RE::NiPoint3{ 0.f, 0.f, -1.f }, right));   // the tail: pointing down into the ground
	// its claws into the ground and on inward (the rope over the lip's corner B down to it); no stake: at B along the rope (as before)
	w.anchB = w.haveSB ? PlaceStat(pc, AnchorBase(), w.SB, RefAngles(w.uf * 0.35f - kUp, right)) : PlaceStat(pc, AnchorBase(), w.B, RefAngles(w.u, right));
	}
	TreadsMake(pc);
	SKSE::log::info("grapple: the bridge left in the world ({:.0f} long, hooks {} / {}, {} tread(s)) - until the next rope is fired", w.L,
		w.anchA.get() ? "in" : "MISSING", w.anchB.get() ? "in" : "MISSING", w.treads.size());
}

void WorldDestroy()
{
	auto& w = g_wb;
	const bool had = w.on || !w.treads.empty() || w.anchA.get() || w.anchB.get();
	DeleteRef(w.anchA);
	DeleteRef(w.anchB);
	for (auto& h : w.treads)
		DeleteRef(h);
	DropGfx(w.gfx);
	w = {};
	if (had)
		SKSE::log::info("grapple: the old bridge taken away (a new rope)");
}

bool BridgeRopeAt(const RE::NiPoint3& a_feet, float a_off, RE::NiPoint3& a_out)   // 11-25 night a point on the bridge's treads a_off along it from the feet's
{
	const auto& w = g_wb;
	if (!w.on || w.treads.empty())
		return false;
	const float s = (a_feet - w.A).Dot(w.u) + a_off;
	if (s < w.sT0 + 30.f || s > w.sT1 - 30.f)
		return false;
	a_out = BrRest(w.A, w.u, w.L, s) + kUp * kTreadTop;
	return true;
}

void WorldSweep(RE::PlayerCharacter* pc)   // after a load: a bridge in the save (its two hooks, its treads) - drawn again; strays taken away
{
	auto* tb = TreadBase();
	auto* ab = AnchorBase();
	auto* sb = StakeBase();        // 11-25 night
	auto* fb = AscentFurnBase();   // ... the way up's furniture left in a save
	auto* tes = RE::TES::GetSingleton();
	if (!tes || !pc || (!tb && !ab && !sb && !fb))
		return;
	std::vector<RE::TESObjectREFR*> anchors, treads, furns;
	tes->ForEachReferenceInRange(pc, 40000.f, [&](RE::TESObjectREFR* a_ref) {
		if (a_ref && fb && a_ref->GetBaseObject() == fb) {   // (11-25 night review: a disabled one too - saved between its disable and its delete)
			furns.push_back(a_ref);
			return RE::BSContainer::ForEachResult::kContinue;
		}
		if (a_ref && !a_ref->IsDisabled()) {
			auto* base = a_ref->GetBaseObject();
			if ((ab && base == ab) || (sb && base == sb))
				anchors.push_back(a_ref);
			else if (tb && base == tb)
				treads.push_back(a_ref);
			else if (fb && base == fb)
				furns.push_back(a_ref);
		}
		return RE::BSContainer::ForEachResult::kContinue;
	});
	if (!furns.empty()) {   // 11-25 night a save made on the way up in our furniture: the player out of it, it taken away
		const auto occ = pc->GetOccupiedFurniture().get();
		for (auto* r : furns)
			if (occ.get() == r) {   // sitting in ours (not any chair): out of it
				pc->NotifyAnimationGraph("IdleForceDefaultState");
				pc->AsActorState()->actorState1.sitSleepState = RE::SIT_SLEEP_STATE::kNormal;
			}
		for (auto* r : furns) {
			r->Disable();
			r->SetDelete(true);
		}
		SKSE::log::info("grapple: {} furniture(s) of a way up in the save taken away", furns.size());
	}
	auto& w = g_wb;
	if (anchors.size() == 2) {
		auto* a = anchors[0];
		auto* z = anchors[1];
		const auto down = [](RE::TESObjectREFR* r) {   // its +Y as placed: the tail's points down
			auto* o = r->Get3D();
			return o ? -(o->world.rotate * RE::NiPoint3{ 0.f, 1.f, 0.f }).z : 0.f;
		};
		const bool stakes = sb && a->GetBaseObject() == sb && z->GetBaseObject() == sb;   // 11-25 night two stakes, both facing the far way
		if (stakes) {
			const RE::NiPoint3 fa{ std::sin(a->GetAngleZ()), std::cos(a->GetAngleZ()), 0.f };
			if (Flat(z->GetPosition() - a->GetPosition()).Dot(fa) < 0.f)
				std::swap(a, z);   // the near one is behind
		} else if (down(z) > down(a))   // the tail (pointing down) is the near end
			std::swap(a, z);
		DropGfx(w.gfx);
		w = {};
		w.on = true;
		w.A = a->GetPosition();
		w.B = z->GetPosition();
		if (stakes || down(z) > 0.5f) {   // 11-25 the far hook staked into the ground past the lip (11-25 night: the far stake) (its claws down): the rope's corner at the lip, 25 back toward the near one
			w.SB = w.B;
			w.haveSB = true;
			w.B = w.SB + Flat(w.A - w.SB) * 25.f - kUp * 1.f;
		}
		w.L = std::max(w.A.GetDistance(w.B), 1.f);
		w.u = (w.B - w.A) / w.L;
		w.uf = Flat(w.u);
		w.anchA = a->CreateRefHandle();
		w.anchB = z->CreateRefHandle();
		w.sT0 = w.L;
		w.sT1 = 0.f;
		for (auto* t : treads) {
			w.treads.push_back(t->CreateRefHandle());
			const float st = (t->GetPosition() - w.A).Dot(w.u);
			w.sT0 = std::min(w.sT0, st - 0.5f * kTreadLen);
			w.sT1 = std::max(w.sT1, st + 0.5f * kTreadLen);
		}
		w.sT0 = std::clamp(w.sT0, 0.f, w.L);
		w.sT1 = std::clamp(w.sT1, w.sT0, w.L);
		w.ends = false;
		w.sA = 40.f;
		w.sB = w.L - 40.f;
		w.dirty = true;
		SKSE::log::info("grapple: a bridge from the save ({:.0f} long, {} tread(s)) - drawn again", w.L, w.treads.size());
		return;
	}
	for (auto* r : anchors) {
		r->Disable();
		r->SetDelete(true);
	}
	for (auto* r : treads) {
		r->Disable();
		r->SetDelete(true);
	}
	if (!anchors.empty() || !treads.empty())
		SKSE::log::info("grapple: {} hook(s), {} tread(s) of an unfinished bridge in the save taken away", anchors.size(), treads.size());
}

// (WaitingForPlayer 1: vanilla and SFF both keep to it - the leap of faith's way in quest four); back to following when the player is off it
void FollowersHold(bool a_on)
{
	auto* pc = RE::PlayerCharacter::GetSingleton();
	if (a_on) {
		auto* pl = RE::ProcessLists::GetSingleton();
		if (!g_held.empty() || !pc || !pl)
			return;
		for (auto& h : pl->highActorHandles) {
			auto  ap = h.get();
			auto* a = ap.get();
			if (!a || a == pc || a->IsDead() || !a->IsPlayerTeammate() || a->IsCommandedActor() || a->GetPosition().GetDistance(pc->GetPosition()) > 5000.f)
				continue;
			auto* av = a->AsActorValueOwner();
			if (av->GetActorValue(RE::ActorValue::kWaitingForPlayer) != 0.f)
				continue;   // waiting already (the player's word): left as it is
			av->SetActorValue(RE::ActorValue::kWaitingForPlayer, 1.f);
			a->EvaluatePackage(true, false);
			g_held.push_back(h);
		}
		if (!g_held.empty())
			SKSE::log::info("grapple: {} follower(s) told to wait (the player on the bridge)", g_held.size());
		return;
	}
	for (auto& h : g_held)
		if (auto a = h.get()) {
			a->AsActorValueOwner()->SetActorValue(RE::ActorValue::kWaitingForPlayer, 0.f);
			a->EvaluatePackage(true, false);
		}
	if (!g_held.empty())
		SKSE::log::info("grapple: {} follower(s) following again", g_held.size());
	g_held.clear();
}

void BridgePreSave()   // kSaveGame: followers let go (a save with them told to wait would keep them waiting); held again on the next frame
{
	if (!g_held.empty()) {
		FollowersHold(false);
		g_reHold = true;
	}
}

// ---- the aim: the near edge, once a look (the camera's way) ----------------------------------------------------------------------------
struct NearEdge
{
	bool         ok = false;
	RE::NiPoint3 lip, out, d;
	float        topZ = 0.f;
	const char*  why = "";
};
NearEdge g_ne;

void BridgeLookStart(RE::PlayerCharacter* pc)
{
	g_ne = {};
	if (!g_gc.bridge && !g_gc.rappel)   // 11-24 the rappel's look uses it too
		return;
	if (pc->IsInMidair()) {
		g_ne.why = "in the air";
		return;
	}
	auto* cam = RE::PlayerCamera::GetSingleton();
	auto* root = cam ? cam->cameraRoot.get() : nullptr;
	if (!root)
		return;
	const auto look = root->world.rotate * RE::NiPoint3{ 0.f, 1.f, 0.f };
	if (look.z > 0.6f) {
		g_ne.why = "looking up (a bridge goes about level)";
		return;
	}
	const auto d = Flat(look);
	if (d.SqrLength() < 0.5f)
		return;
	const auto feet = pc->GetPosition();
	Hit        t;
	float      good = 0.f, bad = -1.f, topZ = feet.z;
	// on: ground near the last one's height (a roof's slope goes); a drop: nothing within kBrDrop under it; a step down between: not an edge
	const auto probe = [&](float s, float z0, float& a_z) -> int {   // 1 on, 0 a drop, -1 neither (a wall, a step)
		const auto q = feet + d * s;
		if (!Ray(pc, RE::NiPoint3{ q.x, q.y, z0 + 60.f }, RE::NiPoint3{ q.x, q.y, z0 - kBrDrop }, t) || t.actor)
			return t.actor ? -1 : 0;
		if (std::abs(t.p.z - z0) <= 30.f && t.n.z >= 0.6f) {
			a_z = t.p.z;
			return 1;
		}
		return -1;
	};
	for (float s = 12.f; s <= kBrNearSearch; s += 12.f) {
		float      z = topZ;
		const int  k = probe(s, topZ, z);
		if (k == 1) {
			good = s;
			topZ = z;
			continue;
		}
		if (k == 0)
			bad = s;
		break;
	}
	if (bad < 0.f) {
		g_ne.why = "no edge with a drop ahead within 600";
		return;
	}
	for (int i = 0; i < 3; ++i) {
		const float s = 0.5f * (good + bad);
		float       z = topZ;
		if (probe(s, topZ, z) == 1) {
			good = s;
			topZ = z;
		} else
			bad = s;
	}
	g_ne.lip = feet + d * good;
	g_ne.lip.z = topZ;
	{   // deep enough a little way out
		const auto o = g_ne.lip + d * 60.f;
		if (Ray(pc, o + kUp * 20.f, o - kUp * kBrDrop, t) && !t.actor) {
			g_ne.why = "the drop past the edge too shallow";
			return;
		}
	}
	g_ne.out = d;
	if (Ray(pc, g_ne.lip + d * 40.f - kUp * 30.f, g_ne.lip - d * 30.f - kUp * 30.f, t) && std::abs(t.n.z) < 0.5f && Flat(t.n).Dot(d) > 0.5f)
		g_ne.out = Flat(t.n);   // the wall under it: its own facing
	g_ne.d = d;
	g_ne.topZ = topZ;
	g_ne.ok = true;
}

// hookable, the middle empty and high"). The near edge looked for along the way to the far end (was: along the camera's way within 600 - the
// log's "no edge with a drop ahead within 600"), in 40s to the first drop of kBrDrop (a roof's slope goes), then 3 halvings; kept a second
// for about the same way and feet (rays)
bool NearEdgeAlong(RE::PlayerCharacter* pc, const RE::NiPoint3& feet, const RE::NiPoint3& uf, float a_max, RE::NiPoint3& a_lip, RE::NiPoint3& a_out, const char*& a_why)
{
	static struct
	{
		RE::NiPoint3 feet{ 1e9f, 0.f, 0.f }, uf, lip, out;
		bool         ok = false;
		const char*  why = "";
		double       at = -10.;
	} c;
	if (g_now - c.at < 1. && c.feet.GetDistance(feet) < 20.f && c.uf.Dot(uf) > 0.998f) {
		a_lip = c.lip;
		a_out = c.out;
		a_why = c.why;
		return c.ok;
	}
	c.feet = feet;
	c.uf = uf;
	c.at = g_now;
	c.ok = false;
	Hit        t;
	const auto probe = [&](float s, float z0, float& a_z) -> int {   // 1 on, 0 a drop, -1 neither (a wall, a step, someone)
		const auto q = feet + uf * s;
		if (!Ray(pc, RE::NiPoint3{ q.x, q.y, z0 + 60.f }, RE::NiPoint3{ q.x, q.y, z0 - kBrDrop }, t))
			return 0;
		if (t.actor)
			return -1;
		if (std::abs(t.p.z - z0) <= 30.f && t.n.z >= 0.6f) {
			a_z = t.p.z;
			return 1;
		}
		return -1;
	};
	float good = 0.f, bad = -1.f, topZ = feet.z;
	int   stop = 1;
	for (float s = 20.f; s <= a_max; s += 40.f) {
		float     z = topZ;
		const int k = probe(s, topZ, z);
		if (k == 1) {
			good = s;
			topZ = z;
			continue;
		}
		stop = k;
		if (k == 0)
			bad = s;
		break;
	}
	if (bad < 0.f) {
		c.why = a_why = stop == 1 ? "no drop between here and the far end" : "something in the way on the ground toward the far end";
		return false;
	}
	for (int i = 0; i < 3; ++i) {
		const float s = 0.5f * (good + bad);
		float       z = topZ;
		if (probe(s, topZ, z) == 1) {
			good = s;
			topZ = z;
		} else
			bad = s;
	}
	c.lip = feet + uf * good;
	c.lip.z = topZ;
	{   // deep enough a little way out
		const auto o = c.lip + uf * 60.f;
		if (Ray(pc, o + kUp * 20.f, o - kUp * kBrDrop, t) && !t.actor) {
			c.why = a_why = "the drop past the near edge too shallow";
			return false;
		}
	}
	c.out = uf;
	if (Ray(pc, c.lip + uf * 40.f - kUp * 30.f, c.lip - uf * 30.f - kUp * 30.f, t) && std::abs(t.n.z) < 0.5f && Flat(t.n).Dot(uf) > 0.5f)
		c.out = Flat(t.n);   // the wall under it: its own facing
	c.ok = true;
	c.why = a_why = "";
	a_lip = c.lip;
	a_out = c.out;
	return true;
}

bool FindBridgeAt(RE::PlayerCharacter* pc, const Edge& f, const RE::NiPoint3& feet, Edge& e)
{
	if (pc->IsInMidair()) {
		e.why = "in the air";
		return false;
	}
	if (!Biteable(f.layer)) {
		e.why = "not something a hook bites";
		return false;
	}
	const float flat = FlatDist(f.lip, feet);
	const float dz = f.lip.z - feet.z;
	if (flat < g_gc.bridgeMin || flat > g_gc.bridgeMax) {
		e.why = flat < g_gc.bridgeMin ? "too near for a bridge" : "too far for a bridge";
		return false;
	}
	if (dz < -1500.f || dz > 0.364f * flat) {
		e.why = dz < 0.f ? "the far end too low for a bridge" : "the far end too high for a bridge";
		return false;
	}
	const auto uf = Flat(f.lip - feet);
	Hit        t;
	// the far top: somewhere to stand 25 - 70 in (within 40 of the lip's height, a slope to 57 deg), 130 of room over it; the rope's stake on the
	// ground the nearest of those in (its hook's ring 3 over it)
	bool         stood = false, roomy = false;
	RE::NiPoint3 SB;
	for (const float in : { 25.f, 40.f, 70.f }) {
		const auto stand = f.lip - f.out * in;
		if (!Ray(pc, stand + kUp * 50.f, stand - kUp * 50.f, t) || t.actor || std::abs(t.p.z - f.lip.z) > 40.f || t.n.z < kTopN)
			continue;
		if (!stood)
			SB = t.p + kUp * 3.f;
		stood = true;
		const auto gp = t.p;
		if (!Ray(pc, gp + kUp * 10.f, gp + kUp * 130.f, t)) {
			roomy = true;
			break;
		}
	}
	if (!stood || !roomy) {
		e.why = stood ? "no room over the far top" : "nowhere to stand on the far top";
		return false;
	}
	// a drop between here and there (the near edge along the way)
	RE::NiPoint3 nlip, nout;
	const char*  why = "";
	if (!NearEdgeAlong(pc, feet, uf, flat - 100.f, nlip, nout, why)) {
		e.why = why;
		return false;
	}
	const auto B = f.lip + f.out * 1.f + kUp * 2.f;   // the rope over the far lip's corner (on to the stake)
	// pinned on the ground at the feet: just ahead of the toes, else just behind them (the feet at the very edge)
	RE::NiPoint3 A;
	bool         haveA = false;
	for (const float o : { 12.f, -12.f, 0.f }) {
		const auto q = feet + uf * o;
		if (Ray(pc, q + kUp * 40.f, q - kUp * 40.f, t) && !t.actor && t.n.z >= 0.6f) {
			A = t.p + kUp * kBrPinUp;
			haveA = true;
			break;
		}
	}
	if (!haveA) {
		e.why = "no ground at the feet to pin the rope";
		return false;
	}
	const auto lineOpen = [&](const RE::NiPoint3& a) {
		auto        d1 = B - a;
		const float l1 = std::max(d1.Length(), 1.f);
		d1 = d1 / l1;
		return !(Ray(pc, a + d1 * 30.f, B - d1 * 20.f, t) && !t.actor);
	};
	// the line blocked from the feet (back from the edge: it goes into the near top's lip) - pinned further on toward the edge, walked to first
	RE::NiPoint3 from = feet;
	bool         walk = false;
	if (!lineOpen(A)) {
		bool        ok = false;
		const float sl = (nlip - feet).Dot(uf);
		for (float s = 40.f; !ok && s <= sl + 30.f; s += 40.f) {
			const auto q = feet + uf * std::max(0.f, std::min(s, sl - 12.f));
			if (!Ray(pc, q + kUp * 60.f, q - kUp * 80.f, t) || t.actor || t.n.z < 0.6f)
				continue;
			const auto gp = t.p;   // (lineOpen reuses t - 11-25 night review)
			const auto pin = gp + kUp * kBrPinUp;
			if (lineOpen(pin)) {
				A = pin;
				from = gp;
				walk = true;
				ok = true;
			}
		}
		if (!ok) {
			e.why = "the bridge's line is blocked";
			return false;
		}
	}
	// lip far ahead (the 20:24 log: 870 off - the treads began 199 over the feet there: no hop, out of reach) or the rope well over it: pinned
	// just behind the near lip on its top and walked to first (1200 at most; the walk's own time limit fWalkTime). Its top far over the feet
	// (a step up the walk cannot take): none - stand at the edge
	if (!walk) {
		const float sl = (nlip - feet).Dot(uf);
		const float L0 = std::max(A.GetDistance(B), 1.f);
		const auto  u0 = (B - A) / L0;
		const float s0 = std::clamp((nlip - A).Dot(u0), 0.f, L0);
		const float over = (A + u0 * s0 - kUp * BrSag(L0, s0)).z - nlip.z;   // the rope over the near lip
		if (sl > 150.f || over > 60.f) {
			bool high = false;
			for (const float back : { 35.f, 60.f, 95.f }) {
				const auto q = nlip - uf * back;
				if ((q - feet).Dot(uf) < 20.f || FlatDist(q, feet) > 1200.f)
					continue;
				if (!Ray(pc, q + kUp * 80.f, q - kUp * 120.f, t) || t.actor || t.n.z < 0.6f || std::abs(t.p.z - nlip.z) > 40.f)
					continue;   // the near top's own ground (not a step down before the lip)
				if (t.p.z - feet.z > 120.f) {
					high = true;
					continue;
				}
				const auto gp = t.p;   // (lineOpen reuses t - 11-25 night review)
				const auto pin = gp + kUp * kBrPinUp;
				if (!lineOpen(pin))
					continue;
				A = pin;
				from = gp;
				walk = true;
				break;
			}
			if (!walk && high) {
				e.why = "the near edge's top too high to walk up to - stand at the edge";
				return false;
			}
		}
	}
	const float L = std::max(A.GetDistance(B), 1.f);
	const auto  u = (B - A) / L;
	{   // the middle empty and high: under the rope at 50 / 30 / 70 % somewhere nothing for 300
		bool open = false;
		for (const float fr : { 0.5f, 0.3f, 0.7f }) {
			const auto m = A + u * (L * fr) - kUp * BrSag(L, L * fr);
			if (!Ray(pc, m - kUp * 20.f, m - kUp * 320.f, t)) {
				open = true;
				break;
			}
		}
		if (!open) {
			e.why = "nothing open under the bridge's middle";
			return false;
		}
	}
	RE::NiPoint3 J = from;   // bBridgeHang: the jump off the edge from kBrStandBack behind the near lip, and room for the hanging body
	if (g_gc.bridgeHang) {
		J = nlip - uf * kBrStandBack;
		if (!Ray(pc, J + kUp * 40.f, J - kUp * 40.f, t) || t.actor || std::abs(t.p.z - nlip.z) > 25.f || t.n.z < 0.6f) {
			e.why = "nowhere to stand at the edge";
			return false;
		}
		J.z = t.p.z;
		const float s0 = std::clamp((nlip + uf * 40.f - A).Dot(u), 0.f, L);
		const auto  at = [&](float s, float off) { return A + u * s - kUp * (off + BrDip(L, s)); };
		if (s0 < L - 120.f) {
			const float sm = std::max(s0, 0.5f * L);
			for (const float off : { 90.f, 165.f })
				if ((sm > s0 + 1.f && Ray(pc, at(s0, off), at(sm, off), t) && !t.actor) || (Ray(pc, at(sm, off), at(L - 80.f, off), t) && !t.actor)) {
					e.why = "no room under the bridge";
					return false;
				}
		}
	}
	e = f;
	e.bridge = true;
	e.rise = dz;
	e.flat = flat;
	e.nearLip = nlip;
	e.nearOut = nout;
	e.ra = A;
	e.rb = B;
	e.rbStake = SB;
	e.pinFeet = !walk;
	e.jumpAt = J;
	e.from = from;
	e.walk = walk && FlatDist(from, feet) > 20.f;
	e.why = "";
	return true;
}

// ---- pressed ------------------------------------------------------------------------------------------------------------------------
void BridgeBegin(RE::PlayerCharacter* pc, const Edge& e)
{
	auto& b = g_br;
	b = {};
	b.A = e.ra;
	b.B = e.rb;
	b.L = std::max(b.A.GetDistance(b.B), 1.f);
	b.u = (b.B - b.A) / b.L;
	b.uf = Flat(b.u);
	b.farE = e;
	b.nearE = {};
	b.nearE.lip = e.nearLip;
	b.nearE.out = e.nearOut;
	b.nearE.layer = e.layer;
	b.ends = true;
	b.jumpAt = e.jumpAt;
	b.SB = e.rbStake;   // 11-25
	// the hands' plane distance off a lip goes linearly along it: where it is kBrEndOff
	const float uoB = b.u.Dot(b.farE.out), uoA = b.u.Dot(b.nearE.out);
	b.sB = uoB < -0.2f ? std::clamp(((b.farE.lip - b.A).Dot(b.farE.out) + kBrEndOff) / uoB, 0.5f * b.L, b.L) : b.L - 40.f;
	b.sA = uoA > 0.2f ? std::clamp(((b.nearE.lip - b.A).Dot(b.nearE.out) + kBrEndOff) / uoA, 0.f, 0.5f * b.L) : 40.f;
	b.sT0 = std::clamp((e.nearLip - b.A).Dot(b.u) - 5.f, 0.f, b.L);   // the treads from the near lip (the roof before it is walked on) ...
	b.sT1 = std::clamp((e.lip - b.A).Dot(b.u) + 5.f, b.sT0, b.L);     // ... to the far one
	b.sneakWas = pc->AsActorState()->actorState1.sneaking;
}

// the way, the arc 25 over the highest), 40 over the straight way at least. Too far / too high: none (walked onto, as before)
constexpr float kHopTime = 0.6f;   // s (the clip's own length once made)
bool HopPlan(RE::PlayerCharacter* pc)
{
	auto& b = g_br;
	if (b.sT1 - b.sT0 < 60.f)
		return false;
	const float s1 = std::clamp(b.sT0 + g_gc.bridgeHopIn, b.sT0 + 20.f, b.sT1 - 30.f);
	const auto  p0 = pc->GetPosition();
	const auto  p1 = BrRest(b.A, b.u, b.L, s1) + kUp * kTreadTop;
	const float flat = FlatDist(p0, p1), dz = p1.z - p0.z;
	if (flat > 350.f || std::abs(dz) > 200.f) {
		SKSE::log::info("grapple: the bridge's treads {:.0f} off, {:+.0f} up - no hop (walked onto)", flat, dz);
		return false;
	}
	float       h = 40.f, top = -1e9f;
	const float zHi = std::max(p0.z, p1.z) + 250.f, zLo = std::min(p0.z, p1.z) - 20.f;
	for (int i = 1; i <= 5; ++i) {
		const float f = static_cast<float>(i) / 6.f;
		const auto  q = p0 + (p1 - p0) * f;
		Hit         t;
		if (!Ray(pc, { q.x, q.y, zHi }, { q.x, q.y, zLo }, t) || t.actor)
			continue;
		top = std::max(top, t.p.z);
		const float need = t.p.z + 25.f - q.z;   // over the straight way there
		if (need > 0.f)
			h = std::max(h, need / (4.f * f * (1.f - f)));
	}
	b.hopFrom = p0;
	b.hopTo = p1;
	b.hopH = std::min(h, 160.f);
	SKSE::log::info("grapple: the hop onto the bridge planned - {:.0f} off, {:+.0f} up, {:.0f} past the near lip, the arc {:.0f} high{}", flat, dz, s1 - b.sT0, b.hopH,
		top > -1e8f ? fmt::format(" (the highest thing on the way {:+.0f} over the feet)", top - p0.z) : "");
	return true;
}

void StartHopOn(RE::PlayerCharacter* pc)
{
	auto& r = g_run;
	auto& b = g_br;
	r.hopOn = false;
	r.st = St::kHopOn;
	r.heading = std::atan2(b.uf.x, b.uf.y);
	b.t0 = g_now;
	b.hopFrom = pc->GetPosition();   // where the turn left the feet
#ifdef HB_GR_BRIDGEHOP_CLIP
	SetClip(pc, kCBridgeHop);
#endif
	if (!pc->IsInMidair())
		pc->NotifyAnimationGraph("JumpFall");   // the fall state (no vanilla jump): moved along the arc
	r.lifted = true;
	r.lastSet = b.hopFrom;
	ColOff(pc);
	SKSE::log::info("grapple: hop onto the bridge{}", kGrHaveBridgeHop ? "" : " (no BridgeHop clip yet: the vanilla fall pose)");
}

// kWait: the rope from the hand to the bite until the clip's pinned (the tail into the ground at the feet / the near lip: the bridge in the world
// from then), the clip played out (the stagger over), then to the edge and the jump off it
void StartEnter(RE::PlayerCharacter* pc);
void BridgeWait(RE::PlayerCharacter* pc, float)
{
	auto& r = g_run;
	auto& b = g_br;
	if (g_now - r.shotAt < r.gripAt) {
		DrawRope(pc, HandPos(pc), r.bite, std::max(0.f, 0.3f - static_cast<float>(g_now - r.t0)));
		return;
	}
	if (!b.pinned) {
		b.pinned = true;
		DropRope();
		WorldBuild(pc);
		GrBite(pc, b.A);   // 11-24 the near end pinned: the vanilla arrow into wood
	}
	EnsureRest(pc);
	if (r.full && g_now - r.shotAt < kGrLaunchFwdLen)
		return;
	LaunchOut();
	if (!g_gc.bridgeHang) {
		if (g_gc.bridgeHop && HopPlan(pc)) {
			r.hopOn = true;
			r.st = St::kTurn;
			r.t0 = g_now;
			r.heading = std::atan2(b.uf.x, b.uf.y);
			return;
		}
		GrappleNote(HbTr("gr_bridge_up", "Rope launcher: the rope bridge is up - walk on"));
		End(pc, "the bridge pinned - walked onto from here");
		return;
	}
	r.afterJump = true;
	const float away = FlatDist(pc->GetPosition(), b.jumpAt);
	if (away > 30.f) {   // pinned at the feet back from the edge: walked to it first
		r.st = St::kWalk;
		r.walkTo = b.jumpAt;
		r.t0 = g_now;
		r.walkBest = away;
		r.walkCheckAt = g_now + 0.3;
		SKSE::log::info("grapple: the bridge pinned - walking {:.0f} to the edge for the jump", away);
		return;
	}
	r.st = St::kTurn;
	r.t0 = g_now;
	r.heading = std::atan2(b.uf.x, b.uf.y);
}

// 11-24 at the edge: the step and the jump off it (JumpOff, the stagger slot: on the ground), then EnterJump in the air
void StartJumpOff(RE::PlayerCharacter* pc)
{
	auto& r = g_run;
	auto& b = g_br;
	r.afterJump = false;
	r.st = St::kJumpOff;
	r.heading = std::atan2(b.uf.x, b.uf.y);
	b.t0 = g_now;
	FollowersHold(true);
	bool clip = false;
	if (kGrHaveJumpOff && AnimFaction()) {
		SetClip(pc, kCJumpOff);
		clip = pc->NotifyAnimationGraph("staggerStart");
		if (!clip) {
			SKSE::log::info("grapple: the graph turned staggerStart down - the jump off the edge without its clip");
			SetClip(pc, kCNone);
		}
	}
	if (!clip)
		b.t0 = g_now - 10.;   // straight on to the jump
	SKSE::log::info("grapple: the jump off the edge onto the bridge");
}

void StartEnter(RE::PlayerCharacter* pc)
{
	auto& r = g_run;
	auto& b = g_br;
	b.pinned = true;
	b.from = pc->GetPosition();
	b.t0 = g_now;
	b.dir = 1;
	r.st = St::kEnter;
	r.heading = std::atan2(b.uf.x, b.uf.y);
	SetClip(pc, kGrHaveEnterJump ? kCEnterJump : kCEnter);   // 11-23 e: a jump off the edge onto it (not made yet: Enter, crouched, hung on)
	LaunchOut();
	if (!pc->IsInMidair())
		pc->NotifyAnimationGraph("JumpFall");   // 11-24: into the fall state without the vanilla jump
	r.lifted = true;
	r.lastSet = pc->GetPosition();
	FollowersHold(true);
	SKSE::log::info("grapple: off the edge onto the bridge ({:.0f} long, {:+.0f} deg)", b.L, std::asin(std::clamp(b.u.z, -1.f, 1.f)) * 57.2958f);
}

// 11-24 walked onto the treads from a platform: on the bridge (its geometry from the world's)
void StartStand(RE::PlayerCharacter* pc);
void StartStandWalkOn(RE::PlayerCharacter* pc)
{
	auto& r = g_run;
	auto& b = g_br;
	auto& w = g_wb;
	r = {};
	r.bridge = true;
	r.started = g_now;
	r.e = w.farE;
	b = {};
	b.A = w.A;
	b.B = w.B;
	b.u = w.u;
	b.uf = w.uf;
	b.L = w.L;
	b.farE = w.farE;
	b.nearE = w.nearE;
	b.ends = w.ends;
	b.sA = w.sA;
	b.sB = w.sB;
	b.sT0 = w.sT0;
	b.sT1 = w.sT1;
	b.pinned = true;
	b.sneakWas = pc->AsActorState()->actorState1.sneaking;
	g_active = true;
	g_dropReq = false;
	g_xReq = false;
	SKSE::log::info("grapple: walked onto the bridge's treads");
	StartStand(pc);
}

// ---- the treads: on / off it -------------------------------------------------------------------------------------------------------
void StartStand(RE::PlayerCharacter* pc)
{
	auto& r = g_run;
	auto& b = g_br;
	SetClip(pc, kCBridgeStand);
	ResetFall(pc, pc->GetPositionZ());
	r.lifted = false;
	b.lastZ = pc->GetPositionZ();
	b.offAt = -1.;
	auto* as = pc->AsActorState();
	as->actorState1.sneaking = 1;
	pc->NotifyAnimationGraph("SneakStart");
	b.sneakForced = true;
	b.standing = true;
	b.offAt = -1.;
	FollowersHold(true);
	g_stickOurs = false;   // the stick the player's again, but only along the rope (no owed vector: projected from the next event)
	g_stickProj = true;
	g_standing = true;
	g_xOurs = g_gc.bridgeHang;   // 11-24 X (down under it) only with the hanging on (bBridgeHang)
	r.st = St::kStand;
	SKSE::log::info("grapple: on the bridge - sneaking on its treads ({}Y: off it)", g_gc.bridgeHang ? "X: down under it, " : "");
}

void StartFlipUp(RE::PlayerCharacter* pc)
{
	auto& r = g_run;
	auto& b = g_br;
	if (!TreadsMake(pc)) {
		if (g_now - b.noteAt > 3.) {
			b.noteAt = g_now;
			GrappleNote(HbTr("gr_no_treads", "Rope launcher: cannot stand on the rope (HiddenBlade.esp lacks the treads)"));
		}
		return;
	}
	const auto fwd = b.uf * static_cast<float>(b.dir);
	b.from = r.lastSet;
	b.t0 = g_now;
	const auto  endRaw = b.from + InFrame(fwd, RefAt(kGrRefFlipUp, kGrRefFlipUpLen));
	const float s1 = std::clamp((endRaw - b.A).Dot(b.u), b.sT0 + 30.f, std::max(b.sT0 + 30.f, b.sT1 - 30.f));   // on the treads
	b.fix = BrRest(b.A, b.u, b.L, s1) + kUp * kTreadTop;
	r.st = St::kFlipUp;
	g_xOurs = false;
	SetClip(pc, kCFlipUp);
	SKSE::log::info("grapple: X - up onto the bridge ({:.0f} along it)", s1);
}

void StartFlipDown(RE::PlayerCharacter* pc)
{
	auto& r = g_run;
	auto& b = g_br;
	g_standing = false;
	g_stickProj = false;
	b.standing = false;
	auto* as = pc->AsActorState();
	as->actorState1.sneaking = 0;
	pc->NotifyAnimationGraph("SneakStop");
	const auto  p = pc->GetPosition();
	const float s = std::clamp((p - b.A).Dot(b.u), 30.f, b.L - 30.f);
	const RE::NiPoint3 hf{ std::sin(pc->GetAngleZ()), std::cos(pc->GetAngleZ()), 0.f };
	b.dir = hf.Dot(b.uf) >= 0.f ? 1 : -1;
	const auto fwd = b.uf * static_cast<float>(b.dir);
	b.from = p;
	b.t0 = g_now;
	b.bs = s;
	b.fix = b.A + b.u * s - kUp * BrDip(b.L, s) - InFrame(fwd, V3(kGrGripHang2));   // ends hanging there in BHang2
	r.st = St::kFlipDown;
	r.heading = std::atan2(fwd.x, fwd.y);
	SetClip(pc, kCFlipDown);
	StickOn();
	g_xOurs = false;
	pc->NotifyAnimationGraph("JumpFall");
	r.lifted = true;
	r.lastSet = p;
	SKSE::log::info("grapple: X - down under the bridge ({:.0f} along it)", s);
}

void BridgeStepOff(RE::PlayerCharacter* pc)   // Y on it: a step off to the side, falls
{
	const auto  p = pc->GetPosition();
	const RE::NiPoint3 hf{ std::sin(pc->GetAngleZ()), std::cos(pc->GetAngleZ()), 0.f };
	RE::NiPoint3 side{ g_br.uf.y, -g_br.uf.x, 0.f };
	if (side.Dot(RE::NiPoint3{ hf.y, -hf.x, 0.f }) < 0.f)
		side = side * -1.f;   // to the player's right
	pc->SetPosition(p + side * 40.f + kUp * 2.f, true);
	End(pc, "Y - stepped off the bridge");
	// bridge's sneak idle) till the engine's own fall or the chute's JumpFallDirectional took it from there (the 3rd person's fall clip then
	// the pack's, not the chute's). JumpFall a root wildcard; the sneak owed as before (back on after the landing)
	pc->NotifyAnimationGraph("JumpFall");
	SKSE::log::info("grapple: off the bridge to the side - the fall entered (JumpFall)");
}

// up onto an end's top (the way up's vault / arc); its tries used up: hangs there
bool BridgeTop(RE::PlayerCharacter* pc, int a_end)
{
	auto&       r = g_run;
	auto&       b = g_br;
	const int   i = a_end > 0 ? 1 : 0;
	const Edge& e = a_end > 0 ? b.farE : b.nearE;
	if (!b.ends) {   // 11-24 a bridge found again after a load: its tops not known - stops here
		b.bv = 0.f;
		if (g_now - b.noteAt > 3.) {
			b.noteAt = g_now;
			GrappleNote(HbTr("gr_end_let_go", "Rope launcher: no way up at this end - Y lets go"));
		}
		return false;
	}
	if (b.tries[i] >= 2) {
		b.bv = 0.f;
		if (g_now - b.noteAt > 3.) {
			b.noteAt = g_now;
			GrappleNote(HbTr("gr_end_other", "Rope launcher: no way up at this end - the other end, or Y to let go"));
		}
		return false;
	}
	const auto feet = r.lastSet;
	r.e = e;
	r.hangClear = std::max(20.f, (feet - e.lip).Dot(e.out));
	const auto col = [&](float z, float d) {
		RE::NiPoint3 p = e.lip + e.out * d;
		p.z = z;
		return p;
	};
	r.topMid0 = r.topMid = col(e.lip.z + 35.f, std::min(r.hangClear, 45.f));
	r.topTo0 = r.topTo = e.lip - e.out * 45.f + kUp * 3.f;
	r.heading = std::atan2(-e.out.x, -e.out.y);
	r.path.assign(1, feet);
	r.cum.assign(1, 0.f);
	r.topTry = b.tries[i];
	b.topEnd = a_end;
	g_xOurs = false;
	SKSE::log::info("grapple: the bridge's {} end - up onto it (the hands {:.0f} off its lip's plane)", a_end > 0 ? "far" : "near", r.hangClear);
	StartTop(pc);
	return true;
}

// kCheck: fell back off an end's top - caught on the bridge again under it
bool BridgeCatch(RE::PlayerCharacter* pc)
{
	auto&     r = g_run;
	auto&     b = g_br;
	const int i = b.topEnd > 0 ? 1 : 0;
	++b.tries[i];
	b.bs = std::clamp(b.topEnd > 0 ? b.sB - 15.f : b.sA + 15.f, 0.f, b.L);
	b.bv = 0.f;
	b.dir = b.topEnd > 0 ? 1 : -1;
	b.hang = 1;
	b.hangAt = g_now;
	b.dip = BrDip(b.L, b.bs);
	r.e = b.farE;
	r.st = St::kBRope;
	r.lifted = true;
	g_active = true;
	StickOn();
	g_xOurs = true;
	if (!pc->IsInMidair())
		pc->NotifyAnimationGraph("JumpFall");
	r.lastSet = pc->GetPosition();   // where it fell to: the next Place puts it under the rope (no "moved off" before that)
	SKSE::log::info("grapple: fell back off the bridge's {} end - caught on it again (try {})", b.topEnd > 0 ? "far" : "near", b.tries[i] + 1);
	return true;
}

// ---- every frame ----------------------------------------------------------------------------------------------------------------
void BridgeUpdate(RE::PlayerCharacter* pc, float dt)
{
	auto& r = g_run;
	auto& b = g_br;
	TreadsCheck();
	if (g_reHold) {   // 11-24 let go for a save: held again
		g_reHold = false;
		FollowersHold(true);
	}
	switch (r.st) {
	case St::kJumpOff:   // 11-24 the step and the jump off the edge (the stagger slot), then EnterJump
		{
			float dh = r.heading - pc->GetAngleZ();
			while (dh > 3.14159265f) dh -= 6.2831853f;
			while (dh < -3.14159265f) dh += 6.2831853f;
			pc->SetHeading(pc->GetAngleZ() + dh * std::min(1.f, dt * 10.f));
			EnsureRest(pc);
			if (g_now - b.t0 >= kGrJumpOffLen)
				StartEnter(pc);
			return;
		}
	case St::kHopOn:
		{
			const float tau = static_cast<float>(g_now - b.t0);
#ifdef HB_GR_BRIDGEHOP_CLIP
			const float len = kGrRefBridgeHopLen;
			const auto  ref = RefAt(kGrRefBridgeHop, tau), refEnd = RefAt(kGrRefBridgeHop, len);
			const float f = std::clamp(tau / len, 0.f, 1.f);
			const float fh = refEnd.y > 1.f ? std::clamp(ref.y / refEnd.y, 0.f, 1.f) : f;
			const float bump = kGrBridgeHopApex > 1.f ? std::max(0.f, ref.z) / kGrBridgeHopApex : 4.f * f * (1.f - f);
#else
			const float len = kHopTime;
			const float f = std::clamp(tau / len, 0.f, 1.f), fh = f, bump = 4.f * f * (1.f - f);
#endif
			auto pos = b.hopFrom + (b.hopTo - b.hopFrom) * fh;
			pos.z += b.hopH * bump;
			Place(pc, r, pos, dt);
			EnsureRest(pc);
			if (tau < len)
				return;
			const auto to = b.hopTo;
			LandOutOfFall(pc, "hopped onto the bridge");
			End(pc, "hopped onto the bridge");
			pc->SetPosition(to, true);
			ResetFall(pc, to.z);
			if (g_wb.on && !g_wb.treads.empty()) {
				StartStandWalkOn(pc);
				g_sneakOwed = true;   // a landing may put the body up with the flag on: SneakStart again until the graph sneaks (SneakBack)
				g_sneakOwedAt = g_now;
			}
			return;
		}
	case St::kEnter:
		{
			// 11-23 e EnterJump: off the edge with a jump, the hands catch the rope (its catch), on into the slide with the pace the clip ends with
			const float tau = static_cast<float>(g_now - b.t0);
			const auto  fwd = b.uf;
			const auto  ref = RefAt(kGrRefEnterJump, tau);
			const auto  refEnd = RefAt(kGrRefEnterJump, kGrRefEnterJumpLen);
			// where it has to end: hanging on the rope where the clip puts the fists last (its real slope and dip there)
			const auto  handsEnd = b.from + InFrame(fwd, refEnd + GripAt(kGrGripEnterJump, kGrRefEnterJumpLen));
			const float sE = std::clamp((handsEnd - b.A).Dot(b.u), 10.f, 0.5f * b.L);
			const auto  target = b.A + b.u * sE - kUp * BrDip(b.L, sE) - InFrame(fwd, V3(kGrGripZip));
			const auto  corr = (target - (b.from + InFrame(fwd, refEnd))) * Smooth(tau / kGrRefEnterJumpLen);
			const auto  pos = b.from + InFrame(fwd, ref) + corr;
			Place(pc, r, pos, dt);
			bool on = false;
			const auto g = GripAt(kGrGripEnterJump, tau, &on);
			if (on && tau >= kGrEnterJumpCatch)
				DrawThrough(pc, b.from + InFrame(fwd, ref + g) + corr);
			else
				EnsureRest(pc);
			if (tau < kGrRefEnterJumpLen)
				return;
			b.bs = sE;
			b.dip = BrDip(b.L, sE);
			b.bv = kGrHaveEnterJump ? kGrEnterJumpSpeed / std::max(0.5f, std::hypot(b.u.x, b.u.y)) : 0.f;   // the jump's pace ahead (flat) along the rope
			b.hang = kGrHaveEnterJump ? 0 : 1;   // the old Enter: swings out under it, then still
			b.hangAt = g_now;
			b.assistUntil = kGrHaveEnterJump ? g_now + kEnterAssistTime : -1.;
			r.st = St::kBRope;
			StickOn();
			g_xOurs = true;
			SetClip(pc, kGrHaveEnterJump ? kCZip : kCBSwing);
			SKSE::log::info("grapple: on the bridge, {:.0f} along it of {:.0f}, sliding on at {:.0f} (the stick: along it; X: up onto it; Y: let go)", sE, b.L, b.bv);
			return;
		}
	case St::kBRope:
		{
			if (pc->GetPosition().GetDistance(r.lastSet) > 80.f) {
				End(pc, "moved off the bridge");
				return;
			}
			// the stick (the rope's while hanging: the game has (0, 0)) along the rope as the camera sees it
			float along = 0.f;
			{
				const float x = g_stickRealX.load(), y = g_stickRealY.load();
				if (std::hypot(x, y) > kStickDead) {
					RE::NiPoint3 cf, cr;
					CamFlat(pc, cf, cr);
					along = (cr * x + cf * y).Dot(b.uf);
				}
			}
			const int   want = along > 0.3f ? 1 : along < -0.3f ? -1 : 0;
			const float amt = std::clamp(std::abs(along), 0.35f, 1.f);
			const float fdir = static_cast<float>(b.dir);
			const bool  busy0 = b.starting || b.turning;
			// braked, then turned round (BTurn), then off; let go of the stick: it coasts on (gravity along it, friction) - no sudden stop
			if (b.turning) {
				b.bv = 0.f;
				if (g_now - b.actAt >= kGrBTurnLen) {
					b.turning = false;
					b.dir = -b.dir;
					const auto f = b.uf * static_cast<float>(b.dir);
					r.heading = std::atan2(f.x, f.y);
					pc->SetHeading(r.heading);   // at once: the clip's last frame is already turned round
					b.hang = 2;
					SetClip(pc, kCHang2);
					SKSE::log::info("grapple: turned round on the bridge ({:.0f} along it)", b.bs);
				}
			} else if (b.starting) {
				b.bv = 0.f;
				if (g_now - b.actAt >= kGrZipStartGo) {
					b.starting = false;
					b.bv = fdir * kZipKick;
					b.hang = 0;
				}
			} else if (want == b.dir && g_now >= b.turnUntil) {
				if (kGrHaveZipStart && std::abs(b.bv) < 30.f && b.hang != 0) {   // from still: the wind-up (not made yet: straight off)
					b.starting = true;
					b.actAt = g_now;
					b.bv = 0.f;
					SetClip(pc, kCZipStart);
				} else {
					const float downhill = std::clamp(-fdir * b.u.z / 0.34f, 0.f, 1.f);   // 20 deg down: all of fZipMax
					const float target = fdir * (g_gc.zipSpeed + (g_gc.zipMax - g_gc.zipSpeed) * downhill) * amt;
					if (fdir * b.bv < fdir * target)   // sped up to it (a faster coast is not braked)
						b.bv = fdir > 0.f ? std::min(target, b.bv + 900.f * dt) : std::max(target, b.bv - 900.f * dt);
				}
			} else if (want == -b.dir) {
				if (std::abs(b.bv) > 30.f) {   // braked first
					const float v = b.bv - (b.bv > 0.f ? 1400.f : -1400.f) * dt;
					b.bv = v * b.bv <= 0.f ? 0.f : v;
				} else if (kGrHaveBTurn) {
					b.bv = 0.f;
					b.turning = true;
					b.actAt = g_now;
					SetClip(pc, kCBTurn);
				} else if (g_now >= b.turnUntil) {   // BTurn not made yet: the old quick turn (the heading eased round)
					b.bv = 0.f;
					b.dir = -b.dir;
					b.turnUntil = g_now + 0.35;
					SKSE::log::info("grapple: turned round on the bridge ({:.0f} along it)", b.bs);
				}
			} else if (want == 0) {   // coasting
				const float a = -kBrG * b.u.z;   // + = toward B
				b.bv += a * dt;
				const float f = kBrFric * dt;
				if (std::abs(b.bv) <= f && std::abs(a) <= kBrFric)
					b.bv = 0.f;
				else
					b.bv -= b.bv > 0.f ? f : -f;
			}
			if (g_now < b.assistUntil) {   // the jump onto it: the winch's push on (stops on a brake / the other way)
				if (want == -b.dir || busy0)
					b.assistUntil = -1.;
				else if (b.bv < kEnterAssistMax)
					b.bv = std::min(kEnterAssistMax, b.bv + kEnterAssist * dt);
			}
			b.bv = std::clamp(b.bv, -g_gc.zipMax, g_gc.zipMax);
			b.bs = std::clamp(b.bs + b.bv * dt, 0.f, b.L);
			const bool busy = b.starting || b.turning;
			if (!busy && b.bs >= b.sB && (b.bv > 1.f || want == 1) && BridgeTop(pc, 1))
				return;   // the far end (a coast that far goes straight over)
			if (!busy && b.bs <= b.sA && (b.bv < -1.f || want == -1) && BridgeTop(pc, -1))
				return;
			if (b.bs >= b.sB || b.bs <= b.sA)
				b.bv = 0.f;
			b.bs = std::clamp(b.bs, b.sA, b.sB);
			const bool moving = !busy && std::abs(b.bv) > 30.f;
			if (moving) {
				b.hang = 0;
				SetClip(pc, kCZip);
			} else if (!busy) {
				if (b.hang == 0) {   // stopped: swings out under it once, then still
					b.hang = 1;
					b.hangAt = g_now;
				}
				if (b.hang == 1 && g_now - b.hangAt >= kGrBSwingLen)
					b.hang = 2;
				SetClip(pc, b.hang == 1 ? kCBSwing : kCHang2);
			}
			b.dip += (BrDip(b.L, b.bs) - b.dip) * std::min(1.f, dt * 6.f);
			const auto fwd = b.uf * static_cast<float>(b.dir);
			const auto hands = b.A + b.u * b.bs - kUp * b.dip;
			// the feet under the fists as this clip has them (the wind-up / the turn: frame by frame - the fists stay on the rope)
			const auto grip = b.starting ? GripAt(kGrGripZipStart, static_cast<float>(g_now - b.actAt)) :
			                  b.turning  ? GripAt(kGrGripBTurn, static_cast<float>(g_now - b.actAt)) :
			                               V3(b.hang == 0 ? kGrGripZip : kGrGripHang2);
			const auto feet = hands - InFrame(fwd, grip);
			if (!b.turning)
				r.heading = std::atan2(fwd.x, fwd.y);
			Place(pc, r, feet, dt);
			DrawThrough(pc, !busy && b.hang == 1 ? feet + InFrame(fwd, GripAt(kGrGripBSwing, static_cast<float>(g_now - b.hangAt))) : hands);
			if (g_xReq.exchange(false))
				b.flipQueued = true;
			if (b.flipQueued && !moving && !busy) {
				b.flipQueued = false;
				StartFlipUp(pc);
			}
			return;
		}
	case St::kFlipUp:
		{
			const float tau = static_cast<float>(g_now - b.t0);
			const auto  fwd = b.uf * static_cast<float>(b.dir);
			const auto  refEnd = RefAt(kGrRefFlipUp, kGrRefFlipUpLen);
			const auto  corr = (b.fix - (b.from + InFrame(fwd, refEnd))) * Smooth(tau / kGrRefFlipUpLen);
			const auto  ref = RefAt(kGrRefFlipUp, tau);
			Place(pc, r, b.from + InFrame(fwd, ref) + corr, dt);
			bool       on = false;
			const auto g = GripAt(kGrGripFlipUp, tau, &on);
			if (on && tau < kGrFlipUpKnee)
				DrawThrough(pc, b.from + InFrame(fwd, ref + g) + corr);
			else
				EnsureRest(pc);
			if (tau >= kGrRefFlipUpLen)
				StartStand(pc);
			return;
		}
	case St::kStand:
		{
			const auto  p = pc->GetPosition();
			const float s = (p - b.A).Dot(b.u);
			{   // the stick only along the rope: its way in the stick's terms (the camera's)
				RE::NiPoint3 cf, cr;
				CamFlat(pc, cf, cr);
				float px = b.uf.Dot(cr), py = b.uf.Dot(cf);
				const float l = std::hypot(px, py);
				if (l > 1e-3f) {
					g_projX = px / l;
					g_projY = py / l;
				}
			}
			const bool air = pc->IsInMidair();
			if (air) {
				// near them; only well under them / off to the side / 3 s = off it (was: 0.6 s in the air = off)
				if (b.offAt < 0.) {
					b.offAt = g_now;
					b.airSneak = pc->AsActorState()->actorState1.sneaking;
				}
				const auto  on = BrRest(b.A, b.u, b.L, std::clamp(s, 0.f, b.L)) + kUp * kTreadTop;
				auto        d = p - on;
				const float dz = d.z;
				d.z = 0.f;
				d = d - b.uf * d.Dot(b.uf);
				const float lat = d.Length();
				if (dz < -40.f || lat > 45.f || s < b.sT0 - 15.f || s > b.sT1 + 15.f || g_now - b.offAt > 3.) {
					End(pc, "off the bridge (fell / jumped off it)");
					return;
				}
				if (p.z < b.lastZ && dz < 8.f && dz > -30.f && s >= b.sT0 && s <= b.sT1 && g_now - b.offAt > 0.12) {   // coming down onto it: onto the treads' middle (11-25 night review: only over them)
					pc->SetPosition(on, true);
					ResetFall(pc, on.z);
					b.offAt = -1.;
					if (b.airSneak || pc->AsActorState()->actorState1.sneaking) {
						g_sneakOwed = true;   // the body stood up for the jump: crouched again (SneakBack)
						g_sneakOwedAt = g_now;
					}
					SKSE::log::info("grapple: back down onto the bridge's treads ({:.0f} off their middle, {:+.0f} over them)", lat, dz);
				}
			} else
				b.offAt = -1.;
			b.lastZ = p.z;
			{
				// throw's layer held or winding up: turned to the camera's way (TDM held off it meanwhile: Busy); the stick still only along the rope
				using AS = RE::ATTACK_STATE_ENUM;
				const auto atk = pc->AsActorState()->GetAttackState();
				// body to the camera's way, the camera after the body: round and round) - a bow / crossbow drawn, a throw winding up / aimed
				const bool aim = (atk >= AS::kBowDraw && atk <= AS::kFired) || g_thCharging.load() || g_thAimHeld.load();
				if (aim != g_bridgeAim.load()) {
					g_bridgeAim = aim;
					SKSE::log::info("grapple: on the bridge - {}", aim ? "aiming: turned to the camera's way" : "not aiming");
				}
				if (aim) {   // the view = the heading + the camera's free rotation: the body turned onto the view, the free rotation down as much (the view stays put; as the throw's / the flick's turns)
					auto* cam = RE::PlayerCamera::GetSingleton();
					auto* tps = cam && cam->currentState ? skyrim_cast<RE::ThirdPersonState*>(cam->currentState.get()) : nullptr;
					if (tps && tps->freeRotationEnabled) {
						const float step = std::clamp(WrapPi(tps->freeRotation.x), -12.f * dt, 12.f * dt);
						pc->SetHeading(pc->GetAngleZ() + step);
						tps->freeRotation.x -= step;
					}
				}
			}
			if (!air && (s < b.sT0 - 15.f || s > b.sT1 + 15.f)) {   // off the treads' span (onto a top)
				End(pc, "walked off the bridge");
				return;
			}
			if (!air) {   // drifted off its middle (pushed, a sidestep): back onto it
				auto d = p - BrRest(b.A, b.u, b.L, std::clamp(s, 0.f, b.L));
				d.z = 0.f;
				d = d - b.uf * d.Dot(b.uf);
				const float lat = d.Length();
				if (lat > 3.f && lat < 30.f)
					pc->SetPosition(p - d * (std::min(lat - 2.f, 80.f * dt) / lat), true);
			}
			EnsureRest(pc);
			if (g_xReq.exchange(false))
				StartFlipDown(pc);
			return;
		}
	case St::kFlipDown:
		{
			const float tau = static_cast<float>(g_now - b.t0);
			const auto  fwd = b.uf * static_cast<float>(b.dir);
			const auto  refEnd = RefAt(kGrRefFlipDown, kGrRefFlipDownLen);
			const auto  corr = (b.fix - (b.from + InFrame(fwd, refEnd))) * Smooth(tau / kGrRefFlipDownLen);
			const auto  ref = RefAt(kGrRefFlipDown, tau);
			Place(pc, r, b.from + InFrame(fwd, ref) + corr, dt);
			bool       on = false;
			const auto g = GripAt(kGrGripFlipDown, tau, &on);
			if (on && tau > kGrFlipDownUnder * 0.6f)
				DrawThrough(pc, b.from + InFrame(fwd, ref + g) + corr);
			else
				EnsureRest(pc);
			if (tau < kGrRefFlipDownLen)
				return;
			b.dip = BrDip(b.L, b.bs);
			b.bv = 0.f;
			b.hang = 2;
			r.st = St::kBRope;
			g_xOurs = true;
			SetClip(pc, kCHang2);
			SKSE::log::info("grapple: under the bridge again ({:.0f} along it)", b.bs);
			return;
		}
	default:
		return;
	}
}

// End: the sneak as it was, the followers back; the bridge itself stays in the world (g_wb) until the next rope is fired
void BridgeOnEnd(RE::PlayerCharacter* pc)
{
	auto& r = g_run;
	auto& b = g_br;
	if (!r.bridge)
		return;
	g_standing = false;
	g_stickProj = false;
	g_xOurs = false;
	g_xReq = false;
	g_bridgeAim = false;   // 11-25 night
	g_bridgeOffAt = g_now;
	// that moment - still sneaking (the flag): crouched on (SneakBack sends SneakStart until the graph sneaks too, 3 s from the landing);
	// stood up on it with the sneak key: standing. Was: as before the rope (fired standing = SneakStop: stood up off it)
	if (pc) {
		auto*      as = pc->AsActorState();
		bool       gs = false;
		const bool graph = pc->GetGraphVariableBool("IsSneaking", gs) && gs;
		if (b.standing)
			SKSE::log::info("grapple: off the bridge - the sneak flag {}, the graph {}{}", as->actorState1.sneaking ? "on" : "off", graph ? "sneaking" : "standing",
				as->actorState1.sneaking ? " - crouched on" : "");
		if (as->actorState1.sneaking) {
			g_sneakOwed = true;
			g_sneakOwedAt = g_now;
		}
	}
	FollowersHold(false);
	g_wb.dirty = true;   // the rest shape again (it may have been drawn pulled down)
	b = {};
}

// no hook out: the bridge left in the world - its rope as it is (hidden far off), its treads walked onto = on the bridge
void BridgeIdleTick(RE::PlayerCharacter* pc)
{
	g_reHold = false;
	auto& w = g_wb;
	if (!w.on)
		return;
	TreadsCheck();
	const auto  p = pc->GetPosition();
	const float s = std::clamp((p - w.A).Dot(w.u), 0.f, w.L);
	const float away = p.GetDistance(w.A + w.u * s);
	if (w.gfx.root)
		w.gfx.root->SetAppCulled(away > 8000.f);
	if (away > 8000.f)
		return;
	EnsureRest(pc);
	static float lastZ = 0.f;
	const float  zWas = lastZ;
	lastZ = p.z;
	if (w.treads.empty() || Interrupted(pc) || s < w.sT0 + 5.f || s > w.sT1 - 5.f)
		return;
	const auto  on = BrRest(w.A, w.u, w.L, s) + kUp * kTreadTop;
	auto        d = p - on;
	const float dz = d.z;
	d.z = 0.f;
	d = d - w.uf * d.Dot(w.uf);
	const float lat = d.Length();
	if (pc->IsInMidair()) {
		if (p.z < zWas && dz < 8.f && dz > -30.f && lat < 35.f && g_now - g_bridgeOffAt > 1.) {
			pc->SetPosition(on, true);
			ResetFall(pc, on.z);
			SKSE::log::info("grapple: jumped onto the bridge - caught onto its middle ({:.0f} off it, {:+.0f} over the treads)", lat, dz);
			StartStandWalkOn(pc);
			g_sneakOwed = true;   // (a landing may put the body up with the flag on)
			g_sneakOwedAt = g_now;
		}
		return;
	}
	if (lat < 12.f && std::abs(dz) < 8.f)
		StartStandWalkOn(pc);
}

void BridgeReset()   // a game loading / a new one (the bridge in the save is found again on the first frame: WorldSweep)
{
	g_br = {};
	DropGfx(g_wb.gfx);
	g_wb = {};
	g_held.clear();
	g_reHold = false;
	g_ne = {};
	g_standing = false;
	g_stickProj = false;
	g_xOurs = false;
	g_xReq = false;
}
