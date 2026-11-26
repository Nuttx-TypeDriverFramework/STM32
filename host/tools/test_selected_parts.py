"""PC-only regression runner for STM32H7 sub-series package authoring models."""
from pathlib import Path
import sys
import unittest


if __name__ == "__main__":
    host = Path(__file__).resolve().parents[1]
    suite = unittest.TestSuite()
    for sub in sorted(p for p in host.iterdir() if p.is_dir() and p.name.upper().startswith("STM32H7")):
        suite.addTests(unittest.defaultTestLoader.discover(str(sub), pattern="checks_*.py", top_level_dir=str(sub)))
    if suite.countTestCases() == 0:
        raise SystemExit("No STM32H7 sub-series checks discovered.")
    result = unittest.TextTestRunner(verbosity=2).run(suite)
    sys.exit(0 if result.wasSuccessful() else 1)
