"""Regenerate original SVG documentation diagrams (Python 3 + Graphviz dot)."""
from pathlib import Path
import subprocess
import html

ROOT = Path(__file__).resolve().parents[1]
IMG = ROOT / "images"
D = Path(__file__).resolve().parent
STYLE = '''
graph [bgcolor="#ffffff", pad=0.18, nodesep=0.34, ranksep=0.42, fontname="DejaVu Sans", fontsize=12];
node [shape=box, style="rounded,filled", fillcolor="#eaf1f7", color="#52758d", fontname="DejaVu Sans", fontsize=12, margin="0.14,0.10", penwidth=1.25, fontcolor="#182c3b"];
edge [color="#50697b", fontname="DejaVu Sans", fontsize=10, fontcolor="#314b5d", arrowsize=0.7, penwidth=1.3];
'''
def graph(name, body):
    src = D / (name + ".dot")
    src.write_text("digraph " + name + " {\n" + STYLE + body + "\n}\n")
    subprocess.run(["dot", "-Tsvg", str(src), "-o", str(IMG / (name + ".svg"))], check=True)

graph("SoftwareFlow", r'''
    wand [label="PixelPanelWand\nPose + events", fillcolor="#e6f5e9"];
    radio [label="PanelRadio\nESP-NOW callback"];
    queue [label="8-packet RTOS queue", shape=cylinder, style=filled, fillcolor="#fdf3dc", color="#b58735"];
    main [label="main.cpp\nApplication coordinator", fillcolor="#d4e8fa", penwidth=2];
    menu [label="PanelMenu\nNavigate / render"];
    ctrl [label="PanelController\nActive Scene*"];
    scene [label="Scene / game\nUpdate and render"];
    fb [label="PixelFramebuffer\n30 × 30 logical RGB", shape=cylinder, style=filled];
    out [label="PixelOutput\nMap + brightness + RMT"];
    leds [label="5 LED data streams\n900 pixels", fillcolor="#e6f5e9"];
    pots [label="Physical pots", fillcolor="#e6f5e9"];
    dif [label="Diffuser\nClamp + PWM"];
    servo [label="4 servos", fillcolor="#e6f5e9"];
    wand -> radio [label=" wireless"];
    radio -> queue [label=" validate / enqueue"];
    queue -> main [label=" dequeue / dedupe"];
    main -> menu [label=" menu input"];
    menu -> main [label=" MenuAction", constraint=false];
    main -> ctrl [label=" dispatch"];
    ctrl -> scene [label=" virtual calls"];
    menu -> fb [label=" draw"]; scene -> fb [label=" draw"];
    fb -> out -> leds;
    pots -> main [label=" sample", constraint=false];
    main -> dif [label=" position"]; dif -> servo;
    main -> out [label=" show()", constraint=false, style=dashed];
    {rank=same; menu; ctrl; dif}
    {rank=same; scene; servo}
''')
graph("MainLoop", r'''
    start [label="setup()\nInitialize / register / boot mode", fillcolor="#e6f5e9"];
    sample [label="Sample pots if due"];
    more [label="Queued packet?", shape=diamond, style=filled, fillcolor="#fdf3dc", margin=0.06];
    event [label="Dequeue packet\nRecognize new event"];
    mode [label="Ambient mode?", shape=diamond, style=filled, fillcolor="#fdf3dc", margin=0.06];
    ambient [label="Double-click exits Ambient\nOther inputs ignored"];
    interactive [label="Route button / gesture\nThen pose to menu or scene"];
    render [label="Clear on mode boundary\nRender active scene OR menu", fillcolor="#d4e8fa"];
    diffuser [label="Compute diffuser request\nClamp and apply"];
    output [label="PixelOutput::show()\nPack GRB / start all channels\nWait for completion", fillcolor="#e6f5e9"];
    start -> sample -> more;
    more -> event [label=" yes"];
    event -> mode;
    mode -> ambient [label=" yes"]; mode -> interactive [label=" no"];
    again [label="Next queued packet", shape=ellipse, style=filled, fillcolor="#f3f7f9"];
    ambient -> again; interactive -> again; again -> more [constraint=false];
    {rank=same; ambient; interactive}
    more -> render [label=" no"];
    render -> diffuser -> output;
    output -> sample [label=" next loop", constraint=false];
''')
graph("Navigation", r'''
    ambient [label="Ambient mode\nBoot; automatic rotation", fillcolor="#e6f5e9"];
    main [label="Main menu\nSCENE / GAMES / SETUP / TEST", fillcolor="#d4e8fa"];
    content [label="SCENE / GAMES / TEST\nItem list"];
    setup [label="SETUP\nBRITE / DIFFO"];
    active [label="Running animation, game or test\nSingle-click is scene-specific"];
    value [label="Value editor\nPitch adjusts setting"];
    ambient -> main [label=" double-click either way", dir=both];
    main -> content [label=" single ↓ / double ↑", dir=both]; main -> setup [label=" single ↓ / double ↑", dir=both];
    content -> active [label=" single ↓ / double ↑", dir=both]; setup -> value [label=" single ↓ / double ↑", dir=both];
    {rank=same; content; setup} {rank=same; active; value}
''')
graph("SceneHierarchy", r'''
    main [label="main.cpp\nConstructs scene objects\nRegisters references", fillcolor="#d4e8fa"];
    ctrl [label="PanelController\nScene* scenes[] / games[]\nOne activeScene pointer"];
    base [label="Scene\nVirtual interface\nname() / render() required", fillcolor="#e6f5e9"];
    simple [label="Simple scenes\nCheckerboard, Eyeballs,\nStars, Pacman, Fireworks"];
    complex [label="Other scenes\nPond, Spiral, Scope,\nMarbles, Bee"];
    games [label="Games\nBUMPR, ROAST, MAZE"];
    special [label="TestScene\nFastLEDScene"];
    main -> ctrl [label=" registers"];
    ctrl -> base [label=" virtual dispatch"];
    base -> simple [dir=back, arrowtail=empty, label=" derives"];
    base -> complex [dir=back, arrowtail=empty];
    base -> games [dir=back, arrowtail=empty];
    base -> special [dir=back, arrowtail=empty];
    {rank=same; simple; complex; games; special}
''')
graph("FastLEDFlow", r'''
    ambient [label="Boot Ambient\n60 s auto-advance", fillcolor="#e6f5e9"];
    manual [label="SCENE → F.LED\nSingle-click advance", fillcolor="#e6f5e9"];
    fast [label="FastLEDScene\nSelect effect / begin / update", fillcolor="#d4e8fa"];
    effects [label="FastLEDAnimation*\nBalls · Dots · Noise\nFlowField · Wave2d · Fire"];
    crgb [label="Shared CRGB[900]", shape=cylinder, style=filled];
    fb [label="PixelFramebuffer\nCopy color components", shape=cylinder, style=filled];
    output [label="PixelOutput\nOriginal RMT pipeline"];
    ambient -> fast; manual -> fast; fast -> effects [label=" update()"];
    effects -> crgb [label=" draw"]; crgb -> fb [label=" copy"]; fb -> output;
    {rank=same; ambient; manual}
''')
graph("PondFlow", r'''
    waves [label="Five base waves"];
    ripple [label="Thrust / skip\nRadial ripple buffer", fillcolor="#e6f5e9"];
    height [label="32 × 32 height field\nSum including one-pixel halo", fillcolor="#d4e8fa"];
    shade [label="Select color mode\nHeight / slope / hybrid"];
    palette [label="Palette + intensity"];
    shimmer [label="Four shimmer waves\nThreshold + cubic highlight"];
    water [label="30 × 30 water image", shape=cylinder, style=filled];
    bubbles [label="Swipe bubbles\nAging particle pool", fillcolor="#e6f5e9"];
    compose [label="Additive bubble overlay"];
    fb [label="Panel framebuffer", shape=cylinder, style=filled];
    waves -> height; ripple -> height; height -> shade -> palette -> water;
    shimmer -> water [label=" highlight"]; water -> compose; bubbles -> compose; compose -> fb;
    {rank=same; waves; ripple} {rank=same; palette; shimmer} {rank=same; water; bubbles}
''')
graph("BeeStates", r'''
    walking [label="Walking\nBackground scrolls", fillcolor="#e6f5e9"];
    disturb [label="DisturbingNest\nChange to standing pose"];
    emerge [label="BeesEmerging\nSpawn bees near nest"];
    attack [label="UnderAttack\nJump / swat"];
    flee [label="Fleeing\nRun, bees follow"];
    end [label="Escaped\nClear bees; scroll text"];
    walking -> disturb [label=" nest trigger"];
    disturb -> emerge [label=" next update"];
    emerge -> attack [label=" 1.5 s"];
    attack -> flee [label=" 2 s"];
    flee -> end [label=" world x ≥ 210"];
    end -> walking [label=" text done + 1 s\n reset", constraint=false];
''')
graph("MarbleFlow", r'''
    pose [label="Roll / pitch\nDeadband + acceleration", fillcolor="#e6f5e9"];
    step [label="Fixed 10 ms physics step"];
    next [label="For each marble\nAcceleration / drag / speed clamp"];
    x [label="Attempt X", shape=diamond, style=filled, fillcolor="#fdf3dc"];
    mx [label="Move X\nUpdate occupancy"];
    bx [label="Blocked: damp vx\nPossible Y deflection"];
    y [label="Clamp vy / attempt Y", shape=diamond, style=filled, fillcolor="#fdf3dc"];
    my [label="Move Y\nUpdate occupancy"];
    by [label="Blocked: damp vy\nPossible X deflection"];
    more [label="More marbles?", shape=diamond, style=filled, fillcolor="#fdf3dc"];
    done [label="Physics step complete\nMaze checks cell after step", fillcolor="#d4e8fa"];
    pose -> step -> next -> x;
    x -> mx [label=" free"]; x -> bx [label=" blocked"];
    mx -> y; bx -> y;
    y -> my [label=" free"]; y -> by [label=" blocked"];
    my -> more; by -> more; more -> next [label=" yes", constraint=false];
    more -> done [label=" no"]; {rank=same; mx; bx} {rank=same; my; by}
''')
graph("CollidingStates", r'''
    ready [label="Ready\n3 s countdown", fillcolor="#e6f5e9"];
    play [label="Playing\nEvaluate analytic positions"];
    result [label="Result (1.7 s)\nScore or MISS!"];
    retry [label="Retry (7 s)\nCLICK TO RETRY", fillcolor="#fdf3dc", color="#b58735"];
    over [label="GameOver\nTotal + best", fillcolor="#d4e8fa"];
    ready -> play [label=" countdown done"];
    play -> result [label=" thrust or timeout"];
    result -> ready [label=" success, next level", constraint=false];
    result -> retry [label=" miss"];
    result -> over [label=" final success"];
    retry -> ready [label=" single-click\n same level", constraint=false];
    retry -> over [label=" timeout"];
    over -> ready [label=" single-click\n new game", constraint=false];
    {rank=same; retry; over}
''')
graph("RoastStates", r'''
    roast [label="Roasting\nHeat + doneness + flares", fillcolor="#e6f5e9"];
    burn [label="Burned\nReset fire intensity", fillcolor="#fdf3dc", color="#b58735"];
    lift [label="Raise stick\nReach drop height"];
    drop [label="Release / fall\nImpact + sparks"];
    result [label="Result\nTime + best OR BURN! NO SCORE", fillcolor="#d4e8fa"];
    roast -> result [label=" doneness ≥ 100"];
    roast -> burn [label=" ignition timer ≥ 0.75 s"];
    burn -> lift; lift -> drop; drop -> result [label=" end spark sequence"];
    result -> roast [label=" single-click", constraint=false];
''')

