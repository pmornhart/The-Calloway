"""Stoffe der eigenen Haeuser (Tools/orte_bauen.py): Name des Faches im Modell -> (Muster, Farbe, Rauheit, Metall, Leuchten).
Wird von calloway_einrichten.py (Unreal) und von Tools/orte_teile.py (Vorschau in Blender) gelesen, damit beide dasselbe zeigen.
Die Muster rechnen im eigenen Rahmen des Hauses (Lo in cm, Nrm ohne Drehung), deshalb laufen Fugen auch in gebogenen Strassen gerade."""

STOFF = {}


def _setze(muster, rau, **farben):
    for name, f in farben.items():
        STOFF[name] = (muster, f, rau, 0.0, None)


# --- Mauern aussen
_setze("PUTZ", .88, Putz_Creme=(.40, .34, .24), Putz_Rose=(.42, .19, .17), Putz_Salbei=(.17, .24, .17), Putz_Ocker=(.40, .24, .08), Putz_Blau=(.10, .18, .27), Putz_Weiss=(.52, .50, .46), Putz_Grau=(.19, .19, .19), Putz_Schwarz=(.022, .022, .026),
       Putz_Rot=(.24, .040, .030), Putz_Mint=(.24, .38, .32), Putz_Terra=(.34, .13, .065), Putz_Pflaume=(.11, .040, .085), Putz_Gelb=(.52, .36, .10), Putz_Petrol=(.022, .095, .105), Putz_Nacht=(.014, .020, .050), Beton_Roh=(.17, .165, .155))
_setze("KLINKER", .74, Klinker_Rot=(.150, .042, .028), Klinker_Braun=(.080, .040, .026), Klinker_Gelb=(.30, .20, .095), Klinker_Schwarz=(.030, .028, .030), Klinker_Weiss=(.40, .385, .35), Klinker_Violett=(.085, .036, .046), Klinker_Russ=(.050, .030, .024))
_setze("QUADER", .70, Sandstein=(.33, .25, .155), Kalkstein=(.40, .37, .31), Granit=(.105, .105, .115), Rotsandstein=(.23, .095, .060), Schiefermauer=(.050, .055, .065), Basalt=(.030, .031, .035))
_setze("BRETTER", .62, Bretter_Rot=(.22, .035, .022), Bretter_Teer=(.018, .016, .015), Bretter_Weiss=(.46, .45, .41), Bretter_Blau=(.045, .12, .19), Bretter_Gruen=(.030, .085, .055), Bretter_Natur=(.17, .092, .045), Bretter_Grau=(.12, .115, .105))
_setze("WELLE", .42, Wellblech=(.20, .21, .22), Wellblech_Rost=(.18, .070, .030), Wellblech_Gruen=(.045, .11, .085), Wellblech_Blau=(.030, .075, .13))
_setze("SCHINDEL", .60, Ziegeldach=(.20, .060, .032), Schieferdach=(.040, .044, .055), Kupferdach=(.075, .21, .165), Holzschindel=(.095, .060, .036), Schuppen_Tuerkis=(.030, .22, .22), Schuppen_Gold=(.36, .21, .055))
# --- Stoffbahnen, Zelte, Markisen
_setze("STREIFEN", .85, Streif_Rot=(.36, .022, .022), Streif_Gruen=(.022, .13, .065), Streif_Blau=(.022, .065, .20), Streif_Rosa=(.52, .13, .20), Streif_Gelb=(.50, .28, .035), Streif_Schwarz=(.016, .016, .018))
_setze(None, .85, Tuch_Rot=(.24, .012, .014), Tuch_Gruen=(.014, .070, .040), Tuch_Blau=(.012, .030, .095), Tuch_Creme=(.46, .40, .29), Tuch_Schwarz=(.010, .010, .012), Tuch_Pflaume=(.085, .014, .055), Tuch_Gold=(.36, .21, .050), Tuch_Petrol=(.010, .070, .080), Tuch_Rosa=(.42, .12, .17))
# --- Anstrich
_setze(None, .30, Lack_Rot=(.30, .014, .012), Lack_Gruen=(.012, .070, .038), Lack_Blau=(.014, .045, .14), Lack_Creme=(.52, .46, .34), Lack_Schwarz=(.012, .012, .013), Lack_Weiss=(.62, .61, .57), Lack_Gelb=(.62, .36, .025), Lack_Tuerkis=(.025, .24, .24), Lack_Rosa=(.56, .19, .25), Lack_Pflaume=(.070, .012, .050),
       Lack_Orange=(.56, .15, .018), Lack_Grau=(.13, .135, .14), Lack_Petrol=(.010, .070, .085), Lack_Braun=(.080, .034, .016), Lack_Silber=(.36, .37, .39), Lack_Nacht=(.016, .014, .040), Kornblond=(.62, .42, .12))
