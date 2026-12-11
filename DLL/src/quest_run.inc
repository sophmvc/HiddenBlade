// route as well as his running, at a pace that follows the player's, so a sprinting player is still pressed to catch him").
// The quest hands the route over (HiddenBladeBH.QuestRunRoute: the points' x / y / z, the leg to start from). From then on, every frame,
// the runner is put on the route itself: moved along it at a speed set off the player's own (a little under it - a straight sprint
// closes the gap slowly, a cut corner closes it more), facing the way the route goes at once (no slow turn at a corner), his feet on the
// ground under the line (a ray down). His AI keeps him in the run animation; where he is and which way he faces are ours.
// It stands still while the player is far off (as the quest's own wait), and never while he is held for a kill, in a killmove, down,
// dead or without 3D. HB_RunPoint (the point's index) as each point is passed, HB_RunDone at the last. Not in a save: the quest calls
// QuestRunRoute again after a load
namespace QuestRun
{
	struct Run
	{
		RE::ActorHandle           who;
		std::vector<RE::NiPoint3> pts;
		std::vector<float>        cum;        // the route's length up to each point
		float                     s = 0.f;    // how far along
		int                       next = 1;   // the next point to pass
		bool                      on = false, waiting = false, said = false;
		RE::NiPoint3              lastPlayer{};
		bool                      havePlayer = false;
		float                     playerSpeed = 0.f;   // smoothed, units / s on the ground
		double                    logAt = 0.;
		double                    calmAt = -10.;
		// 11-20 night b: he runs himself (his package), we steer
		int                       seg = 1;          // the route's segment he is on
		float                     sm = 0.f, sm0 = -1.f;   // his SpeedMult as we set it / as it was before the run
		RE::NiPoint3              mPos{};
		double                    mAt = -1.;        // where he was when his speed was last measured
		float                     mine = 0.f;       // his own speed, measured
		double                    progAt = 0.;      // when he last got on along the route
		float                     progS = 0.f;
		float                     graphBefore = -1.f;   // mode 1: his graph's Speed as found each frame, before ours
		double                    carrotAt = -10.;      // mode 1: when the carrot was last moved on
		double                    lowSince = -1.;       // mode 1: since when his own speed has been ~0 (his package at its end)
		double                    evalAt = -10.;
		int                       evals = 0;
		std::uint32_t             hitsSeen = 0;         // 11-23: the post-channel functor's count as last seen
		double                    missSince = -1.;      // 11-23: since when it has not reached him
		int                       hookFrames = 0, frames = 0;   // for the log: frames it reached him / frames in mode 1
	};
	inline Run g_run;   // main thread (the natives queue a task)
	// 11-21 (the 15:04 test: the run animation for 6 s, then standing and sliding - his graph's own Speed 0 from then on): his travel
	// package had reached its marker (we put him there, along the route) and was done; nothing moved him in his own AI after that, and the
	// engine writes the graph's Speed from that before the graph runs (ours, set after, is never seen). The quest can hand over the marker
	// his run package goes to (QuestRunCarrot): it is kept 500 ahead of him on the route, so the package never arrives. Without one, or if
	// his own speed still drops to 0, his package is evaluated again
	inline RE::ObjectRefHandle g_carrot;

