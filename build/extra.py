"""One fallback font with the symbols Noto Sans CJK lacks."""
from fontTools import subset,merge; from fontTools.ttLib import TTFont; from fontTools.ttLib.scaleUpem import scale_upem; from fontTools.varLib import instancer
R=lambda *a:{c for x,y in a for c in range(x,y+1)}
W=R((0xA0,0x52F),(0x1E00,0x1FFF),(0x2E00,0x2E7F),(0xFB00,0xFB06),(0x2150,0x218F),(0xFFFD,0xFFFD),(0x2000,0x214F),(0x2190,0x22FF),(0x2300,0x23FF),(0x2500,0x27BF),(0x2900,0x29FF),(0x2B00,0x2BFF),(0x1F300,0x1F64F))
have=set(TTFont('NotoSansCJKjp-Regular.otf').getBestCmap()); done=set(); parts=[]
for f in ('Sans','Symbols2','Math','Symbols','Emoji'):
    t=TTFont(f+'.ttf')
    if 'fvar' in t: t=instancer.instantiateVariableFont(t,{'wght':400})
    c=(set(t.getBestCmap())&W)-have-done; done|=c
    o=subset.Options(); o.layout_features=[]; o.hinting=False; o.drop_tables+=['GSUB','GPOS','GDEF','MATH','vhea','vmtx','STAT','DSIG','BASE','HVAR','MVAR','avar']; s=subset.Subsetter(o); s.populate(unicodes=c); s.subset(t)
    if t['head'].unitsPerEm!=1000: scale_upem(t,1000)
    t.save(f'part_{f}.ttf'); parts.append(f'part_{f}.ttf'); print(f,len(c))
merge.Merger().merge(parts).save('Extra.ttf'); print('total',len(TTFont('Extra.ttf').getBestCmap()))
