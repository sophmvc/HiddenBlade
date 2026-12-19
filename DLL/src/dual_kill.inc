// The engine pairs two actors at most (SE 1.5.97 id 32049 builds every scene for 2, and 38290 / 32054 turn down anyone already in one),
// so: the player and victim A in the paired killmove as ever, victim B beside them in the victim half of the same slot on its own. Its
// clip generator finds no scene and makes a default one (id 62112) - the clip plays, its 2_KillActor kills it (id 41757, no killer).
// What the prototype finds out ([DualKill] bPrototype=1, the log's "dual:" lines): does B start within a frame of A, does it stay on its
// spot (the console test had it circling out of combat: iFreeze 1 the killmove flag, 2 + pinned every frame, 3 + its AI off), does it die
// and fall. The player still stabs A only; B stands at fSide to the player's right (where the double kill's right blade will be).

// B's spot (kDualBY ahead, fSide to the right), its victim event (kDualBEvent) and when it is killed (kDualBKillAt): dual_clip.inc
constexpr double kDualEase = 0.15;     // drawn onto it, as PinVictim does
// B is posed by the DLL with our clip (pose_play.inc, included after this file): every bone from a table, the mirror of A's half
// at its death starts from a matching pose: the pose fades into the graph's over the last stretch and stops where B is killed
struct PoseTable;
void PoseStart(RE::Actor* a, const PoseTable* t);
void PoseFade(double a_len);
void PoseStop(const char* a_why);
const PoseTable* DualBTable(bool a_front);   // dual_pose.inc
constexpr double kDualPoseFade = 0.15;       // into the graph's pose, ending at the kill (kDualBKillAt)

struct DualState
{
	// chosen with the key press (TryAssassinate, any thread; under g_mx), started with A's killmove (StartKill, main thread)
	RE::ActorHandle pickA, pickB;
	int             pickSide = 1;
	bool            pickFront = false;   // the front clip (both facing the player)
	int             pickKind = 0;        // kDualThroat / kDualPush (11-11, picked at random)
	// running (main thread only)
	bool            active = false;
	RE::ActorHandle a, b;
	int             side = 1;          // B's spot: +1 the player's right, -1 the left
	bool            clip = false;      // our own clip (kKitDual / kKitDualFront) - else the plain backstab of the first version
	bool            front = false;     // ... the front one
	int             kind = 0;          // ... which variant (DualV)
	bool            shoveSound = false, fallSoundA = false, fallSoundB = false;   // the push's sounds (when its clips carry none)
	bool            bSent = false;     // B's victim event sent: with our clip at A's KillMoveStart (the clip's real first frame)
	bool            posed = false;     // our clip: its pose playing on B (pose_play.inc)
	double          mustDieAt = -1.;   // after the kill: still alive then = out of the killmove and killed outright
	RE::ActorHandle lateB;             // after the kill ended: B still in its clip's fall, killed at lateAt (DualTick), its marker off later
	RE::SpellItem*  lateSpell = nullptr;   // ... its marker (cast again before that kill)
	double          lateAt = -1., lateDropAt = -1.;
	double          bStart = -1.;
	double          ease = kDualEase;  // how long B is drawn onto it (longer from further off)
	double          start = 0.;
	RE::NiPoint3    from;
	float           fromYaw = 0.f;
	bool            checked = false, killed = false, aiOff = false, notTaken = false, stabSound = false;
	RE::TESFaction* crime = nullptr;
	std::uint32_t   goldBefore = 0;
	bool            smoked = false;   // 12-08 bSmokeHidesKill: B in the smoke bomb's cloud (or the player) then
	float           driftMax = 0.f, driftLog = 0.f;
	double          driftAt = 0.;
	int             puts = 0;
	// after the kill (main thread): how it lies a second after it died
	RE::ActorHandle tail;
	double          tailAt = -1.;
} g_dual;

std::atomic<double> g_dualSeenA{ -1. }, g_dualSeenB{ -1. };
// the outward shift of B's body this frame, in world units (x, y), for the animation hook: B's NPC Root moved by it after its graph
// set it - only the body is shifted, the actor stays on its spot (moving the actor every frame fought its character controller: B shook)
std::atomic<float> g_dualShiftX{ 0.f }, g_dualShiftY{ 0.f };   // when their graphs said KillMoveStart (g_now)

class DualSink : public RE::BSTEventSink<RE::BSAnimationGraphEvent>
{
public:
	explicit DualSink(bool a_isB) : isB(a_isB) {}
	bool isB;
	RE::BSEventNotifyControl ProcessEvent(const RE::BSAnimationGraphEvent* e, RE::BSTEventSource<RE::BSAnimationGraphEvent>*) override
	{
		if (!e || !e->tag.c_str())
			return RE::BSEventNotifyControl::kContinue;
		const std::string_view tag = e->tag.c_str();
		const double t = g_now - g_dual.start;
		if (tag.find("KillMoveStart") != std::string_view::npos) {
			double none = -1.;
			(isB ? g_dualSeenB : g_dualSeenA).compare_exchange_strong(none, g_now);
		}
		if (isB && t <= 4.0)
			SKSE::log::info("dual: graph B +{:.3f} s: {}", t, e->tag.c_str());
		return RE::BSEventNotifyControl::kContinue;
	}
};
DualSink g_dualSinkA{ false }, g_dualSinkB{ true };