	// 11-23 (quest three test 09:52: still standing and sliding - his graph's own Speed 0 on nearly every line, "stood in his own AI" 20 times
	// in 51 s). Where the engine writes it (1.5.97 disassembly): BSAnimationGraphManager::Update (62416) polls the bound channels (62435 /
	// 62436 - Speed among them, from his own movement, which SetPosition zeroes every frame), then calls the update data's
	// IPostAnimationChannelUpdateFunctor (every actor hands itself in: 37026 puts actor + 0xD8 there), then runs the graphs (62642). So
	// ours goes in that functor (Character vtable [9] slot 1, 37025): after the engine's write, before the graph reads it. Any thread (the
	// NPC's animation update is a job) - the runner and his speed are handed over in atomics by Tick
	inline std::atomic<RE::Actor*>    g_postActor{ nullptr };
	inline std::atomic<float>         g_postSpeed{ 0.f };
	inline std::atomic<float>         g_postEngine{ -1.f };   // his graph's Speed as the engine left it, found in the functor
	inline std::atomic<std::uint32_t> g_postHits{ 0 };
	struct PostChannel
	{
		static void thunk(RE::IPostAnimationChannelUpdateFunctor* a_this)
		{
			func(a_this);
			auto* a = g_postActor.load();
			if (!a || reinterpret_cast<std::uintptr_t>(a) + 0xD8 != reinterpret_cast<std::uintptr_t>(a_this))
				return;
			static const RE::BSFixedString kSpeed{ "Speed" }, kSampled{ "SpeedSampled" }, kDir{ "Direction" };
			float eng = -1.f;
			a->GetGraphVariableFloat(kSpeed, eng);
			g_postEngine.store(eng);
			const float sp = g_postSpeed.load();
			a->SetGraphVariableFloat(kSpeed, sp);
			a->SetGraphVariableFloat(kSampled, sp);
			a->SetGraphVariableFloat(kDir, 0.f);   // straight ahead: his AI may want elsewhere (a strafe), the route is ours
			g_postHits.fetch_add(1);
		}
		static inline REL::Relocation<decltype(thunk)> func;
	};
	inline void InstallPostChannel()
	{
		REL::Relocation<std::uintptr_t> vt{ RE::VTABLE_Character[9] };
		PostChannel::func = vt.write_vfunc(0x1, PostChannel::thunk);
		SKSE::log::info("quest run: hooked Character's post-channel functor (the runner's graph Speed after the engine's)");
	}

	constexpr float kMin = 260.f, kMax = 760.f;     // his speed's bounds
	constexpr float kLead = 0.93f;                  // x the player's speed while the gap is small
	constexpr float kWaitFar = 1500.f, kWaitNear = 900.f;

	inline RE::NiPoint3 At(float s, int* a_seg = nullptr)
	{
		auto& r = g_run;
		const int n = static_cast<int>(r.pts.size());
		int i = 1;
		while (i < n - 1 && r.cum[i] < s)
			++i;
		const float l0 = r.cum[i - 1], l1 = r.cum[i];
		const float u = l1 > l0 ? std::clamp((s - l0) / (l1 - l0), 0.f, 1.f) : 1.f;
		if (a_seg)
			*a_seg = i;
		return r.pts[i - 1] + (r.pts[i] - r.pts[i - 1]) * u;
	}

	inline float Ground(RE::PlayerCharacter* pc, RE::Actor* a, const RE::NiPoint3& p, float a_guess)
	{
		RE::NiPoint3 from{ p.x, p.y, a_guess + 160.f }, to{ p.x, p.y, a_guess - 260.f }, hit;
		for (int k = 0; k < 3; ++k) {
			bool actor = false;
			if (!RayHit(pc, from, to, hit, &actor))
				return a_guess;
			if (!actor)
				return hit.z;
			from.z = hit.z - 5.f;   // through a body (his own, the player's)
		}
		(void)a;
		return a_guess;
	}

	inline bool Holds(RE::Actor* a)
	{
		return a && g_run.on && g_run.who.get().get() == a;
	}

	inline void Stop(const char* a_why)
	{
		g_postActor.store(nullptr);
		if (g_run.on) {
			SKSE::log::info("quest run: stopped ({})", a_why);
			g_carrot = {};
			if (g_run.sm0 >= 0.f)
				if (auto ap = g_run.who.get(); ap && !ap->IsDead()) {
					auto* av = ap->AsActorValueOwner();
					av->SetBaseActorValue(RE::ActorValue::kSpeedMult, g_run.sm0);
					av->ModActorValue(RE::ACTOR_VALUE_MODIFIER::kPermanent, RE::ActorValue::kCarryWeight, 0.1f);
					av->ModActorValue(RE::ACTOR_VALUE_MODIFIER::kPermanent, RE::ActorValue::kCarryWeight, -0.1f);
				}
		}
		g_run.on = false;
	}

