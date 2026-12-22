"""Controlla ed esporta il case aperto in Fusion (lanciare dopo case_v2.py).

Si ferma se una feature e' in errore o se due parti si compenetrano.
Scrive in cad/v2: STEP e F3D dell'assieme, un STL per ogni parte stampata.
"""
import os

import adsk.core
import adsk.fusion

QUI = os.path.dirname(os.path.abspath(__file__))
STAMPATE = {'Telaio': 'telaio', 'Coperchio': 'coperchio', 'Fondo': 'fondo_clip'}


def controlla(design):
    tl = design.timeline
    errori = [tl.item(i).name for i in range(tl.count) if tl.item(i).healthState != 0]
    assert not errori, 'Feature in errore: %s' % errori
    occ = adsk.core.ObjectCollection.create()
    for o in design.rootComponent.occurrences:
        occ.add(o)
        for b in o.component.bRepBodies:
            assert b.isSolid and b.lumps.count == 1, 'Corpo non unico: ' + b.name
    trovate = design.analyzeInterference(design.createInterferenceInput(occ))
    assert trovate.count == 0, 'Interferenze: %d' % trovate.count


def run(_context: str):
    design = adsk.fusion.Design.cast(adsk.core.Application.get().activeProduct)
    controlla(design)
    dest = os.path.join(QUI, 'v2').replace('\\', '/')
    os.makedirs(dest, exist_ok=True)
    em = design.exportManager
    assert em.execute(em.createSTEPExportOptions(dest + '/case_v2.step'))
    assert em.execute(em.createFusionArchiveExportOptions(dest + '/case_v2.f3d'))
    for o in design.rootComponent.occurrences:
        for b in o.component.bRepBodies:
            if b.name in STAMPATE:
                op = em.createSTLExportOptions(b, dest + '/' + STAMPATE[b.name] + '.stl')
                op.meshRefinement = adsk.fusion.MeshRefinementSettings.MeshRefinementHigh
                assert em.execute(op)
    print('Controlli superati. Esportati:', sorted(os.listdir(dest)))
