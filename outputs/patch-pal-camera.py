#!/usr/bin/env python3
"""Reapply the New 3DS hold-X rear-view hook after PAL code generation."""
from pathlib import Path

root = Path(__file__).resolve().parent.parent
source = root / 'work/pal-recomp/generated/recomp_085.c'
text = source.read_text(encoding='utf-8')
anchor = "void fn_8029F190(CPU* c) {\n\tENTER(0x8029F190u);\n"
hook = '''	/* Align the rear camera to the kart each tick, without leaving mode 8
	   in race control or overriding the start and replay cameras. */
	{
		uint32_t cam=c->r[3];
		if (LD8(cam+0xE3u)==0) {
			uint32_t owner=__atomic_load_n(&g_mkdd_rear_view_override_owner,__ATOMIC_RELAXED);
			if (LD8(cam+0xE1u)!=0) {
				__atomic_store_n(&g_mkdd_rear_view_override_owner,0,__ATOMIC_RELAXED);
			} else if (__atomic_load_n(&g_mkdd_rear_view_held,__ATOMIC_RELAXED)) {
				__atomic_store_n(&g_mkdd_rear_view_override_owner,cam,__ATOMIC_RELAXED);
				fn_802B7714(c);
				ST8(cam+0xE1u,0);
				RET();
			} else if(owner==cam) {
				__atomic_store_n(&g_mkdd_rear_view_override_owner,0,__ATOMIC_RELAXED);
				CPU saved=*c;fn_802B60A0(c);*c=saved;
			}
		}
	}
'''
if text.count(anchor) != 1:
    raise SystemExit('Expected primary KartCam::DoCameraMode at 0x8029F190 exactly once')
if '/* X is a New 3DS-only rear-view hold.' in text or hook.strip() in text:
    print('New 3DS hold-X rear-view hook already present')
else:
    text = text.replace(anchor, anchor + hook, 1)
    source.write_text(text, encoding='utf-8')
    print('Applied New 3DS hold-X rear-view hook to primary KartCam')
