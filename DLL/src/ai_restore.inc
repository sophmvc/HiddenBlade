	// ---- 11-12: an enemy's AI put back in step after we took it out of it -------------------------------------------------
	// kill did not come out: no weapon drawn, following the player.
	// What both had: their graph sent to its default state (IdleForceDefaultState: PrepVictim, the turn wait, a retry - the unarmed root) or held in the
	// cough idle, sent straight to the graph (the AI never knew of it), while the actor's own weapon state still said drawn - its combat AI then asks for
	// swings a sheathed graph does not take, and only closes in. Nothing put the two back together: the smoke's end only started combat on those no
	// longer in it, a dropped kill nothing at all.
	// RestoreAI: the idle ended, the weapon state set to what the graph is in (sheathed), its own packages, then - one that was fighting - combat on
	// the player and the weapon drawn for real. AiWatch looks at it for 6 s after (logged once a second) and draws again / un-sticks a draw if needed.
	struct AiWatch
	{
		RE::ActorHandle who;
		double          at = 0.;
		double          next = 0.;
		bool            fight = false;
		int             redraws = 0;
		double          drawSince = -1.;   // first seen wanting to draw / drawing
		const char*     why = "";
	};
	std::vector<AiWatch> g_aiWatch;   // main thread only

	std::string AiState(RE::Actor* a, RE::PlayerCharacter* pc)
	{
		using BF = RE::Actor::BOOL_FLAGS;
		const auto& rd = a->GetActorRuntimeData();
		auto* tgt = rd.currentCombatTarget.get().get();
		auto* pkg = a->GetCurrentPackage();
		int   st = -1;
		a->GetGraphVariableInt("iState", st);
		return fmt::format("combat {} on player {} hostile {} | weapon {} attack {} | moving {} {:.0f} from the player | package {:08X} | graph iState {} | calmed {} | "
						   "move blocked {} attack off {}",
			a->IsInCombat(), tgt == pc, a->IsHostileToActor(pc), static_cast<int>(a->AsActorState()->GetWeaponState()),
			static_cast<int>(a->AsActorState()->GetAttackState()), a->IsMoving(), a->GetPosition().GetDistance(pc->GetPosition()), pkg ? pkg->GetFormID() : 0, st,
			IsCalmed(a), rd.boolFlags.all(BF::kMovementBlocked), rd.boolFlags.all(BF::kAttackingDisabled));
	}

	// main thread. a_fight: was in the fight (or hostile when the smoke caught it) - back on the player. a_graph: its graph is ours (reset / a cough):
	// out of it, the weapon state to match
	void RestoreAI(RE::Actor* a, RE::PlayerCharacter* pc, bool a_fight, bool a_graph, const char* a_why)
	{
		if (!a || !pc || a->IsDead() || !a->Is3DLoaded() || a->IsInKillMove())
			return;
		const std::string before = AiState(a, pc);
		DropMarkers(a);   // a kill marker left on a victim that was never killed
		DispelArchetype(a, RE::EffectArchetypes::ArchetypeID::kCalm);   // 11-20: not CommonLib's (a 1.5.97-only ID inside it)
		if (a_graph) {
			if (auto* proc = a->GetActorRuntimeData().currentProcess)
				proc->StopCurrentIdle(a, true);
			a->NotifyAnimationGraph("IdleForceDefaultState");   // out of the cough (StopCurrentIdle does not end it) - the unarmed default
			a->AsActorState()->actorState2.weaponState = RE::WEAPON_STATE::kSheathed;   // what the graph is in now: a draw from here is a real one
		}
		a->EvaluatePackage(true, false);
		bool started = false;
		if (a_fight) {
			if (!a->IsInCombat() || a->GetActorRuntimeData().currentCombatTarget.get().get() != pc)
				started = a->StartCombat(pc);
			a->DrawWeaponMagicHands(true);
		}
		SKSE::log::info("ai: {:08X} '{}' put back ({}{}{}) | before: {}", a->GetFormID(), a->GetName(), a_why, a_fight ? (started ? ", combat started" : ", fighting") : "",
			a_graph ? ", graph reset, weapon state sheathed" : "", before);
		const auto h = a->GetHandle();
		std::erase_if(g_aiWatch, [&](const AiWatch& w) { return w.who == h; });
		AiWatch w;
		w.who = h;
		w.at = g_now;
		w.next = g_now + 1.;
		w.fight = a_fight;
		w.why = a_why;
		g_aiWatch.push_back(w);
	}

	void UpdateAiWatch(RE::PlayerCharacter* pc)
	{
		for (auto it = g_aiWatch.begin(); it != g_aiWatch.end();) {
			auto ap = it->who.get();
			auto* a = ap.get();
			if (!a || a->IsDead() || !a->Is3DLoaded() || a->IsInKillMove() || g_now - it->at > 6.) {
				it = g_aiWatch.erase(it);
				continue;
			}
			if (it->fight && g_now - it->at > 1.2) {
				const auto ws = a->AsActorState()->GetWeaponState();
				const bool wantDraw = ws == RE::WEAPON_STATE::kWantToDraw || ws == RE::WEAPON_STATE::kDrawing;
				if (wantDraw && it->drawSince < 0.)
					it->drawSince = g_now;
				if (!wantDraw)
					it->drawSince = -1.;
				if (wantDraw && g_now - it->drawSince > 1.5) {
					// the draw never finished: its graph was armed after all (the reset did not take it out of the stance) - the state to match
					a->AsActorState()->actorState2.weaponState = RE::WEAPON_STATE::kDrawn;
					it->drawSince = -1.;
					SKSE::log::info("ai: {:08X} '{}' stuck drawing for 1.5 s - weapon state set to drawn", a->GetFormID(), a->GetName());
				} else if (ws == RE::WEAPON_STATE::kSheathed && it->redraws < 2 && a->IsHostileToActor(pc)) {
					++it->redraws;
					if (!a->IsInCombat())
						a->StartCombat(pc);
					a->DrawWeaponMagicHands(true);
					SKSE::log::info("ai: {:08X} '{}' still weapon away {:.1f} s after - drawn again ({})", a->GetFormID(), a->GetName(), g_now - it->at, it->redraws);
				}
			}
			if (g_now >= it->next) {
				it->next += 1.;
				SKSE::log::info("ai: {:08X} '{}' +{:.0f} s after ({}): {}", a->GetFormID(), a->GetName(), g_now - it->at, it->why, AiState(a, pc));
			}
			++it;
		}
	}

	bool GraphSynced(RE::Actor* a)
	{
		bool b = false;
		a->GetGraphVariableBool("bIsSynced", b);
		return b;
	}

	// an actor left flagged in a killmove with none playing: the engine keeps it out of the fight (it only follows the player about - the
	// comment at the kill's end, 11-06) and refuses it any paired idle. Off, and put back in step
	void ClearStuckKillMove(RE::Actor* a, RE::PlayerCharacter* pc, const char* a_why)
	{
		a->GetActorRuntimeData().boolFlags.reset(RE::Actor::BOOL_FLAGS::kIsInKillMove);
		SKSE::log::info("ai: {:08X} '{}' still flagged in a killmove with none playing ({}) - let out of it", a->GetFormID(), a->GetName(), a_why);
		RestoreAI(a, pc, a->IsInCombat() || IsEnemy(a, pc), true, a_why);
	}

	// the safety net: anyone near enough to matter, the player's enemy, flagged in a killmove with no pair playing and no kill of the player's on,
	// for 2 s on end - whichever path of ours (or not ours) left it so. Twice a second
	std::unordered_map<RE::FormID, double> g_stuckSeen;   // main thread
	void UpdateStuckSweep(RE::PlayerCharacter* pc)
	{
		static double next = 0.;
		if (g_now < next)
			return;
		next = g_now + 0.5;
		if (g_killActive || g_airBusy) {
			g_stuckSeen.clear();
			return;
		}
		auto* pl = RE::ProcessLists::GetSingleton();
		if (!pl)
			return;
		const auto pp = pc->GetPosition();
		std::unordered_map<RE::FormID, double> seen;
		std::vector<RE::NiPointer<RE::Actor>> stuck;
		for (auto& h : pl->highActorHandles) {
			auto ap = h.get();
			auto* a = ap.get();
			if (!a || a == pc || a->IsDead() || !a->Is3DLoaded() || !a->IsInKillMove() || BhIsRecruit(a) || a->GetPosition().GetDistance(pp) > 4000.f)
				continue;
			if (GraphSynced(a) || a->AsActorState()->IsBleedingOut() || !(a->IsInCombat() || IsEnemy(a, pc)))
				continue;
			const auto it = g_stuckSeen.find(a->GetFormID());
			const double since = it == g_stuckSeen.end() ? g_now : it->second;
			if (g_now - since >= 2.0)
				stuck.push_back(ap);
			else
				seen[a->GetFormID()] = since;
		}
		g_stuckSeen = std::move(seen);
		for (auto& a : stuck)
			ClearStuckKillMove(a.get(), pc, "the sweep: 2 s flagged with no kill");
	}

	// the game is loading: what we noted belongs to the old one
	void AiForget()
	{
		{
			std::scoped_lock lk(g_mx);
			g_aiTouched.clear();
		}
		g_aiWatch.clear();
		g_stuckSeen.clear();
	}

	// victims we touched: once no kill is on them (dropped, refused for good, the leap given up, up again after a knockout), back in step
	void UpdateAiTouched(RE::PlayerCharacter* pc)
	{
		std::vector<std::pair<RE::NiPointer<RE::Actor>, std::pair<bool, bool>>> fix;   // who, (fight, graph)
		std::vector<RE::NiPointer<RE::Actor>> stuck;
		const bool ours = g_killActive || g_airBusy;   // a kill / a leap of the player's under way (it may hold anyone flagged)
		{
			std::scoped_lock lk(g_mx);
			const bool cloud = g_now <= g_smoke.until;
			for (auto it = g_aiTouched.begin(); it != g_aiTouched.end();) {
				auto ap = it->who.get();
				auto* a = ap.get();
				if (!a || a->IsDead() || !a->Is3DLoaded() || g_now - it->first > 180.) {   // killed, gone, or long past
					it = g_aiTouched.erase(it);
					continue;
				}
				if (a->IsInKillMove()) {
					// a kill has it (paired, or a double / high kill's B while the player's is on): wait. Flagged with none of that for 1 s: stuck
					if (ours || GraphSynced(a) || g_now - it->at < 1.0) {
						if (ours || GraphSynced(a))
							it->at = g_now;
						++it;
						continue;
					}
					stuck.push_back(ap);
					it = g_aiTouched.erase(it);
					continue;
				}
				if (a->AsActorState()->IsBleedingOut()) {   // knocked out: when it is up
					it->at = g_now;
					++it;
					continue;
				}
				// the smoke holds it again (still held, or let go for the kill but in the cloud: held again 2 s on) and lets it go itself when it is
				// gone (RestoreAI there). Let go and outside the cloud: nothing would hold it again - back in step here
				const float holdR = g_cfg.throwSmokeRadius + 60.f;
				if (cloud && std::any_of(g_smoke.choked.begin(), g_smoke.choked.end(), [&](const Choke& c) {
						return c.who == it->who && (!c.freed || a->GetPosition().GetDistance(g_smoke.pos) <= holdR);
					})) {
					it = g_aiTouched.erase(it);
					continue;
				}
				const bool pending = g_pending.armed && g_pending.target == it->who;
				const bool killing = g_kill.active && g_kill.target == it->who;
				const bool leaping = AirLeapVictim(it->who);   // 11-24 the air kill's: the player still in the air at it, its marker on since the leap
				if (pending || killing || leaping) {
					it->at = g_now;
					++it;
					continue;
				}
				if (g_now - it->at < 0.35) {   // a moment: the frame that starts the kill may be next
					++it;
					continue;
				}
				fix.push_back({ ap, { it->fought || a->IsInCombat(), it->graph } });
				it = g_aiTouched.erase(it);
			}
		}
		for (auto& a : stuck)
			ClearStuckKillMove(a.get(), pc, "no kill came of it");
		for (auto& [a, fg] : fix) {
			RestoreAI(a.get(), pc, fg.first, fg.second, "no kill came of it");
			if (!a->IsDead() && !NeedleAsleep(a.get()) && KnockedDown(a.get()))   // 12-08 b left on the floor: watched until it is up
				DownWatchAdd(a.get(), "a kill that came to nothing");
		}
		UpdateAiWatch(pc);
		UpdateStuckSweep(pc);
	}
