// From a ledge with two people below close together: the leap lands between them from behind; while the player is in the air both
// are slid onto their spots (A left, B right, backs to the player); A and the player play the paired clip (OAR Dual_air, marker
// kAirDualSpellID, kit kKitAirDual - the left blade); B plays its own clip through its own graph: its stagger, swapped by OAR
// (Dual_B_air) while its marker kAirDualBMarkerID is on, sent with A's KillMoveStart (the clip's first frame). Killed at
// kAirDualBStaggerKillAt of that clip, its graph straight into the ragdoll from the pose it is in (StaggerVictimDie, dual_kill.inc).
// No DLL bone writes any more (they fought the graph; its AI off, the graph took no events).
// Log lines start with "air dual:".

const PoseTable kAirDualBTable{ kAirDualBFrames, kAirDualBBones, kAirDualBBone, &kAirDualB[0][0][0] };

struct AirDual
{
	bool            armed = false;     // the leap is on with two
	bool            started = false;   // A's killmove took: B's pose plays
	RE::ActorHandle a, b;
	RE::NiPoint3    R;                 // the player's reference spot (the clip's origin) and the two spots off it
	RE::NiPoint3    fromA, fromB, spotA, spotB;
	float           heading = 0.f, yawA0 = 0.f, yawB0 = 0.f;
	bool            aiOffB = false;
	double          knockAt = -1.;     // the knock-down began
	bool            killed = false;
	RE::TESFaction* crime = nullptr;
	std::uint32_t   goldBefore = 0;
	bool            smoked = false;   // 12-08 bSmokeHidesKill
	double          loggedAt = 0.;
	double          tailAt = -1.;      // a second after the kill: how it lies (the log)
	double          startAt = 0.;      // the clip's start (A's killmove took)
	bool            underSent = false; // (the pose version)
	bool            staggerSent = false;   // its clip started (staggerStart)
	double          staggerAt = -1.;       // ... then: B's clip clock
} g_ad;   // main thread

// a second one below the ledge for the other blade, next to a (any thread, no sight test: the leap checks that)
RE::Actor* AirDualFindB(RE::PlayerCharacter* pc, RE::Actor* a)
{
	if (!g_cfg.dualProto || !HbUnlocked3() || !g_airDualSpell || !g_airDualBSpell || !a || CreatureKind(a) || a->IsEssential())   // B's marker too (an older ESP: one victim)
		return nullptr;
	{
		std::scoped_lock lk(g_mx);
		if (g_nodes.out[kL].empty() || g_nodes.out[kR].empty())
			return nullptr;
	}
	if (!HandEmpty(pc, kL) || !HandEmpty(pc, kR))
		return nullptr;
	if (auto* cam = RE::PlayerCamera::GetSingleton(); cam && cam->IsInFirstPerson() && !(g_cfg.icHeadView && ICHeadAvailable()))
		return nullptr;
	auto* pl = RE::ProcessLists::GetSingleton();
	if (!pl)
		return nullptr;
	const auto pp = pc->GetPosition(), ap = a->GetPosition();
	const bool hostileOnly = CasualStance(pc) || BystandersSpared(pc);   // 12-15
	RE::Actor* best = nullptr;
	float bestD = g_cfg.dualGapMax;
	for (auto& hh : pl->highActorHandles) {
		auto ptr = hh.get();
		auto* b = ptr.get();
		if (!b || b == pc || b == a || b->IsDead() || !b->Is3DLoaded() || b->IsInKillMove() || b->IsOnMount() || b->IsInMidair())
			continue;
		if (CreatureKind(b) || (g_kwNPC && !b->HasKeyword(g_kwNPC)) || b->IsEssential() || IsFriend(b) || IsSurrendered(b) || SkipGhost(b) ||
			(hostileOnly && !FairGame(b, pc)) || b->AsActorState()->GetSitSleepState() != RE::SIT_SLEEP_STATE::kNormal || LeansInFurniture(b))
			continue;
		const auto bp = b->GetPosition();
		if (std::abs(bp.z - ap.z) > 40.f || pp.z - bp.z < g_cfg.airMinHeight)
			continue;
		const float d = std::hypot(bp.x - ap.x, bp.y - ap.y);
		if (d < 20.f || d > bestD)
			continue;
		best = b;
		bestD = d;
	}
	return best;
}