// the variants' numbers (dual_clip.inc, dual_push_clip.inc): each from behind and from the front
enum DualKind { kDualThroat = 0, kDualPush, kDualKinds };
struct DualVariant
{
	const KitClip*        clip;
	float                 bx, by, yaw, popAt;
	const char*           event;
	double                killAt;
	const float*          shift;
	int                   shiftN;
	int                   kit;
	RE::SpellItem* const* aSpell;      // A's marker (OAR: the paired clip)
	RE::SpellItem* const* bSpell;      // B's (OAR: its stagger swapped for its clip)
	double                shoveAt = -1., fallA = -1., fallB = -1.;   // the DLL's sounds (-1: none / the clip's own annotations)
	float                 room = 0.f;  // clear ground ahead of both (the player's facing) for them to go down on
	const char*           name = "";
	bool Ready() const { return *aSpell && *bSpell; }
};
const DualVariant& DualV(int a_kind, bool a_front)
{
	static const DualVariant v[kDualKinds][2] = {
		{ { &kDualClip, kDualBX, kDualBY, kDualBYaw, kDualPopAt, kDualBEvent, kDualBKillAt, kDualBShift, kDualBShiftCount, kKitDual, &g_dualSpell, &g_dualBSpell[0],
			  -1., -1., -1., 0.f, "throat" },
			{ &kDualClipF, kDualBXF, kDualBYF, kDualBYawF, kDualPopAtF, kDualBEventF, kDualBKillAtF, kDualBShiftF, kDualBShiftCountF, kKitDualFront, &g_dualSpellF,
			  &g_dualBSpell[1], -1., -1., -1., 0.f, "throat front" } },
		{ { &kDualPushClip, kDualPushBX, kDualPushBY, kDualPushBYaw, kDualPushPopAt, "staggerStart", kDualPushBKillAt, nullptr, 0, kKitDualPush, &g_dualPushSpell[0],
			  &g_dualPushBSpell[0], kDualPushAnnotSounds ? -1. : kDualPushShoveAt, kDualPushAnnotSounds ? -1. : kDualPushFallAtA, kDualPushAnnotSounds ? -1. : kDualPushFallAtB,
			  kDualPushRoom, "push" },
			{ &kDualPushClipF, kDualPushBXF, kDualPushBYF, kDualPushBYawF, kDualPushPopAtF, "staggerStart", kDualPushBKillAtF, nullptr, 0, kKitDualPushFront,
			  &g_dualPushSpell[1], &g_dualPushBSpell[1], kDualPushAnnotSounds ? -1. : kDualPushShoveAtF, kDualPushAnnotSounds ? -1. : kDualPushFallAtAF,
			  kDualPushAnnotSounds ? -1. : kDualPushFallAtBF, kDualPushRoomF, "push front" } },
	};
	return v[std::clamp(a_kind, 0, kDualKinds - 1)][a_front ? 1 : 0];
}
const DualVariant& DualCur() { return DualV(g_dual.kind, g_dual.front); }
bool DualKindOn(int a_kind) { return a_kind == kDualThroat ? g_cfg.dualThroat : a_kind == kDualPush ? g_cfg.dualPush : false; }

// our clip: B's root goes outward by this much at clip time t (kDualBShift, one value a frame, build_dual.py) - its vanilla half
// yanks the body in toward the player; the shift keeps the two victims apart (the clip's right arm is solved onto B so shifted)
float DualShift(double t)
{
	if (!g_dual.clip)
		return 0.f;
	const auto& V = DualCur();
	const int n = V.shiftN;
	if (n <= 0)
		return 0.f;
	const double f = std::max(0.0, t * 30.0);
	if (f >= n - 1)
		return V.shift[n - 1];
	const int i = static_cast<int>(f);
	const float u = static_cast<float>(f - i);
	return V.shift[i] + (V.shift[i + 1] - V.shift[i]) * u;
}

// PoseApplyLate (the camera state's update, after the NPC's graph output has landed on its skeleton - in VictimUpdateAnimation it was
// overwritten): B's body moved outward by this frame's shift (NPC Root, in its parent's space), written absolutely
void DualShiftBones(RE::Actor* b)
{
	// what we wrote last time: a frame the graph did not write NPC Root again (an animation update skipped) must not add it twice
	static RE::NiAVObject* lastRoot = nullptr;
	static RE::NiPoint3    lastWritten, lastOffset;
	const RE::NiPoint3 w{ g_dualShiftX.load(), g_dualShiftY.load(), 0.f };
	auto* r3 = b->Get3D(false);
	auto* root = r3 ? r3->GetObjectByName("NPC Root [Root]") : nullptr;
	if (!root || !root->parent)
		return;
	RE::NiPoint3 base = root->local.translate;
	if (root == lastRoot && (base - lastWritten).Length() < 1e-4f)
		base -= lastOffset;   // still ours from the last call: the graph's own value under it
	else if (std::abs(w.x) + std::abs(w.y) < 0.01f)
		return;               // the graph wrote it, nothing to add
	const auto& pw = root->parent->world;
	const float ps = pw.scale > 1e-4f ? pw.scale : 1.f;
	const RE::NiPoint3 off = (pw.rotate.Transpose() * w) * (1.f / ps);
	root->local.translate = base + off;
	lastRoot = root;
	lastWritten = root->local.translate;
	lastOffset = off;
	RE::NiUpdateData ud{};
	root->Update(ud);
}

RE::NiPoint3 DualSpot(RE::PlayerCharacter* pc)
{
	const float h = pc->GetAngleZ();
	const RE::NiPoint3 fwd{ std::sin(h), std::cos(h), 0.f }, right{ std::cos(h), -std::sin(h), 0.f };
	auto p = pc->GetPosition() + right * ((g_dual.clip ? DualCur().bx : g_cfg.dualSide) * static_cast<float>(g_dual.side)) + fwd * (g_dual.clip ? DualCur().by : 43.3f);
	p.z = pc->GetPosition().z;
	return p;
}