# --- Boeden und Waende innen
_setze("DIELEN", .36, Dielen_Hell=(.22, .125, .060), Dielen_Dunkel=(.040, .020, .011), Dielen_Rot=(.12, .038, .018), Dielen_Grau=(.12, .105, .090), Dielen_Schwarz=(.014, .012, .011))
_setze("PARKETT", .28, Parkett=(.17, .080, .034), Parkett_Dunkel=(.060, .027, .013), Parkett_Hell=(.29, .175, .085))
_setze("SCHACH", .20, Schach_Schwarz=(.012, .012, .014), Schach_Rot=(.17, .018, .016), Schach_Gruen=(.014, .085, .055), Schach_Blau=(.016, .045, .12), Schach_Gelb=(.34, .19, .035), Schach_Rosa=(.36, .11, .14))
_setze("KACHEL", .18, Kachel_Weiss=(.54, .53, .50), Kachel_Blau=(.020, .085, .21), Kachel_Tuerkis=(.022, .22, .22), Kachel_Gelb=(.46, .28, .060), Kachel_Schwarz=(.014, .014, .016), Kachel_Rot=(.24, .022, .016), Kachel_Ziegel=(.20, .080, .045))
_setze("TERRAZZO", .22, Terrazzo=(.30, .28, .24), Terrazzo_Rot=(.21, .075, .055), Terrazzo_Dunkel=(.050, .050, .055), Terrazzo_Gruen=(.080, .135, .105))
_setze("MARMOR", .13, Marmor_Weiss=(.46, .45, .43), Marmor_Gruen=(.018, .060, .042), Marmor_Rot=(.13, .034, .028), Marmor_Schwarz=(.012, .012, .014), Marmor_Creme=(.40, .32, .21))
_setze("TAPETE", .85, Tapete_Rose=(.32, .13, .13), Tapete_Gold=(.27, .17, .055), Tapete_Pflaume=(.075, .018, .050), Tapete_Creme=(.40, .35, .25), Tapete_Petrol=(.014, .070, .080), Tapete_Schwarz=(.016, .014, .016), Tapete_Mint=(.18, .29, .24))
_setze("ORNAMENT", .95, Laeufer_Rot=(.16, .012, .014), Laeufer_Blau=(.018, .030, .100), Laeufer_Gruen=(.014, .060, .036), Laeufer_Pflaume=(.070, .014, .050), Laeufer_Gold=(.24, .14, .040), Laeufer_Schwarz=(.014, .012, .016))
_setze("STERNE", .92, Sternteppich=(.020, .014, .050))
_setze("HOLZ", .34, Nussholz=(.080, .036, .017), Eiche=(.24, .135, .062), Kirschholz=(.18, .055, .024), Mahagoni=(.095, .022, .012), Kiefer=(.36, .22, .105), Ebenholz=(.014, .010, .009), Altholz=(.095, .070, .048))
_setze("ESTRICH", .55, Estrich=(.13, .128, .12), Estrich_Rot=(.16, .050, .036), Estrich_Gruen=(.050, .105, .080), Hofpflaster=(.075, .070, .065), Lehm=(.15, .098, .055), Saegespan=(.30, .19, .095), Sand=(.33, .24, .14))
# --- Metall und Glas
for n, f, r in (("Bronze", (.20, .105, .045), .36), ("Gold", (.72, .47, .15), .22), ("Kupfer_Blank", (.56, .22, .11), .22), ("Zinn", (.36, .36, .35), .34), ("Eisen", (.055, .055, .060), .46), ("Edelstahl", (.50, .51, .53), .24), ("Gruenspan", (.085, .22, .17), .55)):
    STOFF[n] = (None, f, r, 1.0 if n != "Gruenspan" else .2, None)
