// furniture (a lever-type marker, OAR swaps mt_leverfloorpull by CurrentFurniture, the motion and the exit written in the clip) where the
// ladder is and has the player use it. Before building our own, three things tried with EVG's own markers (nothing new: no clip, no model,
// no record): [GrappleTest] iFurnTest (0 off) - LB + RB then runs the test instead of the rope:
//   1 E1: EVG's ledge marker (0x891) at the feet, facing the camera's way - does its clip play from the start to its end, the exit on time,
//         the stick held off, a hit cut it?
//   2 E2: EVG's tall ladder marker (0xF1D) 200 over the head, in the air - does the player go into it there?
//   3 E3: the tall ladder marker at the feet, then moved every frame (up 60/s, aside 40/s) while the player uses it - does the player follow?
//   4 E4 (11-24): the tall ladder marker at the feet; the player in it moved up by the DLL (200/s for 3 s, the marker left) - does the furniture
// Logged every 0.1 s ("furn test"): the player's place, off the marker, in the air, the sit state; every 0.5 s what plays (the clip probe).
// The marker away when the player is out of it again or after 8 s

struct FurnTest
{
	int                 mode = 0;   // 0 none running
	RE::ObjectRefHandle ref;
	RE::NiPoint3        at;         // where it was put
	double              t0 = 0., logAt = 0., probeAt = 0.;
	bool                activated = false, wasIn = false;
	double              liftT0 = -1.;   // E4: the lift's start
	int                 step = 0;       // 11-25 E5: the steps done
	RE::NiPoint3        lift0;
};
FurnTest g_ft;

void FurnTestEnd(const char* a_why)
{
	if (auto r = g_ft.ref.get()) {
		r->Disable();
		r->SetDelete(true);
	}
	if (g_ft.mode)
		SKSE::log::info("grapple: furn test {} over ({}) after {:.2f} s", g_ft.mode, a_why, g_now - g_ft.t0);
	if (g_ft.mode == 5)   // 11-25 E5: our rank off
		if (auto* pc = RE::PlayerCharacter::GetSingleton())
			SetRank(pc, kCNone);
	if ((g_ft.mode == 4 || g_ft.mode == 5) && g_ft.liftT0 >= 0.)   // 11-24 QA: lifted - put back down where the lift started (was: dropped from up to 600)
		if (auto* pc = RE::PlayerCharacter::GetSingleton()) {
			pc->SetPosition(g_ft.lift0, true);
			ResetFall(pc, g_ft.lift0.z);
		}
	g_ft = {};
}

bool FurnTestStart(RE::PlayerCharacter* pc)   // LB + RB with iFurnTest on: true = taken (no rope)
{
	if (g_furnTestIni <= 0)
		return false;
	if (g_furnTestIni == 5 && !pc->AsActorState()->actorState1.sneaking)
		return false;   // 11-25 E5 only while sneaking: standing, the rope as usual (both tried in one go)
	FurnTestEnd("a new one");
	auto* dh = RE::TESDataHandler::GetSingleton();
	auto* cell = pc->GetParentCell();
	const RE::FormID id = g_furnTestIni == 1 ? 0x891 : 0xF1D;
	auto* base = dh ? dh->LookupForm<RE::TESFurniture>(id, "EVGAnimatedTraversal.esl") : nullptr;
	if (!base || !cell) {
		SKSE::log::info("grapple: furn test {} - EVG's marker {:X} not found (EVGAnimatedTraversal.esl loaded?)", g_furnTestIni, id);
		GrappleNote("Rope launcher test: EVG's furniture not found (EVGAnimatedTraversal.esl not loaded?)");
		return true;
	}
	RE::NiPoint3 cf, cr;
	CamFlat(pc, cf, cr);
	auto at = pc->GetPosition();
	if (g_furnTestIni == 2)
		at.z += 200.f;
	auto h = dh->CreateReferenceAtLocation(base, at, RefAngles(cf, cr), cell, pc->GetWorldspace(), nullptr, nullptr, RE::ObjectRefHandle(), false, true);
	if (!h.get()) {
		SKSE::log::info("grapple: furn test {} - the marker could not be placed", g_furnTestIni);
		return true;
	}
	g_ft.mode = g_furnTestIni;
	g_ft.ref = h;
	g_ft.at = at;
	g_ft.t0 = g_now;
	SKSE::log::info("grapple: furn test {} - {} placed at ({:.0f} {:.0f} {:.0f}){}, activated in 0.15 s", g_ft.mode, g_furnTestIni == 1 ? "the ledge marker" : "the tall ladder marker",
		at.x, at.y, at.z, g_furnTestIni == 2 ? " (200 over the head)" : "");
	return true;
}

