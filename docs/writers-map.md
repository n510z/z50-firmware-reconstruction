# WRITERS-MAP — who writes the live values (camera → code mapping)

[Русская версия](writers-map.ru.md)

> Archival document. Original: Z:\proshivka\firewere\docs\WRITERS-MAP.md.

Tags (the tags of the original are given in Latin form): [CAM] — a value from a camera session; [CAM S88] — the same, from session S88; [CAM/SEND] — correlation of camera values with the sender marker [SEND] of the MESSAGES table.
Values from camera sessions [CAM] and static laws are located in the code
via the atlas (movw immediates + literal pools). The "owner" is the function
containing the site; the context comes from build/callgraph.json. This is a direct answer
to "what to change and how": to change a value — change its source (the writer).

## stride 4K (6000) = 0x1770 (6000)
*imp-deep entry 4K→3280 [CAM]*

| function | sites | context (callgraph) |
|---|---|---|
| `FUN_1046fc3c` (`0x1046fc3c`) | 2 | called by: FUN_1046fc3c; FUN_1046fcbe · calls: FUN_104109d0; FUN_10419c5c; FUN_10419cfa |
| `FUN_1008da2a` (`0x1008da2a`) | 1 | called by: FUN_1008dd6e; FUN_1008ddb8; FUN_1008df32 · calls: — |
| `FUN_100f7f96` (`0x100f7f96`) | 1 | called by: FUN_100f8072; FUN_100f95f0 · calls: FUN_101d98a0; FUN_100fb9b2; FUN_10172e60 |
| `FUN_100f93d0` (`0x100f93d0`) | 1 | called by: FUN_100f95f0 · calls: FUN_100fbac6; FUN_100fb9b2 |
| `FUN_100f99d2` (`0x100f99d2`) | 1 | called by: FUN_100be54a; FUN_100bf01e; FUN_100bf3ae · calls: FUN_100f8072; FUN_100fb9b2; FUN_101d98a0 |
| `FUN_100f9b2a` (`0x100f9b2a`) | 1 | called by: FUN_100be54a; FUN_100bf01e; FUN_100bf0ec · calls: FUN_100fb9b2; memcpy |
| `FUN_100fa96e` (`0x100fa96e`) | 1 | called by: FUN_100fa998; FUN_100fadda · calls: FUN_100fb9b2 |
| `descriptor_stride_wh_write` (`0x101244aa`) | 1 | called by: descriptor_apply; FUN_10124906 · calls: FUN_101e612c |
| `FUN_10196934` (`0x10196934`) | 1 | called by: FUN_10196ad0 · calls: — |
| `FUN_1020d8e8` (`0x1020d8e8`) | 1 | called by: FUN_10144e3c · calls: FUN_10172f44; FUN_1017203e; FUN_1017220e |

## rows 2268 = 0x8dc (2268)
*imp-deep / 4K descriptor [CAM]*

| function | sites | context (callgraph) |
|---|---|---|
| `thunk_FUN_101b2340` (`0x10191860`) | 2 | called by: FUN_101acd1a; FUN_101acd94; FUN_101acf44 · calls: memcpy; FUN_101b2340 |
| `descriptor_stride_wh_write` (`0x101244aa`) | 1 | called by: descriptor_apply; FUN_10124906 · calls: FUN_101e612c |
| `FUN_1017c622` (`0x1017c622`) | 1 | called by: FUN_100a8b06 · calls: bzero |

## out_w 3446 = 0xd76 (3446)
*imp-deep out [CAM]*

_not found directly in the code (imm/literals) — the value is computed or comes from data_

## in_w 5600 = 0x15e0 (5600)
*imp-deep in [CAM]*

