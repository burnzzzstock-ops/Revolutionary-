"""Offline PCM tests. Run beside bank.json using Python 3.10+."""
from array import array
from collections import defaultdict
import csv
import hashlib
import math
import re
import sys
import wave
from import_audio import plan, require, ROOT

def read(file):
    with wave.open(str(ROOT / file), "rb") as w:
        n, c = w.getnframes(), w.getnchannels()
        data = array('h', w.readframes(n))
        if sys.byteorder != 'little':
            data.byteswap()
        require(len(data) == c*n and (w.getsampwidth(), w.getframerate()) == (2, 48000), file)
        return data, c, n

def db(x):
    return 20*math.log10(x/32768)

def check():
    jobs = plan()
    report = []
    paths = set()
    levels = defaultdict(list)
    hashes = set()
    layers = {}
    for src, name, cue in jobs + [(None, 'Crossing', None)]:
        file = 'Waves/'+name+'.wav' if src else 'Crossing.wav'
        paths.add(file)
        pcm, channels, n = read(file)
        digest = hashlib.sha256(pcm).hexdigest()
        require(digest not in hashes, name)
        hashes.add(digest)
        peak = db(max(map(abs, pcm)))
        rms = db(math.sqrt(sum(x*x for x in pcm)/len(pcm)))
        require(-50 < rms < peak <= -3.95, file)
        group = name[6:-3] if src else name
        levels[group].append(rms)
        if group.startswith('Musket'):
            layers[name[6:]] = pcm
        for j in range(channels):
            a = pcm[j::channels]
            require(abs(sum(a)/n) < 10, file+' DC')
            if cue or not src:
                require(a[0]==a[-1]==0, file+' endpoints')
            else:
                require(n == (32 if channels==2 else 12)*48000, file)
                diff = math.sqrt(sum((s-t)**2 for s,t in zip(a,a[1:]))/(n-1))
                jump = abs(a[0]-a[-1])/diff
                require(jump < 3.5, file+' loop seam')
                print(f'{group} ch{j+1} seam = {jump:.3f} times RMS adjacent-sample change')
        if not src:
            require(channels==2 and n==21*48000, file)
        report.append([file,channels,n,n/48000,round(peak,2),round(rms,2),cue or ('loop' if src else 'demo')])
    require(max(max(a)-min(a) for a in levels.values()) < .25, "variant RMS spread")
    for v in ['_01','_02','_03']:
        direct, tail, full = [layers['Musket'+k+v] for k in ('Direct','Tail','Full')]
        require(len(tail)==len(full) and max(abs(x-y-(direct[i] if i<len(direct) else 0))
                for i,(x,y) in enumerate(zip(full,tail)))<=1, 'layer sum '+v)
    html = (ROOT/'Audition.html').read_text(encoding='utf8')
    require(set(re.findall('data-src="([^"]+)"',html))==paths, 'audition buttons')
    if '--csv' in sys.argv:
        with (ROOT/'levels.csv').open('w', newline='',encoding='utf8') as out:
            writer=csv.writer(out)
            writer.writerow(['file','channels','samples_per_channel','seconds','peak_dBFS','rms_dBFS','cue_or_role'])
            writer.writerows(report)
    print(f'PASS {len(jobs)} unique waves + stereo scene, 3 matched sums, 32 player paths. Max group RMS spread {max(max(a)-min(a) for a in levels.values()):.3f} dB.')

if __name__ == '__main__':
    check()
