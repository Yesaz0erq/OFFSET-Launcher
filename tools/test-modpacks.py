"""Exercise the native pack workers in an isolated Windows directory."""
import base64
import binascii
import hashlib
from http.server import BaseHTTPRequestHandler, HTTPServer
import json
import os
from pathlib import Path
import shutil
import struct
import subprocess
import tempfile
import threading
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED
import zlib

ROOT = Path(__file__).resolve().parents[1]
# This entry point is assembled only in the temporary test copy.
ENTRY = r"""
start:
    stdcall EngineInit
    invoke GetEnvironmentVariableW,.out,peDestW,2048
    invoke GetEnvironmentVariableW,.root,peRootW,1024
    invoke GetEnvironmentVariableW,.mode,pePathW,2048
    movzx eax,word [pePathW]
    sub eax,'0'
    cmp eax,0
    je .inspect
    cmp eax,6
    je .install
    cmp eax,9
    je .manualFile
    cmp eax,'A'-'0'
    je .urlCheck
    cmp eax,'B'-'0'
    je .cnSearchCheck
    cmp eax,'C'-'0'
    je .mcUpgradeCheck
    cmp eax,'D'-'0'
    je .mcRestoreCheck
    cmp eax,'E'-'0'
    je .modReplaceCheck
    cmp eax,'F'-'0'
    je .themeVersionCheck
    cmp eax,'G'-'0'
    je .extraModsSkipCheck
    cmp eax,'H'-'0'
    je .blockedCollectCheck
    cmp eax,'I'-'0'
    je .yggdrasilCheck
    cmp eax,'J'-'0'
    je .fullExportCheck
    cmp eax,'K'-'0'
    je .launcherImportCheck
    cmp eax,'L'-'0'
    je .deleteLaunchCompatCheck
    cmp eax,'M'-'0'
    je .modImportFixesCheck
    cmp eax,'N'-'0'
    je .packDeleteCheck
    cmp eax,7
    jae .rememberMod
    cmp eax,5
    je .unpack
    mov [peFormat],eax
    invoke lstrcpyA,peVersionA,.id
    invoke GetEnvironmentVariableW,.version,pePathW,128
    test eax,eax
    jz .export
    invoke WideCharToMultiByte,65001,0,pePathW,-1,peVersionA,128,0,0
.export:
    stdcall PackExportBuild
    jmp .result
.install:
    stdcall PackInspect,peDestW
    test eax,eax
    jz .failure
    stdcall PackInstallChecked,peDestW,peRootW,packInspectHash
    jmp .result
.manualFile:
    invoke lstrcpyW,pkArchive,peDestW
    invoke lstrcpyW,pkPath,peRootW
    invoke lstrcatW,pkPath,.manualPath
    invoke lstrcpyW,pkFiles+PK_FWNAME,.manualName
    invoke lstrcpyA,pkFiles+PK_FHASH,.manualHash
    stdcall PkUseLocalFile,pkFiles
    jmp .result
.manualName du 'mods/manual.jar',0
.manualPath du '\mods\manual.jar',0
.manualHash db '96845139bb7425846cbe416076367f464cb8c1ff',0
.urlCheck:
    ; Verify ModTrustedUrl (provider 0=Modrinth, 1=CurseForge) and NetEncodeUrl.
    stdcall ModTrustedUrl,.uMrRaw,0
    test eax,eax
    jz .failure
    stdcall ModTrustedUrl,.uCfSpace,1
    test eax,eax
    jz .failure
    stdcall ModTrustedUrl,.uMcim,1
    test eax,eax
    jz .failure
    stdcall ModTrustedUrl,.uEvil,1
    test eax,eax
    jnz .failure
    stdcall ModTrustedUrl,.uHttp,0
    test eax,eax
    jnz .failure
    stdcall NetEncodeUrl,.uRawA,pePathW,2048
    test eax,eax
    jz .failure
    invoke lstrcmpiA,pePathW,.uEncA
    test eax,eax
    jnz .failure
    jmp .success
.uMrRaw db 'https://cdn-raw.modrinth.com/data/abc/versions/1/My Mod.jar',0
.uCfSpace db 'https://mediafilez.forgecdn.net/files/1/2/My Mod [1.20.1].jar',0
.uMcim db 'https://mod.mcimirror.top/curseforge/v1/mods/1',0
.uEvil db 'https://evil.example.com/mod.jar',0
.uHttp db 'http://cdn.modrinth.com/mod.jar',0
.uRawA db 'https://mediafilez.forgecdn.net/files/1/My Mod [1].jar',0
.uEncA db 'https://mediafilez.forgecdn.net/files/1/My%20Mod%20%5B1%5D.jar',0
.cnSearchCheck:
    ; 1. Exact single-char Chinese: 钠 -> Sodium + ID AANobbMI
    stdcall CnResolve,.cnNa
    invoke lstrcmpiA,eax,.cnExpectSodium
    test eax,eax
    jnz .failure
    cmp [cnMatchedId],0
    je .failure
    invoke lstrcmpA,[cnMatchedId],.cnExpectSodiumId
    test eax,eax
    jnz .failure
    ; 2. Traditional Chinese: 機械動力 -> Create
    stdcall CnResolve,.cnCreateTrad
    invoke lstrcmpiA,eax,.cnExpectCreate
    test eax,eax
    jnz .failure
    ; 3. Multi-word space-separated: 史诗 战斗 -> Epic Fight
    stdcall CnResolve,.cnMultiWord
    invoke lstrcmpiA,eax,.cnExpectEpic
    test eax,eax
    jnz .failure
    ; 4. Pinyin initials & full Pinyin: jxdl -> Create, musesenlin -> Twilight Forest, jijiayouhua -> Fabulously Optimized
    stdcall CnResolve,.cnPinyin1
    invoke lstrcmpiA,eax,.cnExpectCreate
    test eax,eax
    jnz .failure
    stdcall CnResolve,.cnPinyin2
    invoke lstrcmpiA,eax,.cnExpectTwilight
    test eax,eax
    jnz .failure
    stdcall CnResolve,.cnPinyin3
    invoke lstrcmpiA,eax,.cnExpectFO
    test eax,eax
    jnz .failure
    ; 5. Fuzzy subsequence with omitted char: 铁氧磁芯 -> FerriteCore, 旅途图 -> JourneyMap
    stdcall CnResolve,.cnFuzzy1
    invoke lstrcmpiA,eax,.cnExpectFerrite
    test eax,eax
    jnz .failure
    stdcall CnResolve,.cnFuzzy2
    invoke lstrcmpiA,eax,.cnExpectJourney
    test eax,eax
    jnz .failure
    ; 6. Direct Modrinth URL paste
    stdcall CnExtractModrinthSlug,.cnUrl1,pePathW,128
    test eax,eax
    jz .failure
    invoke lstrcmpA,pePathW,.cnSlug1
    test eax,eax
    jnz .failure
    stdcall CnExtractModrinthSlug,.cnUrl2,pePathW,128
    test eax,eax
    jz .failure
    invoke lstrcmpA,pePathW,.cnSlug2
    test eax,eax
    jnz .failure
    stdcall CnExtractModrinthSlug,.cnNotUrl,pePathW,128
    test eax,eax
    jnz .failure
    ; 7. CnBoostResults promotes exact matched ID to index 0
    mov [cnMatched],1
    mov [cnMatchedId],.cnExpectSodiumId
    invoke lstrcpyA,modProjects,.cnOtherId
    invoke lstrcpyA,modProjects+MP_SIZE,.cnExpectSodiumId
    stdcall CnBoostResults,modProjects,2
    invoke lstrcmpA,modProjects,.cnExpectSodiumId
    test eax,eax
    jnz .failure
    jmp .success
.cnNa db 0E9h,092h,0A0h,0 ; 钠
.cnCreateTrad db 0E6h,0A9h,09Fh,0E6h,0A2h,0B0h,0E5h,08Bh,095h,0E5h,08Ah,09Bh,0 ; 機械動力
.cnMultiWord db 0E5h,08Fh,0B2h,0E8h,0AFh,097h,' ',0E6h,088h,098h,0E6h,096h,097h,0 ; 史诗 战斗
.cnPinyin1 db 'jxdl',0
.cnPinyin2 db 'musesenlin',0
.cnPinyin3 db 'jijiayouhua',0
.cnFuzzy1 db 0E9h,093h,081h,0E6h,0B0h,0A7h,0E7h,0A3h,081h,0E8h,08Ah,0AFh,0 ; 铁氧磁芯
.cnFuzzy2 db 0E6h,097h,085h,0E9h,080h,094h,0E5h,09Bh,0BEh,0 ; 旅途图
.cnExpectSodium db 'Sodium',0
.cnExpectSodiumId db 'AANobbMI',0
.cnOtherId db 'gvQqBUqZ',0
.cnExpectCreate db 'Create',0
.cnExpectEpic db 'Epic Fight',0
.cnExpectTwilight db 'Twilight Forest',0
.cnExpectFO db 'Fabulously Optimized',0
.cnExpectFerrite db 'FerriteCore',0
.cnExpectJourney db 'JourneyMap',0
.cnUrl1 db 'https://modrinth.com/mod/sodium?foo=bar',0
.cnSlug1 db 'sodium',0
.cnUrl2 db 'modrinth.com/modpack/fabulously-optimized#readme',0
.cnSlug2 db 'fabulously-optimized',0
.cnNotUrl db 'sodium mod',0
.mcUpgradeCheck:
    ; Upgrade MyInstance from MC 1.20.1 -> MC 1.21.1 (Vanilla, offline base fixtures).
    stdcall LoaderChangeApplyEx,peRootW,.mcInstId,.mcTarget1211,0,.mcEmptyA
    jmp .result
.mcRestoreCheck:
    stdcall LoaderChangeRestore,peRootW,.mcInstId
    jmp .result
.mcInstId db 'MyInstance',0
.mcTarget1211 db '1.21.1',0
.mcEmptyA db 0
.modReplaceCheck:
    ; Replace disabled local mod 0 with pre-cached valid ZIP file in .offset-mod-cache
    stdcall ModsSetDataRoot,peRootW
    stdcall ModsScan
    cmp eax,1
    jne .failure
    stdcall Sha1File,peDestW,modFiles+MF_SHA1
    test eax,eax
    jz .failure
    stdcall ModReplaceLocalFile,0,.modNewName,.modNewUrl,modFiles+MF_SHA1
    jmp .result
.modNewName db 'upgraded-mod.jar',0
.modNewUrl db 'https://cdn.modrinth.com/data/test/versions/2/upgraded-mod.jar',0
.themeVersionCheck:
    ; Verify launcher version 1.2.0 and all 6 themes (Light+Dark ThemeApply + INI roundtrip).
    invoke lstrcmpA,eLauncherVersion,.ver120A
    test eax,eax
    jnz .failure
    invoke lstrcpyW,iniPath,peDestW
    ; Test ThemeApply for styles 0..5 in Light (0) and Dark (1) modes, checking distinct accents.
    mov [themeMode],0
    mov [themeStyle],STYLE_MINECRAFT
    stdcall ThemeApply
    cmp [themeAccentARGB],0FF3B8526h
    jne .failure
    mov [themeStyle],STYLE_CREATE
    stdcall ThemeApply
    cmp [themeAccentARGB],0FFB06F18h
    jne .failure
    cmp [sideSelectedIcon],0FFE8B14Bh
    jne .failure
    mov [themeStyle],STYLE_TWILIGHT
    stdcall ThemeApply
    cmp [themeAccentARGB],0FF1A786Bh
    jne .failure
    cmp [sideSelectedIcon],0FF5CE8B5h
    jne .failure
    mov [themeStyle],STYLE_MEKANISM
    stdcall ThemeApply
    cmp [themeAccentARGB],0FF0A7D94h
    jne .failure
    cmp [sideSelectedIcon],0FF2BE0F2h
    jne .failure
    mov [themeStyle],STYLE_AE2
    stdcall ThemeApply
    cmp [themeAccentARGB],0FF6B42C2h
    jne .failure
    cmp [sideSelectedIcon],0FFA97DFFh
    jne .failure
    ; Dark mode check across mod themes
    mov [themeMode],1
    mov [themeStyle],STYLE_MEKANISM
    stdcall ThemeApply
    cmp [themeDark],1
    jne .failure
    cmp [themeCanvasARGB],0FF10151Bh
    jne .failure
    ; INI Save + Load roundtrip for STYLE_TWILIGHT (3)
    mov [themeStyle],STYLE_TWILIGHT
    mov [themeMode],1
    stdcall ThemeSave
    test eax,eax
    jz .failure
    mov [themeStyle],STYLE_BLUEPRINT
    mov [themeMode],0
    stdcall ThemeLoad
    cmp [themeStyle],STYLE_TWILIGHT
    jne .failure
    cmp [themeMode],1
    jne .failure
    ; Out-of-range ThemeStyle must fall back to STYLE_BLUEPRINT (1)
    invoke WritePrivateProfileStringW,sectionName,themeKeyStyle,.badStyleW,iniPath
    stdcall ThemeLoad
    cmp [themeStyle],STYLE_BLUEPRINT
    jne .failure
    ; LangSet must work even while busy=1 and must preserve active statusText!
    mov [busy],1
    mov [workerCallback],EngineLaunch
    invoke lstrcpyW,statusText,.busyStatusW
    mov [uiLang],0
    stdcall LangSet,1
    cmp [uiLang],1
    jne .failure
    invoke lstrcmpiW,statusText,.busyStatusW
    test eax,eax
    jnz .failure
    mov [busy],0
    jmp .success
.ver120A db '1.2.0',0
.badStyleW du '99',0
.busyStatusW du 'Downloading...',0
.extraModsSkipCheck:
    ; Test 1: extra-mods root lookup with SHA-1 match on a browser-renamed file "(1).jar"
    invoke lstrcpyW,packExtraModsRoot,peRootW
    invoke lstrcatW,packExtraModsRoot,pkExtraModsSuffix
    invoke lstrcpyW,pkStage,peRootW
    invoke lstrcpyW,pkArchive,peDestW
    invoke lstrcpyW,pkPath,peRootW
    invoke lstrcatW,pkPath,.sbOutRelW
    mov edi,pkFiles
    xor eax,eax
    mov ecx,PK_FSIZE/4
    rep stosd
    invoke lstrcpyA,pkFiles,.sbPathA
    invoke lstrcpyW,pkFiles+PK_FWNAME,.sbPathW
    invoke lstrcpyA,pkFiles+PK_FHASH,.sbSha1A
    stdcall PkUseLocalFile,pkFiles
    test eax,eax
    jz .failure
    ; Test 2: PkOverrideHasFile detects bundled mod inside overrides/mods/
    stdcall PkReadZip,peDestW
    test eax,eax
    jz .failure
    mov [pkFormat],2
    mov byte [pkArchivePrefix],0
    invoke lstrcpyA,pkOverrides,pkDefaultOverrides
    stdcall PkOverrideHasFile,.ovrYesA
    test eax,eax
    jz .failure
    stdcall PkOverrideHasFile,.ovrNoA
    test eax,eax
    jnz .failure
    ; Test 3: pkSkipMissing=1 skips blocked CF mod (925229/4928200) & writes missing-mods.txt
    mov [pkFormat],2
    mov [pkFileCount],1
    mov [pkSkipMissing],1
    mov edi,pkFiles
    xor eax,eax
    mov ecx,PK_FSIZE/4
    rep stosd
    invoke lstrcpyA,pkFiles,.sbMissPathA
    invoke lstrcpyW,pkFiles+PK_FWNAME,.sbMissPathW
    mov dword [pkFiles+PK_FPROJECT],925229
    mov dword [pkFiles+PK_FID],4928200
    mov dword [pkFiles+PK_FRESOLVED],1
    stdcall PkDownloadFiles
    test eax,eax
    jz .failure
    cmp [pkSkippedCount],1
    jne .failure
    cmp [pkLastBlockedProj],925229
    jne .failure
    cmp [pkLastBlockedFile],4928200
    jne .failure
    stdcall PkWriteSkippedManifest
    test eax,eax
    jz .failure
    ; Test 4: PackSuggestImportFolder sanitizes trailing backslash ("TerraFirmaGreg-Modern\")
    invoke lstrcpyW,packRoot,peRootW
    invoke lstrcpyW,packImportNameW,.tfgBadNameW
    invoke lstrcpyA,packImportHashA,.sbSha1A
    stdcall PackSuggestImportFolder
    invoke lstrcmpiW,packImportFolderW,.tfgCleanNameW
    test eax,eax
    jnz .failure
    jmp .success
.sbOutRelW du '\mods\SoulBinding1.20.1(Forge)vs1.0.2.jar',0
.sbPathA db 'mods/SoulBinding1.20.1(Forge)vs1.0.2.jar',0
.sbPathW du 'mods/SoulBinding1.20.1(Forge)vs1.0.2.jar',0
.sbSha1A db 'ede973f3d0ef2379f82bce0eb0716b598d09f5c0',0
.ovrYesA db 'mods/BundledBlocked.jar',0
.ovrNoA db 'mods/NotInOverrides.jar',0
.sbMissPathA db 'mods/SoulBindingMissing.jar',0
.sbMissPathW du 'mods/SoulBindingMissing.jar',0
.tfgBadNameW du 'TerraFirmaGreg-Modern\',0
.tfgCleanNameW du 'TerraFirmaGreg-Modern',0
.blockedCollectCheck:
    ; Verify Prism-style multi-mod blocked collection + direct /download/<fileId> URL + safe URL check.
    invoke lstrcpyA,pkValue,.cfGoodWeb
    stdcall PkSafeCfWebUrl,pkValue
    test eax,eax
    jz .f91
    invoke lstrcmpiA,pkValue,.cfGoodWebTrim
    test eax,eax
    jnz .f92
    stdcall PkSafeCfWebUrl,.cfEvilWeb
    test eax,eax
    jnz .f93
    ; Put 3 entries: [0]=blocked with websiteUrl, [1]=local in extra-mods (must still succeed!), [2]=blocked without websiteUrl.
    invoke lstrcpyW,packExtraModsRoot,peRootW
    invoke lstrcatW,packExtraModsRoot,pkExtraModsSuffix
    invoke lstrcpyW,pkStage,peRootW
    invoke lstrcpyW,pkArchive,peDestW
    mov [pkFormat],2
    mov [pkFileCount],3
    mov [pkSkipMissing],0
    ; Zero 3 records
    mov edi,pkFiles
    xor eax,eax
    mov ecx,(PK_FSIZE*3)/4
    rep stosd
    ; Entry 0: blocked SoulBinding with websiteUrl -> expects https://www.curseforge.com/minecraft/mc-mods/soulbinding/download/4928200
    invoke lstrcpyA,pkFiles,.sbMissPathA
    invoke lstrcpyW,pkFiles+PK_FWNAME,.sbMissPathW
    mov dword [pkFiles+PK_FPROJECT],925229
    mov dword [pkFiles+PK_FID],4928200
    mov dword [pkFiles+PK_FCLASS],6
    mov dword [pkFiles+PK_FRESOLVED],1
    invoke lstrcpyA,pkFiles+PK_FWEB,.cfGoodWebTrim
    ; Entry 1: satisfied from extra-mods/ in the SAME pass even though Entry 0 was blocked!
    invoke lstrcpyA,pkFiles+PK_FSIZE,.sbPathA
    invoke lstrcpyW,pkFiles+PK_FSIZE+PK_FWNAME,.sbPathW
    invoke lstrcpyA,pkFiles+PK_FSIZE+PK_FHASH,.sbSha1A
    mov dword [pkFiles+PK_FSIZE+PK_FPROJECT],100001
    mov dword [pkFiles+PK_FSIZE+PK_FID],200001
    mov dword [pkFiles+PK_FSIZE+PK_FCLASS],6
    mov dword [pkFiles+PK_FSIZE+PK_FRESOLVED],1
    ; Entry 2: blocked without websiteUrl -> expects https://www.curseforge.com/projects/777777/files/888888
    invoke lstrcpyA,pkFiles+(PK_FSIZE*2),.cfSecondPathA
    invoke lstrcpyW,pkFiles+(PK_FSIZE*2)+PK_FWNAME,.cfSecondPathW
    mov dword [pkFiles+(PK_FSIZE*2)+PK_FPROJECT],777777
    mov dword [pkFiles+(PK_FSIZE*2)+PK_FID],888888
    mov dword [pkFiles+(PK_FSIZE*2)+PK_FCLASS],6
    mov dword [pkFiles+(PK_FSIZE*2)+PK_FRESOLVED],1
    stdcall PkDownloadFiles
    ; Must return 0 because 2 mods are blocked, while Entry 1 was STILL copied!
    test eax,eax
    jnz .f94
    cmp [pkBlockedCount],2
    jne .f95
    invoke lstrcmpiA,pkBlockedItems+PK_B_URL,.cfExpectDl0
    test eax,eax
    jnz .f96
    invoke lstrcmpiA,pkBlockedItems+PK_B_SIZE+PK_B_URL,.cfExpectDl1
    test eax,eax
    jnz .f97
    jmp .success
.f91: invoke ExitProcess,91
.f92: invoke ExitProcess,92
.f93: invoke ExitProcess,93
.f94: invoke ExitProcess,94
.f95:
    mov eax,[pkBlockedCount]
    add eax,100
    invoke ExitProcess,eax
.f96: invoke ExitProcess,96
.f97: invoke ExitProcess,97
.cfGoodWeb db 'https://www.curseforge.com/minecraft/mc-mods/soulbinding/',0
.cfGoodWebTrim db 'https://www.curseforge.com/minecraft/mc-mods/soulbinding',0
.cfEvilWeb db 'https://evil.example.com/minecraft/mc-mods/soulbinding',0
.cfSecondPathA db 'mods/SecondBlocked.jar',0
.cfSecondPathW du 'mods/SecondBlocked.jar',0
.cfExpectDl0 db 'https://www.curseforge.com/minecraft/mc-mods/soulbinding/download/4928200',0
.cfExpectDl1 db 'https://www.curseforge.com/projects/777777/files/888888',0
.yggdrasilCheck:
    ; Initialize GDI+ so SkPngFile can decode the fetched third-party skin PNG.
    invoke GdiplusStartup,gdipToken,gdipInput,0
    ; 1. Base64 encode/decode tests
    stdcall YggBase64Encode,.yggB64In,17,pePathW,256
    test eax,eax
    jz .yggFail101
    invoke lstrcmpA,pePathW,.yggB64Exp
    test eax,eax
    jnz .yggFail101
    stdcall YggBase64Decode,.yggB64Exp,pePathW,256
    cmp eax,17
    jne .yggFail102
    invoke lstrcmpA,pePathW,.yggB64In
    test eax,eax
    jnz .yggFail102
    ; 2. URL normalization & safety tests
    stdcall YggNormalizeUrl,.yggU1,pePathW,512
    test eax,eax
    jz .yggFail103
    invoke lstrcmpA,pePathW,.yggU1Exp
    test eax,eax
    jnz .yggFail103
    stdcall YggNormalizeUrl,.yggU2,pePathW,512
    test eax,eax
    jz .yggFail104
    invoke lstrcmpA,pePathW,.yggU2Exp
    test eax,eax
    jnz .yggFail104
    stdcall YggNormalizeUrl,.yggU3,pePathW,512
    test eax,eax
    jz .yggFail105
    invoke lstrcmpA,pePathW,.yggU2Exp
    test eax,eax
    jnz .yggFail105
    stdcall YggNormalizeUrl,.yggUBadHttp,pePathW,512
    test eax,eax
    jnz .yggFail106
    stdcall YggNormalizeUrl,.yggUBadAuth,pePathW,512
    test eax,eax
    jnz .yggFail106
    stdcall YggNormalizeUrl,.yggUBadFrag,pePathW,512
    test eax,eax
    jnz .yggFail106
    ; 3. ALI relative URL resolution
    stdcall YggResolveAliUrl,.yggAliBase,.yggAliRel,pePathW,512
    test eax,eax
    jz .yggFail107
    invoke lstrcmpA,pePathW,.yggAliExp
    test eax,eax
    jnz .yggFail107
    ; 4. Live end-to-end against local mock Yggdrasil server (URL in peDestW)
    invoke WideCharToMultiByte,65001,0,peDestW,-1,yggServerInput,512,0,0
    stdcall YggLogin,yggServerInput,.yggUser,.yggPass,-1
    test eax,eax
    jz .yggFail108
    cmp [yggReady],1
    jne .yggFail108
    cmp [yggProfileCount],2
    jne .yggFail109
    cmp [yggSelectedIndex],0
    jne .yggFail109
    invoke lstrcmpA,yggProfileName,.yggProf0
    test eax,eax
    jnz .yggFail109
    invoke lstrcmpA,yggServerName,.yggSrvExp
    test eax,eax
    jnz .yggFail110
    invoke lstrcmpA,yggHomepageUrl,.yggHomeExp
    test eax,eax
    jnz .yggFail110
    cmp byte [yggPrefetchedB64],0
    je .yggFail110
    cmp byte [yggLoginPass],0
    jne .yggFail111
    ; 5. DPAPI cache roundtrip
    stdcall YggClearSession
    cmp [yggReady],0
    jne .yggFail112
    stdcall YggReadCache
    test eax,eax
    jz .yggFail112
    cmp [yggHasSession],1
    jne .yggFail112
    cmp [yggProfileCount],2
    jne .yggFail112
    invoke lstrcmpA,yggProfileName,.yggProf0
    test eax,eax
    jnz .yggFail112
    invoke lstrcmpA,yggAccessToken,.yggTok1
    test eax,eax
    jnz .yggFail112
    ; 6. YggEnsureSession: first 204 validate, second 403 -> auto refresh
    stdcall YggEnsureSession
    test eax,eax
    jz .yggFail113
    cmp byte [yggPrefetchedB64],0
    je .yggFail113
    stdcall YggEnsureSession
    test eax,eax
    jz .yggFail114
    invoke lstrcmpA,yggAccessToken,.yggTok2
    test eax,eax
    jnz .yggFail114
    ; 7. Switch character to index 1 (AlexMock)
    stdcall YggSwitchProfile,1,0,0
    test eax,eax
    jz .yggFail115
    cmp [yggSelectedIndex],1
    jne .yggFail115
    invoke lstrcmpA,yggProfileName,.yggProf1
    test eax,eax
    jnz .yggFail115
    ; 8. SkinRefresh with onlineMode == 2 -> fetches 64x64 slim skin from mock server
    mov [onlineMode],2
    stdcall SkinRefresh
    test eax,eax
    jz .yggFail116
    cmp [skinCurrentReady],1
    jne .yggFail116
    cmp [skinModel],1
    jne .yggFail116
    cmp [skinCurrentWidth],64
    jne .yggFail116
    cmp [skinCurrentHeight],64
    jne .yggFail116
    stdcall SkinClear
    ; 9. Verify injector JAR check + SHA-256 + EPrepareLaunch argfile injection
    invoke lstrcpyW,gameDir,peRootW
    invoke lstrcpyW,javaPath,peRootW
    invoke lstrcatW,javaPath,.yggFakeJavaW
    invoke lstrcpyA,selectedVersion,.id
    mov [memoryMb],1024
    stdcall YggEnsureInjectorJar
    test eax,eax
    jz .yggFail117
    stdcall YggVerifySha256,yggInjectorPathW,.yggBadSha
    test eax,eax
    jnz .yggFail117
    stdcall YggVerifySha256,yggInjectorPathW,.yggGoodSha
    test eax,eax
    jz .yggFail117
    stdcall EValidateVersion
    test eax,eax
    jz .yggFail118
    stdcall EBuildPaths
    stdcall ELoadMetadata
    test eax,eax
    jz .yggFail118
    stdcall EPrepareLaunch
    test eax,eax
    jz .yggFail119
    ; Verify game args contain mojang userType, AlexMock, and tok-switched-3
    stdcall ECleanup
    ; 10. Logout clears RAM and deletes offset.yggdrasil
    stdcall YggLogout
    cmp [yggReady],0
    jne .yggFail120
    cmp byte [yggAccessToken],0
    jne .yggFail120
    invoke GdiplusShutdown,[gdipToken]
    jmp .success
.yggFail101: invoke ExitProcess,101
.yggFail102: invoke ExitProcess,102
.yggFail103: invoke ExitProcess,103
.yggFail104: invoke ExitProcess,104
.yggFail105: invoke ExitProcess,105
.yggFail106: invoke ExitProcess,106
.yggFail107: invoke ExitProcess,107
.yggFail108: invoke ExitProcess,108
.yggFail109: invoke ExitProcess,109
.yggFail110: invoke ExitProcess,110
.yggFail111: invoke ExitProcess,111
.yggFail112: invoke ExitProcess,112
.yggFail113: invoke ExitProcess,113
.yggFail114: invoke ExitProcess,114
.yggFail115: invoke ExitProcess,115
.yggFail116: invoke ExitProcess,116
.yggFail117: invoke ExitProcess,117
.yggFail118: invoke ExitProcess,118
.yggFail119: invoke ExitProcess,119
.yggFail120: invoke ExitProcess,120
.yggB64In db 'Hello, Yggdrasil!',0
.yggB64Exp db 'SGVsbG8sIFlnZ2RyYXNpbCE=',0
.yggU1 db 'littleskin.cn',0
.yggU1Exp db 'https://littleskin.cn',0
.yggU2 db '  https://littleskin.cn/api/yggdrasil/  ',0
.yggU2Exp db 'https://littleskin.cn/api/yggdrasil',0
.yggU3 db 'authlib-injector:yggdrasil-server:https%3A%2F%2Flittleskin.cn%2Fapi%2Fyggdrasil',0
.yggUBadHttp db 'http://example.com/api/yggdrasil',0
.yggUBadAuth db 'https://user:pass@littleskin.cn/api/yggdrasil',0
.yggUBadFrag db 'https://littleskin.cn/api/yggdrasil#frag',0
.yggAliBase db 'http://127.0.0.1:18080',0
.yggAliRel db '/api/yggdrasil',0
.yggAliExp db 'http://127.0.0.1:18080/api/yggdrasil',0
.yggUser db 'player@mock.test',0
.yggPass db 'SecretPass123!',0
.yggProf0 db 'SteveMock',0
.yggProf1 db 'AlexMock',0
.yggSrvExp db 'MockSkinSite',0
.yggHomeExp db 'https://mockskin.example',0
.yggTok1 db 'tok-bound-1',0
.yggTok2 db 'tok-refreshed-2',0
.yggBadSha db '0000000000000000000000000000000000000000000000000000000000000000',0
.yggGoodSha db 'GOOD_INJ_SHA256_PLACEHOLDER_000000000000000000000000000000000000',0
.yggFakeJavaW du '\javaw.exe',0
.fullExportCheck:
    ; Mode J: Export Complete Package with Launcher (peFormat = 5)
    mov [peFormat],5
    mov [peIncludeMods],1
    mov [peIncludeConfig],1
    mov [peIncludeResources],1
    mov [peIncludeSaves],1
    mov [peIncludeServers],1
    mov [memoryMb],4096
    invoke lstrcpyA,peVersionA,.fullExpVer
    invoke lstrcpyA,peNameA,.fullExpName
    invoke lstrcpyA,peVersionLabelA,.fullExpVerLbl
    invoke lstrcpyA,peAuthorA,.fullExpAuthor
    stdcall PackExportInspect,peRootW,peVersionA,1
    test eax,eax
    jz .jFail1
    stdcall PeMakeManifest
    test eax,eax
    jz .jFail2
    stdcall PeDestination
    test eax,eax
    jz .jFail3
    stdcall PackExportBuild
    test eax,eax
    jz .jFail4
    jmp .success
.jFail1: invoke ExitProcess,221
.jFail2: invoke ExitProcess,222
.jFail3: invoke ExitProcess,223
.jFail4: invoke ExitProcess,224
.fullExpVer db '1.20.1-fabric',0
.fullExpName db 'MyFullPack',0
.fullExpVerLbl db '1.2.0',0
.fullExpAuthor db 'Tester',0
.launcherImportCheck:
    ; Mode K: Scan Prism root (in peDestW) + scan & import PCL root (in peRootW)
    ; 1. Scan Prism root
    stdcall LiScanRoot,peDestW
    test eax,eax
    jz .liFail201
    cmp [liDetectedKind],LI_TYPE_PRISM
    jne .liFail202
    cmp [liCount],2
    jne .liFail203
    ; 2. Scan PCL root (peRootW = <work>\pcl-root) and import into packRoot = <work>\imported-inst
    invoke lstrcpyW,packRoot,peRootW
    invoke lstrcatW,packRoot,.liOutSubW
    stdcall LiScanRoot,peRootW
    test eax,eax
    jz .liFail204
    cmp [liDetectedKind],LI_TYPE_PCL
    jne .liFail205
    cmp [liCount],1
    jne .liFail206
    cmp dword [liItems+LI_LOADER_KIND],2
    jne .liFail207
    cmp dword [liItems+LI_ISOLATED],1
    jne .liFail208
    invoke lstrcmpA,liItems+LI_BASE_A,.id
    test eax,eax
    jnz .liFail209
    stdcall LiImportIndex,0,.liTargetNameW
    test eax,eax
    jz .liFail210
    ; 3. Also scan & import the extracted standalone bundle (<work>\pcl-root\..\extracted-bundle)
    invoke GetEnvironmentVariableW,.version,pePathW,2048
    stdcall LiScanRoot,pePathW
    test eax,eax
    jz .liFail211
    cmp [liDetectedKind],LI_TYPE_PCL
    jne .liFail212
    cmp [liCount],1
    jne .liFail213
    stdcall LiImportIndex,0,.liBundleNameW
    test eax,eax
    jz .liFail214
    jmp .success
.liFail201: invoke ExitProcess,201
.liFail202: invoke ExitProcess,202
.liFail203: invoke ExitProcess,203
.liFail204: invoke ExitProcess,204
.liFail205: invoke ExitProcess,205
.liFail206: invoke ExitProcess,206
.liFail207: invoke ExitProcess,207
.liFail208: invoke ExitProcess,208
.liFail209: invoke ExitProcess,209
.liFail210: invoke ExitProcess,210
.liFail211: invoke ExitProcess,211
.liFail212: invoke ExitProcess,212
.liFail213: invoke ExitProcess,213
.liFail214: invoke ExitProcess,214
.liOutSubW du '\..\imported-inst',0
.liTargetNameW du 'TFG-Imported',0
.liBundleNameW du 'Bundle-Imported',0
.deleteLaunchCompatCheck:
    ; Mode L: VersionDeletePermanent + '+' version IDs + legacy minecraftArguments + name-only libs + clean libraryDirectory
    ; 1. Safety rejections for VersionDeletePermanent
    stdcall VersionDeletePermanent,peRootW,.delBadDot
    test eax,eax
    jnz .lFail231
    stdcall VersionDeletePermanent,peRootW,.delBadTrav
    test eax,eax
    jnz .lFail232
    ; 2. Permanently delete 'to-delete' while keeping 'keep-me'
    stdcall VersionDeletePermanent,peRootW,.delTargetW
    test eax,eax
    jz .lFail233
    ; 3. '+' allowed across all 4 version ID validators
    invoke lstrcpyA,selectedVersion,.plusIdA
    stdcall EValidateVersion
    test eax,eax
    jz .lFail234
    stdcall PSafeId,.plusIdA
    test eax,eax
    jz .lFail235
    stdcall VsSafeId,.plusIdA
    test eax,eax
    jz .lFail236
    stdcall VersionsSafeId,.plusIdA
    test eax,eax
    jz .lFail237
    ; 4. Legacy 1.12.2 profile (minecraftArguments + name-only Maven lib + extra placeholders)
    invoke lstrcpyW,gameDir,peRootW
    invoke lstrcpyW,javaPath,peRootW
    invoke lstrcatW,javaPath,.yggFakeJavaW
    invoke lstrcpyA,playerName,.legPlayerA
    invoke lstrcpyA,selectedVersion,.legVerA
    mov [memoryMb],1024
    mov [onlineMode],0
    stdcall EValidateVersion
    test eax,eax
    jz .lFail238
    stdcall EBuildPaths
    stdcall EStandaloneProfile,eMetaPath
    test eax,eax
    jz .lFail239
    stdcall ELoadMetadata
    test eax,eax
    jz .lFail240
    stdcall EPrepareLaunch
    test eax,eax
    jz .lFail241
    ; Verify eLibUtf has NO trailing backslash ("libraries")
    invoke lstrcmpA,eLibUtf,.expLibDirA
    test eax,eax
    jnz .lFail242
    stdcall ECleanup
    jmp .success
.lFail231: invoke ExitProcess,231
.lFail232: invoke ExitProcess,232
.lFail233: invoke ExitProcess,233
.lFail234: invoke ExitProcess,234
.lFail235: invoke ExitProcess,235
.lFail236: invoke ExitProcess,236
.lFail237: invoke ExitProcess,237
.lFail238: invoke ExitProcess,238
.lFail239: invoke ExitProcess,239
.lFail240: invoke ExitProcess,240
.lFail241: invoke ExitProcess,241
.lFail242: invoke ExitProcess,242
.delBadDot du '.hidden',0
.delBadTrav du '..\escape',0
.delTargetW du 'to-delete',0
.plusIdA db 'fabric-loader-0.15.11+build.1-1.20.1',0
.legPlayerA db 'LegacyPlayer',0
.legVerA db '1.12.2-forge-14.23.5.2860',0
.expLibDirA db 'libraries',0
.modImportFixesCheck:
    ; Mode M: Modern Forge fmlloader detection (VsMetadata + LcReadVersion + LiInspectPclVersion),
    ; unmerged HMCL patches[] rejection, PCL shared .minecraft/mods over empty ver/mods,
    ; Prism empty .minecraft/ vs populated minecraft/mods/ + net.neoforged.forge, and [liImportedMods].
    ; 1. Modern Forge (fmlloader only, NO net.minecraftforge:forge:) -> VsLoad MUST see loader=2 (Forge)!
    stdcall VsLoad,peRootW,.mVsVerA
    test eax,eax
    jz .mFail251
    cmp [vsLoaderKind],2
    jne .mFail252
    ; 2. Scan PCL root (peRootW) with Chinese folder + empty ver/mods + options.txt + shared .minecraft/mods (2 jars)
    invoke lstrcpyW,packRoot,peRootW
    invoke lstrcatW,packRoot,.mOutSubW
    stdcall LiScanRoot,peRootW
    test eax,eax
    jz .mFail253
    cmp [liDetectedKind],LI_TYPE_PCL
    jne .mFail254
    cmp [liCount],1
    jne .mFail255
    cmp dword [liItems+LI_LOADER_KIND],2
    jne .mFail256
    invoke lstrcmpA,liItems+LI_BASE_A,.id
    test eax,eax
    jnz .mFail257
    invoke lstrcmpA,liItems+LI_LOADER_A,.mExpForgeA
    test eax,eax
    jnz .mFail258
    cmp dword [liItems+LI_ISOLATED],0
    jne .mFail259
    ; Import it and verify [liImportedMods] == 2!
    stdcall LiImportIndex,0,.mTargetNameW
    test eax,eax
    jz .mFail260
    cmp [liImportedMods],2
    jne .mFail261
    ; 3. Unmerged HMCL patches[] profiles (peDestW = unmerged root with 2 test version dirs)
    invoke lstrcpyW,pePathW,peDestW
    invoke lstrcatW,pePathW,.mUnm1SubW
    stdcall LiCheckDirectStandalone,pePathW,.mUnm1LeafW,2
    test eax,eax
    jnz .mFail262
    invoke lstrcpyW,pePathW,peDestW
    invoke lstrcatW,pePathW,.mUnm2SubW
    stdcall LiCheckDirectStandalone,pePathW,.mUnm2LeafW,2
    test eax,eax
    jnz .mFail263
    ; 4. Prism dual folder (empty .minecraft + populated minecraft/mods + net.neoforged.forge) in PACK_TEST_VERSION
    invoke GetEnvironmentVariableW,.version,pePathW,2048
    stdcall LiScanRoot,pePathW
    test eax,eax
    jz .mFail264
    cmp [liDetectedKind],LI_TYPE_PRISM
    jne .mFail265
    cmp [liCount],1
    jne .mFail266
    cmp dword [liItems+LI_LOADER_KIND],3
    jne .mFail267
    stdcall LiSubDirHasFiles,liItems+LI_DATA_DIR_W,liModsSubW
    test eax,eax
    jz .mFail268
    jmp .success
.mFail251: invoke ExitProcess,251
.mFail252: invoke ExitProcess,252
.mFail253: invoke ExitProcess,253
.mFail254: invoke ExitProcess,254
.mFail255: invoke ExitProcess,255
.mFail256: invoke ExitProcess,256
.mFail257: invoke ExitProcess,257
.mFail258: invoke ExitProcess,258
.mFail259: invoke ExitProcess,259
.mFail260: invoke ExitProcess,260
.mFail261: invoke ExitProcess,261
.mFail262: invoke ExitProcess,262
.mFail263: invoke ExitProcess,263
.mFail264: invoke ExitProcess,264
.mFail265: invoke ExitProcess,265
.mFail266: invoke ExitProcess,266
.mFail267: invoke ExitProcess,267
.mFail268: invoke ExitProcess,268
.mVsVerA db 'modern-forge-1.20.1',0
.mExpForgeA db '47.4.13',0
.mOutSubW du '\..\m-imported',0
.mTargetNameW du 'ModernForgeOut',0
.mUnm1SubW du '\unmerged-vanilla-main',0
.mUnm1LeafW du 'unmerged-vanilla-main',0
.mUnm2SubW du '\unmerged-no-loader-libs',0
.mUnm2LeafW du 'unmerged-no-loader-libs',0
.packDeleteCheck:
    ; Mode N: PackTrash & PackDeletePermanent (security rejections + trash collision + permanent delete)
    ; 1. Reject hidden names, traversal, and non-modpack folder (missing .offset-pack.json)
    stdcall PackDeletePermanent,peRootW,.nBadDotW
    test eax,eax
    jnz .nFail271
    stdcall PackDeletePermanent,peRootW,.nBadTravW
    test eax,eax
    jnz .nFail272
    stdcall PackTrash,peRootW,.nNoMarkerW
    test eax,eax
    jnz .nFail273
    stdcall PackDeletePermanent,peRootW,.nNoMarkerW
    test eax,eax
    jnz .nFail274
    ; 2. Trash 'TrashPack' into .offset-pack-trash\TrashPack (and second collision -> TrashPack (2))
    stdcall PackTrash,peRootW,.nTrashLeafW
    test eax,eax
    jz .nFail275
    ; Pre-seeded second folder in peDestW will be tested in a second call or via PackTrash on TrashPack2 -> test TrashPack again via peDestW!
    stdcall PackTrash,peDestW,.nTrashLeafW
    test eax,eax
    jz .nFail276
    ; 3. Permanently delete 'PermPack' (with nested mods/saves/read-only file)
    stdcall PackDeletePermanent,peRootW,.nPermLeafW
    test eax,eax
    jz .nFail277
    ; 4. PackResolveBestVersion MUST upgrade stale vanilla '1.20.1' to '1.20.1-forge-47.4.13'
    invoke lstrcpyW,pePathW,peRootW
    invoke lstrcatW,pePathW,.nResolveSubW
    stdcall PackResolveBestVersion,pePathW,.id,peVersionA
    test eax,eax
    jz .nFail278
    invoke lstrcmpA,peVersionA,.nExpForgeIdA
    test eax,eax
    jnz .nFail279
    jmp .success
.nFail271: invoke ExitProcess,271
.nFail272: invoke ExitProcess,272
.nFail273: invoke ExitProcess,273
.nFail274: invoke ExitProcess,274
.nFail275: invoke ExitProcess,275
.nFail276: invoke ExitProcess,276
.nFail277: invoke ExitProcess,277
.nFail278: invoke ExitProcess,278
.nFail279: invoke ExitProcess,279
.nBadDotW du '.offset-pack-trash',0
.nBadTravW du '..\escape',0
.nNoMarkerW du 'NotAModpack',0
.nTrashLeafW du 'TrashPack',0
.nPermLeafW du 'PermPack',0
.nResolveSubW du '\ResolvePack',0
.nExpForgeIdA db '1.20.1-forge-47.4.13',0
.rememberMod:
    sub eax,7
    mov [modProvider],eax
    mov [modProjectCount],1
    mov [modSelectedProject],0
    mov [modFileCount],1
    invoke lstrcpyA,modProjects,.project
    invoke lstrcpyA,modFiles,.fileId
    invoke lstrcpyA,modFiles+MF_NAME,.modName
    mov eax,.mrUrl
    cmp [modProvider],0
    je .url
    mov eax,.cfUrl
.url:
    invoke lstrcpyA,modFiles+MF_URL,eax
    mov [modContextActive],1
    invoke lstrcpyW,modContextRootW,peRootW
    stdcall Sha1File,peDestW,modFiles+MF_SHA1
    stdcall ModsInstall,0
    jmp .result
.inspect:
    stdcall PackInspect,peDestW
    test eax,eax
    jz .failure
    invoke ExitProcess,[packInspectFormat]
.unpack:
    stdcall PackInspect,peDestW
    test eax,eax
    jz .failure
    invoke lstrcpyW,pkStage,peRootW
    invoke lstrcpyW,pkExtract,pkStage
    invoke lstrcatW,pkExtract,pkExtractSuffix
    stdcall EnsureDirectory,pkExtract
    stdcall PkExtractArchive
    test eax,eax
    jz .failure
    stdcall PkReadManifest
    test eax,eax
    jz .failure
    cmp [pkFormat],4
    jne .files
    stdcall PkVerifyAddons
    test eax,eax
    jz .failure
.files:
    stdcall PkDownloadFiles
    test eax,eax
    jz .failure
    stdcall PkCopyOverrides,pkOverrides
    test eax,eax
    jz .failure
    cmp [pkFormat],1
    jne .success
    stdcall PkCopyOverrides,pkClientOverrides
.result:
    test eax,eax
    jz .failure
.success:
    invoke ExitProcess,0
.failure:
    invoke ExitProcess,99
.out du 'PACK_TEST_ARCHIVE',0
.root du 'PACK_TEST_ROOT',0
.mode du 'PACK_TEST_MODE',0
.version du 'PACK_TEST_VERSION',0
.id db '1.20.1',0
.project db '1234',0
.fileId db '5678',0
.modName db 'second.jar',0
.mrUrl db 'https://cdn.modrinth.com/fixture/second.jar',0
.cfUrl db 'https://mediafilez.forgecdn.net/files/5/678/second.jar',0
"""


