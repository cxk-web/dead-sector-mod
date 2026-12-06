#!/usr/bin/env python3
"""Read-only live memory inspector for DEAD SECTOR Demo (UE5 MOTH_ZOMBIES)."""
import ctypes, ctypes.wintypes as wt, struct, psutil, sys

k32 = ctypes.WinDLL('kernel32', use_last_error=True)
k32.OpenProcess.restype = wt.HANDLE
k32.OpenProcess.argtypes = [wt.DWORD, wt.BOOL, wt.DWORD]
k32.ReadProcessMemory.restype = wt.BOOL
k32.ReadProcessMemory.argtypes = [wt.HANDLE, ctypes.c_void_p, ctypes.c_void_p, ctypes.c_size_t, ctypes.POINTER(ctypes.c_size_t)]
psapi = ctypes.WinDLL('psapi', use_last_error=True)

class MODULEINFO(ctypes.Structure):
    _fields_ = [('lpBaseOfDll', ctypes.c_void_p), ('SizeOfImage', wt.DWORD), ('EntryPoint', ctypes.c_void_p)]
psapi.EnumProcessModulesEx.argtypes = [wt.HANDLE, ctypes.c_void_p, wt.DWORD, ctypes.POINTER(wt.DWORD), wt.DWORD]
psapi.GetModuleInformation.argtypes = [wt.HANDLE, wt.HMODULE, ctypes.POINTER(MODULEINFO), wt.DWORD]

class LiveUE5:
    RVA_GNAMES_BLOCKS = 0x82EAA90
    RVA_GOBJECTS      = 0x83B8AA0
    RVA_GWORLD        = 0x8542DA8

    def __init__(self):
        pid = next(p.info['pid'] for p in psutil.process_iter(['pid', 'name'])
                   if p.info['name'] and p.info['name'].lower() == 'deadsectordemo-win64-shipping.exe')
        self.pid = pid
        self.h = k32.OpenProcess(0x0410, False, pid)
        assert self.h, f"OpenProcess failed: {ctypes.get_last_error()}"
        hmods = (wt.HMODULE * 1024)(); needed = wt.DWORD()
        psapi.EnumProcessModulesEx(self.h, hmods, ctypes.sizeof(hmods), ctypes.byref(needed), 0x03)
        mi = MODULEINFO()
        psapi.GetModuleInformation(self.h, hmods[0], ctypes.byref(mi), ctypes.sizeof(mi))
        self.base = mi.lpBaseOfDll
        self.size = mi.SizeOfImage
        self.blocks_base = self.base + self.RVA_GNAMES_BLOCKS
        self._bc = {}

    def rpm(self, addr, sz):
        if not addr or sz <= 0: return b''
        b = ctypes.create_string_buffer(sz); rd = ctypes.c_size_t()
        return b.raw[:rd.value] if k32.ReadProcessMemory(self.h, ctypes.c_void_p(addr), b, sz, ctypes.byref(rd)) else b''

    def u64(self, a): b = self.rpm(a, 8); return struct.unpack('<Q', b)[0] if len(b) == 8 else 0
    def u32(self, a): b = self.rpm(a, 4); return struct.unpack('<I', b)[0] if len(b) == 4 else 0
    def i32(self, a): b = self.rpm(a, 4); return struct.unpack('<i', b)[0] if len(b) == 4 else 0
    def f32(self, a): b = self.rpm(a, 4); return struct.unpack('<f', b)[0] if len(b) == 4 else 0.0
    def u8(self, a):  b = self.rpm(a, 1); return b[0] if len(b) == 1 else 0

    def gn(self, idx):
        if idx == 0: return 'None'
        blk = idx >> 16; off = (idx & 0xFFFF) * 2
        if blk not in self._bc:
            p = self.u64(self.blocks_base + blk * 8)
            self._bc[blk] = self.rpm(p, 0x20000) if p else b''
        d = self._bc[blk]
        if off + 2 > len(d): return ''
        hdr = struct.unpack_from('<H', d, off)[0]; ln = hdr >> 6
        if ln == 0 or ln > 256: return ''
        if hdr & 1: return d[off+2:off+2+ln*2].decode('utf-16le', 'replace')
        return d[off+2:off+2+ln].decode('latin1', 'replace')

    def gon(self, u):
        if not u: return 'None'
        return self.gn(self.u32(u + 0x18))

    def load_all(self):
        objs_ptr = self.u64(self.base + self.RVA_GOBJECTS)
        num_el = self.u32(self.base + self.RVA_GOBJECTS + 0x14)
        num_ch = self.u32(self.base + self.RVA_GOBJECTS + 0x1C)
        self.by_name = {}
        self.inst = {}
        for ci in range(num_ch):
            ch = self.u64(objs_ptr + ci * 8)
            cnt = min(65536, num_el - ci * 65536)
            raw = self.rpm(ch, cnt * 24)
            for i in range(cnt):
                u = struct.unpack_from('<Q', raw, i*24 + 8)[0]
                if not u: continue
                cn = self.gon(self.u64(u + 0x10)); nm = self.gon(u)
                if cn in ('Class', 'ScriptStruct', 'Function'):
                    self.by_name[f'{self.gon(self.u64(u+0x20))}.{nm}'] = u
                if cn in ('Class', 'ScriptStruct'):
                    self.by_name[nm] = u
                self.inst.setdefault(cn, []).append(u)

    def dump_struct_prop(self, owner_key, prop_name):
        u = self.by_name.get(owner_key)
        if not u: print('NO OWNER:', owner_key); return
        ff = self.u64(u + 0x50)
        while ff:
            fn = self.gn(self.u32(ff + 0x20))
            if fn == prop_name:
                ft = self.gn(self.u32(self.u64(ff + 0x08)))
                st = self.u64(ff + 0x70) if ft == 'StructProperty' else self.u64(self.u64(ff + 0x78) + 0x70)
                print(f'STRUCT {owner_key}.{prop_name} -> {self.gon(st)} (sz=0x{self.u32(st+0x58):X}):')
                sf = self.u64(st + 0x50)
                while sf:
                    sft = self.gn(self.u32(self.u64(sf + 0x08))); sfn = self.gn(self.u32(sf + 0x20))
                    print(f'  +0x{self.u32(sf+0x44):02X} [{self.u32(sf+0x34):2X}] {sft} {sfn}')
                    sf = self.u64(sf + 0x18)
            ff = self.u64(ff + 0x18)

    def close(self):
        k32.CloseHandle(self.h)

