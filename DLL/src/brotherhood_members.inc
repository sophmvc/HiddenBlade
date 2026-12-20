		// The list lives in Papyrus (HBBH_Roster: arrays, so the members stay persistent); what the DLL needs is on the NPCs:
		//   HB_BrotherhoodMemberFaction 0xA04 rank = the Brotherhood level 1-10
		//   HB_BhStateFaction 0xA55 rank bits (the scripts): 1 excluded from LT+Y, 2 away on a contract, 4 the robe when called, 8 resting, 16 persuaded
		//   HB_BhRoleFaction 0xA56 rank: 1 assassin, 2 warrior, 3 mage, 4 no fighter, 9 evil
		//   HB_BhTempFaction 0xA57 rank bits (the DLL, while one is called): 1 made essential by us, 2 the level buff on
		// HB_BhActive 0xA54 (dialogue / the power go by it) = cfg.enable && (HB_BhOpen 0xA53 set by Ezio's 4th quest ||
		// HiddenBlade_Ezio.esp|0x801 'Craft without Ezio's quest'). Lent while called: 0xA5C robe / 0xA5D hood / 0xA5E bracer / 0xA5F sword
		// (copies of the recruits' own, so taking them back never strips what a member owns: Laura's robe is 0xA43)
		RE::TESGlobal*  g_bhOpen = nullptr;
		RE::TESGlobal*  g_bhActive = nullptr;
		RE::TESGlobal*  g_ezioCraft = nullptr;
		RE::TESFaction* g_stateFaction = nullptr;
		RE::TESFaction* g_roleFaction = nullptr;
		RE::TESFaction* g_tempFaction = nullptr;
		RE::SpellItem*  g_bhPower = nullptr;
		RE::TESObjectARMO* g_lendRobe = nullptr;
		RE::TESObjectARMO* g_lendHood = nullptr;
		RE::TESObjectARMO* g_lendBracer = nullptr;
		RE::TESObjectWEAP* g_lendSword = nullptr;
		RE::BGSKeyword*    g_kwBracer = nullptr;   // HB_HiddenBladeKW 0x800: on every bracer of ours
		RE::BGSListForm*   g_uniform = nullptr;    // 12-19 HB_BhUniform 0xA61: the Brotherhood's uniform (the roster script fills it)
		bool            g_active = false;
		double          g_activeAt = -1e9;
		// home markers (XMarkers the roster placed, one per member): where a member goes back to - known after a load too
		std::unordered_map<RE::FormID, RE::ObjectRefHandle> g_homes;   // under g_memMx
		bool            g_rosterSynced = false;                         // the roster told us its homes since the load
		double          g_loadAt = 0.;
		std::vector<RE::ActorHandle> g_strayMembers;                    // from the save, cleaned, waiting for their home marker

		enum StateBit : int { kStExcluded = 1, kStAway = 2, kStRobe = 4, kStResting = 8, kStPersuaded = 16 };
		// 11-19 QA: rank = bits | (the buff's level << 3) - a level-up during the call must not undo more than was given
		enum TempBit : int { kTmpEssential = 1, kTmpBuff = 2, kTmpRobe = 4, kTmpCamp = 0 };   // 12-19 QA: kTmpCamp = dressed at the camp (rank 0: the scripts read "> 0" as called)
		enum Role : int { kRoleNone = 0, kRoleAssassin = 1, kRoleWarrior = 2, kRoleMage = 3, kRoleNoFighter = 4, kRoleEvil = 9, kRoleSerana = 21 };

		int Rank(RE::Actor* a, RE::TESFaction* f)
		{
			if (!a || !f || !a->IsInFaction(f))
				return -1;
			return a->GetFactionRank(f, false);
		}
		int Bits(RE::Actor* a, RE::TESFaction* f) { return std::max(0, Rank(a, f)); }
		int MemberLevel(RE::Actor* a) { return std::clamp(Rank(a, g_memberFaction), 1, 10); }

		void RegisterDialogueSink();   // below, after the assessment
		void MembersInit()
		{
			g_bhOpen = Look<RE::TESGlobal>(0xA53);
			g_bhActive = Look<RE::TESGlobal>(0xA54);
			g_stateFaction = Look<RE::TESFaction>(0xA55);
			g_roleFaction = Look<RE::TESFaction>(0xA56);
			g_tempFaction = Look<RE::TESFaction>(0xA57);
			g_bhPower = Look<RE::SpellItem>(0xA5B);
			g_lendRobe = Look<RE::TESObjectARMO>(0xA5C);
			g_lendHood = Look<RE::TESObjectARMO>(0xA5D);
			g_lendBracer = Look<RE::TESObjectARMO>(0xA5E);
			g_lendSword = Look<RE::TESObjectWEAP>(0xA5F);
			g_kwBracer = Look<RE::BGSKeyword>(0x800);
			g_uniform = Look<RE::BGSListForm>(0xA61);
			auto* dh = RE::TESDataHandler::GetSingleton();
			g_ezioCraft = dh && dh->LookupModByName("HiddenBlade_Ezio.esp") ? dh->LookupForm<RE::TESGlobal>(0x801, "HiddenBlade_Ezio.esp") : nullptr;
			RegisterDialogueSink();
			SKSE::log::info("brotherhood members: {} (open {} active {} factions {}/{}/{} power {} lent {}/{}/{}/{}; Ezio's craft switch {})",
				g_bhActive && g_stateFaction && g_tempFaction ? "ready" : "OFF - the ESP is older", g_bhOpen != nullptr, g_bhActive != nullptr,
				g_stateFaction != nullptr, g_roleFaction != nullptr, g_tempFaction != nullptr, g_bhPower != nullptr, g_lendRobe != nullptr, g_lendHood != nullptr,
				g_lendBracer != nullptr, g_lendSword != nullptr, g_ezioCraft ? "found" : "none");
		}

		// the brotherhood open: Ezio's 4th quest, or the MCM's 'Craft without Ezio's quest'; never in a build with the switch off
		bool ComputeActive()
		{
			if (!cfg.enable || !g_bhActive)
				return false;
			return (g_bhOpen && g_bhOpen->value >= 1.f) || (g_ezioCraft && g_ezioCraft->value >= 1.f) || HbNoQuests();
		}

		// every second on the main thread: HB_BhActive written, the power given / taken back
		void LookedAt(RE::Actor* a);   // below, after the assessment
		void RecruitCountTick();   // brotherhood.inc, after ScanMembers
		void MembersTick(RE::PlayerCharacter* pc)
		{
			if (g_now - g_activeAt < 1.0)
				return;
			g_activeAt = g_now;
			RecruitCountTick();   // 11-21
			const bool act = ComputeActive();
			if (act != g_active)
				SKSE::log::info("brotherhood members: {}", act ? "open (the power, the dialogue, members on LT+Y)" : "closed");
			g_active = act;
			if (g_bhActive)
				g_bhActive->value = act ? 1.f : 0.f;
			if (act)
				if (auto* cp = RE::CrosshairPickData::GetSingleton())
					if (auto t = cp->GetActiveTarget().get())
						if (auto* ta = t->As<RE::Actor>(); ta && !ta->IsDead())
							LookedAt(ta);
			if (pc && g_bhPower) {
				const bool has = pc->HasSpell(g_bhPower);
				if (act && !has)
					pc->AddSpell(g_bhPower);
				else if (!act && has)
					pc->RemoveSpell(g_bhPower);
			}
		}

		// in this scene: loaded and here (the same interior / within fSceneRadius outside) - it would be seen vanishing to make its kill
		bool InScene(RE::Actor* a, RE::PlayerCharacter* pc)
		{
			if (!a || !pc || !a->Is3DLoaded() || a->IsDisabled())
				return false;
			auto* ac = a->GetParentCell();
			auto* pcc = pc->GetParentCell();
			if (!ac || !pcc)
				return false;
			if (pcc->IsInteriorCell())
				return ac == pcc;
			return !ac->IsInteriorCell() && a->GetWorldspace() == pc->GetWorldspace() && a->GetPosition().GetDistance(pc->GetPosition()) < cfg.sceneRadius;
		}

		// can LT + Y call this member now (on top of PickMember's own tests)
		bool MemberCallable(RE::Actor* a, RE::PlayerCharacter* pc, const char** why)
		{
			const int st = Bits(a, g_stateFaction);
			if (st & kStExcluded)
				return *why = "excluded", false;
			if (st & kStAway)
				return *why = "away on a contract", false;
			if (st & kStResting)
				return *why = "resting", false;
			if (InScene(a, pc))
				return *why = "here already (in this scene)", false;
			return true;
		}

		float BaseAV(RE::Actor* a, RE::ActorValue v)
		{
			auto* o = a->AsActorValueOwner();
			return o ? o->GetBaseActorValue(v) : 0.f;
		}
		int AssessRole(RE::Actor* a)
		{
			using AV = RE::ActorValue;
			const float sneak = BaseAV(a, AV::kSneak);
			const float fight = std::max({ BaseAV(a, AV::kOneHanded), BaseAV(a, AV::kTwoHanded), BaseAV(a, AV::kArchery), BaseAV(a, AV::kBlock), BaseAV(a, AV::kHeavyArmor) });
			const float magic = std::max({ BaseAV(a, AV::kDestruction), BaseAV(a, AV::kConjuration), BaseAV(a, AV::kAlteration), BaseAV(a, AV::kIllusion), BaseAV(a, AV::kRestoration) });
			bool rogueClass = false;
			if (auto* npc = a->GetActorBase(); npc && npc->npcClass) {
				std::string ed = npc->npcClass->GetFormEditorID() ? npc->npcClass->GetFormEditorID() : "";
				std::transform(ed.begin(), ed.end(), ed.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
				for (const char* k : { "thief", "assassin", "nightblade", "scout", "rogue", "archer" })
					if (ed.find(k) != std::string::npos)
						rogueClass = true;
			}
			if (sneak >= 40.f || (rogueClass && sneak >= 25.f))
				return kRoleAssassin;
			if (a->GetLevel() < 8 || (fight < 30.f && magic < 30.f))
				return kRoleNoFighter;
			return magic > fight ? kRoleMage : kRoleWarrior;
		}
		int InitialLevel(RE::Actor* a, bool persuaded)
		{
			using AV = RE::ActorValue;
			const float score = 0.6f * BaseAV(a, AV::kSneak) + 0.25f * std::max(BaseAV(a, AV::kOneHanded), BaseAV(a, AV::kArchery)) +
			                    0.15f * std::min(a->GetLevel() * 2.f, 100.f);
			int lv = std::clamp(1 + static_cast<int>(score / 15.f), 1, 5);
			if (persuaded)
				lv = std::max(1, lv - 1);
			return lv;
		}
		float XpNeed(int level) { return 50.f + 50.f * level; }

		// crime and is aggressive, or on this list: Eola (Namira's cannibal), the cannibal cult, necromancers, warlocks
		constexpr RE::FormID kEvilNPCs[] = { 0x01990F };                       // Skyrim.esm Eola
		constexpr RE::FormID kEvilFactions[] = { 0x08942F, 0x034B74, 0x026724 };   // DA11CannibalFaction, NecromancerFaction, WarlockFaction
		// follower mod) so they never report the player. A follower / hireling (potential, current or dismissed) or a teammate is judged by the
		// list above only, never by its morality
		constexpr RE::FormID kFollowerFactions[] = { 0x05C84D, 0x05C84E, 0x05C84C, 0x0BCC9A, 0x0BD738 };   // Potential / Current / Dismissed Follower, Potential / Current Hireling
		bool IsFollowerKind(RE::Actor* a)
		{
			if (a->IsPlayerTeammate())
				return true;
			for (auto id : kFollowerFactions)
				if (auto* f = RE::TESForm::LookupByID<RE::TESFaction>(id); f && a->IsInFaction(f))
					return true;
			return false;
		}
		bool IsEvil(RE::Actor* a)
		{
			if (auto* npc = a->GetActorBase())
				for (auto id : kEvilNPCs)
					if (npc->GetFormID() == id || (npc->faceNPC && npc->faceNPC->GetFormID() == id))
						return true;
			for (auto id : kEvilFactions)
				if (auto* f = RE::TESForm::LookupByID<RE::TESFaction>(id); f && a->IsInFaction(f))
					return true;
			if (IsFollowerKind(a))
				return false;
			return BaseAV(a, RE::ActorValue::kMorality) < 0.5f && BaseAV(a, RE::ActorValue::kAggression) >= 1.f;
		}
		bool IsSerana(RE::Actor* a)
		{
			static RE::TESNPC* serana = [] {
				auto* dh = RE::TESDataHandler::GetSingleton();
				return dh && dh->LookupModByName("Dawnguard.esm") ? dh->LookupForm<RE::TESNPC>(0x002B6C, "Dawnguard.esm") : nullptr;
			}();
			auto* npc = a ? a->GetActorBase() : nullptr;
			return serana && npc && (npc == serana || npc->faceNPC == serana);
		}
		bool IsCicero(RE::Actor* a)
		{
			auto* npc = a ? a->GetActorBase() : nullptr;
			for (auto* n : { npc, npc ? npc->faceNPC : nullptr })
				if (n && n->GetFile(0) && std::string_view(n->GetFile(0)->GetFilename()) == "Skyrim.esm")
					for (RE::FormID id : { 0x01BDB1u, 0x0550F0u, 0x09BCAFu })
						if ((n->GetFormID() & 0xFFFFFF) == id)
							return true;
			return false;
		}
		int AssessFull(RE::Actor* a) { return IsSerana(a) ? kRoleSerana : (!IsCicero(a) && IsEvil(a)) ? kRoleEvil : AssessRole(a); }
		// the role for chance / details: the dialogue's own values (Serana 21) assessed from skills
		int RoleForSkill(RE::Actor* a)
		{
			const int r = Rank(a, g_roleFaction);
			return r <= 0 || r == kRoleSerana ? AssessRole(a) : r;
		}
		// the role written where the dialogue's conditions read it (HB_BhRoleFaction rank); a member keeps the one it joined with
		int AssessInto(RE::Actor* a)
		{
			if (!a || !g_roleFaction)
				return 0;
			if (g_memberFaction && a->IsInFaction(g_memberFaction) && Rank(a, g_roleFaction) > 0)
				return Rank(a, g_roleFaction);
			const int role = AssessFull(a);
			a->AddToFaction(g_roleFaction, static_cast<std::int8_t>(role));
			HB_DEBUG("brotherhood: {:08X} '{}' assessed - role {} (sneak {:.0f}, morality {:.0f}, aggression {:.0f})", a->GetFormID(), a->GetName(), role,
				BaseAV(a, RE::ActorValue::kSneak), BaseAV(a, RE::ActorValue::kMorality), BaseAV(a, RE::ActorValue::kAggression));
			return role;
		}
		// the dialogue opens: whoever talks is assessed before the player picks the topic (the topic's first line does it again)
		class DialogueOpenSink : public RE::BSTEventSink<RE::MenuOpenCloseEvent>
		{
		public:
			RE::BSEventNotifyControl ProcessEvent(const RE::MenuOpenCloseEvent* e, RE::BSTEventSource<RE::MenuOpenCloseEvent>*) override
			{
				if (!e || !e->opening || e->menuName != RE::DialogueMenu::MENU_NAME || !g_active)
					return RE::BSEventNotifyControl::kContinue;
				if (auto* mtm = RE::MenuTopicManager::GetSingleton())
					if (auto sp = mtm->speaker.get())
						if (auto* a = sp->As<RE::Actor>())
							AssessInto(a);
				return RE::BSEventNotifyControl::kContinue;
			}
		} g_dialogueOpenSink;
		// a potential / dismissed follower or Serana under the crosshair: assessed (cheap; the rest are left alone)
		void LookedAt(RE::Actor* a)
		{
			static RE::TESFaction* pot = RE::TESForm::LookupByID<RE::TESFaction>(0x05C84D);
			static RE::TESFaction* dis = RE::TESForm::LookupByID<RE::TESFaction>(0x05C84C);
			static RE::FormID last = 0;
			if (a->GetFormID() == last)
				return;
			if (IsSerana(a) || (pot && a->IsInFaction(pot)) || (dis && a->IsInFaction(dis))) {
				last = a->GetFormID();
				AssessInto(a);
			}
		}
		void RegisterDialogueSink()
		{
			if (auto* ui = RE::UI::GetSingleton())
				ui->AddEventSink<RE::MenuOpenCloseEvent>(&g_dialogueOpenSink);
		}

		// ---- lent things and the level buff while called (Summon -> first frame with 3D; Gone / load)
		void Lend(Recruit& r, RE::Actor* a, RE::TESBoundObject* item)
		{
			if (!item)
				return;
			a->AddObjectToContainer(item, nullptr, 1, nullptr);
			RE::ActorEquipManager::GetSingleton()->EquipObject(a, item, nullptr, 1, nullptr, false, true, false, true);
			r.lent.push_back(item);
		}
		// FormList the roster script fills; the save keeps it). Set: a member wears it when called, and at the camp (Laura too);
		// empty: the robe or the member's own clothes when called, the robe at the camp (HBRQ_ControlScript), as before
		std::vector<RE::TESObjectARMO*> UniformPieces()
		{
			std::vector<RE::TESObjectARMO*> out;
			if (g_uniform)
				g_uniform->ForEachForm([&](RE::TESForm* f) {
					if (auto* arm = f ? f->As<RE::TESObjectARMO>() : nullptr; arm && std::find(out.begin(), out.end(), arm) == out.end())
						out.push_back(arm);
					return RE::BSContainer::ForEachResult::kContinue;
				});
			return out;
		}
		std::uint32_t MaskOf(const std::vector<RE::TESObjectARMO*>& v)
		{
			std::uint32_t m = 0;
			for (auto* p : v)
				m |= p->GetSlotMask().underlying();
			return m;
		}
		bool IsLendCopy(const RE::TESForm* f) { return f && (f == g_lendRobe || f == g_lendHood || f == g_lendBracer || f == g_lendSword); }
		int CountOf(RE::Actor* a, RE::TESBoundObject* item)
		{
			int n = 0;
			for (auto& [obj, data] : a->GetInventory([item](RE::TESBoundObject& o) { return &o == item; }))
				n += data.first;
			return n;
		}
		// 12-19 QA: a uniform piece we lend carries an ownership mark (our temp faction) on its worn entry - taken back by the mark,
		// whatever the uniform is by then (changed, cleared) and after a load (the save keeps the mark). Main thread, after the equip
		void MarkLent(RE::Actor* a, RE::TESBoundObject* p)
		{
			auto* inv = a->GetInventoryChanges();
			if (inv && inv->entryList && g_tempFaction)
				for (auto* e : *inv->entryList)
					if (e && e->object == p && e->extraLists)
						for (auto* x : *e->extraLists)
							if (x && (x->HasType(RE::ExtraDataType::kWorn) || x->HasType(RE::ExtraDataType::kWornLeft)) && !x->GetOwner()) {
								x->SetOwner(g_tempFaction);
								return;
							}
			SKSE::log::warn("brotherhood: {:08X} - the lent {:08X} is not worn yet, not marked: it stays with it", a->GetFormID(), p->GetFormID());
		}
		// every marked piece out of the inventory, but the ones of a_keep
		int TakeMarked(RE::Actor* a, const std::vector<RE::TESObjectARMO*>* a_keep = nullptr)
		{
			auto* inv = a->GetInventoryChanges();
			if (!inv || !inv->entryList || !g_tempFaction)
				return 0;
			std::vector<std::pair<RE::TESBoundObject*, RE::ExtraDataList*>> hits;
			for (auto* e : *inv->entryList) {
				if (!e || !e->object || !e->extraLists)
					continue;
				if (a_keep && std::any_of(a_keep->begin(), a_keep->end(), [e](RE::TESObjectARMO* k) { return k == e->object; }))
					continue;
				for (auto* x : *e->extraLists)
					if (x && x->GetOwner() == g_tempFaction)
						hits.emplace_back(e->object, x);
			}
			int n = 0;
			for (auto& [o, x] : hits) {
				const int c = std::max(1, x->GetCount());
				a->RemoveItem(o, c, RE::ITEM_REMOVE_REASON::kRemove, x, nullptr);
				n += c;
			}
			return n;
		}
		int TakeCopies(RE::Actor* a, std::initializer_list<RE::TESBoundObject*> a_items)
		{
			int n = 0;
			for (auto* item : a_items)
				if (item)
					if (const int c = CountOf(a, item); c > 0) {
						a->RemoveItem(item, c, RE::ITEM_REMOVE_REASON::kRemove, nullptr, nullptr);
						n += c;
					}
			return n;
		}
		bool WornWhole(RE::Actor* a, RE::TESObjectARMO* p)
		{
			const auto m = p->GetSlotMask().underlying();
			for (std::uint32_t bit = 0; bit < 32; ++bit)
				if ((m & (1u << bit)) && a->GetWornArmor(static_cast<RE::BGSBipedObjectForm::BipedObjectSlot>(1u << bit)) != p)
					return false;
			return m != 0;
		}
		bool WearsOurBracer(RE::Actor* a)
		{
			if (!g_kwBracer)
				return false;
			auto* w = a->GetWornArmor(RE::BGSBipedObjectForm::BipedObjectSlot::kModArmRight);   // slot 59
			return w && w->HasKeyword(g_kwBracer);
		}
		bool HasOurBracer(const std::vector<RE::TESObjectARMO*>& v)
		{
			for (auto* p : v)
				if (g_kwBracer && p->HasKeyword(g_kwBracer))
					return true;
			return false;
		}
		void CampUndressNow(RE::Actor* a);   // below
		void BuffAVs(RE::Actor* a, int lv, float sign)
		{
			auto* av = a->AsActorValueOwner();
			if (!av)
				return;
			using AV = RE::ActorValue;
			av->ModActorValue(RE::ACTOR_VALUE_MODIFIER::kTemporary, AV::kHealth, sign * 15.f * lv);
			av->ModActorValue(RE::ACTOR_VALUE_MODIFIER::kTemporary, AV::kOneHanded, sign * 3.f * lv);
			av->ModActorValue(RE::ACTOR_VALUE_MODIFIER::kTemporary, AV::kArchery, sign * 3.f * lv);
			av->ModActorValue(RE::ACTOR_VALUE_MODIFIER::kTemporary, AV::kSneak, sign * 3.f * lv);
			av->ModActorValue(RE::ACTOR_VALUE_MODIFIER::kTemporary, AV::kAttackDamageMult, sign * 0.05f * lv);
		}
		void MemberDress(Recruit& r, RE::Actor* a)
		{
			if (r.dressed || !g_tempFaction)
				return;
			if (Rank(a, g_tempFaction) == kTmpCamp)
				CampUndressNow(a);   // 12-19: called from the camp - the camp's clothes off first
			r.dressed = true;
			int tmp = 0;
			if (!a->IsEssential() && !a->IsProtected()) {
				a->GetActorRuntimeData().boolFlags.set(RE::Actor::BOOL_FLAGS::kEssential);
				r.madeEssential = true;
				tmp |= kTmpEssential;
			}
			r.buffLevel = MemberLevel(a);
			BuffAVs(a, r.buffLevel, 1.f);
			tmp |= kTmpBuff;
			if (auto* av = a->AsActorValueOwner())
				av->RestoreActorValue(RE::ActorValue::kHealth, 1e6f);
			const int st = Bits(a, g_stateFaction);
			const auto uni = UniformPieces();   // 12-19: set, it is worn whatever the member's robe setting says
			const bool robe = (st & kStRobe) && g_lendRobe && g_lendHood;
			if (!uni.empty() || robe) {
				// what the robe and hood (the uniform) push off, put back on afterwards (never one of our copies)
				const auto mask = !uni.empty() ? MaskOf(uni) : g_lendRobe->GetSlotMask().underlying() | g_lendHood->GetSlotMask().underlying();
				for (std::uint32_t bit = 0; bit < 32; ++bit)
					if (mask & (1u << bit))
						if (auto* w = a->GetWornArmor(static_cast<RE::BGSBipedObjectForm::BipedObjectSlot>(1u << bit));
							w && !IsLendCopy(w) && std::find(r.wornBefore.begin(), r.wornBefore.end(), w) == r.wornBefore.end())
							r.wornBefore.push_back(w);
				if (!uni.empty()) {
					auto* em = RE::ActorEquipManager::GetSingleton();
					for (auto* p : uni)
						if (CountOf(a, p) < 1) {
							Lend(r, a, p);   // taken back when it goes (by its mark)
							MarkLent(a, p);
						} else
							em->EquipObject(a, p, nullptr, 1, nullptr, false, true, false, true);   // its own: only put on
				} else {
					Lend(r, a, g_lendRobe);
					Lend(r, a, g_lendHood);
				}
				tmp |= kTmpRobe;
			}
			// the blade's bracer (its kill shows the blade on it) unless one of ours is on already (or comes with the uniform)
			const bool hasBracer = WearsOurBracer(a) || HasOurBracer(uni);
			if (!hasBracer) {
				if (auto* w = a->GetWornArmor(RE::BGSBipedObjectForm::BipedObjectSlot::kModArmRight); w && std::find(r.wornBefore.begin(), r.wornBefore.end(), w) == r.wornBefore.end())
					r.wornBefore.push_back(w);
				Lend(r, a, g_lendBracer);
			}
			auto* rh = a->GetEquippedObject(false);
			if (!rh || !rh->IsWeapon())
				Lend(r, a, g_lendSword);
			tmp |= std::clamp(r.buffLevel, 1, 10) << 3;
			a->AddToFaction(g_tempFaction, static_cast<std::int8_t>(tmp));
			SKSE::log::info("brotherhood: member {:08X} '{}' called - level {} (buff on){}, robe {}, lent {} item(s), {} worn piece(s) to put back",
				a->GetFormID(), a->GetName(), r.buffLevel, r.madeEssential ? ", essential while out" : "",
				!uni.empty() ? fmt::format("the uniform ({} pieces)", uni.size()) : std::string((st & kStRobe) ? "yes" : "own clothes"),
				r.lent.size(), r.wornBefore.size());
		}
		// the lent copies out of an inventory, whatever their count
		int TakeLent(RE::Actor* a)
		{
			int n = 0;
			for (RE::TESBoundObject* item : { static_cast<RE::TESBoundObject*>(g_lendRobe), static_cast<RE::TESBoundObject*>(g_lendHood),
					 static_cast<RE::TESBoundObject*>(g_lendBracer), static_cast<RE::TESBoundObject*>(g_lendSword) }) {
				if (!item)
					continue;
				const auto inv = a->GetInventory([item](RE::TESBoundObject& o) { return &o == item; });
				for (auto& [obj, data] : inv)
					if (data.first > 0) {
						a->RemoveItem(obj, data.first, RE::ITEM_REMOVE_REASON::kRemove, nullptr, nullptr);
						n += data.first;
					}
			}
			return n;
		}
		void UnBuff(RE::Actor* a, int lv)
		{
			BuffAVs(a, lv, -1.f);
			if (auto* av = a->AsActorValueOwner()) {
				av->RestoreActorValue(RE::ActorValue::kHealth, 15.f * lv);
				if (const float h = av->GetActorValue(RE::ActorValue::kHealth); h < 10.f)
					av->RestoreActorValue(RE::ActorValue::kHealth, 10.f - h);
			}
		}
		// 11-19 QA: one read back from a save in the middle of a call had the robe taken off with nothing put back: each slot the
		// robe held and left empty gets the first armour of its own that fits
		void DressOwn(RE::Actor* a)
		{
			if (!g_lendRobe || !g_lendHood)
				return;
			std::uint32_t empty = 0;
			const auto mask = g_lendRobe->GetSlotMask().underlying() | g_lendHood->GetSlotMask().underlying() | MaskOf(UniformPieces()) |
			                  (g_lendBracer ? g_lendBracer->GetSlotMask().underlying() : 0u);
			for (std::uint32_t bit = 0; bit < 32; ++bit)
				if ((mask & (1u << bit)) && !a->GetWornArmor(static_cast<RE::BGSBipedObjectForm::BipedObjectSlot>(1u << bit)))
					empty |= 1u << bit;
			if (!empty)
				return;
			auto* em = RE::ActorEquipManager::GetSingleton();
			for (auto& [obj, data] : a->GetInventory([](RE::TESBoundObject& o) { return o.Is(RE::FormType::Armor); })) {
				auto* arm = obj ? obj->As<RE::TESObjectARMO>() : nullptr;
				if (!arm || data.first <= 0 || (data.second && data.second->IsWorn()) || IsLendCopy(arm))
					continue;
				const auto s = arm->GetSlotMask().underlying();
				if ((s & empty) && !(s & ~empty & mask)) {
					em->EquipObject(a, arm, nullptr, 1, nullptr, false, false, false, true);
					empty &= ~s;
				}
				if (!empty)
					break;
			}
		}
		void MemberUndress(Recruit& r, RE::Actor* a, bool downed)
		{
			if (!r.dressed)
				return;
			r.dressed = false;
			int taken = TakeLent(a);
			taken += TakeMarked(a);   // 12-19: the uniform's pieces lent (by their mark - its own of the same stay)
			auto* em = RE::ActorEquipManager::GetSingleton();
			for (auto* w : r.wornBefore)
				if (!a->GetInventory([w](RE::TESBoundObject& o) { return &o == w; }).empty())
					em->EquipObject(a, w, nullptr, 1, nullptr, false, true, false, true);
			DressOwn(a);   // 12-19: a slot the uniform held and nothing was put back into
			UnBuff(a, r.buffLevel);   // before the essential flag goes
			if (r.madeEssential)
				a->GetActorRuntimeData().boolFlags.reset(RE::Actor::BOOL_FLAGS::kEssential);
			if (g_tempFaction)
				a->AddToFaction(g_tempFaction, -1);
			if (downed)
				if (auto* av = a->AsActorValueOwner())
					av->RestoreActorValue(RE::ActorValue::kHealth, 1e6f);
			SKSE::log::info("brotherhood: member {:08X} back as it was - {} lent item(s) taken, {} piece(s) put back on{}", a->GetFormID(), taken, r.wornBefore.size(),
				downed ? ", downed: healed, resting" : "");
			r.lent.clear();
			r.wornBefore.clear();
		}
		// one a save kept in the middle of a call: whatever the temp faction says is undone (the worn pieces come back with its outfit)
		void MemberCleanSaved(RE::Actor* a)
		{
			const int tmp = Rank(a, g_tempFaction);
			if (tmp == kTmpCamp)
				return;   // 12-19: dressed at the camp (rank 0 - a call's rank always has its level, >= 8): the camp's own
			int taken = TakeLent(a) + TakeMarked(a);
			if (tmp < 0 && !taken)
				return;
			if (tmp > 0 && (tmp & kTmpBuff))
				UnBuff(a, (tmp >> 3) > 0 ? std::clamp(tmp >> 3, 1, 10) : MemberLevel(a));
			if (tmp > 0 && (tmp & kTmpRobe))
				DressOwn(a);
			if (tmp > 0 && (tmp & kTmpEssential)) {
				auto* npc = a->GetActorBase();
				if (!(npc && npc->IsEssential()))
					a->GetActorRuntimeData().boolFlags.reset(RE::Actor::BOOL_FLAGS::kEssential);
			}
			if (g_tempFaction && tmp >= 0)
				a->AddToFaction(g_tempFaction, -1);
			SKSE::log::info("brotherhood: member {:08X} '{}' from the save - undone: buff {}, essential {}, {} lent item(s)", a->GetFormID(), a->GetName(),
				tmp > 0 && (tmp & kTmpBuff), tmp > 0 && (tmp & kTmpEssential), taken);
		}

		// ---- 12-19 the camp (HBRQ_ControlScript): a visitor wears the robe (the uniform when one is set), Laura the uniform only.
		// Marked by temp faction rank 0 (kTmpCamp; a call's rank carries its level, >= 8 - and the scripts read "> 0" as called): a call takes over (MemberDress undoes it
		// first), a load leaves it on (MemberCleanSaved), CampUndress undoes it - and nothing of a called one's
		bool CampDressNow(RE::Actor* a, bool robe)
		{
			if (!a || a->IsDead() || !g_tempFaction)
				return false;
			const int tmp = Rank(a, g_tempFaction);
			if (tmp >= 0 && tmp != kTmpCamp)
				return false;   // called: the call dresses it
			const auto uni = UniformPieces();
			if (uni.empty() && (!robe || !g_lendRobe || !g_lendHood)) {
				if (tmp == kTmpCamp)
					CampUndressNow(a);   // 12-19 QA: the uniform cleared, no robe wanted (Laura): her own clothes again
				return false;
			}
			// 12-19 QA: what is on from before and not wanted now (the uniform changed or cleared; the robe while a uniform is set) first
			int stale = TakeMarked(a, &uni);
			if (!uni.empty())
				stale += TakeCopies(a, { g_lendRobe, g_lendHood });
			if (HasOurBracer(uni))
				stale += TakeCopies(a, { g_lendBracer });
			if (stale)
				DressOwn(a);
			auto* em = RE::ActorEquipManager::GetSingleton();
			auto give = [&](RE::TESObjectARMO* p, bool mark) {
				if (!p || WornWhole(a, p))
					return;   // on already: nothing (CampWatch calls this every 5 s)
				const bool add = CountOf(a, p) < 1;
				if (add)
					a->AddObjectToContainer(p, nullptr, 1, nullptr);
				em->EquipObject(a, p, nullptr, 1, nullptr, false, true, false, true);
				if (add && mark)
					MarkLent(a, p);
			};
			if (!uni.empty())
				for (auto* p : uni)
					give(p, true);
			else {
				give(g_lendRobe, false);
				give(g_lendHood, false);
			}
			if (!WearsOurBracer(a) && !HasOurBracer(uni))
				give(g_lendBracer, false);
			if (tmp != kTmpCamp) {
				a->AddToFaction(g_tempFaction, static_cast<std::int8_t>(kTmpCamp));
				SKSE::log::info("brotherhood: {:08X} '{}' dressed at the camp - {}", a->GetFormID(), a->GetName(),
					uni.empty() ? std::string("the robe") : fmt::format("the uniform ({} pieces)", uni.size()));
			}
			return true;
		}
		void CampUndressNow(RE::Actor* a)
		{
			if (!a || !g_tempFaction)
				return;
			const int tmp = Rank(a, g_tempFaction);
			if (tmp > kTmpCamp)
				return;   // called: the call's own
			int taken = TakeLent(a) + TakeMarked(a);
			DressOwn(a);
			if (tmp >= 0)
				a->AddToFaction(g_tempFaction, -1);
			if (tmp >= 0 || taken)
				SKSE::log::info("brotherhood: {:08X} '{}' out of the camp's clothes - {} piece(s) taken back", a->GetFormID(), a->GetName(), taken);
		}

		RE::TESObjectREFR* HomeOf(RE::Actor* a)
		{
			std::scoped_lock lk(g_memMx);
			auto it = g_homes.find(a->GetFormID());
			if (it == g_homes.end())
				return nullptr;
			auto p = it->second.get();
			return p ? p.get() : nullptr;
		}

		// after a load: the cleaned strays wait (up to 10 s) for the roster's home markers, then go home
		void MembersLoadTick()
		{
			if (g_strayMembers.empty())
				return;
			if (!g_rosterSynced && g_now - g_loadAt < 10.)
				return;
			for (auto& h : g_strayMembers)
				if (auto a = h.get()) {
					if (auto* home = HomeOf(a.get())) {
						a->MoveTo(home);
						SKSE::log::info("brotherhood: member {:08X} from the save sent to its home marker", a->GetFormID());
					} else if (!a->MoveToEditorLocation())
						SKSE::log::warn("brotherhood: member {:08X} has no home to go back to - left where it is", a->GetFormID());
					a->EvaluatePackage(true, false);
				}
			g_strayMembers.clear();
		}

		// ---- the roster menu's text (Papyrus has no non-ASCII in its source): T(key) and two composed lines
#include "brotherhood_members_text.inc"
		// by key, ignoring case: Papyrus strings are interned case-insensitively ("allRobeOn" may come as "allrobeon")
		std::string Text(std::string_view k)
		{
			static const auto lowered = [] {
				std::unordered_map<std::string, std::string_view> m;
				for (auto& [key, v] : kTexts) {
					std::string l(key);
					std::transform(l.begin(), l.end(), l.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
					m.emplace(std::move(l), v);
				}
				return m;
			}();
			std::string l(k);
			std::transform(l.begin(), l.end(), l.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
			auto it = lowered.find(l);
			if (it == lowered.end())
				return std::string(k);
			const std::string en(it->second), key = "bh_" + l;
			std::string v = HbTr(key.c_str(), en.c_str());
			for (std::size_t p; (p = v.find("\\n")) != std::string::npos;)
				v.replace(p, 2, "\n");
			return v;
		}
		// the name as the list shows it: before a middle dot or a space, at most 6 characters (5 + an ellipsis) - UTF-8 aware
		std::string ShortName(const char* full)
		{
			std::string s = full ? full : "";
			for (std::string_view cut : { "\xC2\xB7", " " })
				if (auto p = s.find(cut); p != std::string::npos && p > 0)
					s = s.substr(0, p);
			std::vector<std::string> cps;
			for (std::size_t i = 0; i < s.size();) {
				const unsigned char c = s[i];
				const std::size_t n = c < 0x80 ? 1 : (c >> 5) == 6 ? 2 : (c >> 4) == 14 ? 3 : 4;
				cps.push_back(s.substr(i, n));
				i += n;
			}
			if (cps.size() <= 10)
				return s;
			std::string out;
			for (int i = 0; i < 9; ++i)
				out += cps[i];
			return out + "...";
		}
		std::string RoleName(int role) { return Text(fmt::format("role{}", role == kRoleEvil || (role >= 0 && role <= 4) ? role : 0)); }
		// 12-06: an away / resting member's line carries a short tag after the name (tagAway / tagRest), the name cut shorter so the
		// whole stays within the 20 characters
		std::string RosterLine(RE::Actor* a, [[maybe_unused]] float hoursLeft)
		{
			if (!a)
				return "?";
			const char*                full = a->GetDisplayFullName();
			const std::string          s = full ? full : "";
			std::vector<std::string_view> cps;
			for (std::size_t i = 0; i < s.size();) {
				const unsigned char c = s[i];
				const std::size_t n = std::min(s.size() - i, static_cast<std::size_t>(c < 0x80 ? 1 : (c >> 5) == 6 ? 2 : (c >> 4) == 14 ? 3 : 4));
				cps.emplace_back(s.data() + i, n);
				i += n;
			}
			if (cps.empty())
				return "?";
			const int         st = Bits(a, g_stateFaction);
			const std::string tag = (st & kStAway) ? Text("tagAway") : (st & kStResting) ? Text("tagRest") : std::string();
			std::size_t       tagN = 0;
			for (const unsigned char c : tag)
				tagN += (c & 0xC0) != 0x80;
			const std::size_t room = 20 - std::min<std::size_t>(tagN, 10);
			if (cps.size() <= room)
				return s + tag;
			std::string out;
			for (std::size_t i = 0; i + 3 < room; ++i)
				out += cps[i];
			return out + "..." + tag;
		}
		std::string Describe(RE::Actor* a, float xp, float days, int done)
		{
			if (!a)
				return "?";
			const int lv = MemberLevel(a);
			const int st = Bits(a, g_stateFaction);
			const int role = RoleForSkill(a);
			const std::string xpLine = lv >= 10 ? Text("xpFull") : fmt::format(fmt::runtime(Text("xp")), xp, XpNeed(lv));
			return fmt::format(fmt::runtime(Text("desc")), a->GetDisplayFullName(), lv, RoleName(role), (st & kStPersuaded) ? Text("persuaded") : std::string(),
				xpLine, BaseAV(a, RE::ActorValue::kSneak), a->GetLevel(), static_cast<int>(std::max(0.f, days)), done,
				Text((st & kStExcluded) ? "callNo" : "callYes"), Text(!UniformPieces().empty() ? "wearUniform" : (st & kStRobe) ? "wearRobe" : "wearOwn"));
		}

#include "brotherhood_contracts.inc"   // 11-19 P4-P5: the contracts file, chance, hours, rewards

		// ---- Papyrus (HiddenBladeBH)
		namespace mem
		{
			RE::BSFixedString T(RE::StaticFunctionTag*, RE::BSFixedString k) { return Text(k.c_str()); }
			bool IsActive(RE::StaticFunctionTag*) { return g_active; }
			std::int32_t InitialLevelOf(RE::StaticFunctionTag*, RE::Actor* a, bool persuaded) { return a ? InitialLevel(a, persuaded) : 1; }
			std::int32_t RoleOf(RE::StaticFunctionTag*, RE::Actor* a) { return a ? AssessRole(a) : 0; }
			std::int32_t Assess(RE::StaticFunctionTag*, RE::Actor* a) { return a ? AssessInto(a) : 0; }
			float XpToNext(RE::StaticFunctionTag*, std::int32_t level) { return XpNeed(std::clamp(level, 1, 10)); }
			RE::BSFixedString Line(RE::StaticFunctionTag*, RE::Actor* a, float hoursLeft) { return RosterLine(a, hoursLeft); }
			RE::BSFixedString Detail(RE::StaticFunctionTag*, RE::Actor* a, float xp, float days, std::int32_t done) { return Describe(a, xp, days, done); }
			bool InSceneNow(RE::StaticFunctionTag*, RE::Actor* a) { return a && InScene(a, RE::PlayerCharacter::GetSingleton()); }
			void SetHome(RE::StaticFunctionTag*, RE::Actor* a, RE::TESObjectREFR* home)
			{
				if (!a)
					return;
				std::scoped_lock lk(g_memMx);
				if (home)
					g_homes[a->GetFormID()] = home->CreateRefHandle();
				else
					g_homes.erase(a->GetFormID());
			}
			void RosterReady(RE::StaticFunctionTag*)
			{
				SKSE::GetTaskInterface()->AddTask([]() {
					g_rosterSynced = true;
					std::scoped_lock lk(g_memMx);
					SKSE::log::info("brotherhood: the roster gave {} home marker(s)", g_homes.size());
				});
			}
			// 12-19 QA: Papyrus calls these on its own thread - the inventory work goes to the main thread (an SKSE task)
			bool CampDress(RE::StaticFunctionTag*, RE::Actor* a, bool robe)
			{
				if (!a || a->IsDead() || !g_tempFaction)
					return false;
				const int tmp = Rank(a, g_tempFaction);
				if (tmp >= 0 && tmp != kTmpCamp)
					return false;
				const bool will = (robe && g_lendRobe && g_lendHood) || !UniformPieces().empty();
				SKSE::GetTaskInterface()->AddTask([h = a->GetHandle(), robe]() {
					if (auto p = h.get())
						CampDressNow(p.get(), robe);
				});
				return will;
			}
			void CampUndress(RE::StaticFunctionTag*, RE::Actor* a)
			{
				if (a)
					SKSE::GetTaskInterface()->AddTask([h = a->GetHandle()]() {
						if (auto p = h.get())
							CampUndressNow(p.get());
					});
			}
			bool CampDressed(RE::StaticFunctionTag*, RE::Actor* a) { return a && Rank(a, g_tempFaction) == kTmpCamp; }
			void Register(RE::BSScript::IVirtualMachine* vm)
			{
				constexpr const char* c = "HiddenBladeBH";
				vm->RegisterFunction("CampDress", c, CampDress);       // 12-19
				vm->RegisterFunction("CampUndress", c, CampUndress);
				vm->RegisterFunction("CampDressed", c, CampDressed);
				vm->RegisterFunction("T", c, T, true);
				vm->RegisterFunction("IsActive", c, IsActive, true);
				vm->RegisterFunction("InitialLevel", c, InitialLevelOf);
				vm->RegisterFunction("Role", c, RoleOf);
				vm->RegisterFunction("Assess", c, Assess);
				vm->RegisterFunction("XpToNext", c, XpToNext, true);
				vm->RegisterFunction("RosterLine", c, Line);
				vm->RegisterFunction("Describe", c, Detail);
				vm->RegisterFunction("InScene", c, InSceneNow);
				vm->RegisterFunction("SetHome", c, SetHome);
				vm->RegisterFunction("RosterReady", c, RosterReady);
				ctr::Register(vm);
			}
		}
