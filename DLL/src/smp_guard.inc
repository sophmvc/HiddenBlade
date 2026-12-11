	// (11-19: the "put back" below is replaced by never writing FSMP's bones - see PoseUpdate and the note at Seen)
	// Faster HDT-SMP 4.1.1 (read from its PDB): the physics step runs between frames (read at the end of Main::Update, stepped on its own threads)
	// and its result is written at Main::Update +0x56D (SE id 35565; its "FrameSync" hook: the step waited for, then SkyrimBone::writeTransform) -
	// into the bones' WORLD transforms only (node +0x7C), never their locals. Our arm / spine passes (GunPose, ThrowUpperPose, ThrowPose, ...) call
	// NiAVObject::Update on the clavicle / Spine1 every frame they run, and that recomputes the world of everything under it from the locals:
	// should it come after FSMP's write in the frame, the breasts / cloth / hair under the spine are put back on their animation pose for that
	// frame, FSMP writes them again the next one - physics on, off, on.
	// So the same call is hooked after FSMP (ours at kDataLoaded, FSMP's at kPostPostLoad: ours calls FSMP's): what its write changed on the
	// player's skeletons is noted, and a pass of ours that comes after it in the same frame hands those nodes their physics back, relative to their
	// parent as it now stands. A pass before FSMP's write needs nothing (FSMP writes after it) - the log says which of the two it is
	namespace smpg
	{
		struct Phys
		{
			RE::NiPointer<RE::NiAVObject> node;
			RE::NiAVObject*               parent = nullptr;
			RE::NiTransform               wrote, rel;   // the world FSMP left, and that relative to the parent then
			bool                          held = false;   // still FSMP's at our first pass after the write
			bool                          deviated = false;   // world-only written (not parent x local): FSMP's own bone, not a child it carried
		};
		std::mutex        mx;   // phys/the stats: the sync hook and our passes (the passes under g_mx: g_mx, then this)
		std::vector<Phys> phys;
		// FSMP's write came before our pass in some frames and after it in others (45/17, 22/47, 1/59 a second), and our pass ran on a different
		// job thread each time - the player's UpdateAnimation is a job, run alongside the main thread that reaches the frame sync: the two are not
		// ordered and can overlap. Putting FSMP's result back after the pass (11-13) only covered "FSMP first", and with a snapshot taken while a
		// pass could be half done (kept nodes moved up to 56-112 units). Now our passes never write FSMP's bones at all: PoseUpdate below updates
		// what we posed and all under it except FSMP's bones (and what hangs under them) - whichever comes first, FSMP's result is the one shown,
		// stepped from the pose we left on the skeleton the frame before. Looking down the spine bends furthest (the aim's correction, up to 60
		// deg), so the animation pose those bones were thrown back on was furthest from their physics: the twitch was largest there
		struct Seen
		{
			RE::NiPointer<RE::NiAVObject> node;   // held while scored: never followed once freed
			int                           score = 0;
		};
		std::unordered_map<RE::NiAVObject*, Seen> seen;   // FSMP's own bones, scored over the frame syncs (one race-made hit is not one)
		std::unordered_set<RE::NiAVObject*>       physSet, physAnc;   // FSMP's (score >= kPhysScore) / the nodes above them
		constexpr int                             kPhysScore = 6, kPhysMax = 20;
		int                                       stSkipCalls = 0, stSkipped = 0;
		std::uint32_t     syncs = 0, passSync = 0;
		bool              hooked = false, saidFirst = false;
		int               nodesSeen = 0;
		// since the last log line
		int    stSyncs = 0, stPasses = 0, stWrote = 0, stHeld = 0, stRestored = 0, stPassFirst = 0, stFsmpFirst = 0;
		float  stMoved = 0.f;
		double saidAt = -1e9;

		bool Deviates(const RE::NiAVObject* o)
		{
			const auto want = o->parent->world * o->local;
			if (want.translate.GetDistance(o->world.translate) > 0.05f)
				return true;
			for (int i = 0; i < 3; ++i)
				for (int j = 0; j < 3; ++j)
					if (std::abs(want.rotate.entry[i][j] - o->world.rotate.entry[i][j]) > 0.002f)
						return true;
			return false;
		}

		// them are ours (the open hand: finger locals set, hand->Update every frame), never FSMP's: left out of what the guard keeps - a finger joint
		// it caught had its graph pose (relative to its CME parent) put back over the open hand at PassEnd. Logged once if one turns up
		// 11-20 the crash (crash-2026-11-20-09-22-36, Deviates read o->parent of a freed node): the nodes collected before the frame sync were raw
		// pointers, and the call in between is where the engine / FSMP take 3D off the player (armour attach / detach, the head re-skinned) - a
		// node freed there was followed afterwards. Held now (NiPointer) from the collecting to the end of the comparing: nothing collected is
		// freed in between, and a node taken off the skeleton meanwhile has no parent (skipped). Let go before mx is taken
		using Held = RE::NiPointer<RE::NiAVObject>;
		RE::NiAVObject*   handRoots[4] = {};
		std::vector<Held> handNodes;
		bool              saidHand = false;

		void CollectAll(RE::NiAVObject* o, std::vector<Held>& out)
		{
			out.emplace_back(o);
			if (auto* n = o->AsNode())
				for (auto& c : n->GetChildren())
					if (c)
						CollectAll(c.get(), out);
		}
		void Collect(RE::NiAVObject* o, std::vector<Held>& out)
		{
			if (std::find(std::begin(handRoots), std::end(handRoots), o) != std::end(handRoots)) {
				CollectAll(o, handNodes);   // a hand: not the guard's
				return;
			}
			out.emplace_back(o);
			if (auto* n = o->AsNode())
				for (auto& c : n->GetChildren())
					if (c)
						Collect(c.get(), out);
		}

		struct FrameSync
		{
			static void thunk(void* a1, void* a2, void* a3, void* a4)
			{
				auto* pc = RE::PlayerCharacter::GetSingleton();
				if (!g_cfg.smpGuard || !pc) {
					func(a1, a2, a3, a4);
					return;
				}
				static std::vector<Held> nodes;   // main thread only; held over the call below, emptied before this returns
				static std::vector<RE::NiTransform> pre, preHand;
				nodes.clear();
				handNodes.clear();
				std::unordered_set<RE::NiAVObject*> ours;   // what our passes pose (the hands, the head, and every bone above them): never FSMP's
				{
					std::scoped_lock lk(g_mx);   // g_nodes: set off the main thread too
					for (int r = 0; r < 2; ++r)
						for (int s = 0; s < 2; ++s)
							handRoots[r * 2 + s] = g_nodes.hand[r][s].get();
					for (auto* o : handRoots)
						for (auto* p = o; p; p = p->parent)
							ours.insert(p);
					for (auto* o : { g_nodes.gunHead.get(), g_nodes.gunNeck.get() })
						for (auto* p = o; p; p = p->parent)
							ours.insert(p);
				}
				for (int fp = 0; fp < 2; ++fp)
					if (auto* r = pc->Get3D(fp == 1))
						Collect(r, nodes);
				pre.resize(nodes.size());
				for (std::size_t i = 0; i < nodes.size(); ++i)
					pre[i] = nodes[i]->world;
				if (!saidHand) {
					preHand.resize(handNodes.size());
					for (std::size_t i = 0; i < handNodes.size(); ++i)
						preHand[i] = handNodes[i]->world;
				}
				func(a1, a2, a3, a4);
				if (!saidHand) {   // the diagnosis: would one of them have been taken for FSMP's (world written, not parent x local)?
					for (std::size_t i = 0; i < handNodes.size(); ++i) {
						auto* o = handNodes[i].get();
						if (o->parent && std::memcmp(&o->world, &preHand[i], sizeof(RE::NiTransform)) != 0 && Deviates(o)) {
							saidHand = true;
							SKSE::log::info("smp guard: '{}' (a hand / finger node) written at the frame sync, not parent x local - left alone now (before "
											"11-13 night the guard took these: the twisted 1st-person fingers)", o->name.c_str());
							break;
						}
					}
				}
				// what the call changed: a bone FSMP wrote has a world that is not parent x local (it writes the world only); the nodes under it it
				// carried along (parent x local again) belong to it too. Changed otherwise (an engine job finishing in the same call): not ours to keep
				std::vector<Phys> got;
				std::vector<RE::NiAVObject*> tied;   // preorder: a parent before its children
				for (std::size_t i = 0; i < nodes.size(); ++i) {
					auto* o = nodes[i].get();
					if (!o->parent || std::memcmp(&o->world, &pre[i], sizeof(RE::NiTransform)) == 0)
						continue;
					const bool dev = Deviates(o);
					if (!dev && std::find(tied.begin(), tied.end(), o->parent) == tied.end())
						continue;
					tied.push_back(o);
					got.push_back({ RE::NiPointer<RE::NiAVObject>(o), o->parent, o->world, o->parent->world.Invert() * o->world, false, dev });
				}
				const std::size_t nNodes = nodes.size();
				nodes.clear();   // what was taken off the player during the call is freed here (main thread, no lock of ours held)
				handNodes.clear();
				std::scoped_lock lk(mx);
				// 11-19: the score - FSMP's own bones (written, not parent x local) up, everything else down; held at kPhysScore they are FSMP's
				for (const auto& p : got)
					if (p.deviated && !ours.contains(p.node.get())) {
						auto& s = seen[p.node.get()];
						if (!s.node)
							s.node = p.node;
						s.score = std::min(s.score + 2, kPhysMax);
					}
				physSet.clear();
				physAnc.clear();
				for (auto it = seen.begin(); it != seen.end();) {
					auto& s = it->second;
					if (--s.score <= 0) {
						it = seen.erase(it);
						continue;
					}
					if (s.score >= kPhysScore && s.node->parent) {
						physSet.insert(it->first);
						for (auto* p = s.node->parent; p && physAnc.insert(p).second; p = p->parent) {}
					}
					++it;
				}
				if (!saidFirst && !got.empty()) {
					saidFirst = true;
					std::string names;
					int k = 0;
					for (const auto& p : got)
						if (p.deviated && k++ < 12)
							names += fmt::format("{}'{}'", names.empty() ? "" : ", ", p.node->name.c_str());
					SKSE::log::info("smp guard: FSMP's write seen at the frame sync - {} of the player's {} nodes ({} its own bones: {}{})", got.size(),
						nNodes, std::count_if(got.begin(), got.end(), [](const Phys& p) { return p.deviated; }), names, k > 12 ? ", ..." : "");
				}
				phys = std::move(got);
				nodesSeen = static_cast<int>(nNodes);
				++syncs;
				++stSyncs;
				stWrote = std::max(stWrote, static_cast<int>(phys.size()));
			}
			static inline REL::Relocation<decltype(thunk)> func;
		};

		// our pass starts (PoseFingers, under g_mx): which of FSMP's writes this frame are still there - only the first pass after a write decides
		void PassBegin()
		{
			if (!g_cfg.smpGuard || !hooked)
				return;
			std::scoped_lock lk(mx);
			++stPasses;
			if (passSync == syncs)
				return;
			passSync = syncs;
			int held = 0;
			for (auto& p : phys) {
				p.held = p.node->parent == p.parent && std::memcmp(&p.node->world, &p.wrote, sizeof(RE::NiTransform)) == 0;
				held += p.held;
			}
			stHeld = std::max(stHeld, held);
			if (phys.empty())
				return;
			if (held)
				++stFsmpFirst;   // FSMP wrote before this pass in the frame: the pass would undo it
			else
				++stPassFirst;   // FSMP writes after it (the engine's own update in between): nothing to keep
		}

		// our pass is over (PoseFingers / PoseFingersLate, under g_mx). 11-13 to 11-18 it put FSMP's nodes back here; 11-19 they are never written
		// (PoseUpdate), so nothing to put back. Only how far the pass left them off FSMP's write is measured (0 = untouched)
		void PassEnd()
		{
			if (!g_cfg.smpGuard || !hooked)
				return;
			std::scoped_lock lk(mx);
			if (passSync != syncs)
				return;
			for (auto& p : phys)
				if (p.held && p.deviated && physSet.contains(p.node.get()))
					stMoved = std::max(stMoved, p.wrote.translate.GetDistance(p.node->world.translate));
		}

		void UpdateRec(RE::NiAVObject* o)   // under mx
		{
			if (physSet.contains(o)) {
				++stSkipped;
				return;   // FSMP's bone and all under it: as FSMP wrote them
			}
			if (!physAnc.contains(o)) {
				RE::NiUpdateData ud{};
				o->Update(ud);   // nothing of FSMP's below: the engine's own update
				return;
			}
			if (o->parent)
				o->world = o->parent->world * o->local;
			if (auto* n = o->AsNode())
				for (auto& c : n->GetChildren())
					if (c)
						UpdateRec(c.get());
		}

		// what our passes call instead of NiAVObject::Update on the player's bones (under g_mx): the same, but FSMP's bones are not written
		void PoseUpdate(RE::NiAVObject* o)
		{
			if (!o)
				return;
			if (g_cfg.smpGuard && hooked) {
				std::scoped_lock lk(mx);
				if (physAnc.contains(o) || physSet.contains(o)) {
					++stSkipCalls;
					UpdateRec(o);
					return;
				}
			}
			RE::NiUpdateData ud{};
			o->Update(ud);
		}

		// once a second while our upper-body passes run (under g_mx)
		void Report(bool a_posing)
		{
			if (!g_cfg.smpGuard || !hooked || !a_posing || g_now - saidAt < 1.)
				return;
			std::scoped_lock lk(mx);
			saidAt = g_now;
			SKSE::log::info("smp guard: {} frame syncs, {} passes; FSMP wrote up to {} nodes (of {}), {} held as its bones; its write came before our pass {} "
							"times, after it {} times; our updates went round its bones {} times ({} bones left alone), they ended up to {:.1f} units off "
							"FSMP's write (0 = untouched)",
				stSyncs, stPasses, stWrote, nodesSeen, physSet.size(), stFsmpFirst, stPassFirst, stSkipCalls, stSkipped, stMoved);
			stSyncs = stPasses = stWrote = stHeld = stRestored = stPassFirst = stFsmpFirst = stSkipCalls = stSkipped = 0;
			stMoved = 0.f;
		}
	}