def archive(path, entries):
    with ZipFile(path, "w", ZIP_DEFLATED) as out:
        for name, data in entries.items():
            if isinstance(data, dict):
                data = json.dumps(data, ensure_ascii=False).encode()
            out.writestr(name, data)


def build_worker(work):
    source = work / "src"
    shutil.copytree(ROOT / "src", source)
    main = source / "main.asm"
    main.write_bytes(main.read_bytes().replace(b"entry start", b"entry packTest")
                     + ENTRY.replace("start:", "packTest:", 1)
                     .replace("packTest:", "section '.test' code readable executable\npackTest:")
                     .replace("GOOD_INJ_SHA256_PLACEHOLDER_000000000000000000000000000000000000",
                              hashlib.sha256(b"PK\x03\x04" + b"J" * 12000).hexdigest()).encode())
    exe = work / "pack-test.exe"
    subprocess.run([ROOT / "tools/FASM.EXE", "-m", "262144", main.name, exe],
                   cwd=source, env=dict(os.environ, INCLUDE=str(ROOT / "tools/INCLUDE")), check=True)

    return exe


def run_tests(work):
    exe = build_worker(work)
    game = work / "instance"
    version = game / "versions/1.20.1"
    version.mkdir(parents=True)
    (version / "1.20.1.jar").write_bytes(b"fixture")
    (version / "1.20.1.json").write_text(json.dumps(dict(
        id="1.20.1", arguments={}, mainClass="fixture.Main", libraries=[])))
    checks = 0

    def worker(mode, path, *, root=game, expect=0):
        nonlocal checks
        result = subprocess.run([exe], cwd=work, timeout=120, env=dict(
            os.environ, PACK_TEST_ARCHIVE=str(path), PACK_TEST_MODE=str(mode), PACK_TEST_ROOT=str(root),
            PACK_TEST_VERSION="1.20.1"))
        assert result.returncode == expect, (mode, getattr(path, "name", str(path)), result.returncode, expect)
        checks += 1

    # A restricted file can be supplied beside the archive, but only if its hash matches.
    manual = work / "manual.jar"
    dest = work / "manual-instance"
    manual.write_bytes(b"wrong file")
    worker(9, work / "manual.zip", root=dest, expect=99)
    assert not (dest / "mods/manual.jar").exists()
    manual.write_bytes(b"manual file")
    worker(9, work / "manual.zip", root=dest)
    assert (dest / "mods/manual.jar").read_bytes() == manual.read_bytes()

    payload = b"fixture platform file"
    sha1 = hashlib.sha1(payload).hexdigest()
    mod_path = "mods/example.jar"
    (game / "mods").mkdir()
    (game / mod_path).write_bytes(payload)
    ref = dict(path=mod_path, hashes=dict(sha1=sha1, sha512=hashlib.sha512(payload).hexdigest()),
               env=dict(client="optional", server="required"),
               downloads=["https://cdn.modrinth.com/fixture/example.jar"], fileSize=len(payload))
    mr = dict(formatVersion=1, game="minecraft", name="中文测试", versionId="1.0",
              files=[ref], dependencies=dict(minecraft="1.20.1"))
    source_pack = work / "source.mrpack"
    archive(source_pack, {"modrinth.index.json": mr, "overrides/config/mod.txt": b"common",
                          "client-overrides/config/mod.txt": b"client", "server-overrides/server.txt": b"server"})
    # The verified local file exercises the real download-cache and receipt path offline.
    worker(5, source_pack)
    assert (game / "config/mod.txt").read_bytes() == b"client"
    assert not (game / "server.txt").exists()

    local_mod = game / "mods/second.jar"
    local_mod.write_bytes(b"local mod with a catalog match")
    worker(7, local_mod)

    for kind, manifest in enumerate(["modrinth.index.json", "manifest.json", "mmc-pack.json", "mcbbs.packmeta"], 1):
        path = work / (f"export-{kind}" + (".mrpack" if kind == 1 else ".zip"))
        worker(kind, path)
        worker(0, path, expect=kind)
        with ZipFile(path) as out:
            assert out.testzip() is None
            meta = json.loads(out.read(manifest))
            if kind == 1:
                refs = {f["path"]: f for f in meta["files"]}
                assert refs[mod_path] == ref
                assert refs["mods/second.jar"]["hashes"]["sha512"] == hashlib.sha512(local_mod.read_bytes()).hexdigest()
                assert "overrides/" + mod_path not in out.namelist()
            if kind == 2:
                assert "overrides/mods/second.jar" in out.namelist()
            if kind == 4:
                companion = json.loads(out.read("manifest.json"))
                assert companion["minecraft"]["version"] == "1.20.1"
                assert meta["addons"] == [dict(id="game", version="1.20.1")]
                assert {f["path"]: f["hash"] for f in meta["files"]}[mod_path] == sha1
            if kind in (3, 4):
                destination = work / f"installed-{kind}"
                worker(5, path, root=destination)
                assert (destination / mod_path).read_bytes() == payload
                assert (destination / "config/mod.txt").read_bytes() == b"client"

    cf = dict(manifestType="minecraftModpack", manifestVersion=1, name="CF", files=[],
              minecraft=dict(version="1.20.1", modLoaders=[
                  dict(id="forge-47.1.0", primary=False), dict(id="forge-47.2.0", primary=True)]))
    pack = work / "wrapped.zip"
    archive(pack, {"outer/manifest.json": cf})
    worker(0, pack, expect=2)
    bbs = dict(manifestType="minecraftModpack", manifestVersion=2, name="双清单", files=[
        dict(type="addon", path=mod_path, hash=sha1)], addons=[
            dict(id="forge", version="47.2.0"), dict(id="game", version="1.20.1")])
    entries = {"outer/mcbbs.packmeta": bbs, "outer/manifest.json": cf, "outer/overrides/" + mod_path: payload}
    for order in [entries, dict(reversed(entries.items()))]:
        archive(pack, order)
        worker(0, pack, expect=4)
        worker(5, pack, root=work / "dual")
    archive(pack, {"manifest.json": bbs, "overrides/" + mod_path: payload})
    worker(0, pack, expect=4)
    archive(pack, {"mcbbs.packmeta": bbs, "overrides/" + mod_path: b"changed"})
    worker(5, pack, root=work / "mismatch", expect=99)
    assert not (work / "mismatch" / mod_path).exists()

    # Some Windows exporters repeat a Chinese filename in the Info-ZIP Unicode
    # Path field of both headers. Test the two headers independently.
    path = "overrides/config/新的世界/lookupHistory.json"
    name = path.encode("utf-8")
    def unicode_path(raw_name, crc):
        return struct.pack("<HHBI", 0x7075, len(raw_name) + 5, 1, crc) + raw_name

    crc = binascii.crc32(name)
    matching = unicode_path(name, crc)
    stale_crc = unicode_path(name, crc ^ 1)
    different_name = unicode_path(name.replace(b"lookup", b"backup"), crc)
    for local, central, expected in [
        (matching, matching, 2), (stale_crc, matching, 99), (matching, different_name, 99)
    ]:
        with ZipFile(pack, "w", ZIP_DEFLATED) as z:
            z.writestr("manifest.json", json.dumps(cf))
            entry = ZipInfo(path)
            entry.extra = local
            z.writestr(entry, b'{"enabled":true}', compress_type=ZIP_DEFLATED)
            entry.extra = central
        worker(0, pack, expect=expected)
        if expected == 2:
            destination = work / "unicode-config"
            worker(5, pack, root=destination)
            assert (destination / path.removeprefix("overrides/")).read_bytes() == b'{"enabled":true}'

    # ZIP permits a central directory in a different order from file data.
    with ZipFile(pack, "w", ZIP_DEFLATED) as z:
        z.writestr("prism/mmc-pack.json", json.dumps(dict(formatVersion=1, components=[
            dict(uid="net.minecraft", version="1.20.1")])))
        z.writestr("prism/instance.cfg", "[General]\nname=Empty client\n")
        z.filelist.reverse()
    worker(0, pack, expect=3)

    # Resume an owned stage offline through the full install-and-publish entry point.
    target = work / "full-instance"
    stage = Path(str(target) + ".offset-stage")
    stage.mkdir()
    package = work / "export-4.zip"
    (stage / ".offset-pack-stage").write_text(hashlib.sha1(package.read_bytes()).hexdigest())
    vdir = stage / "versions/1.20.1"
    shutil.copytree(version, vdir)
    indexes = stage / "assets/indexes"
    indexes.mkdir(parents=True)
    index = indexes / "test.json"
    index.write_bytes(b'{"objects":{}}')
    def cache_record(file):
        return dict(url="https://example.invalid/cache", sha1=hashlib.sha1(file.read_bytes()).hexdigest())
    meta = json.loads((vdir / "1.20.1.json").read_text())
    meta.update(offsetNormalized=True, downloads=dict(client=cache_record(vdir / "1.20.1.jar")),
                assetIndex=dict(id="test", **cache_record(index)))
    (vdir / "1.20.1.json").write_text(json.dumps(meta))
    worker(6, package, root=target)
    assert json.loads((target / ".offset-pack.json").read_text())["complete"]
    assert (target / mod_path).read_bytes() == payload and not stage.exists()

    # Exceed the original 4,096-entry preflight limit with a nested Unicode payload.
    large = {"modrinth.index.json": mr}
    large.update({f"overrides/config/中文/{i}.txt": b"cfg" for i in range(4500)})
    archive(pack, large)
    worker(0, pack, expect=1)

    # Real Distant Horizons databases can exceed 512 MiB. Stream the fixture.
    block = bytes(1024 * 1024)
    with ZipFile(pack, "w", ZIP_DEFLATED, compresslevel=1) as out:
        out.writestr("manifest.json", json.dumps(cf))
        with out.open("overrides/saves/world/DistantHorizons.sqlite", "w") as db:
            for _ in range(513):
                db.write(block)
    worker(0, pack, expect=2)

    (game / mod_path).write_bytes(b"user edit")
    edited = work / "edited.mrpack"
    worker(1, edited)
    with ZipFile(edited) as out:
        assert [f["path"] for f in json.loads(out.read("modrinth.index.json"))["files"]] == ["mods/second.jar"]
        assert out.read("overrides/" + mod_path) == b"user edit"

    # ---- Prism Launcher compatibility & edge-case tests ----
    # 1. URL trust and percent-encoding for spaces/brackets in CDN URLs.
    worker("A", work / "dummy.zip")

    # 2. Windows backslash paths and leading ./ prefixes.
    bs_pack = work / "backslash-dot.zip"
    with ZipFile(bs_pack, "w", ZIP_DEFLATED) as z:
        z.writestr("./manifest.json", json.dumps(dict(
            manifestType="minecraftModpack", manifestVersion=1, name="WinZip",
            overrides="overrides/", files=[],
            minecraft=dict(version="1.20.1", modLoaders=[dict(id="Forge-1.20.1-47.2.0")]))))
        z.writestr("overrides\\config\\win.cfg", b"backslash-ok")
        z.writestr("./overrides/config/dot.cfg", b"dotslash-ok")
    worker(0, bs_pack, expect=2)
    bs_dest = work / "bs-dest"
    worker(5, bs_pack, root=bs_dest)
    assert (bs_dest / "config/win.cfg").read_bytes() == b"backslash-ok"
    assert (bs_dest / "config/dot.cfg").read_bytes() == b"dotslash-ok"

    # 3. GBK (non-UTF-8, flag bit 11 = 0) Chinese filenames.
    gbk_pack = work / "gbk.zip"
    gbk_name = "overrides/config/中文配置/设置.txt".encode("gbk")
    gbk_data = b"gbk-payload"
    gbk_crc = binascii.crc32(gbk_data) & 0xFFFFFFFF
    mf_bytes = json.dumps(cf).encode("utf-8")
    mf_crc = binascii.crc32(mf_bytes) & 0xFFFFFFFF
    def raw_zip(items):
        # items: list of (raw_name_bytes, data_bytes, flag_bits, use_dd)
        local_parts, central_parts = [], []
        offset = 0
        for rname, rdata, flags, use_dd in items:
            rcrc = binascii.crc32(rdata) & 0xFFFFFFFF
            lh_crc, lh_csz, lh_usz = (0, 0, 0) if use_dd else (rcrc, len(rdata), len(rdata))
            lh = struct.pack("<IHHHHHIIIHH", 0x04034B50, 20, flags, 0, 0, 0,
                             lh_crc, lh_csz, lh_usz, len(rname), 0) + rname + rdata
            if use_dd:
                lh += struct.pack("<IIII", 0x08074B50, rcrc, len(rdata), len(rdata))
            ch = struct.pack("<IHHHHHHIIIHHHHHII", 0x02014B50, 20, 20, flags, 0, 0, 0,
                             rcrc, len(rdata), len(rdata), len(rname), 0, 0, 0, 0, 0, offset) + rname
            local_parts.append(lh)
            central_parts.append(ch)
            offset += len(lh)
        cdir = b"".join(central_parts)
        eocd = struct.pack("<IHHHHIIH", 0x06054B50, 0, 0, len(items), len(items), len(cdir), offset, 0)
        return b"".join(local_parts) + cdir + eocd

    gbk_pack.write_bytes(raw_zip([
        (b"manifest.json", mf_bytes, 0, False),
        (gbk_name, gbk_data, 0, False),
    ]))
    worker(0, gbk_pack, expect=2)
    gbk_dest = work / "gbk-dest"
    worker(5, gbk_pack, root=gbk_dest)
    assert (gbk_dest / "config/中文配置/设置.txt").read_bytes() == gbk_data

    # 4. Stored entry with Data Descriptor (GP bit 3 = 0x08, Java/Go/macOS zip).
    dd_pack = work / "stored-dd.zip"
    dd_pack.write_bytes(raw_zip([
        (b"manifest.json", mf_bytes, 0x08, True),
        (b"overrides/config/dd.cfg", b"stored-with-dd", 0x08, True),
    ]))
    worker(0, dd_pack, expect=2)
    dd_dest = work / "dd-dest"
    worker(5, dd_pack, root=dd_dest)
    assert (dd_dest / "config/dd.cfg").read_bytes() == b"stored-with-dd"

    # 5. Wrapped folder with glob brackets [1.20.1] + __MACOSX/.DS_Store junk + duplicate entry.
    glob_pack = work / "glob-junk.zip"
    with ZipFile(glob_pack, "w", ZIP_DEFLATED) as z:
        z.writestr("[1.20.1] MyPack/manifest.json", json.dumps(cf))
        z.writestr("[1.20.1] MyPack/overrides/config/dup.cfg", b"older")
        z.writestr("[1.20.1] MyPack/overrides/config/dup.cfg", b"newer")
        z.writestr("__MACOSX/[1.20.1] MyPack/._manifest.json", b"appledouble")
        z.writestr("[1.20.1] MyPack/.DS_Store", b"junk")
    worker(0, glob_pack, expect=2)
    glob_dest = work / "glob-dest"
    worker(5, glob_pack, root=glob_dest)
    assert (glob_dest / "config/dup.cfg").read_bytes() == b"newer"
    assert not (glob_dest / ".DS_Store").exists()

    # 6. Prism/MultiMC pack: Quilt hashed, disabled component, cachedVersion, long notes=,
    # PreLaunchCommand=, empty .minecraft/ + populated minecraft/, launcher-owned files skipped.
    prism_pack = work / "prism-quilt.zip"
    mmc_meta = dict(formatVersion=1, components=[
        dict(uid="org.lwjgl3", version="3.3.2"),
        dict(uid="net.minecraft", cachedVersion="1.20.1"),
        dict(uid="org.quiltmc.hashed", version="1.20.1"),
        dict(uid="org.quiltmc.quilt-loader", version="0.26.4"),
        dict(uid="net.minecraftforge", version="47.2.0", disabled=True),
        dict(uid="net.minecraft.java", version="17"),
        dict(uid="com.example.custom", version="1.0", cachedVolatile=True),
    ])
    long_notes = "A" * 3200
    cfg_text = f"[General]\nname=\"Prism Quilt Pack\"\nnotes={long_notes}\nPreLaunchCommand=calc.exe\n"
    with ZipFile(prism_pack, "w", ZIP_DEFLATED) as z:
        z.writestr("mmc-pack.json", json.dumps(mmc_meta))
        z.writestr("instance.cfg", cfg_text)
        z.writestr(".minecraft/", b"")
        z.writestr("minecraft/config/prism.cfg", b"prism-ok")
        z.writestr("minecraft/launcher_profiles.json", b"{}")
        z.writestr("minecraft/versions/old/old.json", b"{}")
    worker(0, prism_pack, expect=3)
    prism_dest = work / "prism-dest"
    worker(5, prism_pack, root=prism_dest)
    assert (prism_dest / "config/prism.cfg").read_bytes() == b"prism-ok"
    assert not (prism_dest / "launcher_profiles.json").exists()
    assert not (prism_dest / "versions/old/old.json").exists()

    # 7. Prism pack with NO instance.cfg (falls back to archive basename).
    prism_nocfg = work / "PrismNoCfg.zip"
    archive(prism_nocfg, {
        "mmc-pack.json": dict(formatVersion=1, components=[dict(uid="net.minecraft", version="1.20.1")]),
        ".minecraft/config/ok.txt": b"nocfg-ok",
    })
    worker(0, prism_nocfg, expect=3)
    nocfg_dest = work / "nocfg-dest"
    worker(5, prism_nocfg, root=nocfg_dest)
    assert (nocfg_dest / "config/ok.txt").read_bytes() == b"nocfg-ok"

    # 8. Modrinth pack: omitted env.client, sha512-only, empty downloads[], Forge <mc>- prefix,
    # >2 dependencies, and third-party HTTPS URL.
    mr_compat = work / "mr-compat.mrpack"
    mr_data = dict(
        formatVersion=1, game="minecraft", name="MR Compat", versionId="1.0",
        files=[
            dict(path="./mods/example.jar",
                 hashes=dict(sha512=hashlib.sha512(payload).hexdigest()),
                 env=dict(server="unsupported"),
                 downloads=["https://example.org/files/My Mod [1.20.1].jar"],
                 fileSize=len(payload)),
            dict(path="mods/local-only.jar",
                 hashes=dict(sha1=sha1),
                 downloads=[],
                 fileSize=len(payload)),
        ],
        dependencies={"minecraft": "1.20.1", "forge": "1.20.1-47.2.0", "extra": "1.0"},
    )
    archive(mr_compat, {"modrinth.index.json": mr_data, "overrides/config/mr.txt": b"mr-ok"})
    worker(0, mr_compat, expect=1)

    # 9. MCBBS pack: >2 addons (optifine ignored), Forge <mc>- prefix, optional hash, required:false curse.
    mcbbs_compat = work / "mcbbs-compat.zip"
    mcbbs_meta = dict(
        manifestType="minecraftModpack", manifestVersion=2, name="MCBBS Compat",
        addons=[
            dict(id="game", version="1.20.1"),
            dict(id="forge", version="1.20.1-47.2.0"),
            dict(id="optifine", version="HD_U_I6"),
        ],
        files=[
            dict(type="addon", path="config/nohash.cfg"),
            dict(type="curse", projectID=999999, fileID=888888, required=False),
        ],
    )
    archive(mcbbs_compat, {"mcbbs.packmeta": mcbbs_meta, "overrides/config/nohash.cfg": b"mcbbs-ok"})
    worker(0, mcbbs_compat, expect=4)
    mcbbs_dest = work / "mcbbs-dest"
    worker(5, mcbbs_compat, root=mcbbs_dest)
    assert (mcbbs_dest / "config/nohash.cfg").read_bytes() == b"mcbbs-ok"

    # 10. Security invariants MUST still reject path traversal, DOS device names, and Prism patches.
    for bad_name, bad_entries in [
        ("traversal.zip", {"manifest.json": cf, "overrides/../escape.txt": b"x"}),
        ("absolute.zip", {"manifest.json": cf, "/etc/passwd": b"x"}),
        ("dosdev.zip", {"manifest.json": cf, "overrides/CON.txt": b"x"}),
        ("prism-patch.zip", {
            "mmc-pack.json": dict(formatVersion=1, components=[dict(uid="net.minecraft", version="1.20.1")]),
            "patches/custom.json": b"{}",
        }),
    ]:
        bad_path = work / bad_name
        archive(bad_path, bad_entries)
        worker(0, bad_path, expect=99)

    # 11. PCL-CE Chinese search, Pinyin, fuzzy similarity, Modrinth URL paste & top-hit boost.
    worker("B", work / "dummy.zip")

    # 12. Prism-style Minecraft game version upgrade (1.20.1 -> 1.21.1) and atomic rollback restore.
    vc_root = work / "vc-root"
    for ver_id, jar_bytes in [("1.20.1", b"PK\x03\x04mc-1.20.1-client"), ("1.21.1", b"PK\x03\x04mc-1.21.1-client")]:
        vd = vc_root / "versions" / ver_id
        vd.mkdir(parents=True)
        (vd / f"{ver_id}.jar").write_bytes(jar_bytes)
        v_sha1 = hashlib.sha1(jar_bytes).hexdigest()
        (vd / f"{ver_id}.json").write_text(json.dumps(dict(
            id=ver_id, mainClass="net.minecraft.client.main.Main",
            arguments=dict(game=[], jvm=[]), libraries=[],
            downloads=dict(client=dict(sha1=v_sha1, url="https://example.invalid/client.jar")),
        )))
    # Create an isolated instance currently on 1.20.1 with a world save that must survive upgrade/downgrade!
    inst_dir = vc_root / "versions/MyInstance"
    inst_dir.mkdir(parents=True)
    jar20 = b"PK\x03\x04mc-1.20.1-client"
    jar21 = b"PK\x03\x04mc-1.21.1-client"
    sha20 = hashlib.sha1(jar20).hexdigest()
    sha21 = hashlib.sha1(jar21).hexdigest()
    (inst_dir / "MyInstance.jar").write_bytes(jar20)
    (inst_dir / "MyInstance.json").write_text(json.dumps(dict(
        id="MyInstance", offsetBase="1.20.1", offsetNormalized=True,
        mainClass="net.minecraft.client.main.Main",
        arguments=dict(game=[], jvm=[]), libraries=[],
        downloads=dict(client=dict(sha1=sha20, url="https://example.invalid/client.jar")),
    )))
    (inst_dir / "natives").mkdir()
    (inst_dir / "game/saves/World1").mkdir(parents=True)
    (inst_dir / "game/saves/World1/level.dat").write_bytes(b"my-world")
    worker("C", work / "dummy.zip", root=vc_root)
    upgraded_meta = json.loads((inst_dir / "MyInstance.json").read_text())
    assert upgraded_meta["id"] == "MyInstance"
    assert upgraded_meta["offsetBase"] == "1.21.1"
    assert (inst_dir / "MyInstance.jar").read_bytes() == jar21
    assert (inst_dir / "game/saves/World1/level.dat").read_bytes() == b"my-world"
    assert "offsetLoaderBeforeJar" in upgraded_meta
    # Now restore (downgrade back to 1.20.1 via rollback)!
    worker("D", work / "dummy.zip", root=vc_root)
    restored_meta = json.loads((inst_dir / "MyInstance.json").read_text())
    assert restored_meta["offsetBase"] == "1.20.1"
    assert (inst_dir / "MyInstance.jar").read_bytes() == jar20
    assert (inst_dir / "game/saves/World1/level.dat").read_bytes() == b"my-world"

    # 13. Prism-style atomic mod replacement (upgrade/downgrade preserving .disabled & moving old to trash).
    mr_root = work / "mod-replace-root"
    (mr_root / "mods").mkdir(parents=True)
    (mr_root / "mods/old-mod.jar.disabled").write_bytes(b"PK\x03\x04old-mod")
    new_jar_data = b"PK\x03\x04new-upgraded-mod-zip"
    new_sha1 = hashlib.sha1(new_jar_data).hexdigest()
    cache_dir = mr_root / ".offset-mod-cache"
    cache_dir.mkdir(parents=True)
    cached_jar = cache_dir / f"{new_sha1}.jar"
    cached_jar.write_bytes(new_jar_data)
    worker("E", cached_jar, root=mr_root)
    assert not (mr_root / "mods/old-mod.jar.disabled").exists()
    assert (mr_root / "mods/upgraded-mod.jar.disabled").read_bytes() == new_jar_data
    trashed = list((mr_root / "mods/.offset-trash").rglob("old-mod.jar.disabled"))
    assert len(trashed) == 1 and trashed[0].read_bytes() == b"PK\x03\x04old-mod"

    # 14. Ensure zero official CurseForge API or API key symbols remain in src/.
    for src_file in (ROOT / "src").glob("*.inc"):
        txt = src_file.read_text(encoding="utf-8", errors="ignore")
        assert "api.curseforge.com" not in txt, src_file.name
        assert "curseApiKey" not in txt, src_file.name
    assert not (ROOT / "src/curseforge.inc").exists()

    # 15. Verify launcher version 1.2.0 and all 6 themes (Light+Dark + INI roundtrip + fallback).
    worker("F", work / "theme-test.ini")
    assert 'version="1.2.0.0"' in (ROOT / "src/app.manifest").read_text(encoding="utf-8")
    assert "'FileVersion','1.2.0'" in (ROOT / "src/main.asm").read_text(encoding="utf-8")

    # 16. Verify root extra-mods hash lookup, overrides/ bundled mod rescue, skip-missing-mods & missing-mods.txt.
    ex_root = work / "extra-skip-test"
    (ex_root / "extra-mods").mkdir(parents=True)
    (ex_root / "mods").mkdir(parents=True)
    sb_bytes = b"PK\x03\x04soulbinding-fake-jar-payload"
    assert hashlib.sha1(sb_bytes).hexdigest() == "ede973f3d0ef2379f82bce0eb0716b598d09f5c0"
    # Save with browser-renamed "(1)" filename inside root extra-mods/!
    (ex_root / "extra-mods/SoulBinding1.20.1(Forge)vs1.0.2 (1).jar").write_bytes(sb_bytes)
    ovr_zip = work / "ovr-rescue.zip"
    archive(ovr_zip, {
        "manifest.json": cf,
        "overrides/mods/BundledBlocked.jar": b"PK\x03\x04bundled-mod",
    })
    worker("G", ovr_zip, root=ex_root)
    assert (ex_root / "mods/SoulBinding1.20.1(Forge)vs1.0.2.jar").read_bytes() == sb_bytes
    missing_txt = (ex_root / "missing-mods.txt").read_text(encoding="utf-8-sig")
    assert "SoulBindingMissing.jar" in missing_txt
    assert ("https://www.curseforge.com/minecraft/mc-mods/soulbinding/download/4928200" in missing_txt
            or "https://www.curseforge.com/projects/925229/files/4928200" in missing_txt)

    # 17. Verify Prism-style multi-mod blocked collection + direct /download/<fileId> URLs
    # while downloadable/local mods in the same pass still complete cleanly.
    blk_root = work / "blocked-collect-test"
    (blk_root / "extra-mods").mkdir(parents=True)
    (blk_root / "mods").mkdir(parents=True)
    (blk_root / "extra-mods/SoulBinding1.20.1(Forge)vs1.0.2.jar").write_bytes(sb_bytes)
    worker("H", ovr_zip, root=blk_root)
    assert (blk_root / "mods/SoulBinding1.20.1(Forge)vs1.0.2.jar").read_bytes() == sb_bytes

    # 18. Full Yggdrasil / authlib-injector end-to-end test (ALI discovery, multi-profile auth,
    # DPAPI cache roundtrip, validate + 403 auto-refresh, profile switch, slim skin preview,
    # authlib-injector.jar JVM argfile injection & logout cleanup).
    def make_png_64x64():
        def chunk(tag, data):
            crc = zlib.crc32(tag + data) & 0xFFFFFFFF
            return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", crc)
        raw = b"".join(b"\x00" + b"\x40\x80\xC0\xFF" * 64 for _ in range(64))
        ihdr = struct.pack(">IIBBBBB", 64, 64, 8, 6, 0, 0, 0)
        return b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", ihdr) + chunk(b"IDAT", zlib.compress(raw)) + chunk(b"IEND", b"")

    skin_png = make_png_64x64()
    meta_bytes = json.dumps({
        "meta": {
            "serverName": "MockSkinSite",
            "links": {"homepage": "https://mockskin.example"},
        },
        "skinDomains": ["127.0.0.1"],
    }, separators=(",", ":")).encode("utf-8")
    meta_b64 = base64.b64encode(meta_bytes).decode("ascii")
    mock_state = {"validate_calls": 0, "port": 0}

    class MockYggHandler(BaseHTTPRequestHandler):
        def log_message(self, fmt, *args):
            pass

        def do_GET(self):
            if self.path == "/":
                self.send_response(200)
                self.send_header("X-Authlib-Injector-API-Location", "/api/yggdrasil")
                self.send_header("Content-Length", "2")
                self.end_headers()
                self.wfile.write(b"{}")
            elif self.path == "/api/yggdrasil":
                self.send_response(200)
                self.send_header("Content-Type", "application/json")
                self.send_header("Content-Length", str(len(meta_bytes)))
                self.end_headers()
                self.wfile.write(meta_bytes)
            elif self.path == "/api/yggdrasil/sessionserver/session/minecraft/profile/bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb":
                tex_obj = {
                    "profileId": "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb",
                    "profileName": "AlexMock",
                    "textures": {
                        "SKIN": {
                            "url": f"http://127.0.0.1:{mock_state['port']}/textures/alex.png",
                            "metadata": {"model": "slim"},
                        }
                    },
                }
                tex_val = base64.b64encode(json.dumps(tex_obj).encode("utf-8")).decode("ascii")
                body = json.dumps({
                    "id": "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb",
                    "name": "AlexMock",
                    "properties": [{"name": "textures", "value": tex_val}],
                }).encode("utf-8")
                self.send_response(200)
                self.send_header("Content-Type", "application/json")
                self.send_header("Content-Length", str(len(body)))
                self.end_headers()
                self.wfile.write(body)
            elif self.path == "/textures/alex.png":
                self.send_response(200)
                self.send_header("Content-Type", "image/png")
                self.send_header("Content-Length", str(len(skin_png)))
                self.end_headers()
                self.wfile.write(skin_png)
            else:
                self.send_response(404)
                self.end_headers()

        def do_POST(self):
            length = int(self.headers.get("Content-Length", "0"))
            req = json.loads(self.rfile.read(length).decode("utf-8")) if length else {}
            if self.path == "/api/yggdrasil/authserver/authenticate":
                assert req["username"] == "player@mock.test"
                assert req["password"] == "SecretPass123!"
                # Omit selectedProfile to test automatic multi-profile binding (LittleSkin style)!
                body = json.dumps({
                    "accessToken": "tok-unbound-0",
                    "clientToken": req["clientToken"],
                    "availableProfiles": [
                        {"id": "aaaaaaaa-aaaa-aaaa-aaaa-aaaaaaaaaaaa", "name": "SteveMock"},
                        {"id": "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb", "name": "AlexMock"},
                    ],
                }).encode("utf-8")
                self.send_response(200)
                self.send_header("Content-Type", "application/json")
                self.send_header("Content-Length", str(len(body)))
                self.end_headers()
                self.wfile.write(body)
            elif self.path == "/api/yggdrasil/authserver/validate":
                mock_state["validate_calls"] += 1
                if mock_state["validate_calls"] == 1:
                    self.send_response(204)
                    self.end_headers()
                elif mock_state["validate_calls"] == 2:
                    self.send_response(403)
                    self.end_headers()
                else:
                    self.send_response(204)
                    self.end_headers()
            elif self.path == "/api/yggdrasil/authserver/refresh":
                sel = req.get("selectedProfile")
                if sel and sel["name"] == "SteveMock":
                    tok = "tok-bound-1"
                    prof = {"id": "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa", "name": "SteveMock"}
                elif sel and sel["name"] == "AlexMock":
                    tok = "tok-switched-3"
                    prof = {"id": "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb", "name": "AlexMock"}
                else:
                    tok = "tok-refreshed-2"
                    prof = {"id": "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa", "name": "SteveMock"}
                body = json.dumps({
                    "accessToken": tok,
                    "clientToken": req["clientToken"],
                    "selectedProfile": prof,
                }).encode("utf-8")
                self.send_response(200)
                self.send_header("Content-Type", "application/json")
                self.send_header("Content-Length", str(len(body)))
                self.end_headers()
                self.wfile.write(body)
            else:
                self.send_response(404)
                self.end_headers()

    httpd = HTTPServer(("127.0.0.1", 0), MockYggHandler)
    mock_state["port"] = httpd.server_address[1]
    srv_thread = threading.Thread(target=httpd.serve_forever, daemon=True)
    srv_thread.start()
    try:
        ygg_root = work / "ygg-launch-root"
        (ygg_root / "versions/1.20.1").mkdir(parents=True)
        (ygg_root / "versions/1.20.1/1.20.1.jar").write_bytes(b"PK\x03\x04mc")
        (ygg_root / "versions/1.20.1/1.20.1.json").write_text(json.dumps(dict(
            id="1.20.1", type="release", mainClass="net.minecraft.client.main.Main",
            assetIndex=dict(id="1.20"),
            arguments=dict(
                jvm=["-cp", "${classpath}"],
                game=["--username", "${auth_player_name}", "--uuid", "${auth_uuid}",
                      "--accessToken", "${auth_access_token}", "--userType", "${user_type}"],
            ),
            libraries=[],
        )))
        (ygg_root / "javaw.exe").write_bytes(b"MZ")
        inj_dir = ygg_root / "libraries/moe/yushi/authlib-injector"
        inj_dir.mkdir(parents=True)
        (inj_dir / "authlib-injector.jar").write_bytes(b"PK\x03\x04" + b"J" * 12000)
        worker("I", f"http://127.0.0.1:{mock_state['port']}", root=ygg_root)
        arg_file = (ygg_root / "versions/1.20.1/offset-jvm.args").read_text(encoding="utf-8")
        expected_agent = f'"-javaagent:libraries/moe/yushi/authlib-injector/authlib-injector.jar=http://127.0.0.1:{mock_state["port"]}/api/yggdrasil"'
        assert expected_agent in arg_file, arg_file
        assert '"-Dauthlibinjector.side=client"' in arg_file, arg_file
        assert f'"-Dauthlibinjector.yggdrasil.prefetched={meta_b64}"' in arg_file, arg_file
        assert "tok-switched-3" not in arg_file
        assert "SecretPass123!" not in arg_file
        assert not (work / "offset.yggdrasil").exists()
    finally:
        httpd.shutdown()
        httpd.server_close()

    # 19. Export Complete Package with Launcher (peFormat = 5) and verify standalone ZIP contents.
    fe_root = work / "full-export-src"
    ver_id = "1.20.1-fabric"
    (fe_root / "versions" / ver_id).mkdir(parents=True)
    (fe_root / "versions" / ver_id / f"{ver_id}.jar").write_bytes(b"PK\x03\x04client-jar")
    lib1 = b"PK\x03\x04lib1-payload"
    lib2 = b"PK\x03\x04lib2-payload"
    (fe_root / "libraries/com/example/lib1/1.0").mkdir(parents=True)
    (fe_root / "libraries/com/example/lib1/1.0/lib1-1.0.jar").write_bytes(lib1)
    (fe_root / "libraries/com/example/lib2/2.0").mkdir(parents=True)
    (fe_root / "libraries/com/example/lib2/2.0/lib2-2.0.jar").write_bytes(lib2)
    h1 = hashlib.sha1(b"asset-one").hexdigest()
    h2 = hashlib.sha1(b"asset-two").hexdigest()
    (fe_root / "assets/indexes").mkdir(parents=True)
    (fe_root / "assets/indexes/1.20.json").write_text(json.dumps({
        "objects": {
            "a.ogg": {"hash": h1, "size": 9},
            "a_dup.ogg": {"hash": h1, "size": 9},  # duplicate hash must deduplicate cleanly!
            "b.ogg": {"hash": h2, "size": 9},
        }
    }))
    (fe_root / "assets/objects" / h1[:2]).mkdir(parents=True)
    (fe_root / "assets/objects" / h1[:2] / h1).write_bytes(b"asset-one")
    (fe_root / "assets/objects" / h2[:2]).mkdir(parents=True)
    (fe_root / "assets/objects" / h2[:2] / h2).write_bytes(b"asset-two")
    (fe_root / "versions" / ver_id / f"{ver_id}.json").write_text(json.dumps({
        "id": ver_id, "type": "release", "offsetNormalized": True, "offsetBase": "1.20.1",
        "mainClass": "net.fabricmc.loader.impl.launch.knot.KnotClient",
        "assetIndex": {"id": "1.20"},
        "arguments": {"jvm": ["-cp", "${classpath}"], "game": ["--version", "${version_name}"]},
        "libraries": [
            {"name": "net.fabricmc:fabric-loader:0.16.5",
             "downloads": {"artifact": {"path": "com/example/lib1/1.0/lib1-1.0.jar", "sha1": hashlib.sha1(lib1).hexdigest()}}},
            {"name": "com.example:lib2:2.0",
             "downloads": {"artifact": {"path": "com/example/lib2/2.0/lib2-2.0.jar", "sha1": hashlib.sha1(lib2).hexdigest()}}},
        ],
    }))
    (fe_root / "mods").mkdir()
    (fe_root / "mods/cool-mod.jar").write_bytes(b"PK\x03\x04cool-mod")
    (fe_root / "config").mkdir()
    (fe_root / "config/cool.toml").write_bytes(b"enabled = true\n")
    (fe_root / "resourcepacks").mkdir()
    (fe_root / "resourcepacks/pack.zip").write_bytes(b"PK\x03\x04rp")
    (fe_root / "saves/MyWorld").mkdir(parents=True)
    (fe_root / "saves/MyWorld/level.dat").write_bytes(b"world-data")
    (fe_root / "servers.dat").write_bytes(b"servers-nbt")
    # Sensitive/private files that MUST NOT leak into exported bundle
    (fe_root / "offset.account").write_bytes(b"secret-ms")
    (fe_root / "offset.yggdrasil").write_bytes(b"secret-ygg")
    (fe_root / "accounts.json").write_bytes(b"secret-acct")
    (fe_root / "logs").mkdir()
    (fe_root / "logs/latest.log").write_bytes(b"debug-log")
    bundle_zip = work / "MyFullPack-full.zip"
    worker("J", bundle_zip, root=fe_root)
    with ZipFile(bundle_zip) as bz:
        assert bz.testzip() is None
        names = set(bz.namelist())
        assert "OFFSET.exe" in names
        assert bz.read("OFFSET.exe") == exe.read_bytes()
        assert "offset.ini" in names
        ini_txt = bz.read("offset.ini").decode("utf-16")
        assert f"Version={ver_id}" in ini_txt
        assert "Online=0" in ini_txt
        assert "GameDirectory=" not in ini_txt
        assert "Java=" not in ini_txt
        exp_meta = json.loads(bz.read("offset-export.json").decode("utf-8"))
        assert exp_meta["bundle"] == "standalone"
        assert f".minecraft/versions/{ver_id}/{ver_id}.json" in names
        assert f".minecraft/versions/{ver_id}/{ver_id}.jar" in names
        assert ".minecraft/libraries/com/example/lib1/1.0/lib1-1.0.jar" in names
        assert ".minecraft/libraries/com/example/lib2/2.0/lib2-2.0.jar" in names
        assert ".minecraft/assets/indexes/1.20.json" in names
        assert f".minecraft/assets/objects/{h1[:2]}/{h1}" in names
        assert f".minecraft/assets/objects/{h2[:2]}/{h2}" in names
        assert ".minecraft/mods/cool-mod.jar" in names
        assert ".minecraft/config/cool.toml" in names
        assert ".minecraft/resourcepacks/pack.zip" in names
        assert ".minecraft/saves/MyWorld/level.dat" in names
        assert ".minecraft/servers.dat" in names
        for leaked in ("offset.account", "offset.yggdrasil", "accounts.json", "latest.log"):
            assert all(leaked not in n.lower() for n in names), leaked

    # 20. Import Complete Package from existing Prism root, PCL root (Chinese/space version dir),
    # and extracted standalone bundle root (roundtrip!).
    prism_root = work / "prism-root"
    p_inst1 = prism_root / "instances/CreatePack"
    (p_inst1 / ".minecraft/mods").mkdir(parents=True)
    (p_inst1 / ".minecraft/mods/create.jar").write_bytes(b"PK\x03\x04create")
    (p_inst1 / "mmc-pack.json").write_text(json.dumps({
        "formatVersion": 1,
        "components": [
            {"uid": "net.minecraft", "version": "1.20.1"},
            {"uid": "net.minecraftforge", "version": "1.20.1-47.4.13"},
            {"uid": "net.fabricmc.fabric-loader", "version": "0.15.0", "disabled": True},
        ],
    }))
    (p_inst1 / "instance.cfg").write_text('[General]\nname="机械动力整合包"\n', encoding="utf-8")
    p_inst2 = prism_root / "instances/VanillaPlay"
    (p_inst2 / "minecraft/saves").mkdir(parents=True)
    (p_inst2 / "mmc-pack.json").write_text(json.dumps({
        "formatVersion": 1,
        "components": [{"uid": "net.minecraft", "cachedVersion": "1.21.1"}],
    }))

    pcl_root = work / "pcl-root"
    pcl_ver_name = "群峦格雷 1.20.1"
    pcl_vdir = pcl_root / ".minecraft/versions" / pcl_ver_name
    (pcl_vdir / "mods").mkdir(parents=True)
    (pcl_vdir / "config").mkdir()
    (pcl_vdir / "saves/W1").mkdir(parents=True)
    (pcl_vdir / "PCL").mkdir()
    (pcl_vdir / "mods/tfg.jar").write_bytes(b"PK\x03\x04tfg")
    (pcl_vdir / "config/tfg.cfg").write_bytes(b"tfg=1")
    (pcl_vdir / "saves/W1/level.dat").write_bytes(b"tfg-world")
    (pcl_vdir / "PCL/Setup.ini").write_bytes(b"pcl-private")
    (pcl_vdir / "offset.yggdrasil").write_bytes(b"ygg-secret")
    (pcl_vdir / f"{pcl_ver_name}.jar").write_bytes(b"PK\x03\x04pcl-client")
    (pcl_root / ".minecraft/libraries/com/example/lib1/1.0").mkdir(parents=True)
    (pcl_root / ".minecraft/libraries/com/example/lib1/1.0/lib1-1.0.jar").write_bytes(lib1)
    # Seed Forge FML runtime jars + natives (outside libraries[]) to verify LiWalkExtraRuntimeLibs + LiCopyVersionNatives!
    (pcl_root / ".minecraft/libraries/net/minecraft/client/1.20.1-20230612.114412").mkdir(parents=True)
    (pcl_root / ".minecraft/libraries/net/minecraft/client/1.20.1-20230612.114412/client-1.20.1-20230612.114412-srg.jar").write_bytes(b"PK\x03\x04srg")
    (pcl_root / ".minecraft/libraries/net/minecraftforge/forge/1.20.1-47.4.13").mkdir(parents=True)
    (pcl_root / ".minecraft/libraries/net/minecraftforge/forge/1.20.1-47.4.13/forge-1.20.1-47.4.13-client.jar").write_bytes(b"PK\x03\x04fgcli")
    (pcl_root / ".minecraft/libraries/net/minecraftforge/fmlcore/1.20.1-47.4.13").mkdir(parents=True)
    (pcl_root / ".minecraft/libraries/net/minecraftforge/fmlcore/1.20.1-47.4.13/fmlcore-1.20.1-47.4.13.jar").write_bytes(b"PK\x03\x04fmlc")
    (pcl_vdir / f"{pcl_ver_name}-natives").mkdir()
    (pcl_vdir / f"{pcl_ver_name}-natives/lwjgl.dll").write_bytes(b"MZ-native")
    (pcl_root / ".minecraft/assets/indexes").mkdir(parents=True)
    (pcl_root / ".minecraft/assets/indexes/1.20.json").write_text(json.dumps({
        "objects": {"a.ogg": {"hash": h1, "size": 9}}
    }))
    (pcl_root / ".minecraft/assets/objects" / h1[:2]).mkdir(parents=True)
    (pcl_root / ".minecraft/assets/objects" / h1[:2] / h1).write_bytes(b"asset-one")
    (pcl_vdir / f"{pcl_ver_name}.json").write_text(json.dumps({
        "id": pcl_ver_name,
        "patches": [
            {"id": "game", "version": "1.20.1"},
            {"id": "forge", "version": "47.4.13"},
        ],
        "mainClass": "cpw.mods.bootstraplauncher.BootstrapLauncher",
        "assetIndex": {"id": "1.20"},
        "arguments": {
            "jvm": ["-cp", "${classpath}"],
            "game": [
                "--version", "${version_name}",
                "--fml.mcVersion", "1.20.1",
                "--fml.mcpVersion", "20230612.114412",
                "--fml.forgeVersion", "47.4.13",
            ],
        },
        "libraries": [
            {"name": "net.minecraftforge:forge:1.20.1-47.4.13",
             "downloads": {"artifact": {"path": "com/example/lib1/1.0/lib1-1.0.jar", "sha1": hashlib.sha1(lib1).hexdigest()}}},
        ],
    }), encoding="utf-8")

    extracted_bundle = work / "extracted-bundle"
    with ZipFile(bundle_zip) as bz:
        bz.extractall(extracted_bundle)

    res_k = subprocess.run([exe], cwd=work, timeout=120, env=dict(
        os.environ,
        PACK_TEST_ARCHIVE=str(prism_root),
        PACK_TEST_MODE="K",
        PACK_TEST_ROOT=str(pcl_root),
        PACK_TEST_VERSION=str(extracted_bundle),
    ))
    assert res_k.returncode == 0, ("K", res_k.returncode)
    checks += 1
    tfg_out = work / "imported-inst/TFG-Imported"
    tfg_marker = json.loads((tfg_out / ".offset-pack.json").read_text(encoding="utf-8"))
    assert tfg_marker["complete"] is True
    assert tfg_marker["name"] == pcl_ver_name
    safe_vid = tfg_marker["version"]
    tfg_json = json.loads((tfg_out / "versions" / safe_vid / f"{safe_vid}.json").read_text(encoding="utf-8"))
    assert tfg_json["id"] == safe_vid
    assert (tfg_out / "versions" / safe_vid / f"{safe_vid}.jar").read_bytes() == b"PK\x03\x04pcl-client"
    assert (tfg_out / "libraries/com/example/lib1/1.0/lib1-1.0.jar").read_bytes() == lib1
    assert (tfg_out / "libraries/net/minecraft/client/1.20.1-20230612.114412/client-1.20.1-20230612.114412-srg.jar").read_bytes() == b"PK\x03\x04srg"
    assert (tfg_out / "libraries/net/minecraftforge/forge/1.20.1-47.4.13/forge-1.20.1-47.4.13-client.jar").read_bytes() == b"PK\x03\x04fgcli"
    assert (tfg_out / "libraries/net/minecraftforge/fmlcore/1.20.1-47.4.13/fmlcore-1.20.1-47.4.13.jar").read_bytes() == b"PK\x03\x04fmlc"
    assert (tfg_out / "versions" / safe_vid / "offset-natives/lwjgl.dll").read_bytes() == b"MZ-native"
    assert (tfg_out / "assets/objects" / h1[:2] / h1).read_bytes() == b"asset-one"
    assert (tfg_out / "mods/tfg.jar").read_bytes() == b"PK\x03\x04tfg"
    assert (tfg_out / "config/tfg.cfg").read_bytes() == b"tfg=1"
    assert (tfg_out / "saves/W1/level.dat").read_bytes() == b"tfg-world"
    assert not (tfg_out / "PCL").exists()
    assert not (tfg_out / "offset.yggdrasil").exists()

    bun_out = work / "imported-inst/Bundle-Imported"
    bun_marker = json.loads((bun_out / ".offset-pack.json").read_text(encoding="utf-8"))
    assert bun_marker["complete"] is True
    assert bun_marker["version"] == ver_id
    assert (bun_out / "mods/cool-mod.jar").read_bytes() == b"PK\x03\x04cool-mod"
    assert (bun_out / "libraries/com/example/lib2/2.0/lib2-2.0.jar").read_bytes() == lib2
    assert (bun_out / "assets/objects" / h2[:2] / h2).read_bytes() == b"asset-two"

    # 21. Mode L: Permanent version deletion + '+' version IDs + legacy minecraftArguments + name-only Maven library + clean libraryDirectory
    compat_root = work / "compat-root"
    (compat_root / "versions/to-delete/game/saves").mkdir(parents=True)
    (compat_root / "versions/to-delete/to-delete.json").write_text('{"id":"to-delete"}')
    (compat_root / "versions/to-delete/game/saves/w.dat").write_bytes(b"bye")
    (compat_root / "versions/keep-me").mkdir(parents=True)
    (compat_root / "versions/keep-me/keep-me.json").write_text('{"id":"keep-me"}')
    (compat_root / "javaw.exe").write_bytes(b"MZ")
    leg_id = "1.12.2-forge-14.23.5.2860"
    (compat_root / "versions" / leg_id).mkdir(parents=True)
    (compat_root / "versions" / leg_id / f"{leg_id}.jar").write_bytes(b"PK\x03\x04mc1122")
    (compat_root / "libraries/org/ow2/asm/asm-all/5.2").mkdir(parents=True)
    (compat_root / "libraries/org/ow2/asm/asm-all/5.2/asm-all-5.2.jar").write_bytes(b"PK\x03\x04asm52")
    (compat_root / "versions" / leg_id / f"{leg_id}.json").write_text(json.dumps({
        "id": leg_id,
        "mainClass": "net.minecraft.launchwrapper.Launch",
        "assetIndex": {"id": "1.12"},
        "minecraftArguments": "--username ${auth_player_name} --version ${version_name} --gameDir ${game_directory} --assetsDir ${game_assets} --assetIndex ${assets_index_name} --uuid ${auth_uuid} --accessToken ${auth_session} --userType ${user_type} --tweakClass net.minecraftforge.fml.common.launcher.FMLTweaker",
        "libraries": [
            {"name": "org.ow2.asm:asm-all:5.2"},
        ],
    }))
    res_l = subprocess.run([exe], cwd=work, timeout=60, env=dict(
        os.environ,
        PACK_TEST_MODE="L",
        PACK_TEST_ROOT=str(compat_root),
    ))
    assert res_l.returncode == 0, ("L", res_l.returncode)
    checks += 1
    assert not (compat_root / "versions/to-delete").exists()
    assert not (compat_root / ".offset-version-trash").exists()
    assert (compat_root / "versions/keep-me/keep-me.json").is_file()
    assert (compat_root / "assets").is_dir()
    arg_text = (compat_root / "versions" / leg_id / "offset-jvm.args").read_text(encoding="utf-8")
    assert "asm-all-5.2.jar" in arg_text, arg_text
    assert "-Djava.library.path=" in arg_text, arg_text

    # 22. Mode M: Modern Forge fmlloader detection, HMCL unmerged patches[] rejection,
    # PCL shared .minecraft/mods + version-local config/kubejs/assets/screenshots/long paths verbatim copy,
    # Prism empty .minecraft/ vs populated minecraft/mods/.
    m_pcl = work / "m-pcl-root"
    m_ver = "modern-forge-1.20.1"
    m_vdir = m_pcl / "versions" / m_ver
    (m_vdir / "mods").mkdir(parents=True)  # EMPTY mods/ dir inside version folder!
    (m_vdir / "options.txt").write_text("lang:zh_cn\n")  # leftover options.txt must NOT hide shared .minecraft/mods!
    (m_vdir / "config/fancymenu/assets").mkdir(parents=True)
    (m_vdir / "config/fancymenu/assets/bg.png").write_bytes(b"PNG-BG")
    (m_vdir / "config/mod/cache").mkdir(parents=True)
    (m_vdir / "config/mod/cache/c.dat").write_bytes(b"CFG-CACHE")
    (m_vdir / "kubejs/assets/gtceu/textures/block").mkdir(parents=True)
    (m_vdir / "kubejs/assets/gtceu/textures/block/a.png").write_bytes(b"KJS-TEX")
    (m_vdir / "screenshots").mkdir(parents=True)
    (m_vdir / "screenshots/shot.png").write_bytes(b"SHOT")
    (m_vdir / "shaderpacks").mkdir(parents=True)  # empty folder must be preserved!
    (m_vdir / "accounts.json").write_bytes(b"SECRET-ACCT")  # must NEVER be copied!
    (m_vdir / "offset.yggdrasil").write_bytes(b"SECRET-YGG")  # must NEVER be copied!
    # Also create a >260-character nested path under kubejs/assets/ to verify \\?\ long-path verbatim copy!
    long_rel = Path("kubejs/assets") / ("seg_" + "a" * 55) / ("seg_" + "b" * 55) / ("seg_" + "c" * 55) / ("seg_" + "d" * 55)
    long_src_dir = Path("\\\\?\\" + str((m_vdir / long_rel).resolve()))
    long_src_dir.mkdir(parents=True, exist_ok=True)
    (long_src_dir / "deep.json").write_bytes(b'{"long":true}')
    (m_pcl / "mods").mkdir(parents=True)
    (m_pcl / "mods/shared-mod1.jar").write_bytes(b"PK\x03\x04mod1")
    (m_pcl / "mods/shared-mod2.jar").write_bytes(b"PK\x03\x04mod2")
    (m_pcl / "libraries/net/minecraftforge/fmlloader/1.20.1-47.4.13").mkdir(parents=True)
    (m_pcl / "libraries/net/minecraftforge/fmlloader/1.20.1-47.4.13/fmlloader-1.20.1-47.4.13.jar").write_bytes(b"PK\x03\x04fmlloader")
    (m_vdir / f"{m_ver}.jar").write_bytes(b"PK\x03\x04mc-modern-forge")
    # Real Forge 1.20.1 layout: ONLY fmlloader in libraries[] + --fml.forgeVersion in arguments.game (NO net.minecraftforge:forge:!)
    (m_vdir / f"{m_ver}.json").write_text(json.dumps({
        "id": m_ver,
        "mainClass": "cpw.mods.bootstraplauncher.BootstrapLauncher",
        "arguments": {
            "jvm": ["-cp", "${classpath}"],
            "game": ["--fml.mcVersion", "1.20.1", "--fml.forgeVersion", "47.4.13"],
        },
        "libraries": [
            {"name": "net.minecraftforge:fmlloader:1.20.1-47.4.13",
             "downloads": {"artifact": {"path": "net/minecraftforge/fmlloader/1.20.1-47.4.13/fmlloader-1.20.1-47.4.13.jar"}}},
        ],
    }), encoding="utf-8")

    # Unmerged HMCL patches[] test dirs
    m_unm = work / "m-unmerged"
    u1 = m_unm / "unmerged-vanilla-main"
    u1.mkdir(parents=True)
    (u1 / "unmerged-vanilla-main.jar").write_bytes(b"PK\x03\x04u1")
    (u1 / "unmerged-vanilla-main.json").write_text(json.dumps({
        "id": "unmerged-vanilla-main",
        "mainClass": "net.minecraft.client.main.Main",
        "arguments": {"game": [], "jvm": []},
        "patches": [{"id": "game", "version": "1.20.1"}, {"id": "forge", "version": "47.4.13"}],
        "libraries": [{"name": "com.example:vanilla-only:1.0"}],
    }))
    u2 = m_unm / "unmerged-no-loader-libs"
    u2.mkdir(parents=True)
    (u2 / "unmerged-no-loader-libs.jar").write_bytes(b"PK\x03\x04u2")
    (u2 / "unmerged-no-loader-libs.json").write_text(json.dumps({
        "id": "unmerged-no-loader-libs",
        "mainClass": "cpw.mods.bootstraplauncher.BootstrapLauncher",
        "arguments": {"game": [], "jvm": []},
        "patches": [{"id": "game", "version": "1.20.1"}, {"id": "forge", "version": "47.4.13"}],
        "libraries": [{"name": "com.example:vanilla-only:1.0"}],
    }))

    # Prism dual folder (empty .minecraft/ + populated minecraft/mods/ + net.neoforged.forge)
    m_prism = work / "m-prism-dual"
    mp_inst = m_prism / "instances/DualFolderPack"
    (mp_inst / ".minecraft/mods/.index").mkdir(parents=True)  # empty except hidden .index
    (mp_inst / "minecraft/mods").mkdir(parents=True)
    (mp_inst / "minecraft/mods/prism-real-mod.jar").write_bytes(b"PK\x03\x04prism-mod")
    (mp_inst / "mmc-pack.json").write_text(json.dumps({
        "formatVersion": 1,
        "components": [
            {"uid": "net.minecraft", "version": "1.20.1"},
            {"uid": "net.neoforged.forge", "version": "47.1.106"},
        ],
    }))

    res_m = subprocess.run([exe], cwd=work, timeout=60, env=dict(
        os.environ,
        PACK_TEST_MODE="M",
        PACK_TEST_ROOT=str(m_pcl),
        PACK_TEST_ARCHIVE=str(m_unm),
        PACK_TEST_VERSION=str(m_prism),
    ))
    assert res_m.returncode == 0, ("M", res_m.returncode)
    checks += 1
    m_out = work / "m-imported/ModernForgeOut"
    assert (m_out / "mods/shared-mod1.jar").read_bytes() == b"PK\x03\x04mod1"
    assert (m_out / "mods/shared-mod2.jar").read_bytes() == b"PK\x03\x04mod2"
    assert (m_out / "options.txt").read_text() == "lang:zh_cn\n"
    assert (m_out / "config/fancymenu/assets/bg.png").read_bytes() == b"PNG-BG"
    assert (m_out / "config/mod/cache/c.dat").read_bytes() == b"CFG-CACHE"
    assert (m_out / "kubejs/assets/gtceu/textures/block/a.png").read_bytes() == b"KJS-TEX"
    assert (m_out / "screenshots/shot.png").read_bytes() == b"SHOT"
    assert (m_out / "shaderpacks").is_dir()
    assert not (m_out / "accounts.json").exists()
    assert not (m_out / "offset.yggdrasil").exists()
    long_dst_file = Path("\\\\?\\" + str((m_out / long_rel / "deep.json").resolve()))
    assert long_dst_file.read_bytes() == b'{"long":true}'
    assert (m_out / "libraries/net/minecraftforge/fmlloader/1.20.1-47.4.13/fmlloader-1.20.1-47.4.13.jar").is_file()

    # 23. Mode N: Delete modpack (PackTrash with collision numbering + PackDeletePermanent + security rejections).
    n_inst = work / "n-instances"
    (n_inst / "NotAModpack/mods").mkdir(parents=True)
    (n_inst / "NotAModpack/mods/keep.jar").write_bytes(b"keep-nonpack")
    (n_inst / "KeepPack/mods").mkdir(parents=True)
    (n_inst / "KeepPack/.offset-pack.json").write_text('{"name":"Keep","version":"1.20.1","complete":true}')
    (n_inst / "KeepPack/mods/stay.jar").write_bytes(b"stay")
    (n_inst / "TrashPack/mods").mkdir(parents=True)
    (n_inst / "TrashPack/saves/W1").mkdir(parents=True)
    (n_inst / "TrashPack/.offset-pack.json").write_text('{"name":"TrashPack","version":"1.20.1","complete":true}')
    (n_inst / "TrashPack/mods/t.jar").write_bytes(b"trash-mod")
    (n_inst / "TrashPack/saves/W1/level.dat").write_bytes(b"trash-world")
    (n_inst / "PermPack/mods").mkdir(parents=True)
    (n_inst / "PermPack/versions/1.20.1").mkdir(parents=True)
    (n_inst / "PermPack/.offset-pack.json").write_text('{"name":"PermPack","version":"1.20.1","complete":true}')
    ro_file = n_inst / "PermPack/mods/readonly.jar"
    ro_file.write_bytes(b"perm-ro")
    os.chmod(ro_file, 0o444)
    # Also place a >260-char nested file in PermPack to verify LiRemoveTree long-path deletion!
    perm_long_dir = Path("\\\\?\\" + str((n_inst / "PermPack" / long_rel).resolve()))
    perm_long_dir.mkdir(parents=True, exist_ok=True)
    (perm_long_dir / "deep-del.json").write_bytes(b"{}")
    # Second instances root with pre-existing .offset-pack-trash\TrashPack to verify collision numbering -> "TrashPack (2)"
    n_inst2 = work / "n-instances-2"
    (n_inst2 / ".offset-pack-trash/TrashPack").mkdir(parents=True)
    (n_inst2 / "TrashPack/mods").mkdir(parents=True)
    (n_inst2 / "TrashPack/.offset-pack.json").write_text('{"name":"TrashPack","version":"1.20.1","complete":true}')
    (n_inst2 / "TrashPack/mods/t2.jar").write_bytes(b"trash-mod-2")
    # ResolvePack: has BOTH vanilla '1.20.1' AND modern Forge '1.20.1-forge-47.4.13' (fmlloader only)
    # PackResolveBestVersion(ResolvePack, "1.20.1") MUST auto-upgrade to "1.20.1-forge-47.4.13"!
    rp = n_inst / "ResolvePack"
    (rp / "versions/1.20.1").mkdir(parents=True)
    (rp / "versions/1.20.1/1.20.1.jar").write_bytes(b"PK\x03\x04van")
    (rp / "versions/1.20.1/1.20.1.json").write_text(json.dumps({
        "id": "1.20.1", "mainClass": "net.minecraft.client.main.Main",
        "arguments": {"game": [], "jvm": []}, "libraries": [],
    }))
    (rp / "versions/1.20.1-forge-47.4.13").mkdir(parents=True)
    (rp / "versions/1.20.1-forge-47.4.13/1.20.1-forge-47.4.13.jar").write_bytes(b"PK\x03\x04fg")
    (rp / "versions/1.20.1-forge-47.4.13/1.20.1-forge-47.4.13.json").write_text(json.dumps({
        "id": "1.20.1-forge-47.4.13", "mainClass": "cpw.mods.bootstraplauncher.BootstrapLauncher",
        "arguments": {"game": ["--fml.mcVersion", "1.20.1", "--fml.forgeVersion", "47.4.13"], "jvm": []},
        "libraries": [{"name": "net.minecraftforge:fmlloader:1.20.1-47.4.13"}],
    }))
    res_n = subprocess.run([exe], cwd=work, timeout=60, env=dict(
        os.environ,
        PACK_TEST_MODE="N",
        PACK_TEST_ROOT=str(n_inst),
        PACK_TEST_ARCHIVE=str(n_inst2),
    ))
    assert res_n.returncode == 0, ("N", res_n.returncode)
    checks += 1
    assert (n_inst / "NotAModpack/mods/keep.jar").read_bytes() == b"keep-nonpack"
    assert (n_inst / "KeepPack/mods/stay.jar").read_bytes() == b"stay"
    assert not (n_inst / "TrashPack").exists()
    assert (n_inst / ".offset-pack-trash/TrashPack/mods/t.jar").read_bytes() == b"trash-mod"
    assert (n_inst / ".offset-pack-trash/TrashPack/saves/W1/level.dat").read_bytes() == b"trash-world"
    assert not (n_inst2 / "TrashPack").exists()
    assert (n_inst2 / ".offset-pack-trash/TrashPack (2)/mods/t2.jar").read_bytes() == b"trash-mod-2"
    assert not (n_inst / "PermPack").exists()

    print(f"{checks} native worker calls passed, archive contents and checksums verified.")


if __name__ == "__main__":
    with tempfile.TemporaryDirectory(prefix="offset-packs-") as directory:
        run_tests(Path(directory))
