//  * the chain kill: a riposte's kill (or a chained one) ends -> the nearest enemy in reach gets the riposte window at once, fWindow s
//    (fWindowAfterFlick when a knife went at the end of it). LT / RT in it kills it the riposte's way (TryRiposte, chain branch)
//  * the flick: both blades out, hands empty, LT held through a kill: in the clip's last fLead s the right arm flicks a knife (the knife
//    throw clip's second half, the bone overlay) at a humanoid enemy - in a fight first, the farthest first, any side (behind: the
//    skeleton's root turns, not the actor - the victim is placed off the actor's heading). The knife leaves fCurve off the target and
//    curves onto it; it kills whoever humanoid enemy it hits (HitSink, Thrown::sure), or the target anyway when it should have arrived
//    (bGuarantee, not when it stuck in a wall). The camera is held on the target until fCamAfterHit after the hit
// Main thread unless said. Included before OnFrame

constexpr float kDeg = 0.0174532925f;

float WrapPi(float a)
{
	while (a > 3.14159265f)
		a -= 6.2831853f;
	while (a < -3.14159265f)
		a += 6.2831853f;
	return a;
}

float YawTo(const RE::NiPoint3& a_from, const RE::NiPoint3& a_to)
{
	return std::atan2(a_to.x - a_from.x, a_to.y - a_from.y);
}

float Smooth01(float x)
{
	x = std::clamp(x, 0.f, 1.f);
	return x * x * (3.f - 2.f * x);
}

// both blades worn and out, both hands empty (the double kill's test, dual_kill.inc)
bool BothBlades(RE::PlayerCharacter* pc)
{
	bool out;
	{
		std::scoped_lock lk(g_mx);
		out = !g_nodes.out[kL].empty() && !g_nodes.out[kR].empty();
	}
	return out && WearsBracer(pc) && HandEmpty(pc, kL) && HandEmpty(pc, kR);
}

// a straight line clear of statics (people are passed through - DualRay)
bool ClearLine(RE::PlayerCharacter* pc, const RE::NiPoint3& a_from, const RE::NiPoint3& a_to)
{
	auto d = a_to - a_from;
	const float len = d.Length();
	if (len < 30.f)
		return true;
	return DualRay(pc, a_from, d / len, len - 20.f) < 0.f;
}

RE::NiPoint3 PlayerChest(RE::PlayerCharacter* pc)
{
	auto p = pc->GetPosition();
	p.z += 100.f;
	return p;
}

// who either may pick: alive, humanoid, an enemy, not a follower, not in a kill, not this kill's victims
bool ChainFlickCandidate(RE::PlayerCharacter* pc, RE::Actor* a, RE::Actor* a_victim)
{
	if (!a || a == pc || a == a_victim || a->IsDead() || !a->Is3DLoaded() || a->IsInKillMove() || a->IsOnMount() || IsFriend(a))
		return false;
	if (g_kwNPC && !a->HasKeyword(g_kwNPC))
		return false;
	if (g_shot.active && !g_shot.resolved && g_shot.target.get().get() == a)   // a knife is on its way to it
		return false;
	if (a == g_dualVictim.load() || a == g_killVictim.load())
		return false;
	if (g_fall.active && g_fall.target.get().get() == a)
		return false;
	return IsEnemy(a, pc) && !IsSurrendered(a) && !SkipGhost(a);   // 11-15 not one who gave up; 11-30 nor a ghost (bSkipGhosts)
}

// ---- the chain -------------------------------------------------------------------------------------------------------------

RE::Actor* ChainPick(RE::PlayerCharacter* pc, RE::Actor* a_last)
{
	auto* pl = RE::ProcessLists::GetSingleton();
	if (!pl)
		return nullptr;
	const auto pp = pc->GetPosition();
	const float h = pc->GetAngleZ();
	const auto chest = PlayerChest(pc);
	RE::Actor* best = nullptr;
	float      bestScore = 0.f;
	bool       bestFight = false;
	for (auto& hd : pl->highActorHandles) {
		auto ap = hd.get();
		auto* a = ap.get();
		if (!ChainFlickCandidate(pc, a, a_last) || a->IsInRagdollState() || a->AsActorState()->GetSitSleepState() != RE::SIT_SLEEP_STATE::kNormal)
			continue;
		if (g_cfg.essential == 0 && a->IsEssential())
			continue;
		const auto p = a->GetPosition();
		const float d = std::hypot(p.x - pp.x, p.y - pp.y);
		if (d > g_cfg.chainRange || std::abs(p.z - pp.z) > g_cfg.chainMaxHeight)
			continue;
		if (!ClearLine(pc, chest, ChestOf(a)))
			continue;
		const float score = d + g_cfg.chainAngleWeight * std::abs(WrapPi(YawTo(pp, p) - h)) / kDeg;
		const bool  fight = a->IsInCombat();
		if (!best || (fight && !bestFight) || (fight == bestFight && score < bestScore)) {
			best = a;
			bestScore = score;
			bestFight = fight;
		}
	}
	return best;
}

void ChainArm(const KillState& k, RE::Actor* a_victim, bool a_flicked)
{
	if (!g_cfg.chain || !HbUnlocked3() || !g_cfg.riposte || !(k.riposte || k.chain) || FurnitureKill(k.type) || IsAir(k.type)) {
		g_chain.armAt = -1.;
		g_chain.count = 0;
		return;
	}
	const int done = k.chain ? g_chain.count + 1 : 0;   // chained kills so far, this one counted
	if (g_cfg.chainMax > 0 && done >= g_cfg.chainMax) {
		SKSE::log::info("chain: {} chained - iMax {}, no window", done, g_cfg.chainMax);
		g_chain = {};
		return;
	}
	g_chain.count = done;
	g_chain.armAt = g_flick.after && g_flick.state == 1 ? std::max(g_now, g_flick.releaseAt) : g_now;
	g_chain.flicked = a_flicked;
	g_chain.last = a_victim ? a_victim->GetHandle() : RE::ActorHandle{};
	SKSE::log::info("chain: armed after the {} kill ({} chained so far{})", k.chain ? "chained" : "riposte", done, a_flicked ? ", a knife went" : "");
}

void UpdateChain(RE::PlayerCharacter* pc)
{
	if (g_chain.armAt < 0.)
		return;
	if (g_killActive) {   // something else began in between
		g_chain.armAt = -1.;
		return;
	}
	if (g_now < g_chain.armAt + g_cfg.chainDelay)
		return;
	g_chain.armAt = -1.;
	const char* why = nullptr;
	if (pc->IsDead() || pc->IsOnMount() || pc->AsActorState()->GetKnockState() != RE::KNOCK_STATE_ENUM::kNormal || pc->IsInRagdollState())
		why = "the player is down / mounted";
	auto lp = g_chain.last.get();
	RE::Actor* b = why ? nullptr : ChainPick(pc, lp.get());
	if (!b) {
		SKSE::log::info("chain: no window - {}", why ? why : "no enemy within reach");
		g_chain = {};
		return;
	}
	const float len = g_chain.flicked ? g_cfg.chainWindowFlick : g_cfg.chainWindow;
	{
		std::scoped_lock lk(g_mx);
		g_riposte = {};
		g_riposte.target = b->GetHandle();
		g_riposte.from = g_now;
		g_riposte.until = g_now + len;
		g_riposte.shown = false;   // UpdateMarker marks it this frame
		g_riposte.chain = true;
	}
	g_chain.until = g_now + len;
	const auto bp = b->GetPosition(), pp = pc->GetPosition();
	SKSE::log::info("chain: window open on {:08X} '{}' for {:.2f} s ({:.0f} away, {:+.0f} deg off the facing, in combat {})", b->GetFormID(), b->GetName(), len,
		std::hypot(bp.x - pp.x, bp.y - pp.y), WrapPi(YawTo(pp, bp) - pc->GetAngleZ()) / kDeg, b->IsInCombat());
}

// a press the chain window did not take: before it opened (the kill still playing) / after it closed - for the log, to tell the two apart
void ChainPressLog(int s, bool a_early)
{
	if (a_early) {
		bool ours;
		{
			std::scoped_lock lk(g_mx);
			ours = g_kill.active && (g_kill.riposte || g_kill.chain) && g_cfg.chain && HbUnlocked3();
		}
		if (ours)
			SKSE::log::info("chain: {} pressed while the kill still plays - too early, not counted", s == kL ? "LT" : "RT");
		return;
	}
	if (g_chain.until > 0. && g_now > g_chain.until && g_now - g_chain.until < 0.6)
		SKSE::log::info("chain: {} pressed {:.2f} s after the window closed", s == kL ? "LT" : "RT", g_now - g_chain.until);
}

// ---- the flick ---------------------------------------------------------------------------------------------------------------

int KnivesOwned(RE::PlayerCharacter* pc)
{
	auto* m = g_throwMisc[0];
	if (!m)
		return 0;
	auto inv = pc->GetInventoryCounts([m](RE::TESBoundObject& o) { return &o == m; });
	auto it = inv.find(m);
	return it != inv.end() ? it->second : 0;
}

// the skeleton's turn a target needs (rad): none within fArmCone, else round to 30 deg short of it (the throw's aim does the rest)
float FlickTurnFor(RE::PlayerCharacter* pc, RE::Actor* t)
{
	const float off = WrapPi(YawTo(pc->GetPosition(), t->GetPosition()) - pc->GetAngleZ());
	const float cone = g_cfg.flickArmCone * kDeg;
	if (std::abs(off) <= cone)
		return 0.f;
	return off > 0.f ? off - cone : off + cone;
}