if __name__ == '__main__':
    ue = LiveUE5()
    ue.load_all()
    print(f'PID={ue.pid} Base=0x{ue.base:X} Size=0x{ue.size:X}')
    ue.dump_struct_prop('ZWeaponComponent.ServerFire', 'Shot')
    ue.dump_struct_prop('ZWeaponState', 'Ammo')

    gs = [x for x in ue.inst.get('ZGameState', []) if not ue.gon(x).startswith('Default__')][0]
    print(f'\nZGameState @ 0x{gs:X}: Round={ue.i32(gs+0x3D8)} EnemiesLeft={ue.i32(gs+0x3F0)} RoundEnemies={ue.i32(gs+0x3F4)} bFieldPower={ue.u8(gs+0x544)}')

    em_list = [x for x in ue.inst.get('ZEnemyManager', []) if not ue.gon(x).startswith('Default__')]
    enemy_set = set(ue.inst.get('ZEnemy', []))
    if em_list:
        em = em_list[0]
        print(f'ZEnemyManager @ 0x{em:X}:')
        emraw = ue.rpm(em, 0x870)
        for o in range(0x28, 0x860, 8):
            p, cnt, cap = struct.unpack_from('<Qii', emraw, o)
            if 0x100000000 < p < 0x7FFFFFFFFFFF and 1 <= cnt <= 500 and cnt <= cap <= 2000:
                s2 = ue.rpm(p, min(256, cnt * 8))
                if len(s2) >= 8 and struct.unpack_from('<Q', s2, 0)[0] in enemy_set:
                    print(f'  +0x{o:03X}: TArray<ZEnemy*> cnt={cnt} cap={cap}')
                else:
                    s3 = ue.rpm(p, 256)
                    for so in range(0, min(len(s3)-8, 128), 8):
                        if struct.unpack_from('<Q', s3, so)[0] in enemy_set:
                            print(f'  +0x{o:03X}: TArray<struct> cnt={cnt} cap={cap} has ZEnemy* at +0x{so:X}')
                            break

    # Check shared UObject vtable slots [55..94] to find ProcessEvent!
    ch_obj = [x for x in ue.inst.get('ZCharacter', []) if not ue.gon(x).startswith('Default__')][0]
    vt = ue.u64(ch_obj)
    vts = struct.unpack('<120Q', ue.rpm(vt, 120 * 8))
    uvts = struct.unpack('<120Q', ue.rpm(ue.u64(ue.by_name['Object']), 120 * 8))
    shared = [(i, hex(vts[i] - ue.base)) for i in range(55, 95) if vts[i] == uvts[i] and ue.base <= vts[i] < ue.base + ue.size]
    print('\nShared UObject vtable slots [55..94]:', shared)

    # Check ZEnemyManager active list vs pooled ZEnemy: print first 6 from ZEnemyManager if found!
    ue.close()
