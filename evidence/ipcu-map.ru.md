# Карта IPCU (автогенерация tools/arm926/ipcu_map.py)

[English version](ipcu-map.md)

> Архивный документ. Первоисточник: Z:\proshivka\firewere\build\ipcu-map.md, 2026-11-09.

## main: обработчики сервисов (вызываются с ARM926)

| service | обработчик | регистрирует | модуль |
|---|---|---|---|

## main: вызовы в ARM926

| service | cmd | sync | откуда | модуль |
|---|---|---|---|---|

## arm926: обработчики сервисов (вызываются с главный CPU)

| service | обработчик | регистрирует | модуль |
|---|---|---|---|
| 0 | `0xc1018ba0` | 0xc1018c06 | arm926/app/CameraApi |
| 1 | `0xc1018cd4` | 0xc1018cf2 | arm926/app/CameraApi |
| 2 | `0xc1018db8` | 0xc1018dde | arm926/app/CameraApi |
| 3 | `0xc1018c98` | 0xc1018cc4 | arm926/app/CameraApi |
| 4 | `0xc1019bc6` | 0xc1019bd0 | arm926/app/CameraApi |
| 5 | `0xc1019bbc` | 0xc1019bd0 | arm926/app/CameraApi |
| 6 | `0xc1019bb2` | 0xc1019bd0 | arm926/app/CameraApi |
| 7 | `0xc1019ba8` | 0xc1019bd0 | arm926/app/CameraApi |

## arm926: вызовы в главный CPU

| service | cmd | sync | откуда | модуль |
|---|---|---|---|---|
| 0 | 0 | 0 | 0xc1018c42 | arm926/app/CameraApi |
| 0 | 1 | 0 | 0xc1018c6c | arm926/app/CameraApi |
| 2 | 0 | 0 | 0xc1018df6 | arm926/app/CameraApi |
| 4 | 1 | 0 | 0xc10195ac | arm926/app/CameraApi |
| 4 | 3 | 0 | 0xc1019642 | arm926/app/CameraApi |
| 4 | 3 | 0 | 0xc1019f10 | arm926/app/CameraApi |
| 4 | 4 | 0 | 0xc1019642 | arm926/app/CameraApi |
| 4 | 4 | 0 | 0xc1019f10 | arm926/app/CameraApi |
| 6 | 0 | 0 | 0xc101a10c | arm926/net/TcpSocket |
| 6 | 1 | 0 | 0xc101a136 | arm926/net/TcpSocket |
| 6 | 2 | 0 | 0xc101a160 | arm926/net/TcpSocket |
| 6 | 3 | 0 | 0xc101a198 | arm926/net/TcpSocket |
| 6 | 4 | 0 | 0xc101a200 | arm926/net/TcpSocket |
| 6 | 5 | 0 | 0xc101a236 | arm926/net/TcpSocket |

## arm926: таблицы команд сервисов 2, 4–7