_setze(None, .04, Diamant=(.62, .72, .78))
_setze(None, .08, Dunkelglas=(.010, .014, .020), Opalglas=(.62, .60, .54))
_setze(None, .55, Haut_Loewe=(.44, .30, .13), Gips=(.58, .56, .52), Fell=(.12, .060, .028), Fisch=(.30, .33, .36), Eis=(.46, .56, .62), Kaffeebohne=(.032, .014, .008), Gewuerz_Rot=(.36, .050, .014), Gewuerz_Gelb=(.56, .29, .020), Gewuerz_Gruen=(.12, .15, .035), Tee=(.050, .030, .014), Heu=(.36, .25, .085), Kohle=(.010, .010, .011), Moos=(.030, .060, .018), Laubwand=(.022, .070, .020))
# --- Licht: Farbe, wenn aus, und wie stark es leuchtet
for n, f, l in (("Neon_Rot", (1, .06, .05), (9, .35, .28)), ("Neon_Blau", (.08, .30, 1), (.35, 2.4, 10)), ("Neon_Gelb", (1, .62, .06), (8, 4.6, .4)), ("Neon_Gruen", (.10, 1, .30), (.4, 7.5, 1.7)), ("Neon_Weiss", (1, .95, .85), (7, 6.6, 5.8)), ("Neon_Pink", (1, .10, .45), (8.5, .55, 3.4)),
                ("Neon_Tuerkis", (.08, .9, .85), (.35, 6.2, 5.8)), ("Neon_Lila", (.55, .12, 1), (3.6, .5, 9)), ("Neon_Orange", (1, .30, .04), (9, 2.3, .2)), ("Milchlicht", (1, .86, .66), (3.2, 2.5, 1.7)), ("Kaltlicht", (.80, .90, 1), (3.0, 3.6, 4.2)), ("Ladenschein", (1, .70, .40), (.95, .58, .27)),
                ("Buntglas_Rot", (.5, .02, .02), (1.5, .06, .04)), ("Buntglas_Blau", (.02, .08, .5), (.06, .28, 1.6)), ("Buntglas_Gelb", (.6, .36, .04), (1.6, .9, .10)), ("Buntglas_Gruen", (.03, .30, .08), (.08, .9, .22)), ("Schirm_Blau", (.02, .05, .12), (.25, .8, 2.2)), ("Schirm_Gruen", (.01, .08, .03), (.10, 1.6, .45)), ("Schirm_Rosa", (.12, .02, .08), (2.0, .25, 1.1)),
                ("Leinwand", (.8, .8, .78), (1.15, 1.25, 1.4)), ("Wasserlicht", (.02, .22, .24), (.05, .55, .60)), ("Feuer", (1, .30, .04), (11, 2.8, .25)), ("Plakatlicht", (.8, .72, .58), (1.6, 1.4, 1.05)), ("Schrift_Gold", (1, .66, .24), (4.6, 2.5, .72)), ("Schrift_Weiss", (1, .92, .78), (4.2, 3.7, 2.9))):
    STOFF[n] = (None, f, .35, 0.0, l)

STOFF["Stubenlicht"] = ("STUBE", (1, .62, .30), .4, 0.0, (1.5, .93, .45))  # bewohntes Zimmer hinter einem Fenster
STOFF["Schummerlicht"] = ("STUBE", (1, .34, .14), .4, 0.0, (.9, .26, .10))