RE::Actor* FlickPick(RE::PlayerCharacter* pc, const RE::NiPoint3& a_from, RE::Actor* a_victim)
{
	auto* pl = RE::ProcessLists::GetSingleton();
	if (!pl)
		return nullptr;
	const auto pp = pc->GetPosition();
	const float h = pc->GetAngleZ();
	RE::Actor* best = nullptr;
	float      bestD = 0.f;
	bool       bestFight = false;
	for (auto& hd : pl->highActorHandles) {
		auto ap = hd.get();
		auto* a = ap.get();
		if (!ChainFlickCandidate(pc, a, a_victim))
			continue;
		if (g_cfg.flickEssential == 0 && a->IsEssential())
			continue;
		const auto p = a->GetPosition();
		const float d = std::hypot(p.x - pp.x, p.y - pp.y);
		if (d < g_cfg.flickMinRange || d > g_cfg.flickRange)
			continue;
		if (std::abs(WrapPi(YawTo(pp, p) - h)) > g_cfg.flickCone * kDeg)
			continue;
		if (!ClearLine(pc, a_from, ChestOf(a)))
			continue;
		const bool fight = a->IsInCombat();
		if (!best || (fight && !bestFight) || (fight == bestFight && d > bestD)) {   // in a fight first, the farthest first
			best = a;
			bestD = d;
			bestFight = fight;
		}
	}
	return best;
}

// the trunk's twist, the arm, the grip) or the gun's half kneel (the aim, the shot at kFlickGunSteady, the recoil, the arm down, up off the
// knee) play from the graph, as any animation; the DLL keeps the turn, the knife's launch, the shot, the homing, the camera. The overlays
// leave the 3rd-person body to it while it plays (g_flickAnimOn). Turned down by the graph: the overlays, as before. 1st person: the overlays
constexpr double kFlickAnimLead = 0.07;                      // the marker on this long before the clip is asked for (fLeftKillDelay's 0.06)
constexpr double kFlickAnimLen[3] = { 1.20, 1.20, 2.03 };   // flick_hkx.py's clips (flick_hkx.json)
struct FlickAnimRun
{
	int            kind = -1;   // 0 left knife, 1 right knife, 2 gun
	bool           sneak = false, sent = false, on = false;
	double         castAt = -1., startAt = 1e18, endAt = -1.;
	double         waitFrom = -1.;   // 11-12 the graph still in the kill's pair (bIsSynced) from then: the flick's clock held
	RE::SpellItem* spell = nullptr;
} g_flickAnim;

// slot - "player still paired"). The whole flick (the clip, the turn, the arm, the release, the kneel, the chain window) waits for it, up to
// kFlickAnimSyncWait; then bIsSynced is cleared and the clip asked for anyway
constexpr double kFlickAnimSyncWait = 0.25;
void FlickShift(double d)
{
	auto& f = g_flick;
	f.turnAt += d;
	f.armAt += d;
	f.releaseAt += d;
	if (g_kneelAt.load() >= 0.)
		g_kneelAt = g_kneelAt.load() + d;
	if (g_chain.armAt > g_now)
		g_chain.armAt += d;
	g_flickAnim.startAt += d;
}

bool FlickAnimArmed()
{
	return g_flickAnim.kind >= 0;
}

// 11-12 a cut-short kill's weapons, kept sheathed for the clip (main.cpp, the kill's end): drawn now - not while a kill has the player (its end does it)
void FlickRedrawNow(RE::PlayerCharacter* pc, const char* why)
{
	if (!pc || g_killActive || !g_flickRedraw.exchange(false))
		return;
	pc->DrawWeaponMagicHands(true);
	SKSE::log::info("flick clip: the weapons drawn again ({})", why);
}

bool FlickAnimWanted()
{
	auto* cam = RE::PlayerCamera::GetSingleton();
	return g_cfg.flickAnim && cam && !cam->IsInFirstPerson();
}

void FlickAnimDispel(RE::PlayerCharacter* pc, RE::SpellItem* a_spell)
{
	auto* mt = pc && a_spell ? pc->AsMagicTarget() : nullptr;
	auto* list = mt ? mt->GetActiveEffectList() : nullptr;
	if (!list)
		return;
	std::vector<RE::ActiveEffect*> hit;
	for (auto* e : *list)
		if (e && e->spell == a_spell)
			hit.push_back(e);
	for (auto* e : hit)
		e->Dispel(true);
}

// the marker now; the clip at g_flickAnim.startAt (FlickTry sets it). False: no clip (the overlays)
bool FlickAnimArm(RE::PlayerCharacter* pc, int a_kind)
{
	const bool sneak = pc->IsSneaking();
	auto*      sp = g_flickAnimSpell[a_kind + (sneak ? 3 : 0)];
	auto*      caster = pc->GetMagicCaster(RE::MagicSystem::CastingSource::kInstant);
	if (!sp || !caster) {
		SKSE::log::info("flick clip: no marker spell (an old ESP?) - the overlays");
		return false;
	}
	if (g_flickAnim.kind >= 0)
		FlickAnimDispel(pc, g_flickAnim.spell);
	DropMarkers(pc);
	caster->CastSpellImmediate(sp, true, pc, 1.f, false, 0.f, pc);
	g_flickAnim = {};
	g_flickAnim.kind = a_kind;
	g_flickAnim.sneak = sneak;
	g_flickAnim.spell = sp;
	g_flickAnim.castAt = g_now;
	g_flickAnimOn = false;
	return true;
}

// a kill starts / the flick is over: the clip let go (staggerStop if it is still playing), the marker off
void FlickAnimStop(RE::PlayerCharacter* pc, const char* why)
{
	auto& a = g_flickAnim;
	if (a.kind < 0 || !pc)
		return;
	const bool playing = a.on && g_now < a.endAt;
	if (playing) {
		g_guardPassOwn = true;
		pc->NotifyAnimationGraph("staggerStop");
		g_guardPassOwn = false;
		g_flickAnimStopAt = g_now;
	}
	FlickAnimDispel(pc, a.spell);
	SKSE::log::info("flick clip: {} - {}{}", a.kind == 2 ? "gun" : a.kind == 0 ? "left knife" : "right knife", why,
		playing ? fmt::format(" (stopped {:.2f} s in)", g_now - (a.endAt - kFlickAnimLen[a.kind])) : std::string(a.sent ? "" : " (not started)"));
	a = {};
	g_flickAnimOn = false;
	FlickRedrawNow(pc, why);
}

void UpdateFlickAnim(RE::PlayerCharacter* pc)
{
	auto& a = g_flickAnim;
	if (a.kind < 0)
		return;
	if (!a.sent && g_now >= a.startAt) {
		bool synced = false;
		pc->GetGraphVariableBool("bIsSynced", synced);
		if (synced) {
			if (a.waitFrom < 0.)
				a.waitFrom = g_now;
			if (g_now - a.waitFrom < kFlickAnimSyncWait) {
				FlickShift(g_now - a.startAt + 0.001);   // next frame again, everything with it
				return;
			}
			pc->SetGraphVariableBool("bIsSynced", false);
		}
		const double waited = a.waitFrom >= 0. ? g_now - a.waitFrom : 0.;
		a.sent = true;
		pc->SetGraphVariableFloat("staggerMagnitude", 0.1f);   // one fixed branch (all 25 of its clips are ours anyway)
		pc->SetGraphVariableFloat("staggerDirection", 0.f);
		g_guardPassOwn = true;
		const bool took = pc->NotifyAnimationGraph("staggerStart");
		g_guardPassOwn = false;
		if (waited > 0.)
			SKSE::log::info("flick clip: the player's graph was still in the kill's pair - waited {:.2f} s{}", waited,
				synced ? ", then bIsSynced cleared" : ", it left by itself");
		const char* what = a.kind == 2 ? "gun" : a.kind == 0 ? "left knife" : "right knife";
		if (!took) {   // 11-12 with where the graph was (the first build: the cut-short kill's weapon draw every time)
			SKSE::log::info("flick clip: {}{} - the graph turned staggerStart down ({:.2f} s after the marker): the overlays | in: {} [{}]", what, a.sneak ? " (sneaking)" : "",
				g_now - a.castAt, KillProbe::States(pc), KillProbe::Vars(pc));
			FlickAnimDispel(pc, a.spell);
			a = {};
			FlickRedrawNow(pc, "the clip turned down");
			return;
		}
		a.on = true;
		a.endAt = g_now + kFlickAnimLen[a.kind];
		g_flickAnimOn = true;
		SKSE::log::info("flick clip: {}{} playing ({:.2f} s, the marker on {:.2f} s before)", what, a.sneak ? " (sneaking)" : "", kFlickAnimLen[a.kind],
			g_now - a.castAt);
		return;
	}
	if (a.on && g_now >= a.endAt + 0.1)
		FlickAnimStop(pc, "its clip is over");
	else if (!a.sent && g_now - a.castAt > 3.)
		FlickAnimStop(pc, "never asked for");
}

// toggle is on" - with a gamepad the toggle is never asked, the stick's tilt times the RUN speed is the speed (id 40937 +0x272; 41085 +0x11E the
// same). So the two calls are hooked (SE, checked to be that call): while g_aimWalkOn they answer "walking" - the stick's tilt times the walk speed,
// a full stick a walk, keyboard or pad. Not hooked (AE): the run toggle held off, as before (the keyboard only)
std::atomic<bool> g_aimWalkOn{ false };
bool              g_aimWalkHooked = false;

void UpdateAimWalk(RE::PlayerCharacter* pc)
{
	static bool forced = false, was = false;
	bool        want = false;
	if (g_cfg.aimWalk) {
		std::scoped_lock lk(g_mx);
		want = (g_throw.clip >= 0 && !g_throw.flick) || ((g_gun.state == 1 || g_gun.state == 2) && !g_gun.flick);
	}
	auto* ctl = RE::PlayerControls::GetSingleton();
	if (!ctl || !pc)
		return;
	if (want != g_aimWalkOn.load())
		HB_DEBUG("aim walk: {} ({})", want ? "on" : "off", g_aimWalkHooked ? "the run query hooked" : fmt::format("run toggle, was {}", was));
	g_aimWalkOn = want;
	if (g_aimWalkHooked)
		return;
	if (want) {
		if (!forced) {
			forced = true;
			was = ctl->data.running;
		}
		ctl->data.running = false;
	} else if (forced) {
		forced = false;
		ctl->data.running = was;
	}
}

void FlickNone(const char* why)
{
	g_flick.state = 3;
	SKSE::log::info("flick: none this kill - {}", why);
}