// B for a double kill with A - nothing changed, the key press and the marker both ask (any thread, as FindKillTarget). The one nearest A of:
//  - an enemy within fReach of the player, in the fan fCone either side of where the player faces, facing any way, seen or not - only not one fighting the player with its weapon
//    out that has detected them for longer than fDetectedGrace (the single kill's own grace)
//  - anyone else as the first version had it: facing away in front of the player, within fRange, fGapMin..fGapMax beside A
// People only, no essential ones, no followers. a_side: +1 B goes to the player's right, -1 to the left (the side of A it stands on)
RE::Actor* DualFindB(RE::PlayerCharacter* pc, RE::Actor* a, int a_type, int* a_side = nullptr, std::string* a_why = nullptr)
{
	if (!g_cfg.dualProto || !HbUnlocked3() || !a || (a_type != kBack && a_type != kFront) || CreatureKind(a) || a->IsEssential() || LeansInFurniture(a))
		return nullptr;
	if (a_type == kFront && !(g_dualSpellF && g_dualBSpell[1]))
		return nullptr;   // the front clip's markers missing (an older ESP): from behind only
	if (!g_cfg.leftMirror)
		return nullptr;   // the hidden-blade clips off: the left blade's clip could not go on
	if (auto* cam = RE::PlayerCamera::GetSingleton(); cam && cam->IsInFirstPerson() && !(g_cfg.icHeadView && ICHeadAvailable()))
		return nullptr;   // first person without the head view: no first-person clip of it (as the kill sets)
	{
		std::scoped_lock lk(g_mx);
		if (g_nodes.out[kL].empty() || g_nodes.out[kR].empty())
			return nullptr;   // one blade only
	}
	if (!HandEmpty(pc, kL) || !HandEmpty(pc, kR))
		return nullptr;
	auto* pl = RE::ProcessLists::GetSingleton();
	if (!pl)
		return nullptr;
	const auto pp = pc->GetPosition(), ap = a->GetPosition();
	const float h = pc->GetAngleZ();
	const RE::NiPoint3 pf{ std::sin(h), std::cos(h), 0.f }, right{ std::cos(h), -std::sin(h), 0.f };
	const float cone = std::cos(g_cfg.killCone * 0.0174532925f);
	const float behind = std::cos(g_cfg.killBehind * 0.0174532925f);
	const bool casual = CasualStance(pc);
	const float look = std::max(g_cfg.dualReach, g_cfg.killRange);
	RE::Actor* best = nullptr;
	float bestD = 1e9f, whyD = 1e9f;
	int bestSide = 1;
	const auto no = [&](RE::Actor* b, float dist, const char* why) {
		if (a_why && dist < whyD) {
			whyD = dist;
			*a_why = fmt::format("{:08X} '{}' at {:.0f}: {}", b->GetFormID(), b->GetName(), dist, why);
		}
	};
	for (auto& hh : pl->highActorHandles) {
		auto ptr = hh.get();
		auto* b = ptr.get();
		if (!b || b == pc || b == a || b->IsDead() || !b->Is3DLoaded())
			continue;
		const auto bp = b->GetPosition();
		RE::NiPoint3 d{ bp.x - pp.x, bp.y - pp.y, 0.f };
		const float dist = d.Length();
		if (dist < 1.f || dist > look)
			continue;
		if (b->IsInKillMove() || b->IsOnMount()) {
			no(b, dist, "in a killmove / mounted");
			continue;
		}
		if (CreatureKind(b) || (g_kwNPC && !b->HasKeyword(g_kwNPC))) {
			no(b, dist, "not a person");
			continue;
		}
		if (b->IsEssential() || IsFriend(b) || IsSurrendered(b) || SkipGhost(b)) {   // 11-30 SkipGhost
			no(b, dist, "essential / follower / surrendered");
			continue;
		}
		if (b->AsActorState()->GetSitSleepState() != RE::SIT_SLEEP_STATE::kNormal || LeansInFurniture(b)) {
			no(b, dist, "sitting / sleeping / leaning / using furniture");
			continue;
		}
		if (KnockedDown(b)) {   // 12-08 b no paired killmove on a body on the floor
			no(b, dist, "knocked down");
			continue;
		}
		if (std::abs(bp.z - pp.z) > 60.f) {
			no(b, dist, "height difference over 60");
			continue;
		}
		const float gap = (bp - ap).Dot(right);   // > 0: to the right of A
		if (IsEnemy(b, pc)) {
			if (dist > g_cfg.dualReach) {
				no(b, dist, "enemy, out of reach (fReach)");
				continue;
			}
			if (pf.Dot(d * (1.f / dist)) < std::cos(g_cfg.dualCone * 0.0174532925f)) {   // pulled in from behind looks wrong
				no(b, dist, "enemy, not in the fan where the player faces (fCone)");
				continue;
			}
			const bool fights = b->IsInCombat() && !IsCalmed(b) && b->GetActorRuntimeData().currentCombatTarget.get().get() == pc &&
			                    b->AsActorState()->IsWeaponDrawn() && b->RequestDetectionLevel(pc) > 0;
			if (fights && DetectedGraceLeft(b) <= 0.f) {
				no(b, dist, "enemy fighting the player, weapon out, has seen them longer than fDetectedGrace");
				continue;
			}
		} else {
			if (casual && !FairGame(b, pc)) {
				no(b, dist, "standing + sheathed and not fair game (not an enemy, no ring, no contract)");
				continue;
			}
			if (dist > g_cfg.killRange) {
				no(b, dist, "not an enemy, out of reach (fRange)");
				continue;
			}
			const RE::NiPoint3 dn = d * (1.f / dist);
			const float bz = b->GetAngleZ();
			const RE::NiPoint3 bf{ std::sin(bz), std::cos(bz), 0.f };
			const bool facesRight = a_type == kFront ? -bf.Dot(dn) >= std::cos(g_cfg.frontFacing * 0.0174532925f) : bf.Dot(dn) >= behind;
			if (pf.Dot(dn) < cone || !facesRight) {
				no(b, dist, a_type == kFront ? "not an enemy, not in front of the player facing them" : "not an enemy, not in front of the player facing away");
				continue;
			}
			if (std::abs(gap) < g_cfg.dualGapMin || std::abs(gap) > g_cfg.dualGapMax) {
				no(b, dist, "not an enemy, not fGapMin..fGapMax beside A");
				continue;
			}
			if (g_cfg.killUndetected && b->RequestDetectionLevel(pc) > 0) {
				no(b, dist, "not an enemy, detects the player (bRequireUndetected)");
				continue;
			}
		}
		const float fromA = std::hypot(bp.x - ap.x, bp.y - ap.y);
		if (fromA < bestD) {
			best = b;
			bestD = fromA;
			bestSide = gap >= 0.f ? 1 : -1;
		}
	}
	if (a_side)
		*a_side = bestSide;
	return best;
}