	inline void Tick(RE::PlayerCharacter* pc, float a_dt)
	{
		auto& r = g_run;
		if (!r.on || a_dt <= 0.f || a_dt > 0.25f)
			return;
		auto ap = r.who.get();
		auto* a = ap.get();
		if (!a || a->IsDead()) {
			Stop("he is dead / gone");
			return;
		}
		// the player's speed on the ground, smoothed
		const auto pp = pc->GetPosition();
		if (r.havePlayer) {
			const float v = std::hypot(pp.x - r.lastPlayer.x, pp.y - r.lastPlayer.y) / a_dt;
			r.playerSpeed += (std::min(v, 1500.f) - r.playerSpeed) * std::min(1.f, a_dt * 4.f);
		}
		r.lastPlayer = pp;
		r.havePlayer = true;
		// a fight it was in before the run (the gate keeps new ones off): out of it, the weapons away - at most once a second
		if (a->IsInCombat() && g_now - r.calmAt > 1.) {
			r.calmAt = g_now;
			a->StopCombat();
			if (a->AsActorState()->IsWeaponDrawn())
				a->DrawWeaponMagicHands(false);
			SKSE::log::info("quest run: {:08X} was in a fight - taken out of it", a->GetFormID());
		}
		if (!a->Is3DLoaded() || a->IsInKillMove() || a->AsActorState()->GetLifeState() != RE::ACTOR_LIFE_STATE::kAlive ||
			a->AsActorState()->GetKnockState() != RE::KNOCK_STATE_ENUM::kNormal || a->IsInRagdollState()) {
			g_postActor.store(nullptr);
			return;   // held for a kill, in it, down: not ours now
		}
		const auto  ap0 = a->GetPosition();
		const float gap = std::hypot(pp.x - ap0.x, pp.y - ap0.y);
		if (!r.waiting && gap > kWaitFar)
			r.waiting = true;
		else if (r.waiting && gap < kWaitNear)
			r.waiting = false;
		if (r.waiting) {
			g_postActor.store(nullptr);   // standing for the quest's wait: his own graph as it is
			return;
		}
		float speed = std::max(kMin, r.playerSpeed * kLead);
		if (gap < 250.f)
			speed = std::max(speed, r.playerSpeed * 0.98f);   // at his heels: nearly as fast
		else if (gap > 1100.f)
			speed *= 0.85f;   // far behind: let the player come
		speed = std::min(speed, kMax);
		const float total = r.cum.back();
		// cut every frame - the graph saw no speed and played him standing. He runs himself now (his package): we only (1) find how far
		// along the route he is, (2) turn him to the way it goes (a corner taken as it comes, not in a slow arc), (3) set his SpeedMult
		// so his own run is the speed wanted, measured against what he really does, and (4) put him back on the route only when he is
		// stuck or far off it - unseen, or after 6 s
		const int n = static_cast<int>(r.pts.size());
		if (g_cfg.questRunMode == 1) {
			// Placed on the route every frame as before. What stood him still: Actor::SetPosition (36319) warps his character controller
			// and clears its state every time - its velocity is 0, and the graph's speed with it. So, once he is placed, the controller is
			// given the velocity he runs at along the route, and his graph the speed (Speed / SpeedSampled) and the run state - every frame,
			// after the engine's own write of them is the hope; the log says what his graph had before ours (the 2 s line)
			r.s = std::min(total, r.s + speed * a_dt);
			auto p = At(r.s);
			p.z = Ground(pc, a, p, ap0.z);
			a->SetPosition(p, true);
			const auto ahead = At(std::min(total, r.s + 60.f));
			RE::NiPoint3 dir{ ahead.x - p.x, ahead.y - p.y, 0.f };
			const float  dl = dir.Length();
			if (dl > 1.f) {
				dir = dir * (1.f / dl);
				a->SetHeading(std::atan2(dir.x, dir.y));
			}
			if (auto* cc = a->GetCharController()) {
				const float sc = RE::bhkWorld::GetWorldScale();
				cc->SetLinearVelocityImpl(RE::hkVector4(dir.x * speed * sc, dir.y * speed * sc, 0.f, 0.f));
			}
			// 11-23: the speed his graph runs on goes in from the post-channel functor (PostChannel, above); the writes here stay for the
			// frame's other readers. graphBefore = what the engine itself gave his graph (found there), for the log
			g_postSpeed.store(speed);
			g_postActor.store(a);
			const std::uint32_t hits = g_postHits.load();
			const bool          hooked = hits != r.hitsSeen;   // the functor ran for him since the last frame
			r.hitsSeen = hits;
			++r.frames;
			if (hooked)
				++r.hookFrames;
			const float before = g_postEngine.load();
			r.graphBefore = before;
			a->SetGraphVariableFloat("Speed", speed);
			a->SetGraphVariableFloat("SpeedSampled", speed);
			auto& st = a->AsActorState()->actorState1;
			st.movingForward = 1;
			st.running = 1;
			st.walking = 0;
			if (auto cr = g_carrot.get(); cr && g_now - r.carrotAt > 0.25) {
				r.carrotAt = g_now;
				auto c = At(std::min(total, r.s + 500.f));
				cr->SetPosition(c);
			}
			// his package evaluated again only while the functor is not reaching him (11-23: every 1.5 s it restarted his package and fed
			// the stand - with the functor his own Speed 0 no longer shows); and then at most every 5 s
			if (hooked) {
				r.lowSince = -1.;
				r.missSince = -1.;
			} else if (r.missSince < 0.)
				r.missSince = g_now;
			if (!hooked && g_now - r.missSince > 0.5 && before < 30.f) {
				if (r.lowSince < 0.)
					r.lowSince = g_now;
				else if (g_now - r.lowSince > 0.4 && g_now - r.evalAt > 5.) {
					r.evalAt = g_now;
					++r.evals;
					a->EvaluatePackage(true, false);
					auto* pk = a->GetCurrentPackage();
					SKSE::log::info("quest run: {:08X} stood in his own AI ({:.1f} s, package {:08X}) - his package evaluated again (#{}){}", a->GetFormID(),
						g_now - r.lowSince, pk ? pk->GetFormID() : 0u, r.evals, g_carrot.get() ? "" : ", no carrot from the quest");
				}
			} else
				r.lowSince = -1.;
		} else {
		g_postActor.store(nullptr);   // mode 2: his own graph
		{
			float bestD = 1e9f, bestS = r.s;
			int   bestSeg = r.seg;
			for (int i = r.seg; i <= std::min(n - 1, r.seg + 3); ++i) {
				const auto  a0 = r.pts[i - 1], a1 = r.pts[i];
				const float lx = a1.x - a0.x, ly = a1.y - a0.y, l2 = lx * lx + ly * ly;
				const float u = l2 > 1.f ? std::clamp(((ap0.x - a0.x) * lx + (ap0.y - a0.y) * ly) / l2, 0.f, 1.f) : 1.f;
				const float dCand = std::hypot(a0.x + lx * u - ap0.x, a0.y + ly * u - ap0.y);
				if (dCand < bestD) {
					bestD = dCand;
					bestS = r.cum[i - 1] + u * std::sqrt(l2);
					bestSeg = i;
				}
			}
			r.s = std::max(r.s, bestS);
			r.seg = std::max(r.seg, bestSeg);
			if (r.s > r.progS + 40.f) {
				r.progS = r.s;
				r.progAt = g_now;
			}
			const double still = g_now - r.progAt;
			if (bestD > 220.f || still > 2.5) {
				bool los = false;
				const bool seen = pc->HasLineOfSight(a, los);
				if (!seen || still > 6. || bestD > 600.f) {
					auto q = At(std::min(total, r.s + 120.f));
					q.z = Ground(pc, a, q, ap0.z);
					a->SetPosition(q, true);
					a->EvaluatePackage(true, false);
					r.s = std::min(total, r.s + 120.f);
					r.progS = r.s;
					r.progAt = g_now;
					SKSE::log::info("quest run: {:08X} {} ({:.0f} off the route, {:.1f} s no further on){} - put back on it", a->GetFormID(),
						bestD > 220.f ? "off the route" : "stuck", bestD, still, seen ? ", in sight" : ", unseen");
				}
			}
		}
		// the way the route goes, a little ahead of him; turned at most 720 deg / s
		{
			const auto ahead = At(std::min(total, r.s + 150.f));
			if (std::hypot(ahead.x - ap0.x, ahead.y - ap0.y) > 20.f) {
				const float want = std::atan2(ahead.x - ap0.x, ahead.y - ap0.y);
				float       d = want - a->GetAngleZ();
				while (d > 3.14159265f) d -= 6.2831853f;
				while (d < -3.14159265f) d += 6.2831853f;
				const float stepMax = 12.566f * a_dt;
				if (std::abs(d) > 0.035f)
					a->SetHeading(a->GetAngleZ() + std::clamp(d, -stepMax, stepMax));
			}
		}
		// his own speed, measured every 0.3 s; SpeedMult made to bring it to the speed wanted
		{
			auto* av = a->AsActorValueOwner();
			if (r.sm0 < 0.f) {
				r.sm0 = av->GetBaseActorValue(RE::ActorValue::kSpeedMult);
				r.sm = std::max(50.f, r.sm0);
			}
			if (r.mAt < 0.) {
				r.mAt = g_now;
				r.mPos = ap0;
			} else if (g_now - r.mAt >= 0.3) {
				r.mine = std::hypot(ap0.x - r.mPos.x, ap0.y - r.mPos.y) / static_cast<float>(g_now - r.mAt);
				r.mAt = g_now;
				r.mPos = ap0;
				if (r.mine > 30.f) {
					const float k = std::clamp(speed / r.mine, 0.8f, 1.25f);
					const float sm = std::clamp(r.sm * k, 60.f, 400.f);
					if (std::abs(sm - r.sm) > 2.f) {
						r.sm = sm;
						av->SetBaseActorValue(RE::ActorValue::kSpeedMult, sm);
						av->ModActorValue(RE::ACTOR_VALUE_MODIFIER::kPermanent, RE::ActorValue::kCarryWeight, 0.1f);   // the engine takes a new speed on this
						av->ModActorValue(RE::ACTOR_VALUE_MODIFIER::kPermanent, RE::ActorValue::kCarryWeight, -0.1f);
					}
				}
			}
		}
		}   // the mode
		while (r.next < static_cast<int>(r.pts.size()) && r.s >= r.cum[r.next] - 1.f) {
			bh::Event("HB_RunPoint", "", static_cast<float>(r.next), a);
			++r.next;
		}
		if (g_now - r.logAt > 2.) {
			r.logAt = g_now;
			auto* pk = a->GetCurrentPackage();
			if (g_cfg.questRunMode == 1) {
				SKSE::log::info("quest run (mode 1): {:08X} at {:.0f} of {:.0f} (point {}), {:.0f}/s, his own graph Speed {:.0f} - ours put in after it on {}/{} frames "
				                "(package {:08X}{}), the player {:.0f}/s and {:.0f} off",
					a->GetFormID(), r.s, total, r.next, speed, r.graphBefore, r.hookFrames, r.frames, pk ? pk->GetFormID() : 0u, g_carrot.get() ? ", carrot" : "",
					r.playerSpeed, gap);
				r.hookFrames = r.frames = 0;
			} else
				SKSE::log::info("quest run (mode 2): {:08X} at {:.0f} of {:.0f} (point {}), wanted {:.0f}/s, he runs {:.0f}/s at SpeedMult {:.0f}, the player {:.0f}/s and {:.0f} off",
					a->GetFormID(), r.s, total, r.next, speed, r.mine, r.sm, r.playerSpeed, gap);
		}
		if (r.s >= total - 60.f) {
			bh::Event("HB_RunDone", "", 0.f, a);
			Stop("the end of the route");
		}
	}