// a kill starts (StartKill): its own flick from scratch; the camera off the last knife's target (a chained kill now has the player)
//  1. the lock read the LAST flick's shot (g_shot outlives it: active, resolved, its target long dead) - let go in the frame it was taken
//     ("after the hit / the miss"), and the launch's own switch-on kept that stale g_flickCamDeadAt ("it is dead" 0.27 s before the hit).
//     Now a shot counts only if released since this lock began, and the dead time belongs to the actor it was taken for.
//  2. TDM locked on someone else: "left to it" - its camera stayed there. Now TDM's lock itself is moved onto the second one for the flick
//     (TDM's camera turns there, its target marker with it - no two hands on the camera) and back onto the one it held once the flick is
//     over (still alive). TDM's API has no "set target": DirectionalMovementHandler::SetTarget (RVA 0x30570) and its GetSingleton (0x2ccd0)
//     in the TrueDirectionalMovement.dll in use (2.2.7 Patch, read off it 11-14; 2.3.1 Patch 12-07) - called only if both still start with the bytes read then;
//     otherwise our own camera, as with no TDM lock
namespace TdmLock
{
	using GetSingleton_t = void* (*)();
	using SetTarget_t = void (*)(void*, std::uint32_t);
	inline GetSingleton_t g_get = nullptr;
	inline SetTarget_t    g_set = nullptr;
	inline bool Ready()
	{
		static const bool ok = [] {
			auto* mod = reinterpret_cast<const std::uint8_t*>(GetModuleHandleA("TrueDirectionalMovement.dll"));
			// 12-07: the 2.3.1 Patch as well (same handler layout, _target +0x200; read off its PDB)
			struct Build
			{
				const char*  name;
				std::size_t  get, set;
				std::uint8_t getBytes[16], setBytes[16];
			};
			static constexpr Build kBuilds[] = {
				{ "2.2.7 Patch", 0x2ccd0, 0x30570,
					{ 0x40, 0x53, 0x48, 0x83, 0xec, 0x20, 0x8b, 0x0d, 0x3c, 0x5d, 0x0c, 0x00, 0x65, 0x48, 0x8b, 0x04 },
					{ 0x48, 0x89, 0x5c, 0x24, 0x18, 0x48, 0x89, 0x74, 0x24, 0x20, 0x89, 0x54, 0x24, 0x10, 0x55, 0x57 } },
				{ "2.3.1 Patch", 0x288c0, 0x2c4a0,
					{ 0x40, 0x53, 0x48, 0x83, 0xec, 0x20, 0x8b, 0x0d, 0x9c, 0xd5, 0x0b, 0x00, 0x65, 0x48, 0x8b, 0x04 },
					{ 0x48, 0x89, 0x5c, 0x24, 0x18, 0x48, 0x89, 0x74, 0x24, 0x20, 0x89, 0x54, 0x24, 0x10, 0x55, 0x57 } },
			};
			const Build* found = nullptr;
			if (mod) {
				const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(mod + reinterpret_cast<const IMAGE_DOS_HEADER*>(mod)->e_lfanew);
				const std::size_t size = nt->OptionalHeader.SizeOfImage;
				for (auto& b : kBuilds) {
					if (b.get + 16 <= size && b.set + 16 <= size && std::memcmp(mod + b.get, b.getBytes, 16) == 0 &&
						std::memcmp(mod + b.set, b.setBytes, 16) == 0) {
						found = &b;
						break;
					}
				}
			}
			const bool match = found != nullptr;
			if (match) {
				g_get = reinterpret_cast<GetSingleton_t>(const_cast<std::uint8_t*>(mod + found->get));
				g_set = reinterpret_cast<SetTarget_t>(const_cast<std::uint8_t*>(mod + found->set));
				SKSE::log::info("flick cam: TDM's SetTarget found ({}) - its lock can be moved onto the flick's target", found->name);
			} else {
				SKSE::log::info("flick cam: TDM's SetTarget {}", mod ? "not where it was read (another TDM build) - our own camera instead" : "- no TDM");
			}
			return match;
		}();
		return ok;
	}
	inline bool Set(RE::ActorHandle a_h)
	{
		if (!Ready())
			return false;
		void* h = g_get();
		if (!h)
			return false;
		g_set(h, a_h.native_handle());
		return true;
	}
}

double          g_flickCamFrom = -1., g_flickCamDeadAt = -1.;
RE::Actor*      g_flickCamDeadFor = nullptr;   // the actor g_flickCamDeadAt was taken for
bool            g_flickCamTdm = false;         // TDM's lock moved onto the flick's target (TDM's camera is on it, not ours)
RE::ActorHandle g_flickCamTdmPrev;             // ... and who it held before

void FlickCamRelease(const char* why, bool a_restore = true)
{
	if (!g_flickCamOn.exchange(false))
		return;
	std::string back;
	if (g_flickCamTdm) {
		g_flickCamTdm = false;
		auto pp = g_flickCamTdmPrev.get();
		if (a_restore && pp && !pp->IsDead() && TdmLock::Set(g_flickCamTdmPrev))
			back = fmt::format(", TDM's lock back on {:08X}", pp->GetFormID());
		else
			back = a_restore ? ", TDM's lock left where it is (the one it held is gone)" : ", TDM's lock left where it is";
		g_flickCamTdmPrev = {};
	}
	SKSE::log::info("flick cam: let go - {}{}", why, back);
}

void FlickOnKillStart()
{
	if (g_kneelAt.load() >= 0. && g_kneelRiseAt.load() < 0.)
		g_kneelRiseAt = g_now - kKneelUpLag;   // a chained kill straight from the kneel: up at once (the killmove has the body)
	g_flick = {};
	g_flick.key = g_pressKey.load();
	if (g_flick.key == kR && g_rtRaw)
		g_rtHoldEat = true;
	g_flickYaw = 0.f;
	FlickCamRelease("a kill starts");
	FlickAnimStop(RE::PlayerCharacter::GetSingleton(), "a kill starts");
}

void FlickReset()
{
	g_flickAnim = {};
	g_flickAnimOn = false;
	g_flickRedraw = false;
	g_flickGunOn = false;
	g_kneelAt = -1.;
	g_kneelRiseAt = -1.;
	g_flick = {};
	g_shot = {};
	g_chain = {};
	g_flickYaw = 0.f;
	g_flickCamOn = false;
	g_flickCamTdm = false;
	g_flickCamTdmPrev = {};
	g_flickCamDeadFor = nullptr;
}

// the kill ends (UpdateKill, the victim no longer held): the skeleton's turn becomes the actor's heading in the same frame. True = a knife went
// a kill the flick does not follow (nullptr = it may)
const char* FlickKindBad(const KillState& k)
{
	if (k.weapon || k.ownIdle || ClipLength(k) > 20.f)
		return "a weapon's own killmove";
	if (!(k.type == kBack || k.type == kFront || g_cfg.flickSpecial))
		return "an air / bed / seated kill";
	return nullptr;
}
bool FlickTry(RE::PlayerCharacter* pc, const KillState& k, float a_rem, bool a_after);
void UpdateFlick(RE::PlayerCharacter* pc, float delta);

bool FlickKillEnd(RE::PlayerCharacter* pc)
{
	if (g_cfg.flick && HbUnlocked3() && g_cfg.flickTiming == 1 && g_flick.state == 0) {
		KillState k;
		{
			std::scoped_lock lk(g_mx);
			k = g_kill;
		}
		if (const char* bad = FlickKindBad(k))
			FlickNone(bad);
		else if (FlickTry(pc, k, 99.f, true))
			UpdateFlick(pc, 0.f);
	}
	const float y = g_flickYaw.exchange(0.f);
	if (std::abs(y) > 0.001f) {
		pc->SetHeading(pc->GetAngleZ() + y);
		auto* cam = RE::PlayerCamera::GetSingleton();
		auto* st = cam ? cam->currentState.get() : nullptr;
		bool  comp = false;
		if (st && st->id == RE::CameraState::kThirdPerson)
			if (auto* tps = skyrim_cast<RE::ThirdPersonState*>(st); tps && tps->freeRotationEnabled) {
				tps->freeRotation.x -= y;   // the view stays where it looks (as the throw's turn does)
				comp = true;
			}
		SKSE::log::info("flick: the kill ended - the root's turn {:+.0f} deg handed to the heading{}", y / kDeg, comp ? " (free camera kept)" : "");
	}
	if (g_flick.state == 1 && !g_flick.armStarted && !g_flick.after)
		g_flick.state = 3;
	return g_flick.released || (g_flick.after && g_flick.state == 1);
}

// with the left hand, an RT kill with the right, not the other one
int FlickClip(const KillState& k)
{
	return k.side == kL ? kClipFlickL : kClipFlickR;
}
bool  FlickBackhand(int a_clip) { return a_clip == kClipFlickL || a_clip == kClipFlickR; }
float FlickClipStart(int a_clip) { return FlickBackhand(a_clip) ? 0.f : g_cfg.flickStartT; }
float FlickClipSpeed(int a_clip) { return FlickBackhand(a_clip) ? g_cfg.flickSpeedL : g_cfg.flickSpeed; }
// real s from the arm's start to the knife leaving the hand
float FlickArmTime(int a_clip)
{
	return std::max(0.f, ThrowClipOf(a_clip).release - FlickClipStart(a_clip)) / FlickClipSpeed(a_clip);
}

// the arm, fading in (under g_mx)
void FlickStartArm(int a_clip)
{
	DropThrowItem();
	g_throw = {};
	g_throw.clip = a_clip;
	g_throw.item = 0;
	g_throw.t = FlickClipStart(a_clip);
	g_throw.speed = FlickClipSpeed(a_clip);
	g_throw.thrown = true;   // no wind-up: straight on to the release
	g_throw.charge = 1.f;
	g_throw.flick = true;
	g_throw.in = 0.f;
}