// the key press: a second one for the other blade? Of the two, the one more to the player's left becomes A - the left blade's plain
// backstab, whichever key was pressed (a_side -> kL) - and the other one B, on the player's right for the right blade
bool DualPick(RE::PlayerCharacter* pc, RE::Actor*& a_target, int a_type, int& a_kit, int& a_side)
{
	{
		std::scoped_lock lk(g_mx);
		g_dual.pickA = {};
		g_dual.pickB = {};
	}
	std::string why;
	auto* b = DualFindB(pc, a_target, a_type, nullptr, &why);
	if (!b) {
		if (g_cfg.dualProto && HbUnlocked3() && a_type == kBack)
			SKSE::log::info("dual: no B beside {:08X} - {}", a_target->GetFormID(), why.empty() ? std::string("nobody near") : "nearest " + why);
		return false;
	}
	const auto pp = pc->GetPosition();
	const float h = pc->GetAngleZ();
	const RE::NiPoint3 right{ std::cos(h), -std::sin(h), 0.f };
	const float latAim = (a_target->GetPosition() - pp).Dot(right), latB = (b->GetPosition() - pp).Dot(right);   // > 0: to the player's right
	const bool swap = latB < latAim;
	RE::Actor* aim = a_target;
	if (swap) {
		a_target = b;
		b = aim;
	}
	// its own clip on its own clock (no warp), B's vanilla half on the same one; without its marker (an older ESP) the plain
	// backstab, B the vanilla backstab's victim half (the first version)
	// 11-11 the variant: at random of those on (and in the ESP), not the same one twice running if there is another; the push may
	// still become the throat one (DualFitRoom: no room ahead)
	const bool front = a_type == kFront;
	int kind = kDualThroat;
	{
		static std::mt19937 rng{ std::random_device{}() };
		static int last = -1;
		int on[kDualKinds], n = 0;
		for (int k = 0; k < kDualKinds; ++k)
			if (DualKindOn(k) && DualV(k, front).Ready())
				on[n++] = k;
		if (n > 0) {
			int i = std::uniform_int_distribution<int>(0, n - 1)(rng);
			if (n > 1 && on[i] == last)
				i = (i + 1 + std::uniform_int_distribution<int>(0, n - 2)(rng)) % n;
			kind = on[i];
			last = kind;
		}
	}
	a_kit = front ? DualV(kind, true).kit : DualV(kind, false).Ready() ? DualV(kind, false).kit : kKitNone;
	a_side = kL;
	{
		std::scoped_lock lk(g_mx);
		g_dual.pickA = a_target->GetHandle();
		g_dual.pickB = b->GetHandle();
		g_dual.pickSide = 1;
		g_dual.pickFront = a_type == kFront;
		g_dual.pickKind = kind;
	}
	const auto bp = b->GetPosition(), ap = a_target->GetPosition();
	SKSE::log::info("dual: picked {} - A {:08X} '{}' (left blade{}), B {:08X} '{}' (right; {}, {:.0f} from the player, {:.0f} from A; combat {}, weapon out {}, detects {})",
		DualV(kind, front).name, a_target->GetFormID(), a_target->GetName(), swap ? ", the one beside the aimed one - more to the left" : "", b->GetFormID(), b->GetName(),
		IsEnemy(b, pc) ? "enemy" : "not an enemy", std::hypot(bp.x - pp.x, bp.y - pp.y), std::hypot(bp.x - ap.x, bp.y - ap.y), b->IsInCombat(),
		b->AsActorState()->IsWeaponDrawn(), b->RequestDetectionLevel(pc));
	return true;
}

// a ray from a_from along a_dir (LOS layer, as WallDistance): how far to the first thing that is not a person, -1 nothing within a_dist.
// 11-11: people are passed through - the room check's rays start on the clip's spots before the two are moved there, and hit them (or each
// other / the player): "A blocked 6 ahead", "B blocked 87 ahead", and the push never came
float DualRay(RE::PlayerCharacter* pc, const RE::NiPoint3& a_from, const RE::NiPoint3& a_dir, float a_dist)
{
	auto* cell = pc->GetParentCell();
	auto* world = cell ? cell->GetbhkWorld() : nullptr;
	if (!world)
		return -1.f;
	const float sc = RE::bhkWorld::GetWorldScale();
	RE::CFilter own{};
	pc->GetCollisionFilterInfo(own);
	float done = 0.f;
	for (int i = 0; i < 6 && done < a_dist; ++i) {
		const auto from = a_from + a_dir * done;
		const float left = a_dist - done;
		const auto to = from + a_dir * left;
		RE::bhkPickData pick;
		pick.rayInput.from = RE::hkVector4(from.x * sc, from.y * sc, from.z * sc, 0.f);
		pick.rayInput.to = RE::hkVector4(to.x * sc, to.y * sc, to.z * sc, 0.f);
		pick.rayInput.filterInfo.filter = (own.filter & 0xFFFF0000) | static_cast<std::uint32_t>(RE::COL_LAYER::kLOS);
		world->PickObject(pick);
		if (!pick.rayOutput.HasHit())
			return -1.f;
		const float at = done + pick.rayOutput.hitFraction * left;
		auto* ref = RE::TESHavokUtilities::FindCollidableRef(*pick.rayOutput.rootCollidable);
		if (!ref || !ref->As<RE::Actor>())
			return at;
		done = at + 4.f;   // a person: on through it
	}
	return -1.f;
}

// the pending kill (main thread, before FitToWall): a push double kill needs clear, level ground ahead of both for them to go down on
// (the player's facing: from behind they fall forward, from the front backward). Not there: the throat one, same spots
void DualFitRoom(RE::PlayerCharacter* pc, int& a_kit)
{
	if (a_kit != kKitDualPush && a_kit != kKitDualPushFront)
		return;
	if (!g_cfg.dualPushRoom)
		return;
	const bool front = a_kit == kKitDualPushFront;
	const auto& V = DualV(kDualPush, front);
	const float h = pc->GetAngleZ();
	const RE::NiPoint3 fwd{ std::sin(h), std::cos(h), 0.f }, right{ std::cos(h), -std::sin(h), 0.f }, down{ 0.f, 0.f, -1.f };
	const auto pp = pc->GetPosition();
	std::string why;
	for (int s = -1; s <= 1 && why.empty(); s += 2) {
		const auto spot = pp + right * (V.bx * static_cast<float>(s)) + fwd * V.by;
		for (const float zz : { 30.f, 90.f }) {   // knee and chest high
			const RE::NiPoint3 from{ spot.x, spot.y, pp.z + zz };
			if (const float w = DualRay(pc, from, fwd, V.room); w >= 0.f) {
				why = fmt::format("{} blocked {:.0f} ahead at {:.0f} high", s < 0 ? "A" : "B", w, zz);
				break;
			}
		}
		if (!why.empty())
			break;
		for (const float d : { V.room * 0.5f, V.room * 0.9f }) {   // where the body lands: ground within 20 of the feet
			const auto at = spot + fwd * d;
			const float g = DualRay(pc, RE::NiPoint3{ at.x, at.y, pp.z + 40.f }, down, 80.f);
			if (g < 0.f || std::abs(40.f - g) > 20.f) {
				why = g < 0.f ? fmt::format("{}: no ground {:.0f} ahead", s < 0 ? "A" : "B", d) : fmt::format("{}: ground {:+.0f} {:.0f} ahead", s < 0 ? "A" : "B", 40.f - g, d);
				break;
			}
		}
	}
	if (why.empty())
		return;
	a_kit = DualV(kDualThroat, front).Ready() ? DualV(kDualThroat, front).kit : kKitNone;
	{
		std::scoped_lock lk(g_mx);
		g_dual.pickKind = kDualThroat;
	}
	SKSE::log::info("dual: no room for the push ({}) - the throat one", why);
}

