"""Case v2 del sensore di ripetizioni: batteria 2 x 22 x 21 mm, senza interruttore.

Script per Autodesk Fusion: crea un documento nuovo e modella l'assieme.
Per cambiare una misura si modifica la sezione PARAMETRI e si rilancia.

Assi: X lunghezza (+X = lato USB-C), Y larghezza, Z spessore.
Z = 0 e' la faccia esterna del fondo; la clip sta a Z < 0. Quote in mm.
"""
import adsk.core
import adsk.fusion

# ---------------------------------------------------------------- PARAMETRI
# Batteria (misure fornite: spessore 2, larghezza 22, altezza 21)
BAT_T, BAT_W, BAT_L = 2.0, 22.0, 21.0
BAT_GIOCO_Y = 0.4        # per lato
BAT_GIOCO_X = 0.55       # verso il labbro lato USB
BAT_GIOCO_Z = 0.6        # rigonfiamento della cella + biadesivo in schiuma
ZONA_FILI = 2.55         # spazio per fili / PCM sul lato opposto alla USB

# XIAO nRF52840 Sense
PCB_L, PCB_W, PCB_T = 21.0, 17.8, 1.0
USB_W, USB_H, USB_L, USB_SPORGE = 9.0, 3.2, 7.35, 1.5
COMP_H = 1.8
SPAZIO_SOTTO_PCB = 2.1   # saldature e fili tra cella e PCB

# Case
PARETE = 1.4
FONDO_T = 1.4
COPERCHIO_T = 1.4
RAGGIO = 2.0
LABBRO = 1.0             # spessore dei labbri del fondo
GIOCO_LABBRO = 0.15

# Clip
CLIP_W, CLIP_T, CLIP_LUCE = 15.0, 1.2, 1.5

# ------------------------------------------------------------ QUOTE DERIVATE
X_CAV0 = PARETE
X_BAT0 = X_CAV0 + GIOCO_LABBRO + LABBRO + ZONA_FILI
X_BAT1 = X_BAT0 + BAT_L
X_CAV1 = X_BAT1 + BAT_GIOCO_X + LABBRO + GIOCO_LABBRO
LUNGH = X_CAV1 + PARETE
Y_CAV = BAT_W / 2 + BAT_GIOCO_Y
Y_EST = Y_CAV + PARETE

Z_BAT0 = FONDO_T
Z_BAT1 = Z_BAT0 + BAT_T
Z_CAV = Z_BAT1 + BAT_GIOCO_Z        # soffitto della cavita' batteria
Z_PCB0 = Z_BAT1 + SPAZIO_SOTTO_PCB
Z_PCB1 = Z_PCB0 + PCB_T
Z_USB1 = Z_PCB1 + USB_H
Z_TOP = Z_USB1 + 0.3                # piano di appoggio del coperchio
Z_EST = Z_TOP + COPERCHIO_T

X_PCB1 = X_CAV1 - 0.4
X_PCB0 = X_PCB1 - PCB_L
X_FERMO = X_PCB0 - 0.3              # battuta del PCB quando si inserisce il cavo
Y_PCB = 9.1                         # sede del PCB (semilarghezza)
Y_RIPIANO = 8.3                     # luce sotto il PCB
Y_FERMO = 6.6                       # luce tra le due battute

# Posizioni sul PCB ricavate dalla foto Seeed (+-0,3 mm: da verificare al calibro)
RST_X, RST_Y = X_PCB1 - 1.9, 5.95
LED_X0, LED_X1, LED_Y = X_PCB1 - 2.9, X_PCB1 - 0.6, -5.76

NEW = adsk.fusion.FeatureOperations.NewBodyFeatureOperation
JOIN = adsk.fusion.FeatureOperations.JoinFeatureOperation
CUT = adsk.fusion.FeatureOperations.CutFeatureOperation


def cm(v):
    return v / 10.0


def val(v):
    return adsk.core.ValueInput.createByReal(cm(v))