| service | cmd | обёртка | вызывает |
|---|---|---|---|
| 2 | 0x00 | `Ipcu2_Cmd00` app/CameraApi | `FUN_c1093e5e` app/cam_api |
| 2 | 0x01 | `Ipcu2_Cmd01` app/CameraApi | `FUN_c1093e90` app/cam_api |
| 2 | 0x02 | `Ipcu2_Cmd02` app/CameraApi | `FUN_c1093ea4` app/cam_api |
| 2 | 0x03 | `Ipcu2_Cmd03` app/CameraApi | `FUN_c1093ec0` app/cam_api |
| 2 | 0x04 | `Ipcu2_Cmd04` app/CameraApi | `FUN_c1093ed4` app/cam_api |
| 2 | 0x05 | `Ipcu2_Cmd05` app/CameraApi | `FUN_c1093efe` app/cam_api |
| 2 | 0x06 | `Ipcu2_Cmd06` app/CameraApi | `FUN_c1093f1a` app/cam_api |
| 2 | 0x07 | `Ipcu2_Cmd07` app/CameraApi | `FUN_c1093f2e` app/cam_api |
| 2 | 0x08 | `Ipcu2_Cmd08` app/CameraApi | `FUN_c1093f42` app/cam_api |
| 2 | 0x09 | `Ipcu2_Cmd09` app/CameraApi | `FUN_c1093f56` app/cam_api |
| 2 | 0x0a | `Ipcu2_Cmd0a` app/CameraApi | `FUN_c1093f6a` app/cam_api |
| 2 | 0x0b | `Ipcu2_Cmd0b` app/CameraApi | `FUN_c1093f86` app/cam_api |
| 2 | 0x0c | `Ipcu2_Cmd0c` app/CameraApi | `FUN_c1093fa2` app/cam_api |
| 2 | 0x0d | `Ipcu2_Cmd0d` app/CameraApi | `FUN_c1093fd4` app/cam_api |
| 2 | 0x0e | `Ipcu2_Cmd0e` app/CameraApi | `FUN_c1093ff4` app/cam_api |
| 2 | 0x0f | `Ipcu2_Cmd0f` app/CameraApi | `FUN_c1094008` app/cam_api |
| 2 | 0x10 | `Ipcu2_Cmd10` app/CameraApi | `FUN_c109401c` app/cam_api |
| 2 | 0x11 | `Ipcu2_Cmd11` app/CameraApi | `FUN_c1094038` app/cam_api |
| 2 | 0x12 | `Ipcu2_Cmd12` app/CameraApi | `FUN_c109404c` app/cam_api |
| 2 | 0x13 | `Ipcu2_Cmd13` app/CameraApi | `FUN_c1094068` app/cam_api |
| 2 | 0x14 | `Ipcu2_Cmd14` app/CameraApi | `FUN_c1094084` app/cam_api |
| 2 | 0x15 | `Ipcu2_Cmd15` app/CameraApi | `FUN_c1094098` app/cam_api |
| 2 | 0x16 | `Ipcu2_Cmd16` app/CameraApi | `FUN_c104c7a0` bt/stack_core, `FUN_c10cc256` os/RBN |
| 2 | 0x17 | `Ipcu2_Cmd17` app/CameraApi | `FUN_c10940ac` app/cam_api |
| 2 | 0x18 | `Ipcu2_Cmd18` app/CameraApi | `FUN_c10940e2` app/cam_api |
| 2 | 0x19 | `Ipcu2_Cmd19` app/CameraApi | `FUN_c1094106` app/cam_api |
| 2 | 0x1a | `Ipcu2_Cmd1a` app/CameraApi | `FUN_c1094122` app/cam_api |
| 2 | 0x1b | `Ipcu2_Cmd1b` app/CameraApi | `FUN_c1094136` app/cam_api |
| 2 | 0x1c | `Ipcu2_Cmd1c` app/CameraApi | `FUN_c1094156` app/cam_api |
| 2 | 0x1d | `Ipcu2_Cmd1d` app/CameraApi | `FUN_c1094172` app/cam_api |
| 2 | 0x1e | `Ipcu2_Cmd1e` app/CameraApi | `FUN_c109419c` app/cam_api |
| 2 | 0x1f | `Ipcu2_Cmd1f` app/CameraApi | `FUN_c103fe60` bt/gattdb |
| 2 | 0x20 | `Ipcu2_Cmd20` app/CameraApi | `FUN_c104df38` bt/stack_core |
| 2 | 0x21 | `Ipcu2_Cmd21` app/CameraApi | `FUN_c1093344` app/cam_api |
| 2 | 0x22 | `Ipcu2_Cmd22` app/CameraApi | `FUN_c1093376` app/cam_api |
| 2 | 0x23 | `Ipcu2_Cmd23` app/CameraApi | `FUN_c10933a2` app/cam_api |
| 2 | 0x24 | `Ipcu2_Cmd24` app/CameraApi | `FUN_c10933ca` app/cam_api |
| 2 | 0x25 | `Ipcu2_Cmd25` app/CameraApi | `FUN_c10933fe` app/cam_api |
| 2 | 0x26 | `Ipcu2_Cmd26` app/CameraApi | `FUN_c1093432` app/cam_api |
| 2 | 0x27 | `Ipcu2_Cmd27` app/CameraApi | `FUN_c10938f0` app/cam_api |
| 2 | 0x28 | `Ipcu2_Cmd28` app/CameraApi | `FUN_c1093904` app/cam_api |
| 2 | 0x29 | `Ipcu2_Cmd29` app/CameraApi | `FUN_c1093918` app/cam_api |
| 2 | 0x2a | `Ipcu2_Cmd2a` app/CameraApi | `FUN_c1093930` app/cam_api |
| 2 | 0x2b | `Ipcu2_Cmd2b` app/CameraApi | `FUN_c1093944` app/cam_api |
| 2 | 0x2c | `Ipcu2_Cmd2c` app/CameraApi | `FUN_c1093964` app/cam_api |
| 2 | 0x2d | `Ipcu2_Cmd2d` app/CameraApi | `FUN_c1093978` app/cam_api |
| 2 | 0x2e | `Ipcu2_Cmd2e` app/CameraApi | `FUN_c10939b6` app/cam_api |
| 2 | 0x2f | `Ipcu2_Cmd2f` app/CameraApi | `FUN_c10939ca` app/cam_api |
| 2 | 0x30 | `Ipcu2_Cmd30` app/CameraApi | `FUN_c10939f6` app/cam_api |
| 2 | 0x31 | `Ipcu2_Cmd31` app/CameraApi | `FUN_c1093a1e` app/cam_api |
| 2 | 0x32 | `Ipcu2_Cmd32` app/CameraApi | `FUN_c1093a4a` app/cam_api |
| 2 | 0x33 | `Ipcu2_Cmd33` app/CameraApi | `FUN_c1093614` app/cam_api |
| 2 | 0x34 | `Ipcu2_Cmd34` app/CameraApi | `FUN_c109362c` app/cam_api |
| 2 | 0x35 | `Ipcu2_Cmd35` app/CameraApi | `FUN_c1093640` app/cam_api |
| 2 | 0x36 | `Ipcu2_Cmd36` app/CameraApi | `FUN_c1093660` app/cam_api |
| 2 | 0x37 | `Ipcu2_Cmd37` app/CameraApi | `FUN_c1093680` app/cam_api |
| 2 | 0x38 | `Ipcu2_Cmd38` app/CameraApi | `FUN_c1093694` app/cam_api |
| 2 | 0x39 | `Ipcu2_Cmd39` app/CameraApi | `FUN_c10936a8` app/cam_api |
| 2 | 0x3a | `Ipcu2_Cmd3a` app/CameraApi | `FUN_c10936d6` app/cam_api |
| 2 | 0x3b | `Ipcu2_Cmd3b` app/CameraApi | `FUN_c1093704` app/cam_api |
| 2 | 0x3c | `Ipcu2_Cmd3c` app/CameraApi | `FUN_c1093732` app/cam_api |
| 2 | 0x3d | `Ipcu2_Cmd3d` app/CameraApi | `FUN_c1093752` app/cam_api |
| 2 | 0x3e | `Ipcu2_Cmd3e` app/CameraApi | `FUN_c1093766` app/cam_api |
| 2 | 0x3f | `Ipcu2_Cmd3f` app/CameraApi | `FUN_c109377a` app/cam_api |
| 2 | 0x40 | `Ipcu2_Cmd40` app/CameraApi | `FUN_c10937b4` app/cam_api |
| 2 | 0x41 | `Ipcu2_Cmd41` app/CameraApi | `FUN_c10937e0` app/cam_api |
| 2 | 0x42 | `Ipcu2_Cmd42` app/CameraApi | `FUN_c1093a7a` app/cam_api |
| 2 | 0x43 | `Ipcu2_Cmd43` app/CameraApi | `FUN_c1093aa6` app/cam_api |
| 2 | 0x44 | `Ipcu2_Cmd44` app/CameraApi | `FUN_c1093aca` app/cam_api |
| 2 | 0x45 | `Ipcu2_Cmd45` app/CameraApi | `FUN_c1093b08` app/cam_api |
| 2 | 0x46 | `Ipcu2_Cmd46` app/CameraApi | `FUN_c1093b4e` app/cam_api |
| 2 | 0x47 | `Ipcu2_Cmd47` app/CameraApi | `FUN_c1093b7a` app/cam_api |
| 2 | 0x48 | `Ipcu2_Cmd48` app/CameraApi | `FUN_c1093bb2` app/cam_api |
| 2 | 0x49 | `Ipcu2_Cmd49` app/CameraApi | `FUN_c1093be2` app/cam_api |
| 2 | 0x4a | `Ipcu2_Cmd4a` app/CameraApi | `FUN_c1093c06` app/cam_api |
| 2 | 0x4b | `Ipcu2_Cmd4b` app/CameraApi | `FUN_c1093c2a` app/cam_api |
| 2 | 0x4c | `Ipcu2_Cmd4c` app/CameraApi | `FUN_c1093c62` app/cam_api |
| 2 | 0x4d | `Ipcu2_Cmd4d` app/CameraApi | `FUN_c1093c96` app/cam_api |
| 2 | 0x4e | `Ipcu2_Cmd4e` app/CameraApi | `FUN_c1093cba` app/cam_api |
| 2 | 0x4f | `Ipcu2_Cmd4f` app/CameraApi | `FUN_c1093cfc` app/cam_api |
| 2 | 0x50 | `Ipcu2_Cmd50` app/CameraApi | `FUN_c1093d2c` app/cam_api |
| 2 | 0x51 | `Ipcu2_Cmd51` app/CameraApi | `FUN_c1093d64` app/cam_api |
| 2 | 0x52 | `Ipcu2_Cmd52` app/CameraApi | `FUN_c1093d9c` app/cam_api |
| 2 | 0x53 | `Ipcu2_Cmd53` app/CameraApi | `FUN_c104cf58` bt/stack_core |
| 2 | 0x54 | `Ipcu2_Cmd54` app/CameraApi | `FUN_c104cf96` bt/stack_core |
| 2 | 0x55 | `Ipcu2_Cmd55` app/CameraApi | `FUN_c104d04e` bt/stack_core |
| 2 | 0x56 | `Ipcu2_Cmd56` app/CameraApi | `FUN_c104bda2` bt/stack_core |
| 2 | 0x57 | `Ipcu2_Cmd57` app/CameraApi | `FUN_c104d17c` bt/stack_core |
| 2 | 0x58 | `Ipcu2_Cmd58` app/CameraApi | `FUN_c104d1d0` bt/stack_core |
| 2 | 0x59 | `Ipcu2_Cmd59` app/CameraApi | `FUN_c104d224` bt/stack_core |
| 2 | 0x5a | `Ipcu2_Cmd5a` app/CameraApi | `FUN_c104d280` bt/stack_core |
| 2 | 0x5b | `Ipcu2_Cmd5b` app/CameraApi | `FUN_c10941bc` app/cam_api |
| 2 | 0x5c | `Ipcu2_Cmd5c` app/CameraApi | `FUN_c10941e8` app/cam_api |
| 2 | 0x5d | `Ipcu2_Cmd5d` app/CameraApi | `FUN_c101a266` net/TcpSocket, `FUN_c109421c` app/cam_api |
| 2 | 0x5e | `Ipcu2_Cmd5e` app/CameraApi | `FUN_c1094254` app/cam_api |
| 2 | 0x5f | `Ipcu2_Cmd5f` app/CameraApi | `FUN_c1094274` app/cam_api |
| 2 | 0x60 | `Ipcu2_Cmd60` app/CameraApi | `FUN_c10942c8` app/cam_api |
| 2 | 0x61 | `CamApi_Cmd61_PostEvent` app/CameraApi | `IpcuQueue_Put` ipcu/Arm926IpcuService |
| 2 | 0x62 | `Ipcu2_Cmd62` app/CameraApi | `FUN_c1094338` app/cam_api |
| 2 | 0x63 | `Ipcu2_Cmd63` app/CameraApi | `FUN_c109437c` app/cam_api |
| 2 | 0x64 | `Ipcu2_Cmd64` app/CameraApi | `FUN_c10943b8` app/cam_api |
| 2 | 0x65 | `Ipcu2_Cmd65` app/CameraApi | `FUN_c10943f2` app/cam_api |
| 2 | 0x66 | `Ipcu2_Cmd66` app/CameraApi | `FUN_c109442e` app/cam_api |
| 2 | 0x67 | `Ipcu2_Cmd67` app/CameraApi | `FUN_c1094474` app/cam_api |
| 2 | 0x68 | `Ipcu2_Cmd68` app/CameraApi | `FUN_c10944ae` app/cam_api |
| 2 | 0x69 | `Ipcu2_Cmd69` app/CameraApi | `FUN_c10944d6` app/cam_api |
| 2 | 0x6a | `Ipcu2_Cmd6a` app/CameraApi | `FUN_c1093478` app/cam_api |
| 2 | 0x6b | `Ipcu2_Cmd6b` app/CameraApi | `FUN_c10934a4` app/cam_api |
| 2 | 0x6c | `Ipcu2_Cmd6c` app/CameraApi | `FUN_c10934cc` app/cam_api |
| 2 | 0x6d | `Ipcu2_Cmd6d` app/CameraApi | `FUN_c1093504` app/cam_api |
| 2 | 0x6e | `Ipcu2_Cmd6e` app/CameraApi | `FUN_c1093520` app/cam_api |
| 2 | 0x6f | `Ipcu2_Cmd6f` app/CameraApi | `FUN_c1093550` app/cam_api |
| 2 | 0x70 | `Ipcu2_Cmd70` app/CameraApi | `FUN_c1093578` app/cam_api |
| 2 | 0x71 | `Ipcu2_Cmd71` app/CameraApi | `FUN_c10935ac` app/cam_api |
| 2 | 0x72 | `Ipcu2_Cmd72` app/CameraApi | `FUN_c10935ce` app/cam_api |
| 4 | 0x00 | `DataSvc_OpenListen` app/CameraApi |  |
| 4 | 0x01 | `Ipcu4_Cmd01_DataSvc_CloseSession` app/CameraApi | `DataSvc_CloseSession` app/CameraApi |
| 4 | 0x02 | `Ipcu4_Cmd02_DataSvc_CloseSession` app/CameraApi | `DataSvc_CloseSession` app/CameraApi |
| 4 | 0x03 | `Ipcu4_Cmd03_DataSvc_CloseSession` app/CameraApi | `DataSvc_CloseSession` app/CameraApi |
| 4 | 0x04 | `Ipcu4_Cmd04_so_recv` app/CameraApi | `so_recv` net/kstack, `FUN_c10a24a0` net/dns |
| 4 | 0x05 | `Ipcu4_Cmd05_IpcuQueue_Put` app/CameraApi | `IpcuQueue_Put` ipcu/Arm926IpcuService |
| 5 | 0x00 | `Ipcu5_Cmd00_mdns_RegisterService` app/CameraApi | `mdns_RegisterService` net/mdns_responder, `FUN_c10d706e` net/mdns_responder |
| 5 | 0x01 | `Ipcu5_Cmd01_mdns_DeregisterService` app/CameraApi | `mdns_DeregisterService` net/mdns_responder, `FUN_c10d6a2e` net/mdns_responder |
| 5 | 0x02 | `Ipcu5_Cmd02_so_accept` net/TcpSocket | `so_accept` net/kstack, `Arm926IpcuService_Call` ipcu/Arm926IpcuService |
| 5 | 0x03 | `Ipcu5_Cmd03_so_send` net/TcpSocket | `so_send` net/kstack, `Arm926IpcuService_Call` ipcu/Arm926IpcuService |
| 5 | 0x04 | `Ipcu5_Cmd04_so_sendto` net/TcpSocket | `so_sendto` net/kstack, `Arm926IpcuService_Call` ipcu/Arm926IpcuService |
| 5 | 0x05 | `Ipcu5_Cmd05_so_recv` net/TcpSocket | `so_recv` net/kstack, `Arm926IpcuService_Call` ipcu/Arm926IpcuService |
| 5 | 0x06 | `Ipcu5_Cmd06_so_recvfrom` net/TcpSocket | `so_recvfrom` net/kstack, `Arm926IpcuService_Call` ipcu/Arm926IpcuService |
| 5 | 0x07 | `Ipcu5_Cmd07_so_select` net/TcpSocket | `so_select` net/kstack, `Arm926IpcuService_Call` ipcu/Arm926IpcuService |
| 6 | 0x00 | `Ipcu6_Cmd00_so_socket` net/TcpSocket | `so_socket` net/kstack |
| 6 | 0x01 | `Ipcu6_Cmd01_so_bind` net/TcpSocket | `so_bind` net/kstack |
| 6 | 0x02 | `Ipcu6_Cmd02_so_listen` net/TcpSocket | `so_listen` net/kstack |
| 6 | 0x03 | `Ipcu6_Cmd03_Ipcu_Svc6_QueueBlockingOp` net/TcpSocket | `Ipcu_Svc6_QueueBlockingOp` net/TcpSocket |
| 6 | 0x04 | `Ipcu6_Cmd04_so_connect` net/TcpSocket | `so_connect` net/kstack |
| 6 | 0x05 | `Ipcu6_Cmd05_Ipcu_Svc6_QueueBlockingOp` net/TcpSocket | `Ipcu_Svc6_QueueBlockingOp` net/TcpSocket |
| 6 | 0x06 | `Ipcu6_Cmd06_Ipcu_Svc6_QueueBlockingOp` net/TcpSocket | `Ipcu_Svc6_QueueBlockingOp` net/TcpSocket |
| 6 | 0x07 | `Ipcu6_Cmd07_Ipcu_Svc6_QueueBlockingOp` net/TcpSocket | `Ipcu_Svc6_QueueBlockingOp` net/TcpSocket |
| 6 | 0x08 | `Ipcu6_Cmd08_Ipcu_Svc6_QueueBlockingOp` net/TcpSocket | `Ipcu_Svc6_QueueBlockingOp` net/TcpSocket |
| 6 | 0x09 | `Ipcu6_Cmd09_so_close` net/TcpSocket | `so_close` net/kstack |
| 6 | 0x0a | `Ipcu6_Cmd0a_so_shutdown` net/TcpSocket | `so_shutdown` net/kstack |
| 6 | 0x0b | `Ipcu6_Cmd0b_so_setsockopt` net/TcpSocket | `so_setsockopt` net/kstack |
| 6 | 0x0c | `Ipcu6_Cmd0c_so_getsockopt` net/TcpSocket | `so_getsockopt` net/kstack |
| 6 | 0x0d | `Ipcu6_Cmd0d_so_getsockname` net/TcpSocket | `so_getsockname` net/kstack |
| 6 | 0x0e | `Ipcu6_Cmd0e_so_getpeername` net/TcpSocket | `so_getpeername` net/kstack |
| 6 | 0x0f | `Ipcu6_Cmd0f_Ipcu_Svc6_QueueBlockingOp` net/TcpSocket | `Ipcu_Svc6_QueueBlockingOp` net/TcpSocket |
| 6 | 0x10 | `Ipcu6_Cmd10_so_fd_set` net/TcpSocket | `so_fd_set` net/kstack |
| 6 | 0x11 | `Ipcu6_Cmd11_so_fd_clr` net/TcpSocket | `so_fd_clr` net/kstack |
| 6 | 0x12 | `Ipcu6_Cmd12_so_fd_isset` net/TcpSocket | `so_fd_isset` net/kstack |
| 6 | 0x13 | `Ipcu6_Cmd13_so_fd_zero` net/TcpSocket | `so_fd_zero` net/kstack |
| 7 | 0x00 | `Ipcu7_Cmd00_dhcpd_GetLeases` net/TcpSocket | `dhcpd_GetLeases` net/dhcpd, `FUN_c1100e48` lib/libc |