// just before A's killmove (the pending kill, main thread): an enemy that became A may face any way - turned away from the player, as the
// plain backstab's victim
void DualFaceA(RE::PlayerCharacter* pc, RE::Actor* a_target)
{
	RE::ActorHandle bh;
	bool front = false;
	int kind = 0;
	{
		std::scoped_lock lk(g_mx);
		if (!g_dual.pickB || g_dual.pickA.get().get() != a_target)
			return;
		bh = g_dual.pickB;
		front = g_dual.pickFront;
		kind = g_dual.pickKind;
	}
	const float h = pc->GetAngleZ();
	if (DualV(kind, front).Ready()) {
		const auto& V = DualV(kind, front);
		// our clip: both straight onto its first frame's spots (A as the clip's pairing has it, B where its vanilla half is solved
		// to), facing away from the player - no slide at the start, nothing for the pairing to drag
		const auto pp = pc->GetPosition();
		const RE::NiPoint3 fwd{ std::sin(h), std::cos(h), 0.f }, right{ std::cos(h), -std::sin(h), 0.f };
		const auto& pin = V.clip->pin;
		const auto a0 = a_target->GetPosition();
		RE::NiPoint3 ap = pp + right * pin.x + fwd * pin.y0;
		ap.z = pp.z + pin.z;
		FaceYaw(a_target, h + pin.yaw);
		a_target->SetPosition(ap, true);
		g_dualFaceMoved = true;   // 11-19 b: the killmove two frames later (the pairing reads where they were drawn last)
		float bMoved = -1.f;
		if (auto bp = bh.get(); bp && !bp->IsDead()) {
			MarkVictimTouched(bp.get(), false);   // 11-12: turned, moved, its marker on - put back if A's kill never starts
			const auto b0 = bp->GetPosition();
			RE::NiPoint3 p = pp + right * (V.bx + (V.shiftN > 0 ? V.shift[0] : 0.f)) + fwd * V.by;
			p.z = pp.z;
			FaceYaw(bp, h + V.yaw);
			bp->SetPosition(p, true);
			bMoved = std::hypot(p.x - b0.x, p.y - b0.y);
			if (auto* caster = bp->GetMagicCaster(RE::MagicSystem::CastingSource::kInstant)) {   // its stagger becomes its clip
				DropMarkers(bp.get());
				caster->CastSpellImmediate(*V.bSpell, true, bp.get(), 1.f, false, 0.f, bp.get());
			}
		}
		SKSE::log::info("dual {}: onto the clip's first-frame spots - A moved {:.0f}, B moved {:.0f}", V.name, std::hypot(ap.x - a0.x, ap.y - a0.y), bMoved);
		return;
	}
	float d = h - a_target->GetAngleZ();
	while (d > 3.14159265f) d -= 6.2831853f;
	while (d < -3.14159265f) d += 6.2831853f;
	if (std::abs(d) <= g_cfg.killBehind * 0.0174532925f)
		return;
	FaceYaw(a_target, h);
	g_dualFaceMoved = true;
	SKSE::log::info("dual: A {:08X} turned {:.0f} deg to face away from the player", a_target->GetFormID(), d * 57.2957795f);
}

// 11-19 A's killmove was turned down, tried again in a moment: B stays where it was put until then (it walked off between tries)
void DualHoldB()
{
	RE::ActorHandle bh;
	{
		std::scoped_lock lk(g_mx);
		bh = g_dual.pickB;
	}
	if (auto bp = bh.get(); bp && !bp->IsDead())
		HoldOn(bp.get(), kHoldRetry, false);
}

void DualDrop()
{
	std::scoped_lock lk(g_mx);
	g_dual.pickA = {};
	g_dual.pickB = {};
}

// A's killmove was taken (StartKill, main thread): B into the victim half, the same frame
void DualBegin(RE::PlayerCharacter* pc, RE::Actor* a_victim)
{
	RE::ActorHandle bh;
	int side = 1;
	bool front = false;
	int kind = 0;
	{
		std::scoped_lock lk(g_mx);
		const bool mine = g_dual.pickB && g_dual.pickA.get().get() == a_victim;
		bh = mine ? g_dual.pickB : RE::ActorHandle{};
		side = g_dual.pickSide;
		front = g_dual.pickFront;
		kind = g_dual.pickKind;
		g_dual.pickA = {};
		g_dual.pickB = {};
	}
	if (!bh)
		return;
	auto bp = bh.get();
	auto* b = bp.get();
	if (!b || b->IsDead() || !b->Is3DLoaded() || b->IsInKillMove()) {
		SKSE::log::info("dual: B gone / dead / in a killmove of its own by the time A's started - a single kill");
		return;
	}
	g_dual = {};
	g_dual.active = true;
	g_dual.a = a_victim->GetHandle();
	g_dual.b = bh;
	g_dual.side = side;
	g_dual.front = front;
	g_dual.kind = kind;
	g_dual.clip = DualV(kind, front).Ready();
	g_dual.start = g_now;
	g_dual.from = b->GetPosition();
	g_dual.fromYaw = b->GetAngleZ();
	{
		const auto s0 = DualSpot(pc);
		g_dual.ease = std::clamp(std::hypot(g_dual.from.x - s0.x, g_dual.from.y - s0.y) / 450.0, kDualEase, 0.4);   // ~450 units a second at most
	}
	g_dualSeenA = -1.;
	g_dualSeenB = -1.;
	b->InterruptCast(false);
	const bool swinging = b->AsActorState()->GetAttackState() != RE::ATTACK_STATE_ENUM::kNone;
	if (swinging)
		b->NotifyAnimationGraph("IdleForceDefaultState");
	if (g_cfg.dualFreeze >= 1) {
		// what the engine does to both of a "pa_Kill*" pair (id 38048): in the killmove, its killer = the player
		SetInKillMove(b, pc);   // 11-20: the engine's own on 1.5.97, by hand on any other game version (main.cpp)
	}
	if (g_dual.clip)   // 11-19 it cannot walk off while it waits for A's KillMoveStart (let go as its clip is sent, DualUpdate)
		HoldOn(b, kHoldDualB, false, false);
	if (g_cfg.dualFreeze >= 3 && b->IsAIEnabled()) {   // never with our clip: AI off, its graph took the victim event only once it was back on (B walked about, never died)
		b->EnableAI(false);
		g_dual.aiOff = true;
	}
	if (g_cfg.witnessBounty && !IsEnemy(b, pc))
		if ((g_dual.crime = b->GetCrimeFaction()) != nullptr) {
			g_dual.goldBefore = pc->GetCrimeGoldValue(g_dual.crime);
			g_dual.smoked = g_cfg.smokeHidesKill && InSmoke(b, pc);   // 12-08
		}
	a_victim->AddAnimationGraphEventSink(&g_dualSinkA);
	b->AddAnimationGraphEventSink(&g_dualSinkB);
	// our clip: B's half starts with A's (KillMoveStart comes ~0.25 s after the paired idle is taken; started here, B ran 7
	// frames ahead of the blade) - DualUpdate sends it then
	const bool took = g_dual.clip ? true : b->NotifyAnimationGraph("KillMove1HMBackStab");
	if (!g_dual.clip) {
		g_dual.bSent = true;
		g_dual.bStart = g_now;
	}
	g_dualVictim = b;   // the time warp, the kill guard and the hit hooks take it as a victim from here (after our own events)
	StripGore(b);
	const auto bpos = b->GetPosition(), spot = DualSpot(pc);
	SKSE::log::info("dual: B {:08X} '{}': {} - graph took it {} (iFreeze {}, mid-attack {}, combat {}, package {:08X}); {:.0f} off its spot",
		b->GetFormID(), b->GetName(), g_dual.clip ? "waits for A's KillMoveStart" : "victim event sent", took, g_cfg.dualFreeze, swinging, b->IsInCombat(), b->GetCurrentPackage() ? b->GetCurrentPackage()->GetFormID() : 0,
		std::hypot(bpos.x - spot.x, bpos.y - spot.y));
}