| function | sites | context (callgraph) |
|---|---|---|
| `FUN_1025bcc2` (`0x1025bcc2`) | 2 | called by: FUN_100b0bea; FUN_100b0e4a · calls: bzero; cache_clean_invalidate; malloc |
| `FUN_1006dad4` (`0x1006dad4`) | 1 | called by: FUN_1006dad4; FUN_1006db90 · calls: FUN_1017d614; FUN_101b74c4; FUN_10072290 |
| `FUN_10082d42` (`0x10082d42`) | 1 | called by: FUN_101ea6bc; FUN_101ea75e; FUN_101ea77a · calls: FUN_101be5d0; FUN_101bee04; FUN_101658d2 |
| `FUN_100cbba0` (`0x100cbba0`) | 1 | called by: FUN_100cc6ac; FUN_100cc962 · calls: FUN_104befa8; resizer_stage_t1_select; FUN_1017fa96 |
| `FUN_101238fc` (`0x101238fc`) | 1 | called by: FUN_10123e6c · calls: bzero; FUN_101e60f6; FUN_101e6104 |
| `descriptor_stride_wh_write` (`0x101244aa`) | 1 | called by: descriptor_apply; FUN_10124906 · calls: FUN_101e612c |
| `FUN_1017f136` (`0x1017f136`) | 1 | called by: FUN_1017f136; FUN_1017f25c; FUN_1017f294 · calls: FUN_1017f0ee; thunk_FUN_102723ee; FUN_1017f36e |
| `capture_full_size_movw` (`0x1017fc28`) | 1 | called by: FUN_1017fdb4; FUN_10180044; FUN_1018020c · calls: — |
| `FUN_1025b6fc` (`0x1025b6fc`) | 1 | called by: FUN_1025b848; FUN_1025bec0; FUN_1025c1a2 · calls: FUN_103558d6; FUN_1025b6d0; FUN_1026f034 |

## tile 736 = 0x2e0 (736)
*tiles 736/736/720 [CAM S88]*

_not found directly in the code (imm/literals) — the value is computed or comes from data_

## tile 720 = 0x2d0 (720)
*tiles 736/736/720 [CAM S88]*

| function | sites | context (callgraph) |
|---|---|---|
| `FUN_10249c8e` (`0x10249c8e`) | 4 | called by: FUN_10249c8e; FUN_1036b96e; FUN_10249caa · calls: FUN_10249bec; FUN_102499f6; FUN_10249c8e |
| `FUN_1024a34e` (`0x1024a34e`) | 4 | called by: FUN_10059bc0 · calls: FUN_1036b70a; nk_evf_clr; FUN_1036b69c |
| `FUN_100d579e` (`0x100d579e`) | 2 | called by: FUN_100b122a · calls: FUN_10172f44; memcpy; bzero |
| `FUN_1024ccf8` (`0x1024ccf8`) | 2 | called by: FUN_1024ccf8; FUN_1024dbfc; FUN_1024ce28 · calls: FUN_1024a904; FUN_1024e9d4; FUN_1024e90e |
| `FUN_102975c4` (`0x102975c4`) | 2 | called by: FUN_101a73b2 · calls: FUN_102986de; FUN_10172f6c; FUN_1029746a |
| `FUN_1041713e` (`0x1041713e`) | 2 | called by: FUN_1040d5b8; FUN_10417392 · calls: FUN_1041710c; thunk_FUN_10207c54; SettingDataService_c_101eb674 |
| `FUN_1048093c` (`0x1048093c`) | 2 | called by: FUN_103de93c; FUN_103dfd6c; FUN_1042d0b4 · calls: FUN_102d3298; bzero; FUN_10418d36 |
| `FUN_104cecc6` (`0x104cecc6`) | 2 | called by: FUN_104cf3f6 · calls: FUN_1041e094; SettingDataService_c_101eb674; FUN_103f666c |
| `FUN_11e0f7ea` (`0x11e0f7ea`) | 2 | called by: FUN_11e0f7ea; FUN_11e0f8c6 · calls: thunk_FUN_104132dc; FUN_11e0f752; FUN_11e0f7ea |
| `FUN_1007d976` (`0x1007d976`) | 1 | called by: FUN_101887b8 · calls: FUN_10071b2a; thunk_FUN_100c9b8a; bzero |

## slot 0x82800000 = 0x82800000 (2189426688)
*live out-channel slots [CAM]*

| function | sites | context (callgraph) |
|---|---|---|
| `FUN_101ee276` (`0x101ee276`) | 1 | called by: FUN_101ee208 · calls: FUN_10172f44; FUN_101c2658; FUN_10172f3e |

## frame_size 0xcfa440 = 0xcfa440 (13608000)
*4000×2268×1.5 [CAM]*