def punto(x, y):
    return adsk.core.Point3D.create(cm(x), cm(y), 0)


def estrudi(comp, schizzo, nome, z0, z1, op, corpo):
    prof = schizzo.profiles.item(0)
    inp = comp.features.extrudeFeatures.createInput(prof, op)
    inp.startExtent = adsk.fusion.OffsetStartDefinition.create(val(z0))
    inp.setDistanceExtent(False, val(z1 - z0))
    if op != NEW:
        inp.participantBodies = [corpo]
    f = comp.features.extrudeFeatures.add(inp)
    f.name = nome
    return f


def scatola(comp, nome, x0, x1, y0, y1, z0, z1, op=NEW, corpo=None):
    s = comp.sketches.add(comp.xYConstructionPlane)
    s.name = 'Schizzo ' + nome
    s.sketchCurves.sketchLines.addTwoPointRectangle(punto(x0, y0), punto(x1, y1))
    f = estrudi(comp, s, nome, z0, z1, op, corpo)
    if op == NEW:
        f.bodies.item(0).name = nome
    return f.bodies.item(0) if op == NEW else corpo


def foro(comp, nome, x, y, d, z0, z1, corpo):
    s = comp.sketches.add(comp.xYConstructionPlane)
    s.name = 'Schizzo ' + nome
    s.sketchCurves.sketchCircles.addByCenterRadius(punto(x, y), cm(d / 2))
    estrudi(comp, s, nome, z0, z1, CUT, corpo)


def raccorda(comp, corpo, raggio, filtro, nome):
    spigoli = adsk.core.ObjectCollection.create()
    for e in corpo.edges:
        if filtro(e.boundingBox):
            spigoli.add(e)
    inp = comp.features.filletFeatures.createInput()
    inp.addConstantRadiusEdgeSet(spigoli, val(raggio), True)
    comp.features.filletFeatures.add(inp).name = nome


def verticale(bb):
    return (bb.maxPoint.x - bb.minPoint.x < 1e-4
            and bb.maxPoint.y - bb.minPoint.y < 1e-4)


def su_z(z):
    return lambda bb: abs(bb.minPoint.z - cm(z)) < 1e-4 and abs(bb.maxPoint.z - cm(z)) < 1e-4


def guscio(comp, nome, z0, z1):
    b = scatola(comp, nome, 0, LUNGH, -Y_EST, Y_EST, z0, z1)
    raccorda(comp, b, RAGGIO, verticale, 'Spigoli verticali')
    return b


def componente(root, nome):
    occ = root.occurrences.addNewComponent(adsk.core.Matrix3D.create())
    occ.component.name = nome
    return occ.component


def xiao(root):
    c = componente(root, 'XIAO nRF52840 Sense')
    scatola(c, 'PCB', X_PCB0, X_PCB1, -PCB_W / 2, PCB_W / 2, Z_PCB0, Z_PCB1)
    x1 = X_PCB1 + USB_SPORGE
    scatola(c, 'USB-C', x1 - USB_L, x1, -USB_W / 2, USB_W / 2, Z_PCB1, Z_USB1)
    scatola(c, 'Ingombro componenti', X_PCB0 + 2, X_PCB0 + 14, -6.5, 6.5, Z_PCB1, Z_PCB1 + COMP_H)
    # In v1: VBAT(+) a 10,16 mm e GND(-) a 12,07 mm dal bordo opposto alla USB
    scatola(c, 'Pad VBAT (+)', X_PCB0 + 10.16, X_PCB0 + 11.26, 3.2, 5.7, Z_PCB0 - 0.05, Z_PCB0)
    scatola(c, 'Pad GND (-)', X_PCB0 + 12.07, X_PCB0 + 13.17, 3.2, 5.7, Z_PCB0 - 0.05, Z_PCB0)