// the decision: wanted (LT held, or RT when RT started the kill), possible (both blades, knives), someone to throw at. a_after: the kill has
// just ended (iTiming 1) - the actor turns, not the skeleton. True = going
// the knife / the shot missed: our own, the camera alone turned (not the body). 11-14: TDM locked on someone else - TDM's lock moved onto it
// (TdmLock above); TDM already on it - left to it. Called at the pick and again at the release (a lock let go meanwhile taken again)
void FlickCamLock(const char* why, RE::ActorHandle a_target)
{
	if (g_cfg.flickCamAfterHit <= 0.f || g_flickCamOn)
		return;
	auto tp = a_target.get();
	auto* t = tp.get();
	if (!t)
		return;
	if (auto* locked = TdmLockedTarget()) {
		if (locked == t) {
			SKSE::log::info("flick cam: TDM already locked on {:08X} - left to it", t->GetFormID());
			return;
		}
		if (TdmLock::Set(a_target)) {
			g_flickCamTdm = true;
			g_flickCamTdmPrev = locked->GetHandle();
			SKSE::log::info("flick cam: TDM's lock moved from {:08X} onto {:08X} ({})", locked->GetFormID(), t->GetFormID(), why);
		} else
			SKSE::log::info("flick cam: TDM locked on {:08X}, its lock cannot be moved - our own camera on {:08X} ({})", locked->GetFormID(), t->GetFormID(), why);
	} else
		SKSE::log::info("flick cam: locked on {:08X} ({})", t->GetFormID(), why);
	g_flickCamOn = true;
	g_flickCamFrom = g_now;
	g_flickCamDeadAt = -1.;
	g_flickCamDeadFor = nullptr;
}

bool FlickTry(RE::PlayerCharacter* pc, const KillState& k, float a_rem, bool a_after)
{
	auto& f = g_flick;
	auto vp = k.target.get();
	auto* victim = vp.get();
	const bool quick = k.kit >= 0 && k.kit < kKitCount && KitOf(k.kit).slot == 1;
	const auto keyDown = [](bool raw, double upAt) { return raw || g_now - upAt < g_cfg.triggerDebounce; };
	const bool ltDown = keyDown(g_ltRaw, g_ltUpAt.load());
	const bool rtDown = f.key == kR && keyDown(g_rtRaw, g_rtUpAt.load());
	const int   clip = FlickClip(k);
	const float armTime = FlickArmTime(clip);
	const double ltHeld = ltDown ? g_now - g_ltDownAt.load() : -1.;
	const double rtHeld = rtDown ? g_now - g_rtDownAt.load() : -1.;
	const bool   down = ltDown || rtDown;
	const bool   byRT = rtHeld > ltHeld;
	const double held = std::max(ltHeld, rtHeld);
	const char*  keyName = byRT ? "RT" : "LT";
	const char*  why = nullptr;
	if (!down)
		why = "LT / RT not held";
	else if (held < g_cfg.flickHoldMin)
		why = byRT ? "RT held too briefly" : "LT held too briefly";
	else if (!BothBlades(pc))
		why = "not both blades out / a hand not empty";
	else if (!a_after && a_rem < 0.25f)
		why = "too little of the clip left";
	// 11-11 the gun branch (once the kill is over): the hidden gun on the left wrist - a bullet and a knife both: fGunChance of the gun; only one of them: that one
	const bool haveKnife = g_cfg.throwFree || KnivesOwned(pc) > 0;
	bool gunFree;
	{
		std::scoped_lock lk(g_mx);
		gunFree = g_gun.state == 0 && g_throw.clip < 0;
	}
	const bool haveBullet = a_after && g_cfg.gunEnable && gunFree && (g_cfg.throwFree || GunOwned(pc, -1) > 0);
	if (!why && !haveKnife && !haveBullet)
		why = a_after ? "no knives, no bullets" : "no knives";
	static std::mt19937 rng{ std::random_device{}() };
	const bool useGun = !why && haveBullet && (!haveKnife || std::uniform_real_distribution<float>(0.f, 1.f)(rng) < g_cfg.flickGunChance);
	if (why) {
		if (down)
			FlickNone(held >= 0. ? fmt::format("{} ({:.2f} s)", why, held).c_str() : why);
		else
			f.state = 3;   // not asked for: quietly
		return false;
	}
	auto* t = FlickPick(pc, PlayerChest(pc), victim);
	if (!t) {
		FlickNone("nobody to throw at");
		return false;
	}
	f.state = 1;
	f.clip = clip;
	f.after = a_after;
	f.heading0 = pc->GetAngleZ();
	f.target = t->GetHandle();
	if (useGun) {   // round to face it all the way (the gun arm aims ahead), down onto one knee as the arm comes up, the shot once round
		f.gun = true;
		f.armStarted = true;
		f.turn = WrapPi(YawTo(pc->GetPosition(), t->GetPosition()) - pc->GetAngleZ());
		f.turnDur = std::abs(f.turn) / (g_cfg.flickTurnSpeed * kDeg);
		// 11-12 the clip: the shot at its fixed moment (kFlickGunSteady from its start) - the turn made to fit before it
		const bool   anim = FlickAnimWanted() && FlickAnimArm(pc, 2);
		const double lead = anim ? kFlickAnimLead : 0.;
		if (anim)
			f.turnDur = std::min<decltype(f.turnDur)>(f.turnDur, static_cast<decltype(f.turnDur)>(kFlickGunSteady - 0.15));
		f.turnAt = g_now + lead;
		f.releaseAt = anim ? g_now + lead + kFlickGunSteady : g_now + std::max<double>(f.turnDur + 0.15, kFlickGunSteady);   // round, the arm up, steady - then the shot
		g_kneelAt = g_now + lead;
		if (anim)
			g_flickAnim.startAt = g_now + lead;
		g_kneelRiseAt = -1.;
		g_flickGunOn = true;
		{
			std::scoped_lock lk(g_mx);
			g_gun = {};
			g_gun.state = 1;
			g_gun.item = -1;
			g_gun.flick = true;
			g_gun.target = t->GetHandle();
			g_gun.lock = 1.f;
		}
		FlickCamLock("the gun's target picked", t->GetHandle());
		const auto tp = t->GetPosition(), pp = pc->GetPosition();
		SKSE::log::info("flick gun: at {:08X} '{}' {:.0f} away, turn {:+.0f} over {:.2f} s, the shot in about {:.2f} s (knives {}, bullets {}), {} held {:.2f} s",
			t->GetFormID(), t->GetName(), std::hypot(tp.x - pp.x, tp.y - pp.y), f.turn / kDeg, f.turnDur, f.releaseAt - g_now, haveKnife, haveBullet, keyName, held);
		return true;
	}
	f.turn = FlickTurnFor(pc, t);
	f.turnDur = std::abs(f.turn) / (g_cfg.flickTurnSpeed * kDeg);
	// 11-12 the clip (3rd person, the kill over): the marker on now, everything kFlickAnimLead later; the clip runs at its own speed (1)
	const bool   anim = a_after && FlickAnimWanted() && FlickAnimArm(pc, clip == kClipFlickL ? 0 : 1);
	const double lead = anim ? kFlickAnimLead : 0.;
	const float  armT = anim ? ThrowClipOf(clip).release : armTime;
	const double total = std::max<double>(armT, f.turnDur);
	f.turnAt = g_now + lead + (total - f.turnDur);
	f.armAt = g_now + lead + (total - armT);
	f.releaseAt = g_now + lead + total;
	if (anim)
		g_flickAnim.startAt = f.armAt;   // the clip and the DLL's arm clock start together
	if (!a_after) {
		std::scoped_lock lk(g_mx);
		g_kill.retracted = true;   // the blades in: the hand takes a knife
		if (quick)
			g_kill.flickSlow = true;   // the quick set's tail at kFlickQuickTail: room for the arm
	}
	FlickCamLock("the knife's target picked", t->GetHandle());
	const auto tp = t->GetPosition(), pp = pc->GetPosition();
	SKSE::log::info("flick: at {:08X} '{}' {:.0f} away, {:+.0f} deg off the facing (turn {:+.0f} over {:.2f} s), in combat {}, {}, {} held {:.2f} s",
		t->GetFormID(), t->GetName(), std::hypot(tp.x - pp.x, tp.y - pp.y), WrapPi(YawTo(pp, tp) - pc->GetAngleZ()) / kDeg, f.turn / kDeg, f.turnDur,
		t->IsInCombat(), a_after ? std::string("the kill over") : fmt::format("{:.2f} s of the clip left{}", a_rem, quick ? " (quick set, its tail slowed)" : ""),
		keyName, held);
	return true;
}