| function | sites | context (callgraph) |
|---|---|---|
| `descriptor_frame_size` (`0x1012464a`) | 1 | called by: descriptor_frame_size; FUN_10124746; FUN_10124710 · calls: FUN_101e612c; descriptor_frame_size; FUN_101222e2 |

## bitrate 160 = 0xa0 (160)
*bitrate limit [CAM]*

_not found directly in the code (imm/literals) — the value is computed or comes from data_

## width 4000 = 0xfa0 (4000)
*4K width / P1 constant*

| function | sites | context (callgraph) |
|---|---|---|
| `FUN_102052a2` (`0x102052a2`) | 2 | called by: FUN_101fda42; FUN_102052a2; FUN_10205964 · calls: FUN_10165834; FUN_101fad66; FUN_1006093c |
| `FUN_1025a124` (`0x1025a124`) | 2 | called by: FUN_10148618; FUN_1014874c · calls: bzero; FUN_10257ffc; FUN_1026f010 |
| `FUN_104653fa` (`0x104653fa`) | 2 | called by: FUN_10465b98 · calls: FUN_102d2b1e; FUN_1037c0ec; FUN_1037d81e |
| `FUN_1046a09a` (`0x1046a09a`) | 2 | called by: FUN_1046a09a; FUN_1046a338; FUN_1046a3e8 · calls: FUN_103f366c; FUN_103f3796; FUN_10495ccc |
| `FUN_1008c81e` (`0x1008c81e`) | 1 | called by: FUN_1008c96c · calls: FUN_1008d94c; FUN_1008d966; FUN_1008ab52 |
| `FUN_1008da2a` (`0x1008da2a`) | 1 | called by: FUN_1008dd6e; FUN_1008ddb8; FUN_1008df32 · calls: — |
| `descriptor_stride_wh_write` (`0x101244aa`) | 1 | called by: descriptor_apply; FUN_10124906 · calls: FUN_101e612c |
| `FUN_10133838` (`0x10133838`) | 1 | called by: LensSeqSelector_c_10134180 · calls: FUN_1015dbf8; FUN_101c3c28; FUN_10130e6e |
| `FUN_1013516c` (`0x1013516c`) | 1 | called by: FUN_1013516c; FUN_10135cfa; FUN_10135202 · calls: FUN_10161f52; FUN_10163608; FUN_10160f0a |
| `FUN_1013a9aa` (`0x1013a9aa`) | 1 | called by: FUN_101354e0; FUN_101379b0; FUN_10135504 · calls: FUN_101c3c28 |

## width 3280 = 0xcd0 (3280)
*open-gate width*

| function | sites | context (callgraph) |
|---|---|---|
| `ImageInfoService_c_101baa9c` (`0x101baa9c`) | 2 | called by: FUN_1013b914; FUN_1013bc02; FUN_1013c16a · calls: settings_get_u32; FUN_101be648; FUN_101ba97e |
| `CaptureInformationService_c_1016b70c` (`0x1016b70c`) | 1 | called by: CaptureInformationService_c_1016bf0c · calls: bzero; FUN_101e718c; FUN_10170f94 |
| `FUN_103de93c` (`0x103de93c`) | 1 | called by: FUN_103de93c; FUN_103de988 · calls: FUN_1041e094; FUN_103d4c8e; FUN_103e0988 |

## width 2160 = 0x870 (2160)
*P1 constant (preview)*