void FurnTestTick(RE::PlayerCharacter* pc, float dt)
{
	if (!g_ft.mode)
		return;
	auto ref = g_ft.ref.get();
	if (!ref) {
		FurnTestEnd("the marker gone");
		return;
	}
	const double t = g_now - g_ft.t0;
	if (!g_ft.activated) {
		if (t < 0.15)   // its 3D in first (Dynamic Climbable Ladders waits 0.1 s too)
			return;
		g_ft.activated = true;
		const bool took = ref->ActivateRef(pc, 0, nullptr, 1, false);
		SKSE::log::info("grapple: furn test {} - activated ({}), its 3D {}", g_ft.mode, took ? "taken" : "NOT taken", ref->Get3D() ? "in" : "not in yet");
		ClipFix::Log(pc, "furn test", t);
		return;
	}
	if (g_ft.mode == 3 && t < 5.) {   // E3: the marker moved under the player
		g_ft.at = g_ft.at + RE::NiPoint3{ 0.f, 0.f, 60.f * dt };
		RE::NiPoint3 cf, cr;
		CamFlat(pc, cf, cr);
		g_ft.at = g_ft.at + cr * (40.f * dt);
		ref->SetPosition(g_ft.at);
	}
	const auto st = pc->AsActorState()->GetSitSleepState();
	const bool in = st != RE::SIT_SLEEP_STATE::kNormal;
	if (g_now >= g_ft.logAt) {
		g_ft.logAt = g_now + 0.1;
		const auto p = pc->GetPosition();
		const auto m = ref->GetPosition();
		SKSE::log::info("grapple: furn test {} +{:.2f} s: the player ({:.0f} {:.0f} {:.0f}), the marker ({:.0f} {:.0f} {:.0f}) {:.0f} off, {}in the air, sit state {}",
			g_ft.mode, t, p.x, p.y, p.z, m.x, m.y, m.z, p.GetDistance(m), pc->IsInMidair() ? "" : "not ", static_cast<int>(st));
	}
	if (g_now >= g_ft.probeAt) {
		g_ft.probeAt = g_now + 0.5;
		ClipFix::Log(pc, "furn test", t);
	}
	if (in)
		g_ft.wasIn = true;
	if (g_ft.mode == 4 && g_ft.wasIn && in && t < 6.) {   // 11-24 QA: only while in it   // E4: the player moved up while in it (the marker where it is)
		if (g_ft.liftT0 < 0.) {
			g_ft.liftT0 = g_now;
			g_ft.lift0 = pc->GetPosition();
			SKSE::log::info("grapple: furn test 4 - the player in it: lifted from here (200 / s, 3 s)");
		}
		const float k = static_cast<float>(std::min(g_now - g_ft.liftT0, 3.));
		pc->SetPosition(g_ft.lift0 + RE::NiPoint3{ 0.f, 0.f, 200.f * k }, true);
	}
	if (g_ft.mode == 5 && g_ft.wasIn) {
		if (g_ft.liftT0 < 0.) {
			g_ft.liftT0 = g_now;
			g_ft.lift0 = pc->GetPosition();
			g_ft.step = 0;
			SetRank(pc, 60);
			SKSE::log::info("grapple: furn test 5 - in it: rank 60 (a one-shot of ours), lifted from here (150 / s)");
			ClipFix::Log(pc, "furn test 5 rank 60", 0.);
		}
		const double lt = g_now - g_ft.liftT0;
		if (in && lt < 4.)
			pc->SetPosition(g_ft.lift0 + RE::NiPoint3{ 0.f, 0.f, 150.f * static_cast<float>(lt) }, true);
		const auto due = [&](int a_step, double a_t) { return g_ft.step == a_step && lt >= a_t; };
		const auto restartLever = [&]() {   // the furniture slot's clip generators' time back to 0 (as ClipFix::Restart does the fall's)
			ClipFix::ForClips(pc, [](RE::hkbClipGenerator* c) {
				const char* a = c->animationName.c_str();
				if (!a)
					return;
				std::string s(a);
				for (auto& ch : s)
					ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
				if (s.find("leverfloorpull") == std::string::npos)
					return;
				c->localTime = 0.f;
				if (c->animationControl)
					c->animationControl->localTime = 0.f;
			});
		};
		if (due(0, 0.15)) {
			++g_ft.step;
			ClipFix::Log(pc, "furn test 5 rank 60", lt);
		} else if (due(1, 1.0)) {
			++g_ft.step;
			SetRank(pc, 61);
			ClipFix::Log(pc, "furn test 5 -> rank 61 (not restarted)", lt);
		} else if (due(2, 1.15)) {
			++g_ft.step;
			ClipFix::Log(pc, "furn test 5 rank 61", lt);
		} else if (due(3, 1.8)) {
			++g_ft.step;
			SetRank(pc, 60);
			restartLever();
			ClipFix::Log(pc, "furn test 5 -> rank 60 (restarted)", lt);
		} else if (due(4, 1.95)) {
			++g_ft.step;
			ClipFix::Log(pc, "furn test 5 rank 60 again", lt);
		} else if (due(5, 2.6)) {
			++g_ft.step;
			const bool ok = pc->NotifyAnimationGraph("IdleFurnitureExit");
			SKSE::log::info("grapple: furn test 5 - exit 1: IdleFurnitureExit sent ({}), sit state {}", ok ? "taken" : "NOT taken", static_cast<int>(st));
		} else if (due(6, 3.2)) {
			++g_ft.step;
			if (in) {
				const bool ok = pc->NotifyAnimationGraph("IdleForceDefaultState");
				SKSE::log::info("grapple: furn test 5 - still in: exit 2: IdleForceDefaultState sent ({}), sit state {}", ok ? "taken" : "NOT taken", static_cast<int>(st));
			}
		} else if (due(7, 3.8)) {
			++g_ft.step;
			if (in) {
				ref->Disable();
				SKSE::log::info("grapple: furn test 5 - still in: exit 3: the furniture disabled, sit state {}", static_cast<int>(st));
			}
		}
	}
	if ((g_ft.wasIn && !in && t > 0.5) || t > 8.)
	{
		if (g_ft.mode == 5)
			SKSE::log::info("grapple: furn test 5 - out at step {} ({:.2f} s after the lift began), sit state {}", g_ft.step, g_now - g_ft.liftT0, static_cast<int>(st));
		FurnTestEnd(t > 8. ? "8 s" : "the player out of it");
	}
}