# Hand-authored mapping and explanatory geometry in SVG. No external assets.
def svg(name, w, h, inner):
    (IMG/(name+".svg")).write_text(f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}" viewBox="0 0 {w} {h}" font-family="DejaVu Sans, Arial, sans-serif" fill="#182c3b"><rect width="{w}" height="{h}" rx="10" fill="white"/>{inner}</svg>\n')
def txt(x,y,t,size=14,anchor="start",color="#182c3b",weight="normal"):
    return f'<text x="{x}" y="{y}" font-size="{size}" text-anchor="{anchor}" fill="{color}" font-weight="{weight}">{html.escape(str(t))}</text>'
def line(x,y,X,Y,color="#52758d",width=1,dash=""):
    return f'<line x1="{x}" y1="{y}" x2="{X}" y2="{Y}" stroke="{color}" stroke-width="{width}" {f"stroke-dasharray={chr(34)}{dash}{chr(34)}" if dash else ""}/>'
def rect(x,y,w,h,fill,stroke="none",rx=0):
    return f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{rx}" fill="{fill}" stroke="{stroke}"/>'
def circle(x,y,r,fill):
    return f'<circle cx="{x}" cy="{y}" r="{r}" fill="{fill}"/>'

# Physical mapping: all 30 rows and all 900 pixels, channel arrows each row.
colors=["#166b9e","#19856a","#9d6b1b","#923e85","#4a58a6"]
light=["#e7f2fa","#e6f5ed","#fbf1de","#f7e9f3","#eeedf9"]
s=[]; gx=88; gy=55; step=15
s += [txt(28,28,"30 × 30 LED matrix — five independent 180-pixel runs",19,weight="bold")]
for c in range(5):
    top=gy+(4-c)*6*step
    s += [rect(gx-8,top-7,450,90,light[c],"#c5d3dc",3)]
    s += [txt(568,top+26,f"CH {c}   GPIO {[18,19,25,26,27][c]}",15,color=colors[c],weight="bold"),txt(568,top+46,f"y = {c*6}–{c*6+5}",13),txt(568,top+64,"180 LEDs",12)]
    for lr in range(6):
        y=c*6+lr; yy=gy+(29-y)*step
        s += [line(gx,yy,gx+29*step,yy,colors[c],1.5)]
        for x in range(30):
            s += [circle(gx+x*step,yy,2.3,colors[c])]
        if lr<5:
            end=gx+29*step if lr%2==0 else gx
            s += [line(end,yy,end,yy-step,colors[c],2.0)]
        # arrow at center of row
        mid=gx+14.5*step
        d=1 if lr%2==0 else -1
        s += [f'<path d="M {mid-d*4} {yy-4} L {mid+d*4} {yy} L {mid-d*4} {yy+4}" fill="none" stroke="{colors[c]}" stroke-width="2.3"/>']
        if lr==0:
            s += [txt(gx-17,yy+4,str(y),11,"end"),circle(gx,yy,4.8,colors[c])]
        if lr==5:
            s += [txt(gx-17,yy+4,str(y),11,"end"),rect(gx-4,yy-4,8,8,colors[c])]