void UpdateFlick(RE::PlayerCharacter* pc, float delta)
{
	(void)delta;
	auto& f = g_flick;
	if (!g_cfg.flick || !HbUnlocked3() || f.state >= 2)
		return;
	if (f.state == 1) {   // turning, the arm on its way (in the kill's tail, or after it with iTiming 1)
		if (!f.after && !g_killActive)
			return;   // (FlickKillEnd has handed the turn over)
		const float u = f.turnDur > 0. ? static_cast<float>((g_now - f.turnAt) / f.turnDur) : 1.f;   // (Smooth01 clamps: 0 before turnAt)
		if (f.after) {
			// the turn was done - against the flick camera (it turns the body onto where it looks) and the player's own look. Now: written
			// till the turn is done, and a free 3rd-person camera kept where it looks (the body turns under it)
			if (!f.turnDone) {
				const float h = f.heading0 + f.turn * Smooth01(u);
				const float dh = WrapPi(h - pc->GetAngleZ());
				pc->SetHeading(h);
				auto* cam = RE::PlayerCamera::GetSingleton();
				auto* st = cam ? cam->currentState.get() : nullptr;
				if (st && st->id == RE::CameraState::kThirdPerson)
					if (auto* tps = skyrim_cast<RE::ThirdPersonState*>(st); tps && tps->freeRotationEnabled)
						tps->freeRotation.x -= dh;
				f.turnDone = u >= 1.f;
			}
		} else
			g_flickYaw = f.turn * Smooth01(u);
		if (f.gun) {
			bool gone;
			{
				std::scoped_lock lk(g_mx);
				gone = !g_gun.flick;
			}
			if (gone && !f.released) {
				f.state = 3;
				SKSE::log::info("flick gun: called off before the shot");
			}
			return;
		}
		if (!f.armStarted && g_now >= f.armAt) {
			std::scoped_lock lk(g_mx);
			if (g_throw.clip >= 0 && !g_throw.flick) {
				f.state = 3;
				SKSE::log::info("flick: the arm got busy - none");
				return;
			}
			FlickStartArm(f.clip);
			f.armStarted = true;
			SKSE::log::info("flick: {} from {:.2f} at x{:.1f}, the knife out in {:.2f} s{}",
				f.clip == kClipFlickL ? "the left backhand" : f.clip == kClipFlickR ? "the right backhand" : "the right overhead",
				FlickClipStart(f.clip), FlickClipSpeed(f.clip), FlickArmTime(f.clip), f.after ? " (the kill over)" : "");
		}
		// the diagnostic: does the root's turn hold (written after the graph - is it written over before the frame is drawn)
		if (!f.after && std::abs(f.turn) > 0.01f && g_now >= f.nextDiag) {
			f.nextDiag = g_now + 0.1;
			std::scoped_lock lk(g_mx);
			if (auto* root = g_nodes.npcRoot.get()) {
				const auto& m = root->world.rotate;
				const float bodyYaw = std::atan2(m.entry[0][1], m.entry[1][1]);
				SKSE::log::info("flick diag: root faces {:+.0f} deg off the heading, wanted {:+.0f}", WrapPi(bodyYaw - pc->GetAngleZ()) / kDeg,
					g_flickYaw.load() / kDeg);
			}
		}
		return;
	}
	if (!g_killActive || g_cfg.flickTiming == 1)   // iTiming 1: decided as the kill ends (FlickKillEnd)
		return;
	KillState k;
	{
		std::scoped_lock lk(g_mx);
		k = g_kill;
	}
	if (!k.active)
		return;
	// waiting
	const char* bad = FlickKindBad(k);
	if (bad) {
		FlickNone(bad);
		return;
	}
	if (k.animT < ClipRetract(k))
		return;
	auto vp = k.target.get();
	auto* victim = vp.get();
	const float len = ClipLength(k);
	const bool  quick = k.kit >= 0 && k.kit < kKitCount && KitOf(k.kit).slot == 1;
	float       rem;
	if (quick)   // as it would go with a knife: the tail at kFlickQuickTail (set once it is decided)
		rem = static_cast<float>(std::max(0., kQuickStoodAt - k.animT) + (len - std::max(k.animT, kQuickStoodAt)) / kFlickQuickTail);
	else
		rem = static_cast<float>((len - k.animT) / std::max(0.05f, g_killSpeed.load()));
	const bool held = g_ltRaw || (f.key == kR && g_rtRaw);
	if (held && g_now >= f.nextPick && rem <= g_cfg.flickLead + 0.6f) {   // picked ahead: how far round it stands says how much sooner to start
		f.nextPick = g_now + 0.1;
		auto* t = FlickPick(pc, PlayerChest(pc), victim);
		f.pre = t ? t->GetHandle() : RE::ActorHandle{};
		f.preTurn = t ? FlickTurnFor(pc, t) : 0.f;
	}
	const float armTime = FlickArmTime(FlickClip(k));
	const float turnDur = std::abs(f.preTurn) / (g_cfg.flickTurnSpeed * kDeg);
	if (rem > g_cfg.flickLead + std::max(armTime, turnDur))
		return;
	if (FlickTry(pc, k, rem, false))
		UpdateFlick(pc, 0.f);
}

// PoseFingers (under g_mx, after the graph wrote the bones): the 3rd-person skeleton turned about its root by g_flickYaw. The graph writes the
// root each frame - if it does not, the last pose it wrote is kept as the base (no turning on and on), and put back once the turn is over
void FlickRootPose()
{
	static RE::NiMatrix3 base, lastOut;
	static RE::NiPoint3  baseT, lastOutT;
	static bool          have = false;
	static RE::NiAVObject* lastRoot = nullptr;
	auto* root = g_nodes.npcRoot.get();
	if (!root) {
		have = false;
		return;
	}
	if (root != lastRoot) {
		have = false;
		lastRoot = root;
	}
	const auto same = [](const RE::NiMatrix3& a, const RE::NiMatrix3& b) { return std::memcmp(&a, &b, sizeof(a)) == 0; };
	const float y = g_flickYaw.load();
	if (std::abs(y) < 0.0005f) {
		if (have) {
			if (same(root->local.rotate, lastOut)) {   // not written by the graph since: back to its own
				root->local.rotate = base;
				root->local.translate = baseT;
				RE::NiUpdateData ud{};
				smpg::PoseUpdate(root);
			}
			have = false;
		}
		return;
	}
	if (!have || !same(root->local.rotate, lastOut)) {
		base = root->local.rotate;
		baseT = root->local.translate;
	}
	const float c = std::cos(y), s = std::sin(y);
	RE::NiMatrix3 rz;
	rz.entry[0][0] = c;
	rz.entry[0][1] = s;
	rz.entry[0][2] = 0.f;
	rz.entry[1][0] = -s;
	rz.entry[1][1] = c;
	rz.entry[1][2] = 0.f;
	rz.entry[2][0] = 0.f;
	rz.entry[2][1] = 0.f;
	rz.entry[2][2] = 1.f;
	root->local.rotate = rz * base;
	root->local.translate = rz * baseT;
	lastOut = root->local.rotate;
	have = true;
	RE::NiUpdateData ud{};
	smpg::PoseUpdate(root);
}

// while the arm goes. On top of whatever stance the graph has: the hips down (COM), the back bent forward about the body's own left-right axis,
// each leg solved back onto where its foot was (two bones, the knee bending forward), the foot's own turn kept. 3rd-person skeleton only
float FlickBodyWeight()
{
	if (g_throw.clip != kClipFlickL && g_throw.clip != kClipFlickR)
		return 0.f;
	const float t = g_throw.t;
	float w = Smooth01((t - 0.05f) / 0.45f) * (1.f - Smooth01((t - 0.84f) / 0.32f));   // down by the wind-up, held through the throw and the hold, up after (11-11: the 1.2 s clip)
	if (g_throw.quit >= 0.f)
		w *= 1.f - Smooth01(g_throw.quit / kThrowQuit);
	return w;
}

void RotateWorld(RE::NiAVObject* o, const RE::NiPoint3& a_axis, float a_angle)
{
	if (!o || !o->parent || std::abs(a_angle) < 1e-5f)
		return;
	const auto& P = o->parent->world.rotate;
	o->local.rotate = P.Transpose() * GunAxisAngle(a_axis, a_angle) * P * o->local.rotate;
	RE::NiUpdateData ud{};
	smpg::PoseUpdate(o);
}

float FlickKneelWeight();
void  FlickKneelPose(float w, RE::NiAVObject* com, RE::NiAVObject* root);

void FlickBodyPose()
{
	static RE::NiPoint3 lastCom{ 1e9f, 0.f, 0.f };
	auto* com = g_nodes.bodyCom.get();
	auto* root = g_nodes.npcRoot.get();
	const float w = FlickBodyWeight();
	const float kw = FlickKneelWeight();
	if (g_flickAnimOn)
		return;   // 11-12 the flick's clip has the body
	if (!com || !root || !com->parent)
		return;
	if (kw >= 0.001f) {   // the gun branch's half kneel
		if (std::memcmp(&com->local.translate, &lastCom, sizeof(lastCom)) == 0)
			return;
		FlickKneelPose(kw, com, root);
		lastCom = com->local.translate;
		return;
	}
	if (w < 0.001f || (g_cfg.flickCrouch <= 0.f && g_cfg.flickLean <= 0.f))
		return;
	if (std::memcmp(&com->local.translate, &lastCom, sizeof(lastCom)) == 0)
		return;   // already done since the graph last wrote the bones (called twice in a frame)
	// the body's own axes (the root's turn included)
	RE::NiPoint3 f{ root->world.rotate.entry[0][1], root->world.rotate.entry[1][1], 0.f };
	const float fl = f.Length();
	if (fl < 0.1f)
		return;
	f = f / fl;
	const RE::NiPoint3 r{ f.y, -f.x, 0.f };   // right
	// the feet as the graph has them
	RE::NiPoint3   footAt[2];
	RE::NiMatrix3  footRot[2];
	bool           legOK[2];
	for (int s = 0; s < 2; ++s) {
		auto* ft = g_nodes.bodyLeg[s][2].get();
		legOK[s] = g_nodes.bodyLeg[s][0] && g_nodes.bodyLeg[s][1] && ft;
		if (legOK[s]) {
			footAt[s] = ft->world.translate;
			footRot[s] = ft->world.rotate;
		}
	}
	// the hips down and a little back (the weight over the feet as the back goes forward)
	const RE::NiPoint3 drop = RE::NiPoint3{ 0.f, 0.f, -g_cfg.flickCrouch * w } - f * (0.25f * g_cfg.flickCrouch * w);
	const float ps = com->parent->world.scale > 0.01f ? com->parent->world.scale : 1.f;
	com->local.translate += (com->parent->world.rotate.Transpose() * drop) / ps;
	{
		RE::NiUpdateData ud{};
		smpg::PoseUpdate(com);
	}
	// the back bent toward the target: about the body's left axis (that tips up toward forward)
	const float lean = g_cfg.flickLean * kDeg * w;
	const float share[3] = { 0.4f, 0.35f, 0.25f };
	for (int k = 0; k < 3; ++k)
		RotateWorld(g_nodes.bodySpine[k].get(), r * -1.f, lean * share[k]);
	// each foot back where it was: the knee bends to the hip's new height, the thigh swings the foot onto its spot, the foot turned back as it was
	for (int s = 0; s < 2; ++s) {
		if (!legOK[s])
			continue;
		auto* th = g_nodes.bodyLeg[s][0].get();
		auto* ca = g_nodes.bodyLeg[s][1].get();
		auto* ft = g_nodes.bodyLeg[s][2].get();
		const auto H = th->world.translate, K = ca->world.translate, F = ft->world.translate;
		const auto t = K - H, c = F - K;
		const float a = t.Length(), b = c.Length();
		if (a < 1.f || b < 1.f)
			continue;
		const float D = std::clamp((footAt[s] - H).Length(), std::abs(a - b) + 0.5f, a + b - 0.2f);
		const float bendNow = std::acos(std::clamp(t.Dot(c) / (a * b), -1.f, 1.f));
		const float bendWant = 3.14159265f - std::acos(std::clamp((a * a + b * b - D * D) / (2.f * a * b), -1.f, 1.f));
		auto n = t.Cross(c);
		if (n.Length() < 1e-3f * a * b)
			n = r * -1.f;   // straight: the knee goes forward
		else
			n = n / n.Length();
		RotateWorld(ca, n, bendWant - bendNow);
		const auto u = ft->world.translate - H, v = footAt[s] - H;
		const float ul = u.Length(), vl = v.Length();
		if (ul > 1.f && vl > 1.f) {
			auto ax = u.Cross(v);
			const float al = ax.Length();
			if (al > 1e-4f * ul * vl)
				RotateWorld(th, ax / al, std::atan2(al, u.Dot(v)));
		}
		ft->local.rotate = ca->world.rotate.Transpose() * footRot[s];
		RE::NiUpdateData ud{};
		smpg::PoseUpdate(ft);
	}
	lastCom = com->local.translate;
}