# Muster als HLSL, Vorspann FLAECHE aus calloway_shader.py: p und q in Metern, z.n und z.f Rauschen, z.h Zufall je Stein
MUSTER = {
    "STERNE": "float2 g=q/.55; float2 i=floor(g); float2 l=g-i-.5; float2 j=i+float2(17.0,5.0); float los=z.h(int2(i)); float lo2=z.h(int2(j)); float2 m=l-(float2(los,lo2)-.5)*.5; float w=atan2(m.y,m.x), d=length(m); float st=smoothstep(.02,-.02,d-.10-.06*cos(w*(los>.5?5.0:4.0))); float3 k=los>.66?float3(.50,.08,.30):los>.33?float3(.05,.34,.38):float3(.50,.36,.06); return lerp(Farbe*(.8+z.n(q*120.0)*.4),k,st);",
    "STUBE": "float oben=z.f(q*.9+3.0); float ding=smoothstep(.42,.62,z.n(q*float2(2.1,1.3)+11.0)); return Farbe*(.35+1.1*oben)*lerp(1.0,.38,ding);",
    "PUTZ": "float s=z.f(q*.55)*.55+z.f(float2(q.x*2.3,q.y*.28)+5.0)*.45; float fuss=(1.0-smoothstep(.0,1.0,p.z))*(1.0-step(.5,N.z)); return Farbe*(.70+s*.62+z.n(q*44.0)*.09)*lerp(1.0,.52,fuss*(.35+.65*z.n(q*2.7)));",
    "KLINKER": "float r=floor(q.y/.078); float2 g=float2(q.x/.25+r*.5,q.y/.078); float2 i=floor(g), l=g-i; float fuge=smoothstep(.0,.10,min(min(l.x,1.0-l.x)*3.2,min(l.y,1.0-l.y))); float los=z.h(int2(i)); return lerp(float3(.10,.092,.082)*(.6+z.n(q*60.0)*.5),Farbe*(.60+los*.75)*(.8+z.n(q*45.0)*.4),fuge)*(.65+z.f(q*.7)*.7);",
    "QUADER": "float r=floor(q.y/.42); float2 g=float2(q.x/.92+.5*(r-2.0*floor(r*.5)),q.y/.42); float2 i=floor(g), l=min(g-i,1.0-(g-i)); float fuge=smoothstep(.0,.030,min(l.x*2.2,l.y)); float los=z.h(int2(i)); return Farbe*lerp(.38,1.0,fuge)*(.80+los*.34)*(.70+z.f(q*1.4)*.62)*(.90+z.n(q*52.0)*.18);",
    "BRETTER": "float g=q.x/.155; float i=floor(g), l=min(g-i,1.0-(g-i)); float los=z.h(int2(int(i),7)); float2 e=float2(p.z,q.x)+los*3.0; float zug=z.f(float2(e.x*1.1,e.y*24.0)+los*31.0); float fuge=smoothstep(.0,.06,l); return Farbe*(.62+zug*.7)*(.72+los*.5)*lerp(.14,1.0,fuge)*(.85+z.f(q*1.1)*.3);",
    "WELLE": "float w=.5+.5*sin(q.x*82.0); float fleck=z.f(float2(q.x*1.3,q.y*.22)+3.0); return Farbe*(.42+.72*w)*(.62+fleck*.8);",
    "SCHINDEL": "float r=floor(q.y/.17); float2 g=float2(q.x/.21+.5*(r-2.0*floor(r*.5)),q.y/.17); float2 i=floor(g), l=g-i; float rund=length(float2((l.x-.5)*1.25,1.0-l.y)); float kante=smoothstep(1.02,.86,rund); float los=z.h(int2(i)); return Farbe*(.62+los*.6)*lerp(.35,1.0,kante)*(.72+.5*l.y)*(.8+z.f(q*.8)*.4);",
    "STREIFEN": "float g=frac(q.x/.62); float s=smoothstep(.0,.02,g)*smoothstep(.52,.50,g); return lerp(float3(.50,.45,.36),Farbe,s)*(.70+z.f(q*1.6)*.55);",
    "DIELEN": "float r=floor(q.y/.14), los=z.h(int2(int(r),3)); float laenge=q.x/2.2+los*5.0; float s=floor(laenge); los=z.h(int2(int(s),int(r))); float2 e=q; float zug=z.f(float2(e.x*1.3,e.y*26.0)+los*31.0); float ton=.72+zug*.75; float fuge=smoothstep(.0,.05,min(frac(q.y/.14),1.0-frac(q.y/.14)))*smoothstep(.0,.004,min(frac(laenge),1.0-frac(laenge))); return Farbe*ton*(.75+los*.5)*lerp(.15,1.0,fuge);",
    "PARKETT": "float2 g=q/.42; float2 i=floor(g), l=g-i; float quer=frac((i.x+i.y)*.5)>.25?1.0:0.0; float2 e=quer>.5?l.yx:l; float k=floor(e.x*5.0); float los=z.h(int2(int(i.x)*5+int(k),int(i.y))); float f=e.x*5.0-k; float fuge=smoothstep(.0,.07,min(f,1.0-f))*smoothstep(.0,.014,min(e.y,1.0-e.y)); float zug=z.f(float2(e.x*18.0+k*3.0,e.y*1.4)+los*9.0); return Farbe*(.68+zug*.62)*(.78+los*.44)*lerp(.25,1.0,fuge);",
    "SCHACH": "float2 g=q/.40; float2 i=floor(g), l=min(g-i,1.0-(g-i)); float dunkel=frac((i.x+i.y)*.5)>.25?1.0:0.0; float fuge=smoothstep(.0,.012,min(l.x,l.y)); return lerp(float3(.46,.43,.37),Farbe,dunkel)*(.80+z.f(q*3.1)*.42)*lerp(.4,1.0,fuge);",
    "KACHEL": "float g=N.z>.5?.30:.15; float2 c=q/g; float2 i=floor(c), l=min(c-i,1.0-(c-i)); float fuge=smoothstep(.0,.05,min(l.x,l.y)); float los=z.h(int2(i)); return lerp(float3(.16,.155,.145),Farbe*(.80+los*.36),fuge)*(.85+z.f(q*.9)*.3);",
    "TERRAZZO": "float2 g=q*34.0; float a=z.h(int2(floor(g))), b=z.n(q*57.0); float korn=step(.80,a)*step(.35,b); float3 k=a>.93?float3(.05,.045,.04):a>.86?float3(.32,.12,.07):float3(.56,.52,.44); float2 l=min(frac(q/1.6),1.0-frac(q/1.6)); float fuge=smoothstep(.0,.004,min(l.x,l.y)); return lerp(float3(.42,.27,.09),lerp(Farbe*(.85+z.f(q*4.0)*.35),k,korn*.75),fuge);",
    "MARMOR": "float2 o=q*2.6+float2(z.f(q*1.9),z.f(q*1.9+9.0))*1.5; float ader=pow(saturate(1.0-abs(2.0*z.f(o)-1.0)),30.0); float fein=pow(saturate(1.0-abs(2.0*z.f(o*2.7+4.0)-1.0)),22.0); float hell=dot(Farbe,float3(.33,.33,.33)); float3 zug=hell>.25?Farbe*.42:float3(.42,.38,.32); return lerp(Farbe*(.75+z.f(q*3.0)*.5),zug,saturate(ader*.55+fein*.20));",
    "TAPETE": "float2 g=q/float2(.32,.46); g.x+=frac(floor(g.y)*.5)>.25?.5:0.0; float2 l=frac(g)-.5; float w=atan2(l.y,l.x), d=length(l*float2(1.0,1.15)); float blatt=smoothstep(.02,-.02,d-.30-.11*cos(w*4.0)-.05*cos(w*8.0)); float kern=smoothstep(.02,-.02,abs(d-.17)-.025); float m=saturate(blatt-kern*.7); return Farbe*(.90+z.n(q*90.0)*.12)*lerp(1.0,1.5,m*.55)*lerp(.75,1.05,saturate(z.f(q*.9)*1.4));",
    "ORNAMENT": "float2 g=q/.80; float2 i=floor(g), l=g-i-.5; float w=atan2(l.y,l.x), d=length(l); float stern=smoothstep(.015,-.015,d-.30-.07*cos(w*8.0)); float ring=smoothstep(.015,-.015,abs(d-.36)-.018); float2 k=abs(l); float raute=smoothstep(.02,-.02,abs(k.x+k.y-.62)-.02); float kern=smoothstep(.01,-.01,d-.10-.03*cos(w*6.0)); float3 gold=float3(.30,.19,.065); float web=.85+.22*z.n(q*150.0); float3 c=lerp(Farbe,Farbe*.45,stern); c=lerp(c,gold,saturate(ring+raute)*.75); c=lerp(c,gold*.8,kern); return c*web*(.8+z.f(q*1.3)*.4);",
    "HOLZ": "float los=z.h(int2(int(floor(q.x/.55)),int(floor(p.z/1.2)))); float2 e=N.z>.5?q:q.yx; float zug=z.f(float2(e.x*1.3,e.y*26.0)+los*31.0); float ring=.5+.5*sin((e.y*9.0+z.f(float2(e.x*.8,e.y*3.0)+los*17.0)*5.0)*6.2831853); return Farbe*(.62+zug*.75+ring*.22)*(.85+los*.3);",
    "ESTRICH": "float fleck=z.f(q*.8), fein=z.n(q*38.0); float2 l=min(frac(q/3.0),1.0-frac(q/3.0)); float fuge=smoothstep(.0,.004,min(l.x,l.y)); float oel=smoothstep(.58,.70,z.f(q*1.7+7.0)); return Farbe*(.62+fleck*.75+fein*.12)*lerp(.45,1.0,fuge)*lerp(1.0,.55,oel);",
}
