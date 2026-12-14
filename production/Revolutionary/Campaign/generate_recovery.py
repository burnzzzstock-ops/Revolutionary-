"""Generate portable recovery choices from the shipped original Neon content."""
from pathlib import Path
import json,hashlib
root=Path(__file__).resolve().parent.parent
raw=(root/'Campaign/recovery.json').read_bytes(); data=json.loads(raw)
q=lambda s:json.dumps(s,ensure_ascii=True)
stock=lambda c:'{'+','.join(str(c.get(k,0)) for k in ('food','timber','funds','arms','ammunition'))+'}'
reactions=lambda r:'{'+','.join('{'+str(int(x['target'].split('_')[-1]))+','+str(x['delta'])+'}' for x in r)+'}'
out=['// Generated from Campaign/recovery.json; original Neon recovery content.','#pragma once','#include "StoryContent.h"','namespace rev::recovery {',
'inline constexpr const char* ContentHash = '+q(hashlib.sha256(raw).hexdigest())+';',
'struct Choice { const char *id,*label,*receipt; Stock cost; int support,hold; story::Reaction reactions[4]; };',
'struct Event { const char *id,*title,*line,*situation,*fallback; int speaker; bool council; Choice options[2]; };',
'inline constexpr Event events[] = {']
for e in data['dilemmas']:
 out.append('{'+','.join(q(e[k]) for k in ('id','title','line','situation','situation_fallback'))+','+str(int(e['speaker_id'].split('_')[-1]))+','+str(e['venue']=='council').lower()+',{')
 for c in e['choices']:
  out.append('{'+','.join(q(c[k]) for k in ('id','label','receipt'))+','+stock(c['cost'])+','+str(c['support'])+','+str(c['hold_seconds'])+','+reactions(c['loyalty'])+'},')
 out.append('}},')
f=data['exhaustion_fallback'];out.extend(['};','inline constexpr const char* ShiftReceipt = '+q(f['receipt'])+';','inline constexpr story::Reaction ShiftReactions[] = '+reactions(f['loyalty'])+';','}'])
(root/'Source/Revolutionary/Domain/RecoveryContent.h').write_text('\n'.join(out)+'\n',encoding='utf-8')
print('Generated recovery content',hashlib.sha256(raw).hexdigest())
