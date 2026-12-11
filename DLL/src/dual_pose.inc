// the ground double kill's B used to be posed by the DLL (pose_play.inc); it now plays its own clip through its stagger (dual_kill.inc).
// No tables any more: DualBTable stays for the declaration in dual_kill.inc and gives none
const PoseTable* DualBTable(bool) { return nullptr; }