// the gun branch: UpdateGun fires once the body is round (and the arm up)
bool FlickGunGo()
{
	return g_flick.gun && g_flick.state == 1 && g_now >= g_flick.releaseAt;
}

// GunFire, the flick's shot (main thread): the chain window from now, the camera on the target, the guarantee as for a knife
void FlickGunFired(RE::PlayerCharacter* pc)
{
	(void)pc;
	auto& f = g_flick;
	f.released = true;
	f.state = 2;
	if (g_chain.armAt >= 0.)
		g_chain.armAt = g_now;   // (armed as the kill ended, for the planned moment)
	g_shot = {};
	g_shot.active = true;
	g_shot.target = f.target;
	g_shot.releaseAt = g_now;
	g_shot.eta = g_now + 0.1;
	FlickCamLock("the shot fired", f.target);   // (already on since the pick: nothing)
	SKSE::log::info("flick gun: fired");
}

// the kneel's weight: down as the arm comes up, held through the shot, up as the arm goes down (g_gun.w); under g_mx
float FlickKneelWeight()
{
	const double at = g_kneelAt.load();
	if (at < 0.)
		return 0.f;
	const float  down = Smooth01(static_cast<float>((g_now - at) / kKneelDown));
	const double rise = g_kneelRiseAt.load();
	if (rise < 0.)
		return down;
	const float u = static_cast<float>((g_now - rise - kKneelUpLag) / kKneelUp);
	if (u >= 1.f) {
		g_kneelAt = -1.;   // up: over
		return 0.f;
	}
	return down * (1.f - Smooth01(u));
}

// turn bone o so that its child's point a_from lies along a_to (shortest arc, about the joint)
void AimBone(RE::NiAVObject* o, const RE::NiPoint3& a_from, const RE::NiPoint3& a_to)
{
	if (!o)
		return;
	const auto p = o->world.translate;
	const auto u = a_from - p, v = a_to - p;
	const float ul = u.Length(), vl = v.Length();
	if (ul < 1.f || vl < 1.f)
		return;
	auto ax = u.Cross(v);
	const float al = ax.Length();
	if (al > 1e-4f * ul * vl)
		RotateWorld(o, ax / al, std::atan2(al, u.Dot(v)));
}

// 11-11 the gun branch's half kneel (under g_mx, 3rd person, on top of the stance): the hips down, the back a little forward, the right foot a step
// forward with the knee bent over it, the left knee down near the ground behind, its shin back along the ground, the toes turned down
void FlickKneelPose(float w, RE::NiAVObject* com, RE::NiAVObject* root)
{
	RE::NiPoint3 f{ root->world.rotate.entry[0][1], root->world.rotate.entry[1][1], 0.f };
	const float fl = f.Length();
	if (fl < 0.1f)
		return;
	f = f / fl;
	const RE::NiPoint3 r{ f.y, -f.x, 0.f }, up{ 0.f, 0.f, 1.f };
	const float ground = root->world.translate.z;
	RE::NiPoint3  footAt[2], kneeAt[2];
	RE::NiMatrix3 footRot[2];
	for (int s = 0; s < 2; ++s) {
		if (!g_nodes.bodyLeg[s][0] || !g_nodes.bodyLeg[s][1] || !g_nodes.bodyLeg[s][2])
			return;
		kneeAt[s] = g_nodes.bodyLeg[s][1]->world.translate;
		footAt[s] = g_nodes.bodyLeg[s][2]->world.translate;
		footRot[s] = g_nodes.bodyLeg[s][2]->world.rotate;
	}
	const float ps = com->parent->world.scale > 0.01f ? com->parent->world.scale : 1.f;
	com->local.translate += (com->parent->world.rotate.Transpose() * RE::NiPoint3{ 0.f, 0.f, -g_cfg.kneelDrop * w }) / ps;
	{
		RE::NiUpdateData ud{};
		smpg::PoseUpdate(com);
	}
	const float lean = g_cfg.kneelLean * kDeg * w;
	const float share[3] = { 0.4f, 0.35f, 0.25f };
	for (int k = 0; k < 3; ++k)
		RotateWorld(g_nodes.bodySpine[k].get(), r * -1.f, lean * share[k]);
	// the right leg: the foot a step forward on the ground, the knee bending to reach it (the bend first, then the swing - as the crouch)
	{
		auto* th = g_nodes.bodyLeg[kR][0].get();
		auto* ca = g_nodes.bodyLeg[kR][1].get();
		auto* ft = g_nodes.bodyLeg[kR][2].get();
		const auto T = footAt[kR] + f * (g_cfg.kneelStep * w);
		const auto H = th->world.translate, K = ca->world.translate, F = ft->world.translate;
		const auto t = K - H, c = F - K;
		const float a = t.Length(), b = c.Length();
		if (a > 1.f && b > 1.f) {
			const float D = std::clamp((T - H).Length(), std::abs(a - b) + 0.5f, a + b - 0.2f);
			const float bendNow = std::acos(std::clamp(t.Dot(c) / (a * b), -1.f, 1.f));
			const float bendWant = 3.14159265f - std::acos(std::clamp((a * a + b * b - D * D) / (2.f * a * b), -1.f, 1.f));
			auto n = t.Cross(c);
			n = n.Length() < 1e-3f * a * b ? r * -1.f : n / n.Length();
			RotateWorld(ca, n, bendWant - bendNow);
			AimBone(th, ft->world.translate, T);
			ft->local.rotate = ca->world.rotate.Transpose() * footRot[kR];
			RE::NiUpdateData ud{};
			smpg::PoseUpdate(ft);
		}
	}
	// the left leg: the knee down near the ground a little behind the hip, the shin back along the ground, the toes turned down
	{
		auto* th = g_nodes.bodyLeg[kL][0].get();
		auto* ca = g_nodes.bodyLeg[kL][1].get();
		auto* ft = g_nodes.bodyLeg[kL][2].get();
		const auto H = th->world.translate;
		const float a = (ca->world.translate - H).Length(), b = (ft->world.translate - ca->world.translate).Length();
		// deg a frame): gone - the left leg ahead of the hips instead (w^0.6), the shin back before the hips are down, the ankle 1 lower at most
		const float wl = std::pow(w, 0.6f);
		if (a > 1.f && b > 1.f) {
			auto kneel = RE::NiPoint3{ H.x, H.y, ground + g_cfg.kneelKnee } - f * 6.f;
			auto Kt = kneeAt[kL] + (kneel - kneeAt[kL]) * wl;
			auto dk = Kt - H;
			if (dk.Length() > 1.f)
				Kt = H + dk * (a / dk.Length());   // the thigh is as long as it is
			AimBone(th, ca->world.translate, Kt);
			auto shinNow = footAt[kL] - kneeAt[kL];
			auto shinKneel = f * -0.95f + up * 0.3f;
			if (shinNow.Length() > 0.1f)
				shinNow = shinNow / shinNow.Length();
			auto dir = shinNow + (shinKneel / shinKneel.Length() - shinNow) * wl;
			if (dir.Length() > 0.1f) {
				dir = dir / dir.Length();
				AimBone(ca, ft->world.translate, ca->world.translate + dir * b);
			}
			ft->local.rotate = ca->world.rotate.Transpose() * (GunAxisAngle(r, -g_cfg.kneelToe * kDeg * w) * footRot[kL]);
			RE::NiUpdateData ud{};
			smpg::PoseUpdate(ft);
		}
	}
}

// winds up away from the throw and unwinds through it past the middle, the overhead one leaning back on the wind-up and forward into the throw; the
// head turned back by as much (it keeps looking where it looked). Twist > 0: the trunk turns to the right. Keys on the clip's own time; between
// them eased. Under g_mx (PoseFingers), after the crouch / kneel, before the arm; 3rd-person skeleton
struct TwistKey
{
	float t, twist, lean;
};
constexpr TwistKey kTwistOver[] = { { 0.00f, 0.f, 0.f }, { 0.36f, 0.6f, -0.3f }, { 0.86f, 1.f, -0.5f }, { 0.95f, -0.6f, 1.f }, { 1.08f, -0.7f, 0.8f }, { 1.37f, 0.f, 0.f } };
// wind-up, forward into the throw (flick_hkx.py TWIST_KEYS, the clip the same). Was: twist x1, no lean
constexpr TwistKey kTwistBack[] = { { 0.00f, 0.000f, 0.000f }, { 0.32f, 0.655f, 0.000f }, { 0.50f, 1.473f, -0.400f }, { 0.62f, 1.636f, -0.667f }, { 0.69f, -0.900f, 1.067f }, { 0.80f, -1.309f, 1.333f }, { 0.92f, -0.982f, 0.800f }, { 1.10f, 0.000f, 0.000f } };

template <std::size_t N>
TwistKey TwistAt(const TwistKey (&a_keys)[N], float t)
{
	if (t <= a_keys[0].t)
		return a_keys[0];
	for (std::size_t i = 0; i + 1 < N; ++i)
		if (t <= a_keys[i + 1].t) {
			const float u = Smooth01((t - a_keys[i].t) / (a_keys[i + 1].t - a_keys[i].t));
			return { t, a_keys[i].twist + (a_keys[i + 1].twist - a_keys[i].twist) * u, a_keys[i].lean + (a_keys[i + 1].lean - a_keys[i].lean) * u };
		}
	return a_keys[N - 1];
}