s += [txt(gx,515,"(0,0)",13,"middle",weight="bold"),txt(gx+29*step,515,"(29,0)",13,"middle",weight="bold"),
      txt(30,55,"y ↑",13),txt(285,533,"x →",13,"middle"),txt(568,520,"● Input    ■ End",13)]
svg("PanelMapping",780,550,"".join(s))

# Example from level 5: unfolded right mirror, bounce at 29,13.
s=[txt(26,30,"Reflection by unfolding: level 5, pixel A",19,weight="bold")]
# Two tiled panels 29 wide with 8 px / unit, use y=0 ..29
for x,w,c in [(35,232,"#e7f2fa"),(267,232,"#f1f4f5")]:
    s += [rect(x,54,w,232,c,"#52758d")]
s += [txt(151,77,"Real panel",13,"middle",weight="bold"),txt(383,77,"Mirrored tile +1",13,"middle",weight="bold")]
def xy(x,y): return (35+x*8,286-y*8)
A=xy(7,2); B=xy(29,13); V=xy(43,20); F=xy(15,20)
s += [line(*A,*V,"#9d6b1b",2.5,"6 4"),line(*A,*B,"#166b9e",3.4),line(*B,*F,"#166b9e",3.4)]
for p,c in [(A,"#166b9e"),(B,"#166b9e"),(F,"#166b9e"),(V,"#9d6b1b")]: s += [circle(*p,5,c)]
s += [txt(A[0]-7,A[1]-11,"Start (7,2)",12),txt(B[0]+9,B[1]+5,"Bounce (29,13)",12),txt(F[0]-7,F[1]-12,"Meet (15,20)",12,"middle"),txt(V[0]+8,V[1]-10,"Virtual (43,20)",12),
      txt(28,310,"Solid: actual reflected path",13,color="#166b9e"),txt(285,310,"Dashed: unfolded line",13,color="#9d6b1b"),
      txt(28,337,"The virtual endpoint folds back to x = 58 − 43 = 15.",13)]
svg("ReflectedPath",535,355,"".join(s))

# Fractional-y case: below, full row, upper. Visualise proportional intensities.
s=[txt(24,28,"Subpixel ball rendering",19,weight="bold")]
for i,(frac,title) in enumerate([(0,"y = n"),(.35,"y = n + 0.35"),(.8,"y = n + 0.80")]):
    x=36+i*195
    s += [txt(x+52,59,title,14,"middle",weight="bold")]
    for row,scale in enumerate([frac,1,1-frac]):
        for j in range(3):
            ch=round(240*scale); co=f"rgb({ch},{round(150*scale)},{round(45*scale)})"
            s += [rect(x+j*36,74+row*36,33,33,co,"#61717a",4)]
    s += [txt(x+118,95,f"{round(frac*100)}%",12),txt(x+118,131,"100%",12),txt(x+118,167,f"{round((1-frac)*100)}%",12)]
s += [txt(24,211,"The outer rows share one row's brightness; the middle stays full.",14),
      txt(24,233,"As the fractional y increases, brightness shifts upward smoothly.",14)]
svg("BallSubpixel",625,250,"".join(s))
