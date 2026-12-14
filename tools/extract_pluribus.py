#!/usr/bin/env python3
"""Read the original workbook (stdlib only), replay ACPC action logs to TSV.
Only Pluribus's own cards and board up to the action are emitted."""
import collections, re, sys, zipfile, xml.etree.ElementTree as ET
from pathlib import Path
base=Path(__file__).resolve().parents[1]
source=Path(sys.argv[1]) if len(sys.argv)>1 else base/'data/pluribus_results.xlsx'
ns={'m':'http://schemas.openxmlformats.org/spreadsheetml/2006/main'}
with zipfile.ZipFile(source) as z:
    strings=[''.join(t.text or '' for t in s.findall('.//m:t',ns)) for s in ET.fromstring(z.read('xl/sharedStrings.xml'))]
    def rows(sheet):
        for row in ET.fromstring(z.read(f'xl/worksheets/sheet{sheet}.xml')).findall('.//m:row',ns):
            d={}
            for cell in row:
                val=cell.find('m:v',ns)
                if val is not None:
                    d[re.sub(r'\d','',cell.get('r'))]=strings[int(val.text)] if cell.get('t')=='s' else val.text
            yield d
    raw=[r for r in rows(1) if r.get('Q','').startswith('STATE:')]
    matrix=list(rows(3))
positions=['SB','BB','UTG','MP','CO','BTN']
rank='23456789TJQKA'
def cards(s):
    assert len(s)%2==0
    return ','.join(s[i+1]+str(rank.index(s[i])+2) for i in range(0,len(s),2)) or '-'
def replay(row):
    _,_,actions,card_text,pnl,names=row['Q'].split(':')
    hero=names.split('|').index('Pluribus'); assert positions[hero]==row['C']
    pieces=card_text.split('/'); hole=pieces[0].split('|')[hero]
    total=[50,100,0,0,0,0]; folded=[False]*6; board=''; result=[]
    for street,act in enumerate(actions.split('/')):
        if street: board+=pieces[street] if street<len(pieces) else ''
        cur=total[:] if street==0 else [0]*6
        highest=max(cur); cursor=2 if street==0 else 0; raises=0
        for token in re.findall(r'r\d+|[cf]',act):
            for _ in range(6):
                if not folded[cursor] and total[cursor]<10000: break
                cursor=(cursor+1)%6
            else: raise ValueError('no actor')
            i=cursor; owed=min(highest-cur[i],10000-total[i]); pot=sum(total)
            if owed<0: raise ValueError('negative call')
            if token[0]=='r':
                delta=int(token[1:])-total[i]
                if not owed<delta<=10000-total[i]: raise ValueError('invalid raise')
                action=2
                # Preflop: open in BB, re-raise as multiplier of prior bet.
                # Postflop: additional raise as fraction of pot after call.
                size=(cur[i]+delta)/(100 if raises==0 else highest) if street==0 else (delta-owed)/(pot+owed)
            else: action=0 if token=='f' else 1; size=0
            if i==hero:
                live=sum(not f for f in folded)-1
                ip=not any(not folded[j] and total[j]<10000 for j in range(i+1,6))
                result.append((positions[hero],street,min(raises,3),owed/(pot+owed) if owed else 0,int(live>1),int(ip),cards(hole),cards(board),action,size))
            if token=='f': folded[i]=True
            else:
                pay=delta if token[0]=='r' else owed
                total[i]+=pay; cur[i]+=pay
                if token[0]=='r': highest=cur[i]; raises+=1
            cursor=(i+1)%6
    # Compare inferred final investments with observed net losses (all losers).
    # Uncalled excess is implicitly refunded by the log's payoff convention.
    for i,net in enumerate(map(int,pnl.split('|'))):
        if net<0 and -net>total[i]: raise ValueError('investment mismatch')
    return result
records=[]; rejected=0
for row in raw:
    try: records.extend(replay(row))
    except (ValueError,AssertionError,IndexError): rejected+=1
with (base/'data/observations.tsv').open('w') as f:
    for r in records: f.write('\t'.join(map(str,r))+'\n')
with (base/'data/fold_matrix.tsv').open('w') as f:
    for r in matrix:
        for pos,h,v in zip(['UTG','MP','CO','BTN','SB','BB'],'ADGJMP','BEHKNQ'):
            hand=r.get(h,''); val=r.get(v,'')
            if re.fullmatch(r'([2-9TJQKA])\1|[2-9TJQKA][2-9TJQKA][so]',hand):
                try: number=float(val)
                except ValueError: continue
                if 0<=number<=100: f.write(f'{pos}\t{hand}\t{number/100}\n')
print(f'{len(raw)} logs, {rejected} rejected, {len(records)} observed decisions')