void ThrowUpperPose()
{
	static RE::NiMatrix3 lastOut;
	if (g_throw.flick && g_flickAnimOn)
		return;   // 11-12 the flick's clip has the trunk
	if (g_throw.clip < 0 || (g_throw.item != 0 && g_throw.item != 4) || (g_throw.clip != 0 && g_throw.clip != kClipFlickL && g_throw.clip != kClipFlickR))
		return;
	auto* s0 = g_nodes.bodySpine[0].get();
	auto* root = g_nodes.npcRoot.get();
	if (!s0 || !root || (g_cfg.throwTwist <= 0.f && g_cfg.throwLean <= 0.f))
		return;
	if (std::memcmp(&s0->local.rotate, &lastOut, sizeof(lastOut)) == 0)
		return;   // already done since the graph last wrote the bones
	const auto& c = ThrowClipOf(g_throw.clip);
	const float t = std::min(g_throw.t, c.length);
	float w = Smooth01(t / c.ease) * (1.f - Smooth01((t - c.fade) / (c.length - c.fade)));
	if (g_throw.quit >= 0.f)
		w *= 1.f - Smooth01(g_throw.quit / kThrowQuit);
	if (g_throw.in >= 0.f)
		w *= Smooth01(g_throw.in / kFlickIn);
	if (w < 0.001f)
		return;
	const bool over = g_throw.clip == 0;
	const auto k = over ? TwistAt(kTwistOver, t) : TwistAt(kTwistBack, t);
	const float sign = g_throw.clip == kClipFlickR ? -1.f : 1.f;   // the right arm's backhand winds the other way
	const float twist = sign * k.twist * g_cfg.throwTwist * kDeg * w;
	const float lean = k.lean * g_cfg.throwLean * kDeg * w;   // 11-13 the backhand leans too
	RE::NiPoint3 f{ root->world.rotate.entry[0][1], root->world.rotate.entry[1][1], 0.f };
	if (f.Length() < 0.1f)
		return;
	f = f / f.Length();
	const RE::NiPoint3 r{ f.y, -f.x, 0.f }, up{ 0.f, 0.f, 1.f };
	const float share[3] = { 0.3f, 0.35f, 0.35f };
	for (int i = 0; i < 3; ++i) {
		auto* sp = g_nodes.bodySpine[i].get();
		RotateWorld(sp, up, -twist * share[i]);   // about up, + turns left: a turn to the right is the negative
		if (lean != 0.f)
			RotateWorld(sp, r * -1.f, lean * share[i]);   // + forward
	}
	if (auto* head = g_nodes.gunHead.get())
		RotateWorld(head, up, twist);   // the face stays on where it looked
	lastOut = s0->local.rotate;
}

// ---- the knife: launch, homing, the guarantee ---------------------------------------------------------------------------------

struct Homing
{
	RE::ProjectileHandle h;
	RE::ActorHandle      t;
	double               born = 0.;
	RE::NiPoint3         dir, lastPos, wrote;
	int                  frames = 0;
	float                agree = 0.f;
	int                  agreeN = 0;
	int                  bad = 0;          // steps in a row off the direction written
	bool                 manual = false;   // the velocity written did not take: moved by hand ...
	RE::NiPoint3         at;               // ... from here (the engine's own step each frame is undone)
};
std::vector<Homing> g_homing;

// UpdateThrow at the release (main thread): the knife leaves fCurve off the target - to the hand's side and a little up, the other side if
// that bends into a wall, straight if both do. False = nobody left to throw at (the knife is not used up)
bool FlickLaunch(RE::PlayerCharacter* pc, const RE::NiPoint3& a_from)
{
	auto& f = g_flick;
	f.state = 2;
	RE::Actor* victim;
	{
		std::scoped_lock lk(g_mx);
		auto vp = g_kill.target.get();
		victim = vp.get();
	}
	auto tp = f.target.get();
	RE::Actor* t = tp.get();
	if (!t || t->IsDead() || !ClearLine(pc, a_from, ChestOf(t))) {
		t = FlickPick(pc, a_from, victim);
		SKSE::log::info("flick: the target gone / out of sight at the release - {}", t ? fmt::format("{:08X} '{}' instead", t->GetFormID(), t->GetName()) : std::string("nobody left, the knife stays"));
		if (!t)
			return false;
		f.target = t->GetHandle();
	}
	const auto to = ChestOf(t);
	const auto d = to - a_from;
	const float L = std::max(1.f, d.Length());
	const auto dir = d / L;
	RE::NiPoint3 dir0 = dir;
	float side = 0.f;
	const float hl = std::hypot(dir.x, dir.y);
	// 11-11 the arm throws ahead: a target well round (up to fArmCone) gets the knife off the body's facing, at most kFlickOut toward it, and it curves the rest
	constexpr float kFlickOut = 35.f * kDeg;
	const float body = pc->GetAngleZ() + g_flickYaw.load();
	const float off = WrapPi(std::atan2(dir.x, dir.y) - body);
	bool ahead = false;
	if (std::abs(off) > kFlickOut + 5.f * kDeg && hl > 0.3f) {
		const float yaw = body + (off > 0.f ? kFlickOut : -kFlickOut);
		auto out = RE::NiPoint3{ std::sin(yaw) * hl, std::cos(yaw) * hl, dir.z };
		out = out / out.Length();
		const auto mid = a_from + out * (L * 0.35f);
		if (ClearLine(pc, a_from, mid) && ClearLine(pc, mid, to)) {
			dir0 = out;
			ahead = true;
			side = off > 0.f ? 1.f : -1.f;
		}
	}
	const bool leftHand = f.clip == kClipFlickL;   // the right backhand / overhead: the right hand's side first
	if (!ahead && g_cfg.flickCurve > 0.5f && L > 250.f && hl > 0.3f) {
		const float tc = std::tan(g_cfg.flickCurve * kDeg);
		const RE::NiPoint3 right{ dir.y / hl, -dir.x / hl, 0.f };
		for (const float s : { leftHand ? -1.f : 1.f, leftHand ? 1.f : -1.f }) {   // the throwing hand's side first
			auto mid = a_from + d * 0.5f + right * (s * L * 0.25f * tc);
			mid.z += L * 0.08f * tc;
			if (ClearLine(pc, a_from, mid) && ClearLine(pc, mid, to)) {
				side = s;
				break;
			}
		}
		if (side != 0.f) {
			const float yaw = std::atan2(dir.x, dir.y) + side * g_cfg.flickCurve * kDeg;   // (side: the hand's, set by the loop above)
			dir0 = RE::NiPoint3{ std::sin(yaw) * hl, std::cos(yaw) * hl, dir.z + hl * tc * 0.3f };
			dir0 = dir0 / dir0.Length();
		}
	}
	const double eta = L * (ahead ? 1.25 : 1.12) / g_cfg.flickFlySpeed + 0.05;
	const auto aim = a_from + dir0 * 300.f;
	auto h = ThrowLaunch(pc, 0, a_from, 1.f, &aim, t, g_now + eta + 0.3);
	if (!h.get()) {
		SKSE::log::warn("flick: no projectile made");
		return false;
	}
	f.released = true;
	// (ThrowLaunch sets it only for a target it picked itself): ends on the arrival, at the one it homes on
	g_flyHitAt = ChestOf(t);
	g_flyHitIn = std::max(0.f, static_cast<float>(eta) - 0.3f);
	Homing hm;
	hm.h = h;
	hm.t = t->GetHandle();
	hm.born = g_now;
	hm.dir = dir0;
	hm.lastPos = a_from;
	hm.wrote = dir0;
	g_homing.push_back(hm);
	g_shot = {};
	g_shot.active = true;
	g_shot.target = t->GetHandle();
	g_shot.proj = h;
	g_shot.releaseAt = g_now;
	g_shot.eta = g_now + eta;
	FlickCamLock("the knife thrown", t->GetHandle());   // (already on since the pick: nothing)
	SKSE::log::info("flick: knife at {:08X} '{}' {:.0f} away ({:+.0f} deg off the body), {}, there in about {:.2f} s", t->GetFormID(), t->GetName(), L, off / kDeg,
		ahead ? fmt::format("thrown ahead and curving {} the rest", side > 0.f ? "right" : "left") :
		side != 0.f ? fmt::format("curving in from the {} ({:.0f} deg)", side > 0.f ? "right" : "left", g_cfg.flickCurve) :
		std::string("straight - both sides blocked / too near"), eta);
	return true;
}

RE::NiPoint3 TurnToward(const RE::NiPoint3& a, const RE::NiPoint3& b, float a_max)
{
	const float c = std::clamp(a.Dot(b), -1.f, 1.f);
	const float ang = std::acos(c);
	if (ang <= a_max || ang < 1e-4f)
		return b;
	const float sa = std::sin(ang);
	if (sa < 1e-3f)   // straight back: round by the side
		return a;
	const float u = a_max / ang;
	auto r = a * (std::sin((1.f - u) * ang) / sa) + b * (std::sin(u * ang) / sa);
	return r / r.Length();
}

