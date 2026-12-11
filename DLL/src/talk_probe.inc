// nothing"). The logs of that session show the last dialogue at 23:03:21, none after the Templar fight, the crosshair still
// picking actors (another mod's crosshair event fired on a follower), no menu left open, the player out of the kill - and not why.
// A probe, nothing else. It changes nothing in the game.
// 11-20 the first one (activate down on a living actor under the crosshair, no dialogue 0.6 s later -> the log) wrote nothing in the
// user's next try: either the press never came as "Activate" or the crosshair held no actor - it could not say which. Now every
// press of gamepad A / keyboard E / whatever comes as "Activate" is one line (what the game called the press, what the crosshair
// holds, who stands in front), and 0.6 s later what came of it; when no dialogue opened, the player's, that actor's and the dialogue
// manager's state as before. Once every 1.5 s at most.
namespace TalkProbe
{
	struct Press
	{
		std::string   event;
		int           device = 0;
		std::uint32_t id = 0;
		bool          activate = false;
	};
	std::mutex          mx;
	Press               latest;
	bool                have = false;       // a press waits for Tick (the input thread -> the main thread)
	double              pressAt = -1., lastLog = -100.;
	RE::ObjectRefHandle aimed;
	bool                said = false;

	// any button going down, with whether its user event is "Activate"
	void OnButton(const RE::ButtonEvent* b, bool a_activate)
	{
		if (!g_cfg.talkProbe)
			return;
		const auto dev = b->GetDevice();
		const auto id = b->GetIDCode();
		if (!a_activate && !(dev == RE::INPUT_DEVICE::kGamepad && id == 0x1000) && !(dev == RE::INPUT_DEVICE::kKeyboard && id == 0x12))
			return;
		std::scoped_lock lk(mx);
		latest = { b->QUserEvent().c_str(), static_cast<int>(dev), id, a_activate };
		have = true;
	}

	std::string Branches(const RE::BSTArray<RE::BGSDialogueBranch*>& a_list)
	{
		std::string s = fmt::format("{}", a_list.size());
		int n = 0;
		for (auto* b : a_list) {
			if (!b || ++n > 8)
				continue;
			s += fmt::format(" [{:08X} flags {} quest {:08X} '{}']", b->GetFormID(), b->flags.underlying(), b->quest ? b->quest->GetFormID() : 0,
				b->quest ? b->quest->GetFormEditorID() : "");
		}
		return s;
	}
	std::string Ref(const RE::ObjectRefHandle& h)
	{
		auto p = h.get();
		return p ? fmt::format("{:08X} '{}' (form type {})", p->GetFormID(), p->GetName(), p->GetBaseObject() ? static_cast<int>(p->GetBaseObject()->GetFormType()) : -1) :
		           std::string("nothing");
	}
	std::string Menus(RE::UI* ui)
	{
		std::string menus;
		for (auto& m : ui->menuStack)
			if (m)
				for (auto& [name, entry] : ui->menuMap)
					if (entry.menu.get() == m.get())
						menus += fmt::format(" {}", name.c_str());
		return menus;
	}