// a victim playing its clip through its stagger (the double kills' B), dead now and its graph into the ragdoll from the pose it is in:
// killed while staggering the graph stayed in the stagger, and at the clip's end (staggerStop -> MTState) the corpse stood up again
// a_marker: its marker cast again first. The ragdoll's state (FullyRagdoll) plays Reanimate / ReanimateFaceDown, which its submod swaps for
// its own lying pose while the marker is on - vanilla's face-down pose has the head the other way and the high kill's B turned 180 deg
// the instant it died. The marker lasts 5 s: cast again now it covers the switch and the settling, and it is never taken off a corpse
bool StaggerVictimDie(RE::PlayerCharacter* pc, RE::Actor* b, RE::SpellItem* a_marker = nullptr)
{
	if (!b)
		return false;
	if (a_marker && !b->IsDead())
		if (auto* caster = b->GetMagicCaster(RE::MagicSystem::CastingSource::kInstant))
			caster->CastSpellImmediate(a_marker, true, b, 1.f, false, 0.f, b);
	if (b->IsInKillMove())   // flagged (37659) a kill does nothing
		b->GetActorRuntimeData().boolFlags.reset(RE::Actor::BOOL_FLAGS::kIsInKillMove);
	// the kill itself first; damage only if that did not take, and no more than its health: the -1000 left on it stayed after a
	if (!b->IsDead())
		b->KillImpl(pc, 0.f, true, false);
	if (!b->IsDead())
		b->DoDamage(b->AsActorValueOwner()->GetActorValue(RE::ActorValue::kHealth) + 1.f, pc, true);
	if (!b->IsDead())
		b->KillImmediate();
	// RagdollInstant, not Ragdoll: Ragdoll blended out of the clip first and the body started from that blend - the high kill's B turned
	// 52 deg on the ground the moment it died (pelvis -23 -> 29), the ground one dropped flat. Its marker stays on until the kill ends
	// (dispelled in the middle of that, the clip could go back to the vanilla stagger under the blend)
	g_guardPassOwn = true;   // the kill guard: our own event
	bool rag = b->NotifyAnimationGraph("RagdollInstant");
	if (!rag)
		rag = b->NotifyAnimationGraph("Ragdoll");   // not taken where it is: the blended one rather than none (it stood up again)
	g_guardPassOwn = false;
	SKSE::log::info("dual/air: {:08X} into the ragdoll ({} taken)", b->GetFormID(), rag ? "an event was" : "NO event");
	return rag;
}

void DualKillB(RE::PlayerCharacter* pc, RE::Actor* b, const char* a_why)
{
	if (g_dual.killed || !b)
		return;
	g_dual.killed = true;
	if (g_dual.posed) {
		PoseStop(a_why);
		g_dual.posed = false;
	}
	if (g_dual.aiOff) {
		b->EnableAI(true);
		g_dual.aiOff = false;
	}
	const bool flagged = b->IsInKillMove();
	bool rag = false;
	if (g_dual.clip)   // its stagger: no graph KillActor - dead now, the ragdoll from its clip's pose
		rag = StaggerVictimDie(pc, b, *DualCur().bSpell);
	else if (!b->IsDead())
		b->KillImpl(pc, 0.f, true, false);   // in a victim half (no clip) this does nothing: its graph's KillActor (1.833 s) kills it
	SKSE::log::info("dual: B {:08X} killed ({}) at {:.2f} s - dead {} (was in the killmove {}), ragdoll {} (graph Ragdoll taken {})", b->GetFormID(), a_why,
		g_now - g_dual.start, b->IsDead(), flagged, b->IsInRagdollState(), rag);
	g_dual.mustDieAt = g_now + 0.35;   // its graph's kill is due by then: else DualMakeSureDead
	if (g_dual.crime)
		ReportCrime(pc, b, g_dual.crime, g_dual.goldBefore, true, g_dual.smoked);
	g_dual.tail = b->GetHandle();
	g_dual.tailAt = g_now + 1.0;
}

// B still alive after its kill (its graph never killed it): out of the killmove state and dead now - left flagged in a killmove
// the game refuses it any paired idle for good (the next high kill on that bandit was refused over and over)
void DualMakeSureDead(RE::PlayerCharacter* pc, RE::Actor* b, const char* a_why)
{
	if (!b || b->IsDead()) {
		g_dual.mustDieAt = -1.;   // seen dead: no more looking (left armed, it looked every frame to the kill's end - one brought back in that time died again)
		return;
	}
	if (b->IsInKillMove())
		b->GetActorRuntimeData().boolFlags.reset(RE::Actor::BOOL_FLAGS::kIsInKillMove);
	b->KillImpl(pc, 0.f, true, false);   // the kill first, then the least damage that does it (see StaggerVictimDie)
	if (!b->IsDead())
		b->DoDamage(b->AsActorValueOwner()->GetActorValue(RE::ActorValue::kHealth) + 1.f, pc, true);
	if (!b->IsDead())
		b->KillImmediate();
	SKSE::log::info("dual: B {:08X} made sure of ({}) - dead {} in killmove {} ragdoll {}", b->GetFormID(), a_why, b->IsDead(), b->IsInKillMove(),
		b->IsInRagdollState());
	g_dual.mustDieAt = -1.;
}