def batteria(root):
    c = componente(root, 'LiPo 2x22x21')
    scatola(c, 'Cella', X_BAT0, X_BAT1, -BAT_W / 2, BAT_W / 2, Z_BAT0, Z_BAT1)


def telaio(root):
    c = componente(root, 'Case v2 - Telaio')
    b = guscio(c, 'Telaio', FONDO_T, Z_TOP)
    scatola(c, 'Cavita batteria', X_CAV0, X_CAV1, -Y_CAV, Y_CAV, FONDO_T, Z_CAV, CUT, b)
    scatola(c, 'Luce sotto PCB', X_FERMO, X_CAV1, -Y_RIPIANO, Y_RIPIANO, Z_CAV, Z_PCB0, CUT, b)
    scatola(c, 'Sede PCB', X_FERMO, X_CAV1, -Y_PCB, Y_PCB, Z_PCB0, Z_TOP, CUT, b)
    scatola(c, 'Vano fili', X_CAV0, X_FERMO, -Y_FERMO, Y_FERMO, Z_CAV, Z_TOP, CUT, b)
    scatola(c, 'Apertura USB-C', X_CAV1 - 0.1, LUNGH + 0.1, -4.8, 4.8, Z_PCB1 - 0.2, Z_TOP, CUT, b)
    # Scanalature degli scatti: fondo sui lati corti, coperchio sui lati lunghi
    scatola(c, 'Scanalatura fondo fili', X_CAV0 - 0.3, X_CAV0 + 0.05, -9, 9, 2.4, 3.2, CUT, b)
    scatola(c, 'Scanalatura fondo USB', X_CAV1 - 0.05, X_CAV1 + 0.3, -9, 9, 2.4, 3.2, CUT, b)
    for lato, s in (('dx', 1), ('sx', -1)):
        y = sorted((s * (Y_PCB - 0.05), s * (Y_PCB + 0.3)))
        scatola(c, 'Scanalatura coperchio ' + lato, X_PCB0 + 3.1, X_PCB1 - 2.9,
                y[0], y[1], Z_TOP - 1.1, Z_TOP - 0.5, CUT, b)


def coperchio(root):
    c = componente(root, 'Case v2 - Coperchio')
    b = guscio(c, 'Coperchio', Z_TOP, Z_EST)
    for lato, s in (('dx', 1), ('sx', -1)):
        def yy(a, z):
            return sorted((s * a, s * z))
        y = yy(8.25, Y_PCB - 0.15)
        scatola(c, 'Labbro ' + lato, X_PCB0 + 2.6, X_PCB1 - 2.4, y[0], y[1], Z_TOP - 1.4, Z_TOP + 0.05, JOIN, b)
        y = yy(8.9, Y_PCB + 0.1)
        scatola(c, 'Scatto ' + lato, X_PCB0 + 4.1, X_PCB1 - 3.9, y[0], y[1], Z_TOP - 1.0, Z_TOP - 0.6, JOIN, b)
        y = yy(7.6, 8.6)
        scatola(c, 'Premi-PCB fili ' + lato, X_PCB0 + 0.5, X_PCB0 + 3.5, y[0], y[1], Z_PCB1 + 0.05, Z_TOP + 0.05, JOIN, b)
        scatola(c, 'Premi-PCB USB ' + lato, X_PCB1 - 4.0, X_PCB1 - 0.5, y[0], y[1], Z_PCB1 + 0.05, Z_TOP + 0.05, JOIN, b)
    # Finestra LED cieca: 0,4 mm di materiale, cosi' il sudore non entra
    scatola(c, 'Finestra LED', LED_X0 - 0.8, LED_X1 + 0.8, LED_Y - 0.9, LED_Y + 0.9, Z_TOP - 0.1, Z_EST - 0.4, CUT, b)
    raccorda(c, b, 0.8, su_z(Z_EST), 'Raccordo superiore')
    # Il reset resta raggiungibile con uno spillo: serve per il bootloader (doppio reset).
    # Va dopo il raccordo, altrimenti anche il bordo del foro viene raccordato.
    foro(c, 'Foro reset', RST_X, RST_Y, 1.4, Z_TOP - 0.1, Z_EST + 0.1, b)