void UpdateHoming(RE::PlayerCharacter* pc, float delta)
{
	(void)pc;
	if (g_homing.empty() || delta <= 0.f)
		return;
	for (auto it = g_homing.begin(); it != g_homing.end();) {
		auto pp = it->h.get();
		auto* p = pp.get();
		const double age = g_now - it->born;
		if (!p || age > 3.) {
			SKSE::log::info("flick homing: {} after {:.2f} s ({} frames, the velocity written took {:.2f} of {} steps{})", p ? "given up" : "the knife is gone", age,
				it->frames, it->agreeN ? it->agree / static_cast<float>(it->agreeN) : 0.f, it->agreeN, it->manual ? ", moved by hand" : "");
			it = g_homing.erase(it);
			continue;
		}
		auto& rt = p->GetProjectileRuntimeData();
		const auto pos = p->GetPosition();
		// did last frame's direction take?
		if (it->frames > 0 && !it->manual) {
			const auto step = pos - it->lastPos;
			const float sl = step.Length();
			if (sl > 1.f) {
				const float a = (step / sl).Dot(it->wrote);
				it->agree += a;
				++it->agreeN;
				it->bad = a < 0.9f ? it->bad + 1 : 0;
			}
			if (it->frames == 2 || it->frames == 6)
				SKSE::log::info("flick homing diag: frame {} step {:.0f} along the direction written {:.2f}; linearVelocity ({:.0f} {:.0f} {:.0f}) velocity ({:.0f} {:.0f} {:.0f})",
					it->frames, sl, sl > 1.f ? (step / sl).Dot(it->wrote) : 0.f, rt.linearVelocity.x, rt.linearVelocity.y, rt.linearVelocity.z, rt.velocity.x,
					rt.velocity.y, rt.velocity.z);
			// three steps that do not follow the turns written: the engine keeps its own velocity - moved by hand from here
			if (it->bad >= 3) {
				it->manual = true;
				it->at = pos;
				SKSE::log::info("flick homing: the velocity written does not take (3 steps off it, {:.2f} on average) - the knife moved by hand", it->agree / static_cast<float>(it->agreeN));
			}
		}
		auto tp = it->t.get();
		auto* t = tp.get();
		if (!t || t->IsDead()) {
			SKSE::log::info("flick homing: the target is {} - the knife flies on", t ? "dead" : "gone");
			it = g_homing.erase(it);
			continue;
		}
		const auto to = ChestOf(t);
		const auto from = it->manual ? it->at : pos;
		auto d = to - from;
		const float dist = d.Length();
		const auto want = dist > 1.f ? d / dist : it->dir;
		float rate = g_cfg.flickHomingStart + (g_cfg.flickHomingEnd - g_cfg.flickHomingStart) * std::clamp(static_cast<float>(age / 0.3), 0.f, 1.f);
		// never too slow to come round before it gets there: the angle left over half the time left (a near one thrown well off would circle it)
		const float left = std::acos(std::clamp(it->dir.Dot(want), -1.f, 1.f)) / kDeg;
		rate = std::max(rate, left / std::max(0.04f, 0.5f * dist / g_cfg.flickFlySpeed));
		const auto nd = dist < 60.f ? want : TurnToward(it->dir, want, rate * kDeg * delta);
		it->dir = nd;
		const auto v = nd * g_cfg.flickFlySpeed;
		rt.linearVelocity = v;
		rt.velocity = v;
		p->data.angle.x = std::atan2(-nd.z, std::hypot(nd.x, nd.y));
		p->data.angle.z = std::atan2(nd.x, nd.y);
		if (it->manual) {
			const float stepLen = std::min(dist, g_cfg.flickFlySpeed * delta);
			it->at = it->at + nd * stepLen;
			MoveStuck(p, it->at);
			if (dist < 45.f && g_shot.active && !g_shot.resolved) {   // there: the hit the engine will not report
				g_flickHitAt = g_now;
				Play(g_sndKnifeHit, nullptr, &to);
				if (t->IsEssential())
					t->DoDamage(t->AsActorValueOwner()->GetActorValue(RE::ActorValue::kHealth) * 4.f + 1.f, pc, true);
				else
					SureKill(t, pc);
				SKSE::log::info("flick homing: moved by hand onto {:08X} - killed {}", t->GetFormID(), t->IsDead());
				RangedKillEvent(t, "knife");
			}
		}
		for (auto& fb : g_flying)   // the wall fix's ray follows the turns
			if (fb.h == it->h)
				fb.dir = nd;
		it->wrote = nd;
		it->lastPos = it->manual ? it->at : pos;
		++it->frames;
		++it;
	}
}

// the knife landed / should have: hit, guaranteed, or a miss
void UpdateFlickShot(RE::PlayerCharacter* pc)
{
	auto& s = g_shot;
	if (!s.active || s.resolved)
		return;
	auto tp = s.target.get();
	auto* t = tp.get();
	if (g_flickHitAt.load() >= s.releaseAt) {
		s.resolved = true;
		s.hitAt = g_flickHitAt.load();
		return;
	}
	if (!t || t->IsDead()) {
		s.resolved = true;
		s.hitAt = g_now;
		SKSE::log::info("flick: the target {} before the knife got there", t ? "died" : "is gone");
		return;
	}
	if (g_now < s.eta + 0.25)
		return;
	s.resolved = true;
	s.hitAt = g_now;
	bool stuck = false;
	for (auto& fb : g_flying)
		if (fb.h == s.proj && fb.placed)
			stuck = true;
	if (!g_cfg.flickGuarantee || stuck) {
		SKSE::log::info("flick: missed {:08X}{}", t->GetFormID(), stuck ? " - the knife is in a wall" : "");
		return;
	}
	const auto at = ChestOf(t);
	Play(g_sndKnifeHit, nullptr, &at);
	if (t->IsEssential())
		t->DoDamage(t->AsActorValueOwner()->GetActorValue(RE::ActorValue::kHealth) * 4.f + 1.f, pc, true);
	else
		SureKill(t, pc);
	SKSE::log::info("flick: no hit {:.2f} s after it should have arrived - {:08X} '{}' dies anyway (bGuarantee): dead {}", g_now - s.eta, t->GetFormID(),
		t->GetName(), t->IsDead());
	RangedKillEvent(t, "knife");
}

// ---- the camera on the knife's target ---------------------------------------------------------------------------------------

void UpdateFlickCam(RE::PlayerCharacter* pc, float delta)
{
	static double nextLog = 0.;
	if (!g_flickCamOn)
		return;
	auto& s = g_shot;
	// 11-12 the lock: the picked one until the knife / the shot is out, then the shot's. 11-14: a shot released before this lock began is the
	// last flick's (g_shot outlives it) - not this one's
	const bool shot = s.active && s.releaseAt >= g_flickCamFrom - 0.001;
	auto tp = shot ? s.target.get() : g_flick.state == 1 ? g_flick.target.get() : RE::NiPointer<RE::Actor>{};
	auto* t = tp.get();
	if (t != g_flickCamDeadFor) {
		g_flickCamDeadFor = t;
		g_flickCamDeadAt = -1.;
	}
	if (t && t->IsDead() && g_flickCamDeadAt < 0.)
		g_flickCamDeadAt = g_now;
	const char* off = nullptr;
	bool restore = true;
	auto* tdmOn = TdmLockedTarget();
	if (!t)
		off = !shot && g_flick.state >= 3 ? "the flick called off" : "no target";
	else if (g_flickCamDeadAt >= 0. && g_now > g_flickCamDeadAt + g_cfg.flickCamAfterHit)
		off = "it is dead";
	else if (shot && s.resolved && g_now > s.hitAt + g_cfg.flickCamAfterHit)
		off = "after the hit / the miss";
	else if (shot ? g_now > s.releaseAt + g_cfg.flickCamMax : g_now > g_flickCamFrom + 3.)
		off = "fCamMax";
	else if (g_flickCamTdm && tdmOn != t && !t->IsDead()) {
		off = "the player moved TDM's lock";   // (or let it go): theirs, not put back
		restore = false;
	} else if (!g_flickCamTdm && tdmOn && tdmOn != t)
		off = "TDM locked on someone else";   // a TDM lock taken meanwhile: its camera
	if (off) {
		FlickCamRelease(off, restore);
		return;
	}
	if (g_flickCamTdm)
		return;   // TDM's camera has it
	auto eye = pc->GetPosition();
	eye.z += 110.f;
	const auto to = ChestOf(t);
	const float wantYaw = YawTo(eye, to);
	const float wantPitch = std::clamp(std::atan2(-(to.z - eye.z), std::hypot(to.x - eye.x, to.y - eye.y)), -1.f, 1.f);
	const float ease = 1.f - std::exp(-g_cfg.flickLockTurn * delta);   // 11-12 the lock: firm (fLockTurn), as TDM's
	auto* cam = RE::PlayerCamera::GetSingleton();
	auto* st = cam ? cam->currentState.get() : nullptr;
	RE::ThirdPersonState* tps = nullptr;
	if (st && st->id == RE::CameraState::kThirdPerson)
		tps = skyrim_cast<RE::ThirdPersonState*>(st);
	const float heading = pc->GetAngleZ();
	if (g_now >= nextLog) {
		nextLog = g_now + 0.1;
		SKSE::log::info("flick cam diag: state {} free {} rot ({:+.0f} {:+.0f}) heading {:+.0f} pitch {:+.0f} | want yaw {:+.0f} pitch {:+.0f} | kill {} IC view {}",
			st ? static_cast<int>(st->id) : -1, tps ? tps->freeRotationEnabled : false, tps ? tps->freeRotation.x / kDeg : 0.f,
			tps ? tps->freeRotation.y / kDeg : 0.f, heading / kDeg, pc->data.angle.x / kDeg, wantYaw / kDeg, wantPitch / kDeg, g_killActive.load(), g_icView.state);
	}
	// 11-12 a free 3rd-person camera (TDM's): the camera alone onto the target, held on it as the body turns under it (the turn's own
	// compensation in UpdateFlick is overwritten here); the pitch only once the kill is over
	if (tps && tps->freeRotationEnabled) {
		const float cur = tps->freeRotation.x;
		const float want = WrapPi(wantYaw - heading);
		tps->freeRotation.x = cur + WrapPi(want - cur) * ease;
		if (!g_killActive)
			pc->data.angle.x += (wantPitch - pc->data.angle.x) * ease;
		return;
	}
	if (g_killActive)
		return;   // the actor must not turn (the victim is placed off its heading)
	if (g_flick.after && g_flick.state == 1 && !g_flick.turnDone)
		return;   // the body still on its turn (UpdateFlick writes the heading): not two hands on it
	// the kill is over, the camera behind the body (1st person, no free camera): the body (and with it the view) turns onto the target
	const float view = heading + (tps && tps->freeRotationEnabled ? tps->freeRotation.x : 0.f);
	const float nv = view + WrapPi(wantYaw - view) * ease;
	pc->SetHeading(nv);
	if (tps && tps->freeRotationEnabled)
		tps->freeRotation.x = 0.f;
	pc->data.angle.x += (wantPitch - pc->data.angle.x) * ease;
}