// every frame of the kill (UpdateKill, main thread): B on its spot, killed just before its own KillActor
void DualUpdate(RE::PlayerCharacter* pc, const KillState& k)
{
	if (!g_dual.active)
		return;
	auto bp = g_dual.b.get();
	auto* b = bp.get();
	if (!b)
		return;
	const double age = g_now - g_dual.start;
	if (!g_dual.bSent) {
		const double sa = g_dualSeenA.load();
		if (sa >= 0. || age >= 0.6) {   // A's half has started (or never says so): B's now, and the kill clock from there
			// its clip through its stagger (OAR swaps every stagger clip for it while its marker is on): one fixed branch
			b->SetGraphVariableFloat("staggerMagnitude", 0.1f);
			b->SetGraphVariableFloat("staggerDirection", 0.f);
			g_guardPassOwn = true;   // the kill guard drops staggers to victims (the first test: B never played its clip, died standing)
			HoldOffActor(b, "its clip starts");   // 11-19
			const bool took = b->NotifyAnimationGraph("staggerStart");
			g_guardPassOwn = false;
			g_dual.checked = true;      // a stagger says no KillMoveStart: what the graph answered is all there is
			g_dual.notTaken = !took;
			g_dual.bSent = true;
			g_dual.bStart = g_now;
			if (sa >= 0.) {
				std::scoped_lock lk(g_mx);
				g_kill.animT = g_now - sa;
			}
			SKSE::log::info("dual: B {:08X} victim event sent {:.3f} s after the paired idle (A's KillMoveStart {}) - graph took it {}; kill clock set to {:.3f}",
				b->GetFormID(), age, sa >= 0. ? "seen" : "NOT seen", took, sa >= 0. ? g_now - sa : k.animT);
			SKSE::log::info("dual: B {:08X} staggerStart (its clip) - taken {}", b->GetFormID(), took);
		}
	}
	if (!g_dual.checked && g_dual.bSent && g_now - g_dual.bStart >= 0.3) {
		g_dual.checked = true;
		const double sa = g_dualSeenA.load(), sb = g_dualSeenB.load();
		if (sb < 0.) {
			g_dual.notTaken = true;
			SKSE::log::info("dual: B {:08X} never started its victim half (no KillMoveStart in 0.3 s) - it dies at the stab", b->GetFormID());
		} else
			SKSE::log::info("dual: KillMoveStart A +{:.3f} s, B +{:.3f} s: B {} frame(s) {} (at 30 fps)", sa < 0. ? -1. : sa - g_dual.start, sb - g_dual.start,
				sa < 0. ? -1. : std::round(std::abs(sb - sa) * 30.), sb >= sa ? "later" : "sooner");
	}
	if (!b->IsDead()) {
		const auto want = DualSpot(pc);
		const float yaw = pc->GetAngleZ() + (g_dual.clip ? DualCur().yaw : 0.f);   // away from the player (from behind) / facing them (front)
		const auto at = b->GetPosition();
		const float off = std::hypot(at.x - want.x, at.y - want.y);
		if (age < g_dual.ease) {
			float u = static_cast<float>(age / g_dual.ease);
			u = u * u * (3.f - 2.f * u);
			b->SetPosition(g_dual.from + (want - g_dual.from) * u, true);
			float d = yaw - g_dual.fromYaw;
			while (d > 3.14159265f) d -= 6.2831853f;
			while (d < -3.14159265f) d += 6.2831853f;
			FaceYaw(b, g_dual.fromYaw + d * u);
		} else if (k.animT < (g_dual.clip ? DualCur().killAt : 2.22f)) {
			g_dual.driftMax = std::max(g_dual.driftMax, off);
			g_dual.driftLog = std::max(g_dual.driftLog, off);
			if ((g_cfg.dualFreeze >= 2 && off > 0.5f) || off > kPinDrift) {   // posed: small drift is made up in its pose (below), not by moving it
				b->SetPosition(want, true);
				FaceYaw(b, yaw);
				++g_dual.puts;
			}
			if (g_now - g_dual.driftAt >= 0.5) {
				g_dual.driftAt = g_now;
				SKSE::log::info("dual: B at {:.2f} s: drift up to {:.1f} in the last 0.5 s (put back {} times so far), moving {} AI {} in killmove {} combat {}",
					k.animT, g_dual.driftLog, g_dual.puts, b->IsMoving(), b->IsAIEnabled(), b->IsInKillMove(), b->IsInCombat());
				g_dual.driftLog = 0.f;
			}
		}
	}
	{
		// posed B: its body drawn where the clip has it although the actor drifts a little (its graph's victim half moves it): the pose's
		// root is moved by the difference after it is written (PoseApplyLate: PoseApply, then DualShiftBones) - the actor itself is only
		// put back past kPinDrift (moving it every frame fought its character controller: it twitched)
		RE::NiPoint3 d{};
		if (g_dual.posed && !b->IsDead()) {
			const auto want = DualSpot(pc), at = b->GetPosition();
			d = { want.x - at.x, want.y - at.y, 0.f };
		}
		g_dualShiftX = d.x;
		g_dualShiftY = d.y;
	}
	// the right blade goes in with the left one: its own stab sound at B's neck, a frame after A's (two sounds, not one louder)
	if ((g_dual.clip ? k.animT >= DualCur().clip->stab + 1.f / 30.f : k.stabbed) && !g_dual.stabSound) {
		g_dual.stabSound = true;
		const auto pos = BladeSoundPos(pc, b, kR);
		const int s1 = Play(g_sndStab, nullptr, &pos);
		const int s2 = g_cfg.gameStab ? PlayNamed("NPCKillStabIn", pos) : -1;   // 11-25 bGameStab
		SKSE::log::info("dual: right blade into B at {:.2f} s - sounds (0 = played): stab {} flesh {}", k.animT, s1, s2);
	}
	if (g_dual.clip) {   // the push: the shove and the two bodies hitting the ground (when its clips carry no sound annotations)
		const auto& V = DualCur();
		if (V.shoveAt > 0. && !g_dual.shoveSound && k.animT >= V.shoveAt) {
			g_dual.shoveSound = true;
			PlayNamed("NPCKillShove", pc->GetPosition());
		}
		if (V.fallA > 0. && !g_dual.fallSoundA && k.animT >= V.fallA) {
			g_dual.fallSoundA = true;
			if (auto ap = g_dual.a.get())
				PlayNamed("NPCKillBodyfall", ap->GetPosition());
		}
		if (V.fallB > 0. && !g_dual.fallSoundB && g_dual.bSent && g_now - g_dual.bStart >= V.fallB) {
			g_dual.fallSoundB = true;
			PlayNamed("NPCKillBodyfall", b->GetPosition());
		}
	}
	if (g_dual.posed && !g_dual.killed && k.animT >= DualCur().killAt - kDualPoseFade)
		PoseFade(kDualPoseFade);
	if (!g_dual.killed && !b->IsDead() && g_dual.bSent && (g_dual.notTaken ? k.stabbed : k.animT >= (g_dual.clip ? DualCur().killAt : 2.22f)))
		DualKillB(pc, b, g_dual.notTaken ? "it never took the victim half - at the stab" : "before its KillActor");
	if (g_dual.killed && g_dual.mustDieAt > 0. && g_now >= g_dual.mustDieAt - (g_dual.clip ? 0.3 : 0.))   // our clip: right after the kill
		DualMakeSureDead(pc, b, "its graph did not kill it");
	if (!g_dual.killed && b->IsDead()) {   // its graph's KillActor (or someone) got there first
		g_dual.killed = true;
		if (g_dual.posed) {
			PoseStop("B died: its graph's kill");
			g_dual.posed = false;
		}
		SKSE::log::info("dual: B {:08X} died by itself at {:.2f} s (clip {:.2f} s), killer {:08X}", b->GetFormID(), age, k.animT,
			b->GetActorRuntimeData().myKiller.get() ? b->GetActorRuntimeData().myKiller.get()->GetFormID() : 0);
		g_dual.tail = b->GetHandle();
		g_dual.tailAt = g_now + 1.0;
	}
}

