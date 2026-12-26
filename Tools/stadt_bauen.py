"""Baut das Strassennetz von Port Halden neu: Strassen, Bloecke, Haeuser, Adressen, Baeume und Seitenverstecke.
Schreibt Source/TheCalloway/Core/NetzData.inl. Danach Tools/karte_bauen.py laufen lassen.
Braucht numpy, scipy und shapely, nur zum Bauen, nicht im Spiel. Aufruf: python3 Tools/stadt_bauen.py
Form der Insel und Autobahn: Tools/stadt/form.json, Strassen je Viertel: netz.py, Grundstuecke und Haeuser: haus.py, Groessen der Laeden: laden_plaetze.txt."""
import os
import runpy
import shutil
import sys

HIER = os.path.join(os.path.dirname(os.path.abspath(__file__)), "stadt")
sys.dont_write_bytecode = True
sys.path.insert(0, HIER)
os.chdir(HIER)
runpy.run_path(os.path.join(HIER, "haus.py"), run_name="__main__")
shutil.move("NetzData.inl", os.path.join(HIER, "..", "..", "Source", "TheCalloway", "Core", "NetzData.inl"))