RE::NiPoint3 AirDualSpot(const RE::NiPoint3& R, float h, float x, float y, float z)
{
	const RE::NiPoint3 fwd{ std::sin(h), std::cos(h), 0.f }, right{ std::cos(h), -std::sin(h), 0.f };
	auto p = R + right * x + fwd * y;
	p.z = R.z + z;
	return p;
}

// its kill - the kill's end resets g_ad, so this has its own state
struct AirBWatch
{
	RE::ActorHandle b;
	double          from = -1.;      // B's clip started (g_now)
	double          killedAt = -1.;
	int             next = 0;        // the next lying check (0.25, 0.5, 1, 1.5, 2, 3, 4 s after the kill)
	float           yaw0 = 0.f;
} g_abw;   // main thread (the sink reads only the times)

class AirBSink : public RE::BSTEventSink<RE::BSAnimationGraphEvent>
{
public:
	RE::BSEventNotifyControl ProcessEvent(const RE::BSAnimationGraphEvent* e, RE::BSTEventSource<RE::BSAnimationGraphEvent>*) override
	{
		if (e && e->tag.c_str() && g_abw.from >= 0. && g_now - g_abw.from <= 8.)
			SKSE::log::info("air dual: graph B +{:.3f} s: {}", g_now - g_abw.from, e->tag.c_str());
		return RE::BSEventNotifyControl::kContinue;
	}
} g_airBSink;

// the body as it lies: pelvis and head in the world, and the pelvis -> head direction on the ground (a prone body's own facing is
// near vertical: its yaw says little)
std::string AirBBody(RE::Actor* b)
{
	auto* r3 = b->Get3D(false);
	auto* p = r3 ? r3->GetObjectByName("NPC Pelvis [Pelv]") : nullptr;
	auto* h = r3 ? r3->GetObjectByName("NPC Head [Head]") : nullptr;
	auto* rt = r3 ? r3->GetObjectByName("NPC Root [Root]") : nullptr;
	if (!p || !h)
		return "no skeleton";
	const auto P = p->world.translate, H = h->world.translate;
	const float along = std::atan2(H.x - P.x, H.y - P.y) * 57.2957795f;
	float rootYaw = 0.f;
	if (rt) {
		const auto& m = rt->world.rotate;
		rootYaw = std::atan2(m.entry[0][1], m.entry[1][1]) * 57.2957795f;
	}
	return fmt::format("pelvis ({:.0f},{:.0f},{:.0f}) head ({:.0f},{:.0f},{:.0f}) body axis {:.0f} deg, NPC Root yaw {:.0f}", P.x, P.y, P.z, H.x, H.y, H.z,
		along, rootYaw);
}

float AirBPelvisYaw(RE::Actor* b)
{
	auto* r3 = b->Get3D(false);
	auto* p = r3 ? r3->GetObjectByName("NPC Pelvis [Pelv]") : nullptr;
	if (!p)
		return 0.f;
	const auto& m = p->world.rotate;   // its local y axis in the world: where the pelvis faces
	return std::atan2(m.entry[0][1], m.entry[1][1]) * 57.2957795f;
}

void AirBWatchTick()
{
	if (g_abw.killedAt < 0.)
		return;
	static constexpr double kAt[] = { 0.0, 0.017, 0.034, 0.05, 0.07, 0.1, 0.15, 0.25, 0.5, 1.0, 2.0, 4.0 };   // every frame at first
	if (g_abw.next >= static_cast<int>(std::size(kAt))) {
		if (auto bp = g_abw.b.get())
			bp->RemoveAnimationGraphEventSink(&g_airBSink);
		g_abw = {};
		return;
	}
	if (g_now - g_abw.killedAt < kAt[g_abw.next])
		return;
	if (auto bp = g_abw.b.get()) {
		auto* b = bp.get();
		const auto pos = b->GetPosition();
		SKSE::log::info("air dual: B +{:.3f} s after its kill: actor yaw {:.0f} (at the kill {:.0f}) at ({:.0f}, {:.0f}, {:.0f}); {}; dead {} ragdoll {}",
			g_now - g_abw.killedAt, b->GetAngleZ() * 57.2957795f, g_abw.yaw0, pos.x, pos.y, pos.z, AirBBody(b), b->IsDead(), b->IsInRagdollState());
	}
	++g_abw.next;
}

