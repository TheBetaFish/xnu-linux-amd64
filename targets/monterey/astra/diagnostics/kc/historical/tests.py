#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Regression checks for the resolver and the two recorded loader decisions."""
import json
from pathlib import Path
import unittest
from unittest.mock import patch
import kcselect as k
import inventory as inv
import branches

D=inv.HERE
def js(name):
    return json.loads((D/name).read_text())

r=js('inventory.json')
table=r['bundles']
class Checks(unittest.TestCase):
    def test_01_input(self):
        inv.pin(D/'inventory.json',k.BASELINE)
        self.assertEqual((len(table),sum(v['fileoff'] is not None for v in table.values())),(391,349))
        self.assertEqual(sum(v['x86_override'] for v in table.values()),30)

    def test_02_paths(self):
        allnames=[k.BOOT,*k.PAGEABLE.values()]
        self.assertEqual(k.names('recovery',allnames)[1],'BaseSystemKernelExtensions.kc')
        self.assertEqual(k.names('system',allnames)[1],'SystemKernelExtensions.kc')
        self.assertRaises(ValueError,k.names,'system',allnames[:2])
        self.assertRaises(ValueError,k.names,'recovery',allnames[1:])

    def test_03_identity(self):
        inv.paired(r['boot'],r['pageable'])
        self.assertRaises(ValueError,inv.paired,r['boot'],dict(r['pageable'],boot_uuid=None))
        self.assertRaises(ValueError,inv.paired,r['boot'],dict(r['pageable'],uuid=r['boot']['uuid']))

    def test_04_arch(self):
        data={'OSBundleLibraries':{'a':'1'},'OSBundleLibraries_x86_64':{'b':'2'},
              'CFBundleVersion':'1.5','CFBundleVersion_x86_64':'2'}
        self.assertEqual(inv.arch(data,'OSBundleLibraries'),{'b':'2'})
        self.assertEqual(inv.arch(data,'CFBundleVersion'),'1.5')
        data['OSBundleLibraries_x86_64']={}
        self.assertEqual(inv.arch(data,'OSBundleLibraries'),{})

    def test_05_edges(self):
        ordered=k.order(table,table)
        idx={s:i for i,s in enumerate(ordered)}
        self.assertEqual(len(idx),391)
        edges=[(key,dep) for key,d in table.items() for dep in d['OSBundleLibraries']]
        self.assertEqual(len(edges),2553)
        self.assertTrue(all(idx[a]>idx[b] for a,b in edges))
        self.assertFalse(any(table[a]['collection']=='boot' and table[b]['collection']=='pageable' for a,b in edges))

    def test_06_reject(self):
        a={'collection':'boot','OSBundleLibraries':{'b':'1'}}
        self.assertRaises(ValueError,k.order,{'a':a},['a'])
        self.assertRaises(ValueError,k.order,{'a':a,'b':dict(a,OSBundleLibraries={'a':'1'})},['a'])
        self.assertRaises(ValueError,k.order,{'a':a,'b':dict(a,collection='pageable',OSBundleLibraries={})},['a'])
        self.assertRaises(ValueError,k.inspect_graph,table,['wrong'],[])

    def test_07_roots(self):
        requests=(D/'targets.txt').read_text().split()
        actual=k.closure(table,requests)
        self.assertEqual(actual['counts'],{'boot':47,'pageable':2})
        self.assertEqual(actual['embedded'],39)
        self.assertEqual(actual,js('final/fusion.json')['graph']['requested'])
        self.assertEqual(actual,k.closure(table,list(reversed(requests))+requests))

    def test_08_hosted_without_recovery(self):
        with patch.object(inv,'verify_inputs',side_effect=RuntimeError('unexpected media access')):
            self.assertEqual(k.select('hosted',D/'native/read-payload',k.KERNEL,k.R95,[]),js('hosted.json'))
        self.assertRaises(ValueError,k.open_kernel,D/'native/read-payload',k.KERNEL,'0'*64)

    def test_09_parser(self):
        self.assertEqual(k.read_payload(D/'native/read-payload',b'\0'*32),{'xnu_payload_check':-8})
        for path in ('fusion.json','final/fusion.json'):
            data=js(path)
            self.assertFalse(data['execution'])
            self.assertIsNone(data['collection_payload'])
            self.assertEqual(data['admission'],'HOLD')
            self.assertEqual(data['selected_source_built_payload']['xnu_payload_check'],0)
            self.assertEqual([v['xnu_payload_check'] for v in data['verified_pair'].values()],[-8,-8])

    def test_10_chains(self):
        a=js('chains-first.json')
        self.assertEqual(a,js('final/chains.json'))
        self.assertEqual(sum(a[x]['pointers'] for x in ('boot','pageable')),654572)
        self.assertEqual(sum(a[x]['references']['exact_external_name'] for x in ('boot','pageable')),454286)
        self.assertTrue(all(a[x]['reference_verified'] for x in ('boot','pageable')))

    def test_11_branches(self):
        branches.selftest()
        b=js('branches.json')
        self.assertEqual(sum(b['decoded_to_kernel'].values()),195843)
        self.assertEqual(b['reference_classes'],{'external_name_present':195843})
        self.assertTrue(b['external_sets_identical'])

    def test_12_slots(self):
        m=js('layout.json')['integrated']
        self.assertTrue(all(m['map_anchors'].values()))
        self.assertEqual(m['placement_mismatches'],8)
        self.assertEqual(m['source_built_segments']['__DATA']['bytes']-m['slots_by_name']['__DATA']['bytes'],872448)
        self.assertFalse(m['segments_with_initial_wx'])
        self.assertEqual(m['boot_segments_with_initial_wx'],['__HIB'])

    def test_13_abi(self):
        for path,choose in [('../abi/recovery.json','final/fusion.json'),('../abi/R95.json','fusion.json')]:
            other=js(path)
            self.assertEqual(other['kext_inventory_sha256'],k.BASELINE)
            self.assertEqual(other['kext']['dependency_edges'],js(choose)['graph']['edges_total'])
            self.assertFalse(other['kext']['edges_outside_advertised_range'])
            self.assertFalse(other['kext']['boot_to_pageable'])

    def test_14_manifest(self):
        item=js('final/fusion.json')['graph']['manifest']
        self.assertEqual(item['requested'],138)
        self.assertEqual(len(item['indirect']),3)
        self.assertFalse(item['not_reached'])
        self.assertEqual(item['referenced_boot'],51)

if __name__=='__main__':
    unittest.main(verbosity=2)

