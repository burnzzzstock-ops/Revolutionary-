// Generated from Campaign/recovery.json; original Neon recovery content.
#pragma once
#include "StoryContent.h"
namespace rev::recovery {
inline constexpr const char* ContentHash = "d477db812d70150c88cce0a40ae2bc7b1438cc2c7f53bdf4ff8f134ce3a0cc81";
struct Choice { const char *id,*label,*receipt; Stock cost; int support,hold; story::Reaction reactions[4]; };
struct Event { const char *id,*title,*line,*situation,*fallback; int speaker; bool council; Choice options[2]; };
inline constexpr Event events[] = {
{"chalked_manifest","The seat tally","The wagon stayed at the brook, not the debt. Feed the horses that pulled the wounded out.","The crossing is lost and the supply wagon sits stranded by the brook. Two draft horses hauled wounded neighbors clear of the lane, while rear pickets ask for carried stores to screen the turn.","The crossing is lost and the supply wagon remains stranded by the brook. Draft horses that pulled wounded neighbors clear need grain from carried packs, while rear pickets ask for stores to screen the bend.",8,false,{
{"grain_for_the_team","Issue carried food for the team and its drivers","Oats go into canvas bags for the team. The rear watch draws closer to the column.",{6,0,0,0,0},2,0,{{8,5},{10,2},{2,-2},{6,-2}}},
{"screen_the_bend","Issue carried watch stores and keep grain for walkers","Pickets take their packs to the bend. The draft horses crop dry roadside brush.",{2,0,0,0,24},-2,0,{{2,4},{6,2},{8,-5},{10,-2}}},
}},
{"lanterns_at_the_fork","Two doors left open","Two families missed the road in the mist. Send guides with rations, or name who we leave.","Two farm families from the upper lane missed the withdrawal column at the fork. Scouts can backtrack with carried rations to bring them in, or pickets can hold the lane until dawn and let them walk alone.","Two farm families from the upper lane missed the column at the fork. A carried ration pack can bring them in with guides, or pickets can spend reserve stores to hold the lane open until dawn.",10,false,{
{"guide_the_stragglers","Send guides back with carried food for the families","Two guides carry wrapped loaves down the lane. Both families reach the woods before frost.",{7,0,0,0,12},3,0,{{10,5},{11,4},{1,-3},{4,-2}}},
{"hold_the_fork_watch","Post a picket at the fork and ration only the column","Pickets stand at the fork till daybreak. One household reaches camp; the other turns west.",{2,0,0,0,30},-3,0,{{1,3},{4,2},{10,-5},{11,-3}}},
}},
{"sailcloth_ledger","The frost measure","Alder Brook is closed to us. Measure one equal ration, or feed the watch first.","Hard frost locks the ridge camp while Alder Brook stays occupied. Carried sacks are shrinking fast, and the company must choose between equal rations for every shelter or heavier issues for night pickets.","Hard frost locks the ridge camp while Alder Brook remains occupied. Carried stores are running low, forcing a choice between equal rations for every shelter or heavier issues for night pickets.",6,true,{
{"equal_kettle","Issue equal camp rations to every shelter","Every shelter gets the same dipper from the kettle. Sentries stamp their boots through the watch.",{8,0,0,0,0},3,0,{{3,4},{5,3},{6,-3},{2,-2}}},
{"watch_measure","Cut shelter rations and supply the outer pickets","Outer pickets draw full packs and warm broth. Two shelters boil parched corn alone.",{3,0,0,0,24},-2,0,{{6,5},{2,3},{5,-4},{3,-3}}},
}},
{"borrowed_kettle","A kindness on credit","They patched our camp kettles without asking coin. Spare them a sack before the drift closes.","A woodcutter family beyond the ridge patched camp kettles and sheltered two wounded scouts during the freeze. They ask for carried camp provisions before snow seals the trail, while unpaid hands count every remaining sack.","A woodcutter family beyond the ridge patched camp kettles and sheltered two wounded scouts in the freeze. They ask for carried camp provisions before snow seals the trail, while camp hands count the remaining sacks.",7,false,{
{"share_the_sack","Send carried food to the woodcutters before the snow","A flour sack goes up the ridge path. Two hands mark the shortfall beside the camp roll.",{7,0,0,0,0},4,0,{{7,5},{10,3},{12,-4},{8,-2}}},
{"escort_in_exchange","Keep most rations and send an escort to haul their wood","Camp guards haul cordwood down before dark. The woodcutter nods once and closes his gate.",{3,0,0,0,22},-1,0,{{12,5},{8,3},{7,-4},{11,-2}}},
}},
{"mill_notches","Two rows under the counter","The notches under my counter are still whole. Open the bin to all, or settle the old tally first.","Alder Brook is friendly again and the sealed village bin still holds its grain. Families who stayed under occupation stand beside returning camp households while old flour debts remain notched under the mill counter.","Alder Brook is friendly again and the sealed village store still holds its grain. Households who endured occupation wait beside returning camp families while clerks debate open relief against settling old mill tallies.",3,true,{
{"open_the_bin","Issue village grain to every household and close old notches","The mill sweeps both rows of notches away with a plane. Every returning hearth draws flour.",{22,0,0,0,0},4,0,{{3,5},{5,4},{1,-3},{12,-2}}},
{"audited_issue","Issue smaller rations and pay clerks to settle each tally","Clerks copy each notch onto paper beside a measure of meal. Two doors stay shut till evening.",{12,0,10,0,0},-2,0,{{1,4},{12,3},{3,-4},{5,-4}}},
}},
{"quiet_shavings","Grass in the yard","My yard has stood idle long enough. Set my joiners to the crossing and read both sums aloud.","Both village and crossing are friendly again, yet damaged approaches still halt the stranded wagon. The council can fund rapid timber repairs to reopen the span, or pay crews to mend roofs first while holding the road.","Both village and crossing are friendly again, yet damaged approaches keep the stranded wagon idle. The council can spend timber to reopen the span at once, or pay joiners to mend village roofs first while holding the road.",9,true,{
{"reopen_the_span","Fund timber and wages to inspect and reopen the crossing","Fresh planks bridge the broken approach. The stranded wagon rolls across before dusk.",{0,28,14,0,0},-1,0,{{9,5},{8,4},{4,-3},{2,-2}}},
{"mend_roofs_first","Pay crews to patch roofs first and hold the road 16 seconds","Shingles close four wet roofs before sunset. The crossing stays posted shut for sixteen seconds.",{0,14,24,0,0},4,16,{{4,5},{2,3},{9,-4},{8,-3}}},
}},
};
inline constexpr const char* ShiftReceipt = "Three hands cut deadfall and tend creek lines through the shift. Camp holds; town stays shut.";
inline constexpr story::Reaction ShiftReactions[] = {{2,2},{7,2},{12,1},{1,-2}};
}