void AirDualRelease(const char* a_why)
{
	auto bp = g_ad.b.get();
	if (auto* b = bp.get()) {
		HoldOffActor(b, a_why);   // 11-19
		if (g_ad.aiOffB && !b->IsDead())
			b->EnableAI(true);
		if (!b->IsDead() && b->IsInKillMove())
			b->GetActorRuntimeData().boolFlags.reset(RE::Actor::BOOL_FLAGS::kIsInKillMove);
	}
	if (g_poseActor.load() && g_poseActor.load() == bp.get())
		PoseStop(a_why);
	if (auto* b = bp.get(); b && !b->IsDead())
		DropMarkers(b);   // alive: its stagger its own again (a corpse keeps it: its ragdoll's pose)
	if (auto ap = g_ad.a.get())
		ap->RemoveAnimationGraphEventSink(&g_dualSinkA);
	if (g_dualVictim.load() && g_dualVictim.load() == bp.get())
		g_dualVictim = nullptr;
	SKSE::log::info("air dual: released ({}) - B {:08X} dead {}", a_why, bp ? bp->GetFormID() : 0, bp && bp->IsDead());
	g_ad = {};
}

// the leap was picked (UpdateAir, main thread): the geometry. A = the one more to the left as the player comes down on them.
// Out: the player's reference spot R and its heading (the hang point is figured off them as for one victim)
bool AirDualArm(RE::PlayerCharacter* pc, RE::Actor* t1, RE::Actor* t2, RE::NiPoint3& a_R, float& a_heading, RE::ActorHandle& a_target)
{
	bool seen = false;
	if (!pc->HasLineOfSight(t2, seen)) {
		SKSE::log::info("air dual: the second one {:08X} is out of sight - one victim", t2->GetFormID());
		return false;
	}
	const auto P = pc->GetPosition(), p1 = t1->GetPosition(), p2 = t2->GetPosition();
	RE::NiPoint3 mid = (p1 + p2) * 0.5f;
	RE::NiPoint3 d{ mid.x - P.x, mid.y - P.y, 0.f };
	if (d.Length() < 1.f)   // right above them: face the way the first one does
		d = { std::sin(t1->GetAngleZ()), std::cos(t1->GetAngleZ()), 0.f };
	const float h = std::atan2(d.x, d.y);
	const RE::NiPoint3 right{ std::cos(h), -std::sin(h), 0.f }, fwd{ std::sin(h), std::cos(h), 0.f };
	RE::Actor* a = (p1 - P).Dot(right) <= (p2 - P).Dot(right) ? t1 : t2;
	RE::Actor* b = a == t1 ? t2 : t1;
	const auto& pin = kAirDualClip.pin;   // A's spot in the clip: x (left, negative), y ahead, z
	g_ad = {};
	g_ad.armed = true;
	g_ad.a = a->GetHandle();
	g_ad.b = b->GetHandle();
	g_ad.heading = h;
	g_ad.R = mid - fwd * pin.y0;   // the two spots straddle the midpoint
	g_ad.R.z = a->GetPositionZ() - pin.z;
	g_ad.spotA = AirDualSpot(g_ad.R, h, pin.x, pin.y0, pin.z);
	g_ad.spotB = AirDualSpot(g_ad.R, h, kAirDualBSpot[0], kAirDualBSpot[1], kAirDualBSpot[2]);
	g_ad.spotB.z = b->GetPositionZ();   // B on its own ground
	g_ad.fromA = a->GetPosition();
	g_ad.fromB = b->GetPosition();
	g_ad.yawA0 = a->GetAngleZ();
	g_ad.yawB0 = b->GetAngleZ();
	for (RE::Actor* v : { a, b }) {   // out of what they were doing: no swing, no spell during the slide
		v->InterruptCast(false);
		const bool reset = v->AsActorState()->GetAttackState() != RE::ATTACK_STATE_ENUM::kNone;
		MarkVictimTouched(v, reset);   // 11-12: slid, maybe reset, B flagged in a killmove - put back in step if the leap gives up (ai_restore.inc)
		if (reset)
			v->NotifyAnimationGraph("IdleForceDefaultState");
	}
	// B never pairs: in a killmove as far as the game goes (its killer the player). Its AI stays on (off, its graph took no events)
	SetInKillMove(b, pc);   // 11-20: the engine's own on 1.5.97, by hand on any other game version (main.cpp)
	// 11-19 neither walks off while they are slid onto their spots (AirDualSlide moves them: not kept in place). A until its killmove is asked
	// for (as one victim's hold), B until its clip is sent
	HoldOn(a, kHoldAir, false, false);
	HoldOn(b, kHoldDualB, false, false);
	if (auto* caster = b->GetMagicCaster(RE::MagicSystem::CastingSource::kInstant); caster && g_airDualBSpell) {
		DropMarkers(b);
		caster->CastSpellImmediate(g_airDualBSpell, true, b, 1.f, false, 0.f, b);
	}
	if (g_cfg.witnessBounty && !IsEnemy(b, pc))
		if ((g_ad.crime = b->GetCrimeFaction()) != nullptr) {
			g_ad.goldBefore = pc->GetCrimeGoldValue(g_ad.crime);
			g_ad.smoked = g_cfg.smokeHidesKill && InSmoke(b, pc);   // 12-08
		}
	a_R = g_ad.R;
	a_heading = h;
	a_target = g_ad.a;
	SKSE::log::info("air dual: A {:08X} '{}' (left, slid {:.0f}), B {:08X} '{}' (right, slid {:.0f}), {:.0f} apart",
		a->GetFormID(), a->GetName(), (g_ad.spotA - g_ad.fromA).Length(), b->GetFormID(), b->GetName(), (g_ad.spotB - g_ad.fromB).Length(),
		std::hypot(p1.x - p2.x, p1.y - p2.y));
	return true;
}