// the kill ended (UpdateKill's end, main thread)
void DualEnd(RE::PlayerCharacter* pc)
{
	if (!g_dual.active)
		return;
	auto ap = g_dual.a.get();
	auto bp = g_dual.b.get();
	auto* b = bp.get();
	// its clip still has it going down (killed near the ground, after the pairing ends): killed then, by DualTick
	const double bLeft = (b && !b->IsDead() && g_dual.clip && g_dual.bSent && !g_dual.killed) ?
		DualCur().killAt - (g_now - g_dual.bStart) : 0.;
	RE::ActorHandle lateB;
	RE::SpellItem*  lateSpell = *DualCur().bSpell;   // g_dual is cleared below
	if (bLeft > 0.02 && bLeft < 1.5) {
		lateB = g_dual.b;
		SKSE::log::info("dual: B {:08X} still going down - killed in {:.2f} s", b->GetFormID(), bLeft);
	} else if (b && !b->IsDead()) {
		DualKillB(pc, b, "still alive at the end");   // the pose off, the kill tried (once)
		DualMakeSureDead(pc, b, "still alive at the end");
	}
	if (g_dual.posed) {
		PoseStop("the kill ended");
		g_dual.posed = false;
	}
	if (b && g_dual.aiOff)
		b->EnableAI(true);
	if (b) {
		HoldOffActor(b, "the kill ended");   // 11-19
		b->RemoveAnimationGraphEventSink(&g_dualSinkB);
		if (!lateB && !b->IsDead())
			DropMarkers(b);   // alive: its stagger its own again. A corpse keeps it (its ragdoll pose), a late one until after its kill
	}
	if (auto* a = ap.get())
		a->RemoveAnimationGraphEventSink(&g_dualSinkA);
	SKSE::log::info("dual: done - B {:08X} dead {}, drift up to {:.1f}, put back {} times, it {} its victim half", b ? b->GetFormID() : 0, b && b->IsDead(),
		g_dual.driftMax, g_dual.puts, g_dual.notTaken ? "never started" : "played");
	g_dualVictim = nullptr;
	g_dualShiftX = g_dualShiftY = 0.f;
	const auto tail = g_dual.tail;
	const auto tailAt = g_dual.tailAt;
	g_dual = {};
	g_dual.tail = tail;
	g_dual.tailAt = tailAt;
	g_dual.lateB = lateB;
	g_dual.lateAt = lateB ? g_now + bLeft : -1.;
	g_dual.lateSpell = lateB ? lateSpell : nullptr;
}

// every frame (OnFrame): B's late kill (its clip outlasts the pairing); how B lies a second after it died
void DualTick()
{
	if (g_dual.lateAt > 0. && g_now >= g_dual.lateAt) {
		g_dual.lateAt = -1.;
		if (auto lp = g_dual.lateB.get(); lp && !lp->IsDead()) {
			auto* pc = RE::PlayerCharacter::GetSingleton();
			const bool rag = StaggerVictimDie(pc, lp.get(), g_dual.lateSpell);
			SKSE::log::info("dual: B {:08X} killed late (its clip's kill time) - dead {} ragdoll {} (event taken {})", lp->GetFormID(), lp->IsDead(),
				lp->IsInRagdollState(), rag);
			g_dual.tail = g_dual.lateB;
			g_dual.tailAt = g_now + 1.0;
		}
		g_dual.lateDropAt = g_now + 0.6;
	}
	if (g_dual.lateDropAt > 0. && g_now >= g_dual.lateDropAt) {
		g_dual.lateDropAt = -1.;
		if (auto lp = g_dual.lateB.get()) {
			DualMakeSureDead(RE::PlayerCharacter::GetSingleton(), lp.get(), "the late kill did not take");
			if (!lp->IsDead())
				DropMarkers(lp.get());   // a corpse keeps it (its ragdoll pose)
		}
		g_dual.lateB = {};
	}
	if (g_dual.tailAt < 0. || g_now < g_dual.tailAt)
		return;
	if (auto tp = g_dual.tail.get()) {
		auto* t = tp.get();
		SKSE::log::info("dual: B {:08X} 1 s after it died: ragdoll {} knock {} dead {} in killmove {}", t->GetFormID(), t->IsInRagdollState(),
			static_cast<int>(t->AsActorState()->GetKnockState()), t->IsDead(), t->IsInKillMove());
	}
	g_dual.tail = {};
	g_dual.tailAt = -1.;
}

// a game was loaded: nothing of the last one stays. Called from the load clear, which already holds g_mx (std::mutex: locking it again throws -> CTD)
void DualReset()
{
	g_dual.pickA = {};
	g_dual.pickB = {};
	g_dual.active = false;
	g_dual.tail = {};
	g_dual.tailAt = -1.;
	g_dual.a = {};
	g_dual.b = {};
	g_dualVictim = nullptr;
}