def fondo(root):
    c = componente(root, 'Case v2 - Fondo con clip')
    b = guscio(c, 'Fondo', 0, FONDO_T)
    y = Y_CAV - 0.2            # i labbri centrano il fondo anche in Y
    x0, x1 = X_CAV0 + GIOCO_LABBRO, X_CAV1 - GIOCO_LABBRO
    scatola(c, 'Labbro fili', x0, x0 + LABBRO, -y, y, FONDO_T - 0.05, 3.4, JOIN, b)
    scatola(c, 'Labbro USB', x1 - LABBRO, x1, -y, y, FONDO_T - 0.05, 3.4, JOIN, b)
    scatola(c, 'Scatto fili', X_CAV0 - 0.1, x0 + 0.05, -8, 8, 2.6, 3.0, JOIN, b)
    scatola(c, 'Scatto USB', x1 - 0.05, X_CAV1 + 0.1, -8, 8, 2.6, 3.0, JOIN, b)
    raccorda(c, b, 0.6, su_z(0), 'Raccordo inferiore')

    # Profilo della clip nel piano XZ (nello schizzo la y positiva e' -Z)
    s = c.sketches.add(c.xZConstructionPlane)
    s.name = 'Schizzo profilo clip'
    g, e = CLIP_LUCE, CLIP_LUCE + CLIP_T
    p = [(2, -0.05), (6.5, -0.05), (6.5, g - 1), None, (7.5, g), (21.0, g), (22.5, 0.35),
         (23.5, 0.35), (27.2, 1.6), (27.2, e), (2, e)]
    linee, archi = s.sketchCurves.sketchLines, s.sketchCurves.sketchArcs
    for a, z in zip(p, p[1:] + p[:1]):
        if a and z:
            linee.addByTwoPoints(punto(*a), punto(*z))
    r = 2 ** -0.5
    archi.addByThreePoints(punto(6.5, g - 1), punto(7.5 - r, g - 1 + r), punto(7.5, g))
    inp = c.features.extrudeFeatures.createInput(s.profiles.item(0), JOIN)
    inp.setSymmetricExtent(val(CLIP_W), True)
    inp.participantBodies = [b]
    c.features.extrudeFeatures.add(inp).name = 'Clip a molla'


# Aspetti presi dalla libreria di Fusion (gli id non dipendono dalla lingua)
LIB_ASPETTI = 'BA5EE55E-9982-449B-9D66-9F036540E140'
COLORI = {'PCB': 'Prism-118', 'USB-C': 'Prism-028', 'Ingombro componenti': 'Prism-116',
          'Pad VBAT (+)': 'Prism-040', 'Pad GND (-)': 'Prism-040', 'Cella': 'Prism-129',
          'Telaio': 'Prism-113', 'Coperchio': 'Prism-115', 'Fondo': 'Prism-121'}


def colora(app, root):
    aspetti = app.materialLibraries.itemById(LIB_ASPETTI).appearances
    for occ in root.occurrences:
        for corpo in occ.component.bRepBodies:
            corpo.appearance = aspetti.itemById(COLORI[corpo.name])


def run(_context: str):
    app = adsk.core.Application.get()
    app.documents.add(adsk.core.DocumentTypes.FusionDesignDocumentType)
    design = adsk.fusion.Design.cast(app.activeProduct)
    design.designType = adsk.fusion.DesignTypes.ParametricDesignType
    root = design.rootComponent
    for crea in (xiao, batteria, telaio, coperchio, fondo):
        crea(root)
    colora(app, root)
    app.activeViewport.fit()
    print('Case %.1f x %.1f x %.1f mm, clip +%.1f' % (LUNGH, 2 * Y_EST, Z_EST, CLIP_LUCE + CLIP_T))