float AirDualAngle(float from, float to, float u)
{
	float d = to - from;
	while (d > 3.14159265f) d -= 6.2831853f;
	while (d < -3.14159265f) d += 6.2831853f;
	return from + d * u;
}

// the player in the air (UpdateAir, eased 0..1): both slid onto their spots, turned away from the player
void AirDualSlide(float e)
{
	if (!g_ad.armed || g_ad.started)
		return;
	auto ap = g_ad.a.get();
	auto bp = g_ad.b.get();
	if (auto* a = ap.get(); a && !a->IsDead()) {
		a->SetPosition(g_ad.fromA + (g_ad.spotA - g_ad.fromA) * e, true);
		FaceYaw(a, AirDualAngle(g_ad.yawA0, g_ad.heading, e));
	}
	if (auto* b = bp.get(); b && !b->IsDead()) {
		b->SetPosition(g_ad.fromB + (g_ad.spotB - g_ad.fromB) * e, true);
		FaceYaw(b, AirDualAngle(g_ad.yawB0, g_ad.heading + kAirDualBSpot[3], e));
	}
}

// A's killmove took (StartKill, main thread): B's pose from the same frame
void AirDualBegin(RE::PlayerCharacter* pc, RE::Actor* a_victim)
{
	if (!g_ad.armed || g_ad.started || g_ad.a.get().get() != a_victim)
		return;
	auto bp = g_ad.b.get();
	auto* b = bp.get();
	if (!b || b->IsDead() || !b->Is3DLoaded()) {
		SKSE::log::info("air dual: B gone / dead by the landing - A alone");
		AirDualRelease("no B");
		return;
	}
	g_ad.started = true;
	g_ad.startAt = g_now;
	b->SetPosition(g_ad.spotB, true);
	FaceYaw(b, g_ad.heading + kAirDualBSpot[3]);
	StripGore(b);
	g_dualSeenA = -1.;
	a_victim->AddAnimationGraphEventSink(&g_dualSinkA);   // A's KillMoveStart = the clip's first frame: B's clip from then (AirDualTick)
	g_dualVictim = b;   // the hit hooks and the kill guard leave it be, both blades out (Wanted)
	SKSE::log::info("air dual: landed - B {:08X} waits for A's KillMoveStart", b->GetFormID());
	(void)pc;
}

void AirDualKillB(RE::PlayerCharacter* pc, RE::Actor* b, const char* a_why)
{
	if (g_ad.killed)
		return;
	g_ad.killed = true;
	const double at = g_ad.staggerAt >= 0. ? g_now - g_ad.staggerAt : -1.;
	g_abw.killedAt = g_now;
	g_abw.next = 0;
	g_abw.yaw0 = b->GetAngleZ() * 57.2957795f;
	SKSE::log::info("air dual: B before its kill: {}", AirBBody(b));
	const bool rag = StaggerVictimDie(pc, b, g_airDualBSpell);
	SKSE::log::info("air dual: B {:08X} killed ({}) at {:.2f} s of its clip - dead {} ragdoll {} (graph Ragdoll taken {})", b->GetFormID(), a_why, at,
		b->IsDead(), b->IsInRagdollState(), rag);
	g_ad.tailAt = g_now + 1.0;
	if (g_ad.crime)
		ReportCrime(pc, b, g_ad.crime, g_ad.goldBefore, true, g_ad.smoked);
}