	// ---- the natives -----------------------------------------------------------------------------------------------------
	// QuestRunRoute(akWho, afX[], afY[], afZ[], aiFrom): the route's points (two at least); aiFrom = the point he runs to first (his
	// own position is the start). False: no route taken
	inline bool QuestRunRoute(RE::StaticFunctionTag*, RE::Actor* a_who, std::vector<float> a_x, std::vector<float> a_y, std::vector<float> a_z,
		std::int32_t a_from)
	{
		const std::size_t n = std::min({ a_x.size(), a_y.size(), a_z.size() });
		if (!a_who || n < 1 || a_from < 0 || static_cast<std::size_t>(a_from) >= n)
			return false;
		const auto h = a_who->GetHandle();
		std::vector<RE::NiPoint3> pts;
		for (std::size_t i = static_cast<std::size_t>(a_from); i < n; ++i)
			pts.push_back({ a_x[i], a_y[i], a_z[i] });
		SKSE::GetTaskInterface()->AddTask([h, pts, a_from]() mutable {
			auto ap = h.get();
			if (!ap)
				return;
			pts.insert(pts.begin(), ap->GetPosition());
			auto& r = g_run;
			r = {};
			r.who = h;
			r.pts = std::move(pts);
			r.cum.assign(r.pts.size(), 0.f);
			for (std::size_t i = 1; i < r.pts.size(); ++i)
				r.cum[i] = r.cum[i - 1] + std::hypot(r.pts[i].x - r.pts[i - 1].x, r.pts[i].y - r.pts[i - 1].y);
			r.next = 1;
			r.progAt = g_now;
			r.on = r.cum.back() > 1.f;
			SKSE::log::info("quest run: {:08X} '{}' on a route of {} point(s) from point {}, {:.0f} long", ap->GetFormID(), ap->GetName(), r.pts.size() - 1, a_from,
				r.cum.back());
		});
		return true;
	}
	inline void QuestRunStop(RE::StaticFunctionTag*, RE::Actor*)
	{
		SKSE::GetTaskInterface()->AddTask([]() { Stop("the quest asked"); });
	}
	// QuestRunCarrot(akWho, akMarker): the marker his run package travels to - moved on ahead of him while the run is on (None: no carrot).
	// Call it after QuestRunRoute (or before: it is kept until a QuestRunStop / another call)
	inline void QuestRunCarrot(RE::StaticFunctionTag*, RE::Actor*, RE::TESObjectREFR* a_marker)
	{
		const auto h = a_marker ? a_marker->GetHandle() : RE::ObjectRefHandle{};
		SKSE::GetTaskInterface()->AddTask([h]() {
			g_carrot = h;
			auto m = h.get();
			SKSE::log::info("quest run: carrot {:08X}", m ? m->GetFormID() : 0u);
		});
	}
	inline bool Register(RE::BSScript::IVirtualMachine* vm)
	{
		vm->RegisterFunction("QuestRunRoute", "HiddenBladeBH", QuestRunRoute);
		vm->RegisterFunction("QuestRunStop", "HiddenBladeBH", QuestRunStop);
		vm->RegisterFunction("QuestRunCarrot", "HiddenBladeBH", QuestRunCarrot);
		return true;
	}
}
