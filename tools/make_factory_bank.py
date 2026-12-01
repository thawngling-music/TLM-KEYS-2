#!/usr/bin/env python3
"""
TLM Signature Keys — factory bank generator.

Authors 32 original FM voices in the DX7 *unpacked* (VCED, 155-byte) layout,
then packs them into a VMEM cartridge (.syx, 4104 bytes) using the exact
algorithm from Dexed's Cartridge::packProgram, and zips it as
assets/builtin_pgm.zip containing Dexed_01.syx — which the processor loads
as its startup cartridge.

Operator authoring order is OP1..OP6 (sound-design order); storage order in
the program data is OP6 first, so blocks are written reversed.

Run:  python3 tools/make_factory_bank.py
Out:  assets/builtin_pgm.zip  (+ tools/factory_bank_check.txt round-trip log)
"""

import os
import zipfile

# ---------------------------------------------------------------------------
# Voice authoring helpers (unpacked layout, per Dexed parameter/Model.h)
#   op block (21 bytes): egRate[4], egLevel[4], breakpoint, lDepth, rDepth,
#   lCurve, rCurve, rateScaling, ampModSens, keyVelSens, outputLevel,
#   mode (0=ratio, 1=fixed), freqCoarse, freqFine, detune (7 = centre)
# ---------------------------------------------------------------------------

def op(rates, levels, ol=0, coarse=1, fine=0, detune=7, kvs=2, ams=0,
       bp=0, ld=0, rd=0, lc=0, rc=0, rs=0, mode=0):
    assert len(rates) == 4 and len(levels) == 4
    return list(rates) + list(levels) + [bp, ld, rd, lc, rc, rs, ams, kvs,
                                         ol, mode, coarse, fine, detune]

def voice(name, ops, algo, feedback=0, peg_r=None, peg_l=None,
          lfo=(35, 0, 0, 0, 0, 1, 0), transpose=24, oks=1):
    """ops: [OP1..OP6]; algo: DX7 algorithm number 1..32 (stored minus 1)."""
    assert len(ops) == 6 and len(name) <= 10
    data = [0] * 156
    for storage_block in range(6):
        o = ops[5 - storage_block]  # block 0 = OP6 ... block 5 = OP1
        data[storage_block * 21:(storage_block + 1) * 21] = o
    data[126:130] = peg_r or [99, 99, 99, 99]
    data[130:134] = peg_l or [50, 50, 50, 50]
    data[134] = algo - 1
    data[135] = feedback
    data[136] = oks
    data[137], data[138], data[139], data[140], data[141], data[142], data[143] = lfo
    data[144] = transpose
    for i, ch in enumerate(name.ljust(10)):
        data[145 + i] = ord(ch)
    data[155] = 63  # all operators on
    return data

# Envelope shorthands
FULL = ([99, 99, 99, 99], [99, 99, 99, 0])          # instant, sustained
EP_CAR = ([96, 42, 22, 34], [99, 76, 58, 0])        # EP carrier decay
EP_MOD = ([99, 56, 34, 44], [99, 44, 0, 0])         # EP modulator ping
TINE = ([99, 84, 72, 58], [99, 0, 0, 0])            # metallic tine attack (V0.3: faster decay)
PAD_ENV = ([30, 24, 16, 22], [99, 88, 84, 0])       # slow pad swell (V0.3: slower attack)
STR_ENV = ([52, 40, 30, 34], [99, 90, 86, 0])       # strings swell
LEAD_ENV = ([92, 60, 50, 46], [99, 94, 92, 0])      # smooth lead
BELL_ENV = ([99, 38, 18, 24], [99, 52, 30, 0])      # bell decay

