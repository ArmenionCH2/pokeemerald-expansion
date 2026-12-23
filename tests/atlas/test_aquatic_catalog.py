#!/usr/bin/env python3
"""Check the authored aquatic expansion against native default-form graphics."""
from collections import Counter
import csv
from pathlib import Path
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'dev_scripts'))
import atlas_candidate_audit as audit
import atlas_water_habitats as water

rows = audit.audit_aquatic_catalog()
assert len(rows) == 24
assert len({r['species_id'] for r in rows}) == 24
assert Counter((r['habitat'], r['rarity']) for r in rows) == {
    (h, t): 1 for h in water.HABITATS for t in water.TIERS
}
assert all(int(r['mask']) & int(r['favorite']) for r in rows)
assert all(int(r['mask']) & 6 for r in rows if r['habitat'] == 'DEEP_SEA')
assert all(r['width'] == 32 and r['frames'] in (6, 8) for r in rows)
assert len(water.spans()[0]) == 48 and len(water.spans(baseline=True)[0]) == 24
with tempfile.TemporaryDirectory() as tmp:
    csvpath = Path(tmp) / 'bad.csv'
    fields = ['habitat','rarity','species','mask','favorite','reason']
    def rejected(row):
        with csvpath.open('w') as f:
            writer = csv.DictWriter(f, fieldnames=fields, extrasaction='ignore')
            writer.writeheader(); writer.writerow(row)
        try:
            audit.audit_aquatic_catalog(csvpath)
        except ValueError:
            return
        raise AssertionError('invalid aquatic row accepted')
    rejected(dict(rows[0], mask='8', favorite='4'))
    rejected(dict(rows[0], mask='2', favorite='1'))
    rejected(dict(rows[0], habitat='DEEP_SEA', mask='1', favorite='1'))
    rejected(dict(rows[0], species='GRENINJA')) # existing terrestrial member
    rejected(dict(rows[0], species='MAGIKARP')) # existing aquatic member
print('PASS 24 additional aquatic default-form graphics and environmental diets; no cross-roster duplicates')
