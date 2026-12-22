"""Run from the checkout with Blender in background mode."""
import sys
from pathlib import Path

sys.dont_write_bytecode = True
sys.path.insert(0,str(Path(__file__).parent))
import atelier
import stone
import gear
import clockface
import garden

atelier.init()
stone.build()
gear.build()
clockface.build()
garden.build()
atelier.save()