def ep_stack(detune_car=4, mod_ol=76, tine_ol=64, bright=0):
    """Classic algo-5 EP: (2->1) body, (4->3) tine, (6->5) shimmer.
    V0.3 re-voice: the tine modulator is 14:1 with a fast-decaying envelope
    and strong velocity sensitivity (kvs=6); the 1:1 body modulator is
    velocity-sensitive too (kvs=5), so brightness follows touch. All Keys
    share this carrier structure (99/88/58+bright) so no preset is wildly
    louder or quieter than another — variation is timbre, not level."""
    detune_car = max(0, min(7, detune_car))  # detune range is 0..14, centre 7
    return [
        op(*EP_CAR, ol=99, coarse=1, detune=7 + detune_car, kvs=2),                    # OP1 carrier
        op(*EP_MOD, ol=mod_ol, coarse=1, kvs=5),                                       # OP2 mod 1:1
        op(*EP_CAR, ol=88, coarse=1, detune=7 - detune_car, kvs=2),                    # OP3 carrier
        op(*TINE, ol=tine_ol, coarse=14, kvs=6),                                       # OP4 tine 14:1
        op(*EP_CAR, ol=58 + bright, coarse=2, detune=8, kvs=1),                        # OP5 carrier 2:1
        op(*EP_MOD, ol=46 + bright, coarse=3, fine=20, kvs=4),                         # OP6 shimmer
    ]

VOICES = []
# ---------------------------------------------------------------- KEYS (0-11)
VOICES.append(voice("VELVET EP", ep_stack(), 5, feedback=5))
VOICES.append(voice("VELVET SFT", ep_stack(detune_car=2, mod_ol=60, tine_ol=44), 5, feedback=4))
VOICES.append(voice("MIDNITE EP", ep_stack(detune_car=6, mod_ol=84, tine_ol=72, bright=6), 5, feedback=6))
_v = ep_stack(detune_car=3, mod_ol=70, tine_ol=58)
_v[0] = op(*([90, 36, 18, 30], [99, 80, 66, 0]), ol=99, coarse=1, detune=9, kvs=3)
VOICES.append(voice("SMOOTH GOS", _v, 5, feedback=5,
                    lfo=(42, 10, 18, 0, 0, 1, 3)))  # gentle vibrato for gospel
VOICES.append(voice("YANGONRAIN", ep_stack(detune_car=5, mod_ol=64, tine_ol=40), 5, feedback=3))
_v = ep_stack(detune_car=2, mod_ol=54, tine_ol=36)
_v[4] = op(*EP_CAR, ol=46, coarse=2, detune=8, kvs=1)  # V0.3: was 40 — keep loudness in line with the other Keys
VOICES.append(voice("BEDROOM KY", _v, 5, feedback=3))
_v = ep_stack(mod_ol=88, tine_ol=80)
_v[1] = op(*([99, 70, 50, 55], [99, 30, 0, 0]), ol=88, coarse=1, kvs=7)  # funky, velocity-bright
VOICES.append(voice("FUNK KEYS", _v, 5, feedback=6))
VOICES.append(voice("JANGLYBELL", [
    op(*BELL_ENV, ol=92, coarse=1, kvs=3),
    op(*BELL_ENV, ol=66, coarse=3, fine=50, kvs=5),
    op(*BELL_ENV, ol=70, coarse=1, detune=10, kvs=2),
    op(*TINE, ol=58, coarse=11, kvs=6),
    op(*([99, 30, 14, 20], [99, 40, 20, 0]), ol=44, coarse=2, kvs=2),
    op(*([99, 44, 22, 30], [99, 30, 0, 0]), ol=40, coarse=5, fine=30, kvs=4),
], 5, feedback=4))
_v = ep_stack(detune_car=7, mod_ol=68, tine_ol=52)
_v[5] = op(*EP_MOD, ol=52, coarse=1, detune=12, kvs=3)
VOICES.append(voice("SUITCASE", _v, 5, feedback=7))  # chorus-y detune pair
VOICES.append(voice("MELLOW KEY", ep_stack(detune_car=2, mod_ol=48, tine_ol=30), 5, feedback=2))
VOICES.append(voice("BRIGHT EP", ep_stack(mod_ol=92, tine_ol=84, bright=12), 5, feedback=6))
VOICES.append(voice("DREAM EP", ep_stack(detune_car=8, mod_ol=58, tine_ol=38), 5, feedback=4,
                    lfo=(30, 0, 10, 6, 0, 1, 2)))