| function | sites | context (callgraph) |
|---|---|---|
| `FUN_102975c4` (`0x102975c4`) | 2 | called by: FUN_101a73b2 · calls: FUN_102986de; FUN_10172f6c; FUN_1029746a |
| `FUN_1038da4a` (`0x1038da4a`) | 2 | called by: FUN_10332ab8; FUN_10332bb0 · calls: FUN_1036b70a; FUN_1048225a; FUN_1038d698 |
| `FUN_100abcd8` (`0x100abcd8`) | 1 | called by: FUN_100abf16 · calls: bzero; memcpy; vsize_accessor2 |
| `FUN_100afd0c` (`0x100afd0c`) | 1 | called by: FUN_100afd0c; FUN_100b0216 · calls: bzero; FUN_10206460; FUN_102065a2 |
| `FUN_100b122a` (`0x100b122a`) | 1 | called by: FUN_100b122a; FUN_100b131c · calls: FUN_101c3cdc; FUN_100ffa4c; FUN_100d579e |
| `FUN_10122b76` (`0x10122b76`) | 1 | called by: FUN_10123248; FUN_1012329a; FUN_101232ec · calls: bzero; vsize_accessor2; FUN_101e6198 |
| `FUN_102935dc` (`0x102935dc`) | 1 | called by: FUN_102937e6 · calls: FUN_104d5d8a; FUN_104d5e3c; FUN_10172e60 |
| `FUN_1036bada` (`0x1036bada`) | 1 | called by: CaptureInformationService_c_1016bf0c; FUN_1016cbf8; FUN_1017169a · calls: — |
| `FUN_1036bb92` (`0x1036bb92`) | 1 | called by: FUN_1042202c; FUN_104220b6 · calls: FUN_1024c822; FUN_1036c774 |
| `FUN_1036d614` (`0x1036d614`) | 1 | called by: FUN_1036d710; FUN_1036f3ae · calls: — |

## width 2236 = 0x8bc (2236)
*P1 constant (preview)*

| function | sites | context (callgraph) |
|---|---|---|
| `FUN_1017fd1c` (`0x1017fd1c`) | 1 | called by: FUN_1017fdb4 · calls: FUN_101e60f6 |
| `FUN_1018f204` (`0x1018f204`) | 1 | called by: FUN_1050dbf2 · calls: — |
| `FUN_102a953a` (`0x102a953a`) | 1 | called by: FUN_102a96c4 · calls: bzero; FUN_1033088a; FUN_103307ac |
| `FUN_104727fe` (`0x104727fe`) | 1 | called by: FUN_104728de; FUN_1047298a; FUN_10472b2c · calls: FUN_1041e094; thunk_FUN_102acb82; FUN_10412e2c |
| `FUN_1047be18` (`0x1047be18`) | 1 | called by: FUN_1047298a; FUN_10472a54 · calls: thunk_FUN_102acb82; FUN_1040ffc4; FUN_1040ff1e |

## width 1866 = 0x74a (1866)
*tiles 1866→2 [CAM S88]*

| function | sites | context (callgraph) |
|---|---|---|
| `descriptor_stride_wh_write` (`0x101244aa`) | 1 | called by: descriptor_apply; FUN_10124906 · calls: FUN_101e612c |
| `FUN_101a724e` (`0x101a724e`) | 1 | called by: FUN_101a1abc · calls: — |

## P1: output rectangle table 0x11dc* (DATA)

Candidate addresses lie outside the code regions — template entries.
STRUCTURE (established by the scan of 2026-11-07): entry stride **0x40**,
a u16 header: **src 3840×2160 (4K UHD) + 2304**, +0x0a u16 1,
then u32 dst W pairs. 6 entries with the 4K header:

- `0x11dc1c3e`: dstW = 3984 (3984 full-width (open gate)), second field 3984
- `0x11dc1c7e`: dstW = 1024 (1024 small preview), second field 1024
- `0x11dc8416`: dstW = 0 (?), second field 0
- `0x11dc8d06`: dstW = 1920 (1920 1080p preview), second field 1920
- `0x11dc9f2e`: dstW = 3984 (3984 full-width (open gate)), second field 3984
- `0x11dc9f6e`: dstW = 1024 (1024 small preview), second field 1024

- CORRELATION [CAM/SEND]: at 4K→3280 the imp0 entries **+0x4c8 = 0xf90 = 3984** —
  exactly the dst W from the full-path templates (s112-imp-deep-diff.json).
- PAIRS by scenario: (3984 full + 1024 small) ×2, (290, 1920) —
  the "entry + preview" of each branch; 1920 = the 1080p-preview path (P4).
- NO pointers to the entries (0 raw xrefs) — access is base+index
  (computed address); the table base is yet to be pinned (candidates in the 0x11dc0042 family,
  244 references to the area, top reader 0x101806xx).
- 0x11dc8416: dst is stored at +0x10 (=290), while +0x0c = 0 — an entry variant.