	void Tick(RE::PlayerCharacter* pc)   // every frame, main thread
	{
		if (!g_cfg.talkProbe)
			return;
		if (!said) {
			said = true;
			SKSE::log::info("talk probe: on (gamepad A / keyboard E / any press the game calls Activate is logged)");
		}
		auto* ui = RE::UI::GetSingleton();
		if (!ui)
			return;
		// 11-20 what the wider probe found: "controls FFFFFFFB (activate false)" - the Activate control itself was switched off (the game
		// then gives A / E no user event at all) and the save kept it. Not by whom: every change of it is a line from now on, with the
		// time to hold against the other logs
		if (auto* cm0 = RE::ControlMap::GetSingleton()) {
			static int lastAct = -1;
			const int  act = cm0->IsActivateControlsEnabled() ? 1 : 0;
			if (act != lastAct) {
				if (lastAct >= 0 || !act)
					SKSE::log::info("talk probe: the Activate control is {} now (controls {:08X}{}) | player sit {} furniture {:X} combat {} killmove {} | paused {} menus:{}",
						act ? "ON" : "OFF", static_cast<std::uint32_t>(cm0->GetRuntimeData().enabledControls.underlying()), lastAct < 0 ? ", as loaded" : "",
						static_cast<int>(pc->AsActorState()->GetSitSleepState()), pc->GetOccupiedFurniture().native_handle(), pc->IsInCombat(), pc->IsInKillMove(),
						ui->GameIsPaused(), Menus(ui));
				lastAct = act;
			}
		}
		Press p;
		bool  got = false;
		{
			std::scoped_lock lk(mx);
			if (have) {
				p = latest;
				have = false;
				got = true;
			}
		}
		if (got && pressAt < 0. && g_now - lastLog >= 1.5) {
			lastLog = g_now;
			auto* cp = RE::CrosshairPickData::GetSingleton();
			RE::ObjectRefHandle ch, cha;
			if (cp) {
				ch = cp->GetActiveTarget();
				cha = cp->target[1];   // SE: targetActor is at +08 (this build's header lays the members out as VR's arrays of three)
			}
			// who stands in front (the nearest living actor within 250 units, 50 deg of the player's facing)
			RE::Actor* front = nullptr;
			float      frontD = 250.f;
			if (auto* pl = RE::ProcessLists::GetSingleton())
				for (auto& h : pl->highActorHandles) {
					auto  ap = h.get();
					auto* a = ap.get();
					if (!a || a == pc || a->IsDead() || !a->Is3DLoaded())
						continue;
					const float d = a->GetPosition().GetDistance(pc->GetPosition());
					if (d < frontD && std::abs(pc->GetHeadingAngle(a->GetPosition(), false)) <= 50.f) {
						frontD = d;
						front = a;
					}
				}
			auto* cm = RE::ControlMap::GetSingleton();
			auto* pcl = RE::PlayerControls::GetSingleton();
			std::string ctx;
			if (cm)
				for (auto c : cm->GetRuntimeData().contextPriorityStack)
					ctx += fmt::format(" {}", static_cast<int>(c));
			SKSE::log::info("talk probe: PRESS device {} id {:X} comes as '{}' (activate: {}) | crosshair holds {} / actor {} | in front: {} | paused {} menus:{} | "
				"input contexts:{} text entry {} ignore kb/mouse {} | activate handler on {} block player input {}",
				p.device, p.id, p.event, p.activate, Ref(ch), Ref(cha), front ? fmt::format("{:08X} '{}' at {:.0f}", front->GetFormID(), front->GetName(), frontD) : std::string("nobody"),
				ui->GameIsPaused(), Menus(ui), ctx, cm ? static_cast<int>(cm->GetRuntimeData().textEntryCount) : -1, cm && cm->GetRuntimeData().ignoreKeyboardMouse,
				pcl && pcl->activateHandler && pcl->activateHandler->IsInputEventHandlingEnabled(), pcl && pcl->blockPlayerInput);
			auto  t = ch.get();
			auto* a = t ? t->As<RE::Actor>() : nullptr;
			if (!a || a == pc || a->IsDead())
				a = front;   // not under the crosshair: the one in front then, to see what it is like
			if (a && !ui->GameIsPaused()) {
				aimed = a->GetHandle();
				pressAt = g_now;
			}
		}
		if (pressAt < 0. || g_now - pressAt < 0.6)
			return;
		pressAt = -1.;
		auto tp = aimed.get();
		auto* a = tp ? tp->As<RE::Actor>() : nullptr;
		if (!a)
			return;
		if (ui->IsMenuOpen(RE::DialogueMenu::MENU_NAME) || ui->GameIsPaused()) {
			SKSE::log::info("talk probe: 0.6 s later {} - menus:{}", ui->IsMenuOpen(RE::DialogueMenu::MENU_NAME) ? "the dialogue is open" : "the game is paused (a menu)", Menus(ui));
			return;
		}
		const auto* ps = pc->AsActorState();
		const auto& pf = pc->GetPlayerRuntimeData().playerFlags;
		auto*       cm = RE::ControlMap::GetSingleton();
		SKSE::log::info("talk probe: no dialogue 0.6 s later with {:08X} '{}'. PLAYER combat {} sneaking {} killmove {} life {} sit {} knock {} weapon {} attack {} ghost {} "
			"ai-driven {}/{}/{} flags {:08X} bits {:08X} | controls {:04X} (activate {}, menu {}, movement {}) | kill active {} air {} holds {} disguise {}",
			a->GetFormID(), a->GetName(), pc->IsInCombat(), pc->IsSneaking(), pc->IsInKillMove(), static_cast<int>(ps->GetLifeState()),
			static_cast<int>(ps->GetSitSleepState()), static_cast<int>(ps->GetKnockState()), static_cast<int>(ps->GetWeaponState()),
			static_cast<int>(ps->GetAttackState()), pc->IsGhost(), static_cast<bool>(pf.aiControlledToPos), static_cast<bool>(pf.aiControlledFromPos),
			static_cast<bool>(pf.aiControlledPackage), pc->GetActorRuntimeData().boolFlags.underlying(), pc->GetActorRuntimeData().boolBits.underlying(),
			cm ? static_cast<std::uint32_t>(cm->GetRuntimeData().enabledControls.underlying()) : 0u, cm && cm->IsActivateControlsEnabled(), cm && cm->IsMenuControlsEnabled(),
			cm && cm->IsMovementControlsEnabled(), g_killActive.load(), g_airBusy.load(), g_holds.size(), Disguise::on.load());
		const auto* as = a->AsActorState();
		auto*       pkg = a->GetCurrentPackage();
		auto*       scene = a->GetCurrentScene();
		auto*       race = a->GetRace();
		SKSE::log::info("talk probe: TARGET can talk to the player {} | combat {} hostile {} life {} killmove {} sit {} knock {} child {} ghost {} teammate {} 3D {} {:.0f} away | "
			"scene {:08X} package {:08X} type {} | race allows dialogue {} | flags {:08X} bits {:08X}",
			a->CanTalkToPlayer(), a->IsInCombat(), a->IsHostileToActor(pc), static_cast<int>(as->GetLifeState()), a->IsInKillMove(), static_cast<int>(as->GetSitSleepState()),
			static_cast<int>(as->GetKnockState()), a->IsChild(), a->IsGhost(), a->IsPlayerTeammate(), a->Is3DLoaded(), a->GetPosition().GetDistance(pc->GetPosition()),
			scene ? scene->GetFormID() : 0, pkg ? pkg->GetFormID() : 0, pkg ? static_cast<int>(pkg->packData.packType.underlying()) : -1,
			race && race->data.flags.any(RE::RACE_DATA::Flag::kAllowPCDialogue), a->GetActorRuntimeData().boolFlags.underlying(), a->GetActorRuntimeData().boolBits.underlying());
		if (auto* mtm = RE::MenuTopicManager::GetSingleton())
			SKSE::log::info("talk probe: DIALOGUE manager menu open {} speaker {} last speaker {} greeting {} force goodbye {} shut {} waiting {} | blocking branches {} | "
				"top-level branches {} | menus open:{}",
				mtm->menuOpen, Ref(mtm->speaker), Ref(mtm->lastSpeaker), mtm->isGreetingPlayer, mtm->forceGoodbye, mtm->shutMenu, mtm->waitingToAdvance,
				Branches(mtm->blockingBranches), mtm->topLevelBranches.size(), Menus(ui));
	}
}