# ---------------------------------------------------------------- PADS (12-19)
def pad_voice(name, detune=6, mod_ol=42, fb=4, wave_lfo=(24, 20, 14, 8, 0, 1, 2)):  # V0.3: darker (mod 52->42)
    return voice(name, [
        op(*PAD_ENV, ol=92, coarse=1, detune=7 + detune // 2, kvs=1),
        op(*PAD_ENV, ol=mod_ol, coarse=2, kvs=2),
        op(*PAD_ENV, ol=84, coarse=1, detune=7 - detune // 2, kvs=1),
        op(*PAD_ENV, ol=mod_ol - 8, coarse=3, fine=10, kvs=2),
        op(*PAD_ENV, ol=66, coarse=2, detune=9, kvs=1),
        op(*PAD_ENV, ol=38, coarse=4, fine=30, kvs=2),
    ], 5, feedback=fb, lfo=wave_lfo)

VOICES.append(pad_voice("SOUL PAD"))
VOICES.append(pad_voice("NIGHT DRV", detune=9, mod_ol=38, fb=5))
VOICES.append(pad_voice("SILK PAD", detune=4, mod_ol=50, fb=3))
VOICES.append(pad_voice("DREAM PAD", detune=11, mod_ol=40, fb=6))
VOICES.append(voice("GLASS PAD", [
    op(*PAD_ENV, ol=86, coarse=1, kvs=1),
    op(*PAD_ENV, ol=34, coarse=4, fine=40, kvs=2),
    op(*PAD_ENV, ol=80, coarse=1, detune=11, kvs=1),
    op(*PAD_ENV, ol=30, coarse=6, fine=20, kvs=2),
    op(*PAD_ENV, ol=58, coarse=3, kvs=1),
    op(*PAD_ENV, ol=26, coarse=8, fine=60, kvs=2),
], 5, feedback=3, lfo=(20, 24, 10, 6, 0, 1, 2)))
VOICES.append(voice("CHOIR PAD", [
    op(*PAD_ENV, ol=90, coarse=1, kvs=1),
    op(*PAD_ENV, ol=48, coarse=2, fine=8, kvs=2),
    op(*PAD_ENV, ol=82, coarse=1, detune=10, kvs=1),
    op(*PAD_ENV, ol=42, coarse=2, fine=92, kvs=2),
    op(*PAD_ENV, ol=60, coarse=1, detune=4, kvs=1),
    op(*([30, 24, 18, 22], [80, 70, 66, 0]), ol=30, coarse=3, kvs=1),
], 5, feedback=4, lfo=(28, 14, 22, 0, 0, 1, 4)))  # pitch LFO = vocal-ish drift
VOICES.append(pad_voice("DEEP PAD", detune=5, mod_ol=34, fb=5))
VOICES.append(pad_voice("WARM PAD", detune=7, mod_ol=46, fb=4))

# ---------------------------------------------------------------- STRINGS (20-23)
def string_voice(name, detune=8, mod_ol=56, bright=0):
    return voice(name, [
        op(*STR_ENV, ol=90, coarse=1, detune=7 + detune // 2, kvs=2),
        op(*STR_ENV, ol=mod_ol + bright, coarse=2, kvs=3),
        op(*STR_ENV, ol=84, coarse=1, detune=7 - detune // 2, kvs=2),
        op(*STR_ENV, ol=mod_ol - 6 + bright, coarse=2, fine=14, kvs=3),
        op(*STR_ENV, ol=64, coarse=1, detune=9, kvs=1),
        op(*STR_ENV, ol=34, coarse=3, fine=24, kvs=2),
    ], 5, feedback=4, lfo=(36, 8, 16, 0, 0, 1, 3))

VOICES.append(string_voice("VELVET STR"))
VOICES.append(string_voice("WARM STR", detune=6, mod_ol=48))
VOICES.append(string_voice("SYNTH STR", detune=12, mod_ol=66, bright=8))
VOICES.append(string_voice("SLOW STR", detune=9, mod_ol=44))

# ---------------------------------------------------------------- LEADS (24-31)
# V0.2 redesign (Sam's V0.1 feedback: "all leads sound the same, no sine
# smooth lead"). Every lead now has its OWN architecture — different
# algorithm, envelope shape, pitch-EG character and vibrato — and the whole
# category plays mono/legato with portamento glide (set in the processor's
# setCurrentProgram), which is what makes a lead sing instead of stack.
OFF = op(*([0, 0, 0, 0], [0, 0, 0, 0]), ol=0)   # silent operator
SINE_ENV = ([96, 72, 64, 54], [99, 97, 95, 0])  # instant, full sustain, smooth release

# 24 — the pure sine lead: ONE carrier, nothing else. Smoothness comes from
# the mono legato + glide in the engine and the delayed vibrato.
VOICES.append(voice("SINE LEAD", [
    op(*SINE_ENV, ol=99, coarse=1, kvs=2),
    OFF, OFF, OFF, OFF, OFF,
], 32, feedback=0, lfo=(42, 16, 26, 0, 0, 1, 5)))

# 25 — soul lead: 1:1 stack with velocity warmth + a soft 2:1 stack, and a
# pitch-EG scoop (starts a touch flat, leans up into the note) — vocal feel.
VOICES.append(voice("SOUL LEAD", [
    op(*([94, 66, 58, 50], [99, 95, 93, 0]), ol=98, coarse=1, kvs=2),
    op(*([94, 66, 58, 50], [99, 95, 93, 0]), ol=46, coarse=1, kvs=4),
    op(*([90, 62, 56, 48], [99, 94, 92, 0]), ol=52, coarse=2, kvs=2),
    op(*([90, 62, 56, 48], [99, 94, 92, 0]), ol=30, coarse=2, kvs=3),
    OFF, OFF,
], 5, feedback=2, peg_r=[72, 64, 99, 99], peg_l=[44, 50, 50, 50],
   lfo=(38, 12, 22, 0, 0, 1, 5)))

# 26 — midnight lead: darker and wider — detuned carrier pair, slow deep
# vibrato, softer attack. Night-drive R&B.
VOICES.append(voice("MIDNITE LD", [
    op(*([84, 60, 54, 48], [99, 95, 93, 0]), ol=94, coarse=1, kvs=2),
    op(*([84, 60, 54, 48], [99, 95, 93, 0]), ol=30, coarse=1, kvs=3),
    op(*([84, 60, 54, 48], [99, 95, 93, 0]), ol=80, coarse=1, detune=10, kvs=2),
    op(*([84, 60, 54, 48], [99, 95, 93, 0]), ol=22, coarse=3, kvs=2),
    OFF, OFF,
], 5, feedback=3, lfo=(30, 20, 30, 0, 0, 1, 6)))

# 27 — soft lead: additive sine stack (1:1 + 2:1 + 3:1 + a breath of 4:1),
# mellow like a soft synth flute.
VOICES.append(voice("SOFT LEAD", [
    op(*([88, 64, 58, 50], [99, 96, 94, 0]), ol=99, coarse=1, kvs=2),
    op(*([88, 64, 58, 50], [99, 96, 94, 0]), ol=48, coarse=2, kvs=2),
    op(*([88, 64, 58, 50], [99, 96, 94, 0]), ol=26, coarse=3, kvs=1),
    op(*([88, 64, 58, 50], [99, 96, 94, 0]), ol=12, coarse=4, kvs=1),
    OFF, OFF,
], 32, feedback=0, lfo=(36, 14, 18, 0, 0, 1, 4)))

# 28 — breath lead: 1:1 body plus an 11:1 modulator that speaks only in the
# first instant of the note (breath chiff), over a slow-swell 2:1 carrier.
VOICES.append(voice("BREATH LD", [
    op(*([92, 66, 58, 50], [99, 95, 93, 0]), ol=96, coarse=1, kvs=2),
    op(*([99, 80, 60, 50], [99, 20, 0, 0]), ol=56, coarse=11, kvs=5),  # V0.3: softer breath chiff (64->56)
    op(*([70, 56, 52, 46], [99, 94, 92, 0]), ol=40, coarse=2, kvs=1),
    OFF, OFF, OFF,
], 5, feedback=1, lfo=(34, 10, 16, 0, 0, 1, 4)))

# 29 — gospel lead: additive stack with a detuned chorus pair and a
# percussive 4:1 click on top; quicker vibrato. Organ-meets-synth lead.
VOICES.append(voice("GOSPEL LD", [
    op(*([97, 70, 62, 52], [99, 96, 94, 0]), ol=99, coarse=1, kvs=2),
    op(*([97, 70, 62, 52], [99, 96, 94, 0]), ol=56, coarse=2, kvs=2),
    op(*([97, 70, 62, 52], [99, 96, 94, 0]), ol=60, coarse=1, detune=9, kvs=1),
    op(*([99, 84, 66, 54], [99, 30, 0, 0]), ol=20, coarse=4, kvs=3),
    OFF, OFF,
], 32, feedback=0, peg_r=[80, 70, 99, 99], peg_l=[54, 50, 50, 50],
   lfo=(46, 8, 24, 0, 0, 1, 5)))

# 30 — mellow lead: slow-blooming attack (the note swells in), low 1:1
# modulation, a whisper of feedback edge from the third stack.
VOICES.append(voice("MELLOW LD", [
    op(*([76, 58, 52, 46], [99, 95, 93, 0]), ol=97, coarse=1, kvs=2),
    op(*([76, 58, 52, 46], [99, 95, 93, 0]), ol=26, coarse=1, kvs=2),
    op(*([76, 58, 52, 46], [99, 95, 93, 0]), ol=54, coarse=1, detune=5, kvs=1),
    op(*([76, 58, 52, 46], [99, 95, 93, 0]), ol=18, coarse=2, kvs=1),
    op(*([76, 58, 52, 46], [99, 95, 93, 0]), ol=16, coarse=3, kvs=1),
    op(*([76, 58, 52, 46], [99, 95, 93, 0]), ol=20, coarse=3, kvs=1),
], 6, feedback=3, lfo=(32, 18, 20, 0, 0, 1, 5)))

# 31 — bright lead: velocity-bright 2:1 stack, 7:1 tine ping in the attack,
# pitch-EG chirp. The one that cuts through a mix.
VOICES.append(voice("BRIGHT LD", [
    op(*([95, 68, 60, 50], [99, 95, 93, 0]), ol=97, coarse=1, kvs=2),
    op(*([95, 68, 60, 50], [99, 95, 93, 0]), ol=70, coarse=2, kvs=5),  # V0.3: soften harsh edge (78->70)
    op(*([95, 68, 60, 50], [99, 95, 93, 0]), ol=62, coarse=2, kvs=2),
    op(*TINE, ol=24, coarse=7, kvs=4),  # V0.3: softer tine ping (30->24)
    OFF, OFF,
], 5, feedback=5, peg_r=[78, 66, 99, 99], peg_l=[56, 48, 50, 50],
   lfo=(44, 10, 26, 0, 0, 1, 5)))

assert len(VOICES) == 32, len(VOICES)

# ---------------------------------------------------------------------------
# Packing — exact mirror of Dexed Cartridge::packProgram (VMEM, 128 B/voice)
# ---------------------------------------------------------------------------

def pack_program(src, bulk, offset):
    op_switch = src[155]
    for o in range(6):
        pp = offset + o * 17
        up = o * 21
        bulk[pp:pp + 11] = src[up:up + 11]
        bulk[pp + 11] = (src[up + 11] & 0x03) | ((src[up + 12] & 0x03) << 2)
        bulk[pp + 12] = (src[up + 13] & 0x07) | ((src[up + 20] & 0x0F) << 3)
        bulk[pp + 13] = (src[up + 14] & 0x03) | ((src[up + 15] & 0x07) << 2)
        bulk[pp + 14] = src[up + 16] if ((op_switch >> (5 - o)) & 1) else 0
        bulk[pp + 15] = (src[up + 17] & 0x01) | ((src[up + 18] & 0x1F) << 1)
        bulk[pp + 16] = src[up + 19]
    bulk[offset + 102:offset + 111] = src[126:135]
    bulk[offset + 111] = (src[135] & 0x07) | ((src[136] & 0x01) << 3)
    bulk[offset + 112:offset + 116] = src[137:141]
    bulk[offset + 116] = (src[141] & 0x01) | ((src[142] & 0x07) << 1) | ((src[143] & 0x07) << 4)
    bulk[offset + 117] = src[144]
    for i in range(10):
        c = src[145 + i]
        bulk[offset + 118 + i] = c if 32 <= c <= 127 else ord(' ')

def unpack_program(bulk, offset):
    """Mirror of Cartridge::unpackProgram for round-trip verification."""
    ret = [0] * 155
    for o in range(6):
        b = offset + o * 17
        u = o * 21
        ret[u:u + 11] = [x & 0x7F for x in bulk[b:b + 11]]
        lr = bulk[b + 11] & 0xF
        ret[u + 11] = lr & 3
        ret[u + 12] = (lr >> 2) & 3
        drs = bulk[b + 12] & 0x7F
        ret[u + 13] = drs & 7
        kvsams = bulk[b + 13] & 0x1F
        ret[u + 14] = kvsams & 3
        ret[u + 15] = (kvsams >> 2) & 7
        ret[u + 16] = bulk[b + 14] & 0x7F
        fcm = bulk[b + 15] & 0x3F
        ret[u + 17] = fcm & 1
        ret[u + 18] = (fcm >> 1) & 0x1F
        ret[u + 19] = bulk[b + 16] & 0x7F
        ret[u + 20] = (drs >> 3) & 0x7F
    ret[126:134] = [x & 0x7F for x in bulk[offset + 102:offset + 110]]
    ret[134] = bulk[offset + 110] & 0x1F
    oksfb = bulk[offset + 111] & 0xF
    ret[135] = oksfb & 7
    ret[136] = oksfb >> 3
    ret[137:141] = [x & 0x7F for x in bulk[offset + 112:offset + 116]]
    lp = bulk[offset + 116] & 0x7F
    ret[141] = lp & 1
    ret[142] = (lp >> 1) & 7
    ret[143] = lp >> 4
    ret[144] = bulk[offset + 117] & 0x7F
    ret[145:155] = [x & 0x7F for x in bulk[offset + 118:offset + 128]]
    return ret

def build_sysex():
    data = bytearray(4096)
    for idx, v in enumerate(VOICES):
        pack_program(v, data, idx * 128)
    sysex = bytearray()
    sysex += bytes([0xF0, 0x43, 0x00, 0x09, 0x20, 0x00])
    sysex += data
    checksum = (-sum(data)) & 0x7F
    sysex += bytes([checksum, 0xF7])
    assert len(sysex) == 4104
    return bytes(sysex)

def main():
    here = os.path.dirname(os.path.abspath(__file__))
    root = os.path.dirname(here)
    sysex = build_sysex()

    # round-trip verification: unpack every voice and compare to the source
    log = []
    ok = True
    for idx, v in enumerate(VOICES):
        back = unpack_program(sysex[6:4102], idx * 128)
        src = v[:155]
        # fields that packing intentionally masks are compared post-mask
        if back != src:
            diffs = [(i, src[i], back[i]) for i in range(155) if src[i] != back[i]]
            ok = False
            log.append(f"voice {idx} MISMATCH: {diffs[:8]}")
        else:
            name = ''.join(chr(c) for c in v[145:155]).strip()
            log.append(f"voice {idx:2d} OK  {name}")
    log.append("ROUND-TRIP: " + ("ALL 32 VOICES EXACT" if ok else "FAILED"))
    with open(os.path.join(here, "factory_bank_check.txt"), "w") as f:
        f.write("\n".join(log) + "\n")
    if not ok:
        raise SystemExit("round-trip verification failed — see factory_bank_check.txt")

    assets = os.path.join(root, "assets")
    os.makedirs(assets, exist_ok=True)
    with zipfile.ZipFile(os.path.join(assets, "builtin_pgm.zip"), "w", zipfile.ZIP_DEFLATED) as z:
        z.writestr("Dexed_01.syx", sysex)
    print("wrote assets/builtin_pgm.zip (Dexed_01.syx, 4104 bytes, checksum ok, round-trip exact)")

if __name__ == "__main__":
    main()