// every frame (OnFrame, main thread): B's clip started with A's, B held on its spot (only when it has drifted off: moving it every
// frame fights its character controller), killed at kAirDualBStaggerKillAt
void AirDualTick(RE::PlayerCharacter* pc)
{
	AirBWatchTick();
	if (!g_ad.armed)
		return;
	if (!g_ad.started) {
		if (!g_killActive && !g_airBusy)   // the leap or the pending kill gave up
			AirDualRelease("the leap was dropped");
		return;
	}
	auto bp = g_ad.b.get();
	auto* b = bp.get();
	if (!b) {
		AirDualRelease("B gone");
		return;
	}
	if (g_ad.killed && g_ad.tailAt > 0. && g_now >= g_ad.tailAt) {
		g_ad.tailAt = -1.;
		SKSE::log::info("air dual: B {:08X} 1 s after the kill: dead {} ragdoll {} knock {}", b->GetFormID(), b->IsDead(), b->IsInRagdollState(),
			static_cast<int>(b->AsActorState()->GetKnockState()));
	}
	if (g_ad.killed)
		return;
	if (!g_ad.staggerSent) {
		const double sa = g_dualSeenA.load();
		if (sa >= 0. || g_now - g_ad.startAt >= 0.6) {   // A's half has started (or never says so): B's clip now
			b->SetGraphVariableFloat("staggerMagnitude", 0.1f);
			b->SetGraphVariableFloat("staggerDirection", 0.f);
			g_guardPassOwn = true;   // the kill guard drops staggers to victims
			if (auto old = g_abw.b.get())
				old->RemoveAnimationGraphEventSink(&g_airBSink);
			g_abw = {};
			g_abw.b = b->GetHandle();
			g_abw.from = g_now;
			b->AddAnimationGraphEventSink(&g_airBSink);
			HoldOffActor(b, "its clip starts");   // 11-19
			const bool took = b->NotifyAnimationGraph("staggerStart");
			g_guardPassOwn = false;
			g_ad.staggerSent = true;
			g_ad.staggerAt = g_now;
			SKSE::log::info("air dual: B {:08X} staggerStart (its clip) {:.3f} s after the landing (A's KillMoveStart {}) - taken {}", b->GetFormID(),
				g_now - g_ad.startAt, sa >= 0. ? "seen" : "NOT seen", took);
			if (!took)
				AirDualKillB(pc, b, "its graph turned its clip down");
		}
		return;
	}
	const double t = g_now - g_ad.staggerAt;   // B's clip clock
	if (b->IsDead()) {   // someone else got there
		g_ad.killed = true;
		g_ad.tailAt = g_now + 1.0;   // its marker stays (a corpse's ragdoll pose)
		SKSE::log::info("air dual: B {:08X} died at {:.2f} s of its clip (not by us), ragdoll {}", b->GetFormID(), t, b->IsInRagdollState());
		return;
	}
	if (t < kAirDualBStaggerKillAt && (b->GetPosition() - g_ad.spotB).Length() > kPinDrift) {
		b->SetPosition(g_ad.spotB, true);
		FaceYaw(b, g_ad.heading + kAirDualBSpot[3]);
	}
	if (g_now - g_ad.loggedAt >= 0.5) {
		g_ad.loggedAt = g_now;
		SKSE::log::info("air dual: B at {:.2f} s - {:.1f} off its spot, moving {} ragdoll {} AI {} in killmove {}", t, (b->GetPosition() - g_ad.spotB).Length(),
			b->IsMoving(), b->IsInRagdollState(), b->IsAIEnabled(), b->IsInKillMove());
	}
	if (t >= kAirDualBStaggerKillAt)
		AirDualKillB(pc, b, "its clip's kill time");
}

// the kill ended (UpdateKill's end): B dead whatever happened, everything let go
void AirDualEnd(RE::PlayerCharacter* pc)
{
	if (!g_ad.armed)
		return;
	auto bp = g_ad.b.get();
	if (auto* b = bp.get(); b && g_ad.started && !g_ad.killed && !b->IsDead())
		AirDualKillB(pc, b, "still alive at the end");
	AirDualRelease("the kill ended");
}

void AirDualReset()   // a game was loaded (under g_mx)
{
	g_ad = {};
	g_abw = {};   // its sink: the actor is gone with the load
}
