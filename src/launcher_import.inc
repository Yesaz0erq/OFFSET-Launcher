; OFFSET Launcher - native complete-package importer from existing Prism Launcher / MultiMC
; and PCL / HMCL / .minecraft launcher root directories.
; Copies versions, libraries, assets, mods, configs, saves, and resources read-only from the
; source launcher without ever modifying the source launcher or copying credentials/tokens.

LI_MAX           = 128
LI_TYPE_PRISM    = 1
LI_TYPE_PCL      = 2

LI_TYPE          = 0      ; dd: 1=Prism/MultiMC, 2=PCL/.minecraft
LI_LOADER_KIND   = 4      ; dd: 0=Vanilla, 1=Fabric, 2=Forge, 3=NeoForge, 4=Quilt
LI_ISOLATED      = 8      ; dd: 1=isolated per-version data, 0=shared .minecraft data
LI_NAME_A        = 12     ; rb 128 (UTF-8 display name)
LI_BASE_A        = 140    ; rb 64  (MC version, e.g. 1.20.1)
LI_LOADER_A      = 204    ; rb 64  (Loader version, e.g. 47.2.0)
LI_INHERITS_A    = 268    ; rb 128 (optional inheritsFrom id)
LI_SRC_DIR_W     = 396    ; rw 512 (1024 bytes: instance dir or version dir)
LI_DATA_DIR_W    = 1420   ; rw 512 (1024 bytes: game data dir with mods/config/saves)
LI_VER_LEAF_W    = 2444   ; rw 128 (256 bytes: folder leaf name)
LI_STRIDE        = 2700

section '.lid' data readable writeable
liCount          dd 0
liDetectedKind   dd 0
liSelected       dd -1
liResult         dd 0
liCopiedFiles    dd 0
liMissingLibs    dd 0
liMissingAssets  dd 0

liSlashW         du '\',0
liWildW          du '\*',0
liInstancesW     du '\instances',0
liDotMcW         du '\.minecraft',0
liAltMcW         du '\minecraft',0
liVersionsW      du '\versions',0
liLibrariesW     du '\libraries',0
liAssetsW        du '\assets',0
liIndexesW       du '\assets\indexes\',0
liObjectsW       du '\assets\objects\',0
liMmcJsonW       du '\mmc-pack.json',0
liInstCfgW       du '\instance.cfg',0
liPrismCfgW      du '\prismlauncher.cfg',0
liMmcCfgW        du '\multimc.cfg',0
liGameSubW       du '\game',0
liModsSubW       du '\mods',0
liConfigSubW     du '\config',0
liSavesSubW      du '\saves',0
liResSubW        du '\resourcepacks',0
liShaderSubW     du '\shaderpacks',0
liOptionsSubW    du '\options.txt',0
liJsonExtW       du '.json',0
liJarExtW        du '.jar',0
liPclDirW        du 'PCL',0
liHmclDirW       du 'HMCL',0
liNativesDirW    du 'natives',0
liRuntimeDirW    du 'runtime',0
liLauncherProfW  du 'launcher_profiles.json',0
liOffsetIniW     du 'offset.ini',0
liOffsetExeW     du 'OFFSET.exe',0
liExeExtW        du '.exe',0
liBatExtW        du '.bat',0
liCmdExtW        du '.cmd',0
liPs1ExtW        du '.ps1',0
liVbsExtW        du '.vbs',0
liOffsetNatPreW  du 'offset-natives',0

liKeyPatches     db 'patches',0
liKeyClientVer   db 'clientVersion',0
liKeyId          db 'id',0
liKeyVersion     db 'version',0
liKeyInherits    db 'inheritsFrom',0
liKeyOffsetBase  db 'offsetBase',0
liKeyJar         db 'jar',0
liKeyRuntime     db 'offsetLoaderArtifacts',0
liKeyMcArgs      db 'minecraftArguments',0
liKeyArguments   db 'arguments',0
liKeyJvm         db 'jvm',0
liKeyGame        db 'game',0
liKeyMain        db 'mainClass',0
liKeyLibraries   db 'libraries',0
liKeyDownloads   db 'downloads',0
liKeyArtifact    db 'artifact',0
liKeyClassifiers db 'classifiers',0
liKeyPath        db 'path',0
liKeyName        db 'name',0
liKeyAssetIdx    db 'assetIndex',0
liKeyObjects     db 'objects',0
liKeyHash        db 'hash',0
liKeyNatWin      db 'natives-windows',0
liKeyNatWin64    db 'natives-windows-64',0
liPatchGame      db 'game',0
liPatchFabric    db 'fabric',0
liPatchFabric2   db 'fabric-loader',0
liPatchForge     db 'forge',0
liPatchNeo       db 'neoforge',0
liPatchQuilt     db 'quilt',0
liPatchQuilt2    db 'quilt-loader',0
liLoaderTagFabA  db 'fabric',0
liLoaderTagFgA   db 'forge',0
liLoaderTagNeoA  db 'neoforge',0
liLoaderTagQtA   db 'quilt',0
liLoaderTagsA    dd 0,liLoaderTagFabA,liLoaderTagFgA,liLoaderTagNeoA,liLoaderTagQtA
liFmtLoaderIdA   db '%s-%s-%s',0
liFmtLoaderNoVA  db '%s-%s',0
liCfgInstDir     db 'InstanceDir=',0
liFlagMcA        db '--fml.mcVersion',0
liFlagMcpA       db '--fml.mcpVersion',0
liFlagForgeA     db '--fml.forgeVersion',0
liFlagNeoA       db '--fml.neoForgeVersion',0
liFlagNeoFormA   db '--fml.neoFormVersion',0
liFmtMcSrgA      db 'net/minecraft/client/%s-%s/client-%s-%s-srg.jar',0
liFmtMcExtraA    db 'net/minecraft/client/%s-%s/client-%s-%s-extra.jar',0
liFmtMcSlimA     db 'net/minecraft/client/%s-%s/client-%s-%s-slim.jar',0
liFmtFgClientA   db 'net/minecraftforge/forge/%s-%s/forge-%s-%s-client.jar',0
liFmtFgUnivA     db 'net/minecraftforge/forge/%s-%s/forge-%s-%s-universal.jar',0
liFmtFgCoreA     db 'net/minecraftforge/fmlcore/%s-%s/fmlcore-%s-%s.jar',0
liFmtFgJavaA     db 'net/minecraftforge/javafmllanguage/%s-%s/javafmllanguage-%s-%s.jar',0
liFmtFgLowA      db 'net/minecraftforge/lowcodelanguage/%s-%s/lowcodelanguage-%s-%s.jar',0
liFmtFgMcLangA   db 'net/minecraftforge/mclanguage/%s-%s/mclanguage-%s-%s.jar',0
liFmtNeoClientA  db 'net/neoforged/neoforge/%s/neoforge-%s-client.jar',0
liFmtNeoUnivA    db 'net/neoforged/neoforge/%s/neoforge-%s-universal.jar',0
liFmtNeoPatchA   db 'net/neoforged/minecraft-client-patched/%s/minecraft-client-patched-%s.jar',0
liFmtNeoLgCliA   db 'net/neoforged/forge/%s-%s/forge-%s-%s-client.jar',0
liFmtNeoLgUnivA  db 'net/neoforged/forge/%s-%s/forge-%s-%s-universal.jar',0
liFmtNeoLgCoreA  db 'net/neoforged/fmlcore/%s-%s/fmlcore-%s-%s.jar',0
liFmtNeoLgJavaA  db 'net/neoforged/javafmllanguage/%s-%s/javafmllanguage-%s-%s.jar',0
liFmtNeoLgLowA   db 'net/neoforged/lowcodelanguage/%s-%s/lowcodelanguage-%s-%s.jar',0
liFmtNeoLgMcA    db 'net/neoforged/mclanguage/%s-%s/mclanguage-%s-%s.jar',0
liNatDashSuffixW du '-natives',0
liLongPrefixW    du 92,92,'?',92,0
liLongUncW       du 92,92,'?',92,'UNC',92,0
liRootVersionsW  du 'versions',0
liRootLibsW      du 'libraries',0
liRootAssetsW    du 'assets',0
liRootLogsW      du 'logs',0
liRootCrashW     du 'crash-reports',0
liSensNames      dd peSkipAccounts,peSkipLauncherAccounts,peSkipTokens,peSkipAuth,peSkipCredentials,peSkipSession,peSkipCf
                 dd peSkipSingleToken,peSkipTokenText,peSkipAccess,peSkipRefresh,peSkipEnv
                 dd peSkipAccount,peSkipAccountNew,peSkipYgg
liSensNamesEnd:
liHasNatives     dd 0
liImportedMods   dd 0
liDataFiles      dd 0
liUidNeoForge2   db 'net.neoforged.forge',0
liIntermedA      db 'net.fabricmc:intermediary:',0
liQuiltHashA     db 'org.quiltmc:hashed:',0
liVanillaMainA   db 'net.minecraft.client.main.Main',0
liFallbackIdA    db 'imported-mc',0
liImportedPreA   db 'mc-',0

; Status messages (translated in strings.json)
liMsgScanning    db 'Scanning launcher directory for versions and instances...',0
liMsgBadRoot     db 'Enter or browse to a valid existing launcher root directory.',0
liMsgNoneFound   db 'No Prism Launcher instances or PCL/.minecraft versions were found in this directory.',0
liMsgFoundFmt    db 'Found %u importable versions/instances.',0
liMsgImportStart db 'Importing complete version package...',0
liMsgCopyLibs    db 'Copying version libraries and assets from source launcher...',0
liMsgCopyData    db 'Copying mods, configs, resource packs and saves...',0
liMsgImportDone  db 'Complete version package imported! Switch to Installed to launch.',0
liMsgImportDoneMods db 'Complete version package imported (%u mods, %u files copied) and activated! Ready to play.',0
liMsgImportFail  db 'Failed to import version package. Source launcher was not modified.',0
liMsgNeedSelect  db 'Select a version or instance from the list first.',0
liMsgCancel      db 'Complete package import cancelled.',0

align 4
liScanRootW      rw 1024
liCacheRootW     rw 1024
liTargetDirW     rw 1024
liStageDirW      rw 1024
liTmpPathW       rw 2048
liTmpPath2W      rw 2048
liTmpPath3W      rw 2048
liWinSrcW        rw 1056
liWinDstW        rw 1056
liTmpA           rb 4096
liTmp2A          rb 512
liStatusBufA     rb 256
liItems          rb LI_MAX * LI_STRIDE

section '.lic' code readable executable
 nop

proc LiCancelled
 cmp [engineCancel],0
 jne .yes
 cmp [modCancel],0
 jne .yes
 xor eax,eax
 ret
.yes:
 mov eax,1
 ret
endp

; Trim spaces/quotes, canonicalize via GetFullPathNameW, trim trailing '\', verify directory.
proc LiCleanRoot uses ebx esi edi,srcW,dstW
 locals
  trimW rw 1024
 endl
 mov esi,[srcW]
 test esi,esi
 jz .bad
.lead:
 mov ax,[esi]
 cmp ax,' '
 je .skipL
 cmp ax,9
 je .skipL
 cmp ax,'"'
 je .skipL
 jmp .copy
.skipL:
 add esi,2
 jmp .lead
.copy:
 lea edi,[trimW]
 mov ecx,1020
.cp:
 lodsw
 test ax,ax
 jz .endCp
 dec ecx
 jz .bad
 stosw
 jmp .cp
.endCp:
 mov word [edi],0
.trail:
 lea eax,[trimW]
 cmp edi,eax
 jbe .bad
 mov ax,[edi-2]
 cmp ax,' '
 je .popT
 cmp ax,9
 je .popT
 cmp ax,'"'
 je .popT
 jmp .canon
.popT:
 sub edi,2
 mov word [edi],0
 jmp .trail
.canon:
 invoke GetFullPathNameW,addr trimW,1024,[dstW],0
 test eax,eax
 jz .bad
 cmp eax,950
 jae .bad
 mov edi,[dstW]
.trimSlash:
 cmp eax,3
 jbe .checkDir
 cmp word [edi+eax*2-2],92
 jne .checkDir
 dec eax
 mov word [edi+eax*2],0
 jmp .trimSlash
.checkDir:
 stdcall LiIsDir,[dstW]
 ret
.bad:
 xor eax,eax
 ret
endp

; Convert any path into a canonical Win32 path, adding \\?\ (or \\?\UNC\) when >= 240
; UTF-16 units so deeply nested modpack trees (kubejs/assets/..., config/...) never fail MAX_PATH.
proc LiMakeWinPathW uses esi edi,inW,outW
 locals
  canon rw 1056
 endl
 mov esi,[inW]
 mov edi,[outW]
 cmp word [esi],92
 jne .canonPath
 cmp word [esi+2],92
 jne .canonPath
 cmp word [esi+4],'?'
 jne .canonPath
 cmp word [esi+6],92
 je .plain
.canonPath:
 invoke GetFullPathNameW,esi,1040,addr canon,0
 test eax,eax
 jz .chkLenRaw
 cmp eax,1040
 jae .chkLenRaw
 lea esi,[canon]
 jmp .chkLen
.chkLenRaw:
 invoke lstrlenW,esi
.chkLen:
 cmp eax,240
 jb .plain
 cmp eax,1040
 ja .plain
 cmp word [esi],92
 jne .chkDrive
 cmp word [esi+2],92
 jne .chkDrive
 invoke lstrcpyW,edi,liLongUncW
 lea eax,[esi+4]
 invoke lstrcatW,edi,eax
 ret
.chkDrive:
 cmp word [esi+2],':'
 jne .plain
 invoke lstrcpyW,edi,liLongPrefixW
 invoke lstrcatW,edi,esi
 ret
.plain:
 invoke lstrcpyW,edi,esi
 ret
endp

; Ensure directory exists even for > 260 character paths (using \\?\ prefix).
proc LiEnsureDirLong uses ebx esi edi,dirW
 locals
  buf rw 1056
 endl
 invoke lstrlenW,[dirW]
 test eax,eax
 jz .bad
 cmp eax,240
 jb .shortPath
 cmp eax,1040
 ja .bad
 stdcall LiMakeWinPathW,[dirW],addr buf
 lea esi,[buf]
 cmp word [esi+10],':'
 jne .unc
 cmp word [esi+12],92
 jne .bad
 add esi,14
 jmp .walk
.unc:
 add esi,16
 xor ecx,ecx
.skipUnc:
 mov ax,[esi]
 test ax,ax
 jz .final
 cmp ax,92
 jne .nextUnc
 inc ecx
 add esi,2
 cmp ecx,2
 jb .skipUnc
 jmp .walk
.nextUnc:
 add esi,2
 jmp .skipUnc
.walk:
 mov ax,[esi]
 test ax,ax
 jz .final
 cmp ax,92
 jne .adv
 mov word [esi],0
 invoke CreateDirectoryW,addr buf,0
 mov word [esi],92
.adv:
 add esi,2
 jmp .walk
.final:
 invoke CreateDirectoryW,addr buf,0
 invoke GetFileAttributesW,addr buf
 cmp eax,-1
 je .bad
 test eax,FILE_ATTRIBUTE_DIRECTORY
 jz .bad
 mov eax,1
 ret
.shortPath:
 stdcall EnsureDirectory,[dirW]
 ret
.bad:
 xor eax,eax
 ret
endp

; Reparse-tolerant directory / file checks for read-only source launcher scanning
; (works cleanly on OneDrive-synced Desktop/Documents folders, junctions, and long paths).
proc LiIsDir,pathW
 locals
  winP rw 1056
 endl
 stdcall LiMakeWinPathW,[pathW],addr winP
 invoke GetFileAttributesW,addr winP
 cmp eax,-1
 je .no
 test eax,FILE_ATTRIBUTE_DIRECTORY
 jz .no
 mov eax,1
 ret
.no:
 xor eax,eax
 ret
endp

proc LiIsFile,pathW
 locals
  winP rw 1056
 endl
 stdcall LiMakeWinPathW,[pathW],addr winP
 invoke GetFileAttributesW,addr winP
 cmp eax,-1
 je .no
 test eax,FILE_ATTRIBUTE_DIRECTORY
 jnz .no
 mov eax,1
 ret
.no:
 xor eax,eax
 ret
endp

; Return 1 if dirW contains at least one non-hidden file or non-hidden subdirectory
; (ignores empty folders and Prism's hidden .index metadata dir).
proc LiDirHasFiles uses ebx esi edi,dirW
 locals
  find WIN32_FIND_DATAW
  pat rw 1024
  fh dd ?
  found dd ?
 endl
 mov [fh],-1
 mov [found],0
 stdcall LiIsDir,[dirW]
 test eax,eax
 jz .done
 invoke lstrlenW,[dirW]
 cmp eax,950
 ja .done
 invoke lstrcpyW,addr pat,[dirW]
 invoke lstrcatW,addr pat,liWildW
 invoke FindFirstFileW,addr pat,addr find
 cmp eax,-1
 je .done
 mov [fh],eax
.loop:
 cmp word [find.cFileName],'.'
 je .next
 mov [found],1
 jmp .close
.next:
 invoke FindNextFileW,[fh],addr find
 test eax,eax
 jnz .loop
.close:
 invoke FindClose,[fh]
.done:
 mov eax,[found]
 ret
endp

; Return 1 if <dirW><subW> exists and contains at least one non-hidden entry.
proc LiSubDirHasFiles,dirW,subW
 local p[1024]:WORD
 cmp [dirW],0
 je .no
 mov eax,[dirW]
 cmp word [eax],0
 je .no
 invoke lstrlenW,[dirW]
 cmp eax,900
 ja .no
 invoke lstrcpyW,addr p,[dirW]
 invoke lstrcatW,addr p,[subW]
 stdcall LiDirHasFiles,addr p
 ret
.no:
 xor eax,eax
 ret
endp

; Count non-hidden mod files inside <rootW>\mods (including one nested subfolder like mods/1.20.1).
proc LiCountMods uses ebx esi edi,rootW
 locals
  find WIN32_FIND_DATAW
  subFind WIN32_FIND_DATAW
  modsDir rw 1024
  pat rw 1024
  subPat rw 1024
  fh dd ?
  sfh dd ?
  cnt dd ?
 endl
 mov [fh],-1
 mov [cnt],0
 invoke lstrcpyW,addr modsDir,[rootW]
 invoke lstrcatW,addr modsDir,liModsSubW
 stdcall LiIsDir,addr modsDir
 test eax,eax
 jz .done
 invoke lstrcpyW,addr pat,addr modsDir
 invoke lstrcatW,addr pat,liWildW
 invoke FindFirstFileW,addr pat,addr find
 cmp eax,-1
 je .done
 mov [fh],eax
.loop:
 cmp word [find.cFileName],'.'
 je .next
 test [find.dwFileAttributes],FILE_ATTRIBUTE_DIRECTORY
 jnz .subDir
 inc [cnt]
 jmp .next
.subDir:
 invoke lstrcpyW,addr subPat,addr modsDir
 invoke lstrcatW,addr subPat,liSlashW
 invoke lstrcatW,addr subPat,addr find.cFileName
 invoke lstrcatW,addr subPat,liWildW
 invoke FindFirstFileW,addr subPat,addr subFind
 cmp eax,-1
 je .next
 mov [sfh],eax
.subLoop:
 cmp word [subFind.cFileName],'.'
 je .subNext
 test [subFind.dwFileAttributes],FILE_ATTRIBUTE_DIRECTORY
 jnz .subNext
 inc [cnt]
.subNext:
 invoke FindNextFileW,[sfh],addr subFind
 test eax,eax
 jnz .subLoop
 invoke FindClose,[sfh]
.next:
 invoke FindNextFileW,[fh],addr find
 test eax,eax
 jnz .loop
 invoke FindClose,[fh]
.done:
 mov eax,[cnt]
 ret
endp

; Extract parent directory of pathW into outW. Returns 1 if parent exists.
proc LiParentDir uses esi edi,pathW,outW
 invoke lstrcpyW,[outW],[pathW]
 invoke lstrlenW,[outW]
 cmp eax,3
 jbe .bad
 mov esi,[outW]
 lea edi,[esi+eax*2]
.back:
 sub edi,2
 cmp edi,esi
 jbe .bad
 cmp word [edi],92
 jne .back
 lea eax,[esi+4]
 cmp edi,eax
 jne .cut
 cmp word [esi+2],':'
 jne .cut
 add edi,2
.cut:
 mov word [edi],0
 mov eax,1
 ret
.bad:
 xor eax,eax
 ret
endp

; Extract leaf folder name of pathW into outW (max 127 chars).
proc LiLeafName uses esi edi,pathW,outW
 mov esi,[pathW]
 mov edi,esi
.scan:
 lodsw
 test ax,ax
 jz .done
 cmp ax,92
 je .mark
 cmp ax,'/'
 jne .scan
.mark:
 mov edi,esi
 jmp .scan
.done:
 invoke lstrlenW,edi
 test eax,eax
 jz .bad
 cmp eax,127
 ja .bad
 invoke lstrcpyW,[outW],edi
 mov eax,1
 ret
.bad:
 xor eax,eax
 ret
endp

; Check if dirW contains a regular file or directory with relW appended.
proc LiHasSubDir,dirW,relW
 local p[1024]:WORD
 invoke lstrlenW,[dirW]
 cmp eax,900
 ja .no
 invoke lstrcpyW,addr p,[dirW]
 invoke lstrcatW,addr p,[relW]
 stdcall LiIsDir,addr p
 ret
.no:
 xor eax,eax
 ret
endp

proc LiHasSubFile,dirW,relW
 local p[1024]:WORD
 invoke lstrlenW,[dirW]
 cmp eax,900
 ja .no
 invoke lstrcpyW,addr p,[dirW]
 invoke lstrcatW,addr p,[relW]
 stdcall LiIsFile,addr p
 ret
.no:
 xor eax,eax
 ret
endp

; Inspect one Prism / MultiMC instance folder containing mmc-pack.json.
proc LiInspectPrismInstance uses ebx esi edi,instDirW,cacheRootW
 locals
  mmcPath rw 1024
  cfgPath rw 1024
  leafW rw 128
  mmcText dd ?
  cfgText dd ?
  ctx dd ?
  root dd ?
  list dd ?
  cnt dd ?
  idx dd ?
  item dd ?
  baseA rb 64
  loaderA rb 64
  loaderKind dd ?
  rec dd ?
  ok dd ?
 endl
 mov [mmcText],0
 mov [cfgText],0
 mov [ctx],0
 mov [ok],0
 cmp [liCount],LI_MAX
 jae .done
 invoke lstrlenW,[instDirW]
 cmp eax,480
 ja .done
 invoke lstrcpyW,addr mmcPath,[instDirW]
 invoke lstrcatW,addr mmcPath,liMmcJsonW
 stdcall LiIsFile,addr mmcPath
 test eax,eax
 jz .done
 stdcall EReadFile,addr mmcPath
 test eax,eax
 jz .done
 mov [mmcText],eax
 stdcall JsonParse,eax
 test eax,eax
 jz .done
 mov [ctx],eax
 stdcall JsonRoot,eax
 test eax,eax
 jz .done
 mov [root],eax
 mov byte [baseA],0
 mov byte [loaderA],0
 mov [loaderKind],0
 stdcall JsonGet,[ctx],[root],pkKeyComponents
 test eax,eax
 jz .done
 mov [list],eax
 stdcall JsonCount,[ctx],eax
 test eax,eax
 jz .done
 cmp eax,64
 jbe @f
 mov eax,64
@@:
 mov [cnt],eax
 mov [idx],0
.compLoop:
 mov eax,[idx]
 cmp eax,[cnt]
 jae .compDone
 stdcall JsonAt,[ctx],[list],eax
 mov [item],eax
 stdcall JsonGet,[ctx],eax,pkKeyDisabled
 test eax,eax
 jz .readUid
 stdcall JsonBool,[ctx],eax
 cmp eax,1
 je .nextComp
.readUid:
 stdcall JsonGet,[ctx],[item],pkKeyUid
 stdcall JsonString,[ctx],eax,liTmpA,512
 test eax,eax
 jz .nextComp
 ; Read version (fallback cachedVersion) into liTmp2A
 mov byte [liTmp2A],0
 stdcall JsonGet,[ctx],[item],liKeyVersion
 test eax,eax
 jz .tryCached
 stdcall JsonString,[ctx],eax,liTmp2A,128
 test eax,eax
 jnz .matchUid
.tryCached:
 stdcall JsonGet,[ctx],[item],pkKeyCachedVersion
 test eax,eax
 jz .nextComp
 stdcall JsonString,[ctx],eax,liTmp2A,128
 test eax,eax
 jz .nextComp
.matchUid:
 invoke lstrcmpiA,liTmpA,pkUidMinecraft
 test eax,eax
 jnz .chkFab
 invoke lstrcpyA,addr baseA,liTmp2A
 jmp .nextComp
.chkFab:
 mov ebx,1
 invoke lstrcmpiA,liTmpA,pkUidFabric
 test eax,eax
 jz .setLoader
 mov ebx,2
 invoke lstrcmpiA,liTmpA,pkUidForge
 test eax,eax
 jz .setLoader
 mov ebx,3
 invoke lstrcmpiA,liTmpA,pkUidNeo
 test eax,eax
 jz .setLoader
 invoke lstrcmpiA,liTmpA,liUidNeoForge2
 test eax,eax
 jz .setLoader
 mov ebx,4
 invoke lstrcmpiA,liTmpA,pkUidQuilt
 test eax,eax
 jnz .nextComp
.setLoader:
 cmp [loaderKind],0
 jne .nextComp
 mov [loaderKind],ebx
 invoke lstrcpyA,addr loaderA,liTmp2A
.nextComp:
 inc [idx]
 jmp .compLoop
.compDone:
 cmp byte [baseA],0
 je .done
 cmp [loaderKind],2
 je .stripPre
 cmp [loaderKind],3
 jne .readName
.stripPre:
 stdcall PkStripForgePrefix,addr baseA,addr loaderA
.readName:
 stdcall LiLeafName,[instDirW],addr leafW
 test eax,eax
 jz .done
 ; Optional instance.cfg name=
 invoke WideCharToMultiByte,65001,0,addr leafW,-1,liTmpA,128,0,0
 invoke lstrcpyW,addr cfgPath,[instDirW]
 invoke lstrcatW,addr cfgPath,liInstCfgW
 stdcall LiIsFile,addr cfgPath
 test eax,eax
 jz .populate
 stdcall EReadFile,addr cfgPath
 test eax,eax
 jz .populate
 mov [cfgText],eax
 stdcall PkReadCfg,eax
 invoke lstrcmpA,packInstalledName,pkMmcDefaultName
 test eax,eax
 je .populate
 invoke lstrcpyA,liTmpA,packInstalledName
.populate:
 mov eax,[liCount]
 imul eax,LI_STRIDE
 lea edi,[liItems+eax]
 mov [rec],edi
 mov dword [edi+LI_TYPE],LI_TYPE_PRISM
 mov eax,[loaderKind]
 mov dword [edi+LI_LOADER_KIND],eax
 mov dword [edi+LI_ISOLATED],1
 lea eax,[edi+LI_NAME_A]
 invoke lstrcpyA,eax,liTmpA
 lea eax,[edi+LI_BASE_A]
 mov byte [baseA+63],0
 invoke lstrcpyA,eax,addr baseA
 lea eax,[edi+LI_LOADER_A]
 mov byte [loaderA+63],0
 invoke lstrcpyA,eax,addr loaderA
 mov byte [edi+LI_INHERITS_A],0
 lea eax,[edi+LI_SRC_DIR_W]
 invoke lstrcpyW,eax,[instDirW]
 lea eax,[edi+LI_VER_LEAF_W]
 invoke lstrcpyW,eax,addr leafW
 ; Data dir: prefer whichever of .minecraft or minecraft actually contains mods (or files),
 ; so an empty .minecraft dir never hides a populated minecraft\mods folder.
 lea esi,[edi+LI_DATA_DIR_W]
 invoke lstrcpyW,esi,[instDirW]
 invoke lstrcatW,esi,liDotMcW
 stdcall LiSubDirHasFiles,esi,liModsSubW
 test eax,eax
 jnz .dataReady
 invoke lstrcpyW,esi,[instDirW]
 invoke lstrcatW,esi,liAltMcW
 stdcall LiSubDirHasFiles,esi,liModsSubW
 test eax,eax
 jnz .dataReady
 invoke lstrcpyW,esi,[instDirW]
 invoke lstrcatW,esi,liDotMcW
 stdcall LiDirHasFiles,esi
 test eax,eax
 jnz .dataReady
 invoke lstrcpyW,esi,[instDirW]
 invoke lstrcatW,esi,liAltMcW
 stdcall LiDirHasFiles,esi
 test eax,eax
 jnz .dataReady
 invoke lstrcpyW,esi,[instDirW]
 invoke lstrcatW,esi,liDotMcW
 stdcall LiIsDir,esi
 test eax,eax
 jnz .dataReady
 invoke lstrcpyW,esi,[instDirW]
 invoke lstrcatW,esi,liAltMcW
 stdcall LiIsDir,esi
 test eax,eax
 jnz .dataReady
 invoke lstrcpyW,esi,[instDirW]
 invoke lstrcatW,esi,liDotMcW
.dataReady:
 cmp [cacheRootW],0
 je @f
 cmp word [liCacheRootW],0
 jne @f
 invoke lstrcpyW,liCacheRootW,[cacheRootW]
@@:
 inc [liCount]
 mov [ok],1
.done:
 stdcall FreeMem,[cfgText]
 cmp [ctx],0
 je @f
 stdcall JsonFree,[ctx]
@@:
 stdcall FreeMem,[mmcText]
 mov eax,[ok]
 ret
endp

; Scan a Prism instances directory for subfolders containing mmc-pack.json.
proc LiScanPrismDir uses ebx esi edi,instRootW,cacheRootW
 locals
  find WIN32_FIND_DATAW
  pattern rw 1024
  child rw 1024
  fh dd ?
 endl
 mov [fh],-1
 invoke lstrlenW,[instRootW]
 cmp eax,900
 ja .done
 invoke lstrcpyW,addr pattern,[instRootW]
 invoke lstrcatW,addr pattern,liWildW
 invoke FindFirstFileW,addr pattern,addr find
 cmp eax,-1
 je .done
 mov [fh],eax
.next:
 stdcall LiCancelled
 test eax,eax
 jnz .close
 test [find.dwFileAttributes],FILE_ATTRIBUTE_DIRECTORY
 jz .adv
 cmp word [find.cFileName],'.'
 je .adv
 invoke lstrlenW,[instRootW]
 mov ebx,eax
 invoke lstrlenW,addr find.cFileName
 add eax,ebx
 cmp eax,470
 ja .adv
 invoke lstrcpyW,addr child,[instRootW]
 invoke lstrcatW,addr child,liSlashW
 invoke lstrcatW,addr child,addr find.cFileName
 stdcall LiInspectPrismInstance,addr child,[cacheRootW]
.adv:
 invoke FindNextFileW,[fh],addr find
 test eax,eax
 jnz .next
.close:
 invoke FindClose,[fh]
.done:
 mov eax,[liCount]
 ret
endp

; Inspect one PCL / HMCL / .minecraft version folder (<verDirW>\<leafW>.json).
proc LiInspectPclVersion uses ebx esi edi,verDirW,leafW,mcRootW
 locals
  jsonPath rw 1024
  text dd ?
  ctx dd ?
  root dd ?
  list dd ?
  cnt dd ?
  idx dd ?
  item dd ?
  baseA rb 128
  loaderA rb 128
  inheritsA rb 128
  loaderKind dd ?
  isolated dd ?
  ok dd ?
 endl
 mov [text],0
 mov [ctx],0
 mov [ok],0
 cmp [liCount],LI_MAX
 jae .done
 invoke lstrlenW,[verDirW]
 cmp eax,470
 ja .done
 invoke lstrcpyW,addr jsonPath,[verDirW]
 invoke lstrcatW,addr jsonPath,liSlashW
 invoke lstrcatW,addr jsonPath,[leafW]
 invoke lstrcatW,addr jsonPath,liJsonExtW
 stdcall LiIsFile,addr jsonPath
 test eax,eax
 jz .done
 stdcall EReadFile,addr jsonPath
 test eax,eax
 jz .done
 mov [text],eax
 stdcall JsonParse,eax
 test eax,eax
 jz .done
 mov [ctx],eax
 stdcall JsonRoot,eax
 test eax,eax
 jz .done
 mov [root],eax
 cmp dword [eax],J_OBJ
 jne .done
 mov byte [baseA],0
 mov byte [loaderA],0
 mov byte [inheritsA],0
 mov [loaderKind],0
 ; 1. Check PCL2/HMCL "patches" array
 stdcall JsonGet,[ctx],[root],liKeyPatches
 test eax,eax
 jz .checkInherits
 mov [list],eax
 stdcall JsonCount,[ctx],eax
 cmp eax,64
 jbe @f
 mov eax,64
@@:
 mov [cnt],eax
 mov [idx],0
.patchLoop:
 mov eax,[idx]
 cmp eax,[cnt]
 jae .checkInherits
 stdcall JsonAt,[ctx],[list],eax
 mov [item],eax
 stdcall JsonGet,[ctx],eax,liKeyId
 stdcall JsonString,[ctx],eax,liTmpA,128
 test eax,eax
 jz .nextPatch
 stdcall JsonGet,[ctx],[item],liKeyVersion
 stdcall JsonString,[ctx],eax,liTmp2A,128
 test eax,eax
 jz .nextPatch
 invoke lstrcmpiA,liTmpA,liPatchGame
 test eax,eax
 jnz .pFab
 invoke lstrcpyA,addr baseA,liTmp2A
 jmp .nextPatch
.pFab:
 mov ebx,1
 invoke lstrcmpiA,liTmpA,liPatchFabric
 test eax,eax
 jz .pSet
 invoke lstrcmpiA,liTmpA,liPatchFabric2
 test eax,eax
 jz .pSet
 mov ebx,2
 invoke lstrcmpiA,liTmpA,liPatchForge
 test eax,eax
 jz .pSet
 mov ebx,3
 invoke lstrcmpiA,liTmpA,liPatchNeo
 test eax,eax
 jz .pSet
 mov ebx,4
 invoke lstrcmpiA,liTmpA,liPatchQuilt
 test eax,eax
 jz .pSet
 invoke lstrcmpiA,liTmpA,liPatchQuilt2
 test eax,eax
 jnz .nextPatch
.pSet:
 cmp [loaderKind],0
 jne .nextPatch
 mov [loaderKind],ebx
 invoke lstrcpyA,addr loaderA,liTmp2A
.nextPatch:
 inc [idx]
 jmp .patchLoop
.checkInherits:
 stdcall JsonGet,[ctx],[root],liKeyInherits
 test eax,eax
 jz .checkOffsetBase
 stdcall JsonString,[ctx],eax,addr inheritsA,128
 test eax,eax
 jz .checkOffsetBase
 cmp byte [baseA],0
 jne .checkOffsetBase
 invoke lstrcpyA,addr baseA,addr inheritsA
.checkOffsetBase:
 cmp byte [baseA],0
 jne .checkLibs
 stdcall JsonGet,[ctx],[root],liKeyOffsetBase
 test eax,eax
 jz .checkClientVer
 stdcall JsonString,[ctx],eax,addr baseA,64
 test eax,eax
 jnz .checkLibs
.checkClientVer:
 stdcall JsonGet,[ctx],[root],liKeyClientVer
 test eax,eax
 jz .checkJarKey
 stdcall JsonString,[ctx],eax,addr baseA,64
 test eax,eax
 jnz .checkLibs
.checkJarKey:
 stdcall JsonGet,[ctx],[root],liKeyJar
 test eax,eax
 jz .checkFmlMc
 stdcall JsonString,[ctx],eax,addr baseA,64
 test eax,eax
 jnz .checkLibs
.checkFmlMc:
 if defined OFFSET_LOADER_CHANGE
 stdcall LcGameFlag,[ctx],liFlagMcA,addr baseA
 end if
.checkLibs:
 cmp [loaderKind],0
 jne .stripPrefix
 ; Inspect libraries[] for Fabric/Forge/NeoForge/Quilt Maven coordinates
 stdcall JsonGet,[ctx],[root],liKeyLibraries
 test eax,eax
 jz .tryLcRead
 mov [list],eax
 stdcall JsonCount,[ctx],eax
 cmp eax,1024
 jbe @f
 mov eax,1024
@@:
 mov [cnt],eax
 mov [idx],0
.libLoop:
 mov eax,[idx]
 cmp eax,[cnt]
 jae .tryLcRead
 stdcall JsonAt,[ctx],[list],eax
 stdcall JsonGet,[ctx],eax,liKeyName
 stdcall JsonString,[ctx],eax,liTmpA,512
 test eax,eax
 jz .nextLib
 cmp byte [baseA],0
 jne .chkLibLoader
 mov esi,liIntermedA
 stdcall VsPrefix,liTmpA,esi
 test eax,eax
 jnz .copyIntermedBase
 mov esi,liQuiltHashA
 stdcall VsPrefix,liTmpA,esi
 test eax,eax
 jz .chkLibLoader
.copyIntermedBase:
 invoke lstrlenA,esi
 lea esi,[liTmpA+eax]
 lea edi,[baseA]
 xor ecx,ecx
.cpBase:
 lodsb
 test al,al
 jz .endBase
 cmp al,':'
 je .endBase
 cmp ecx,62
 jae .endBase
 stosb
 inc ecx
 jmp .cpBase
.endBase:
 mov byte [edi],0
.chkLibLoader:
 xor ebx,ebx
.prefLoop:
 cmp ebx,4
 jae .chkModernForgeLib
 mov esi,[pePrefixes+ebx*4]
 stdcall VsPrefix,liTmpA,esi
 test eax,eax
 jnz .foundLibLoader
 inc ebx
 jmp .prefLoop
.chkModernForgeLib:
 ; Modern Forge (1.17-1.20.1+) uses net.minecraftforge:fmlloader:<mc>-<forge>
 mov esi,vsForgeFmlA
 mov ebx,1
 stdcall VsPrefix,liTmpA,esi
 test eax,eax
 jnz .foundLibLoader
 ; Legacy NeoForge 1.20.1 (47.1.x) uses net.neoforged:forge:<mc>-<ver>
 mov esi,vsNeoLegacyA
 mov ebx,2
 stdcall VsPrefix,liTmpA,esi
 test eax,eax
 jnz .foundLibLoader
 jmp .nextLib
.foundLibLoader:
 invoke lstrlenA,esi
 lea esi,[liTmpA+eax]
 lea edi,[loaderA]
 xor ecx,ecx
.cpVer:
 lodsb
 test al,al
 jz .endVer
 cmp al,':'
 je .endVer
 cmp ecx,62
 jae .endVer
 stosb
 inc ecx
 jmp .cpVer
.endVer:
 mov byte [edi],0
 inc ebx
 mov [loaderKind],ebx
 cmp byte [baseA],0
 jne .stripPrefix
 cmp word [loaderA],'1.'
 jne .stripPrefix
 lea esi,[loaderA]
 lea edi,[baseA]
 xor ecx,ecx
.inferBase:
 lodsb
 test al,al
 jz .noInferBase
 cmp al,'-'
 je .doneInferBase
 cmp ecx,62
 jae .noInferBase
 stosb
 inc ecx
 jmp .inferBase
.doneInferBase:
 test ecx,ecx
 jz .noInferBase
 mov byte [edi],0
 jmp .stripPrefix
.noInferBase:
 mov byte [baseA],0
 jmp .stripPrefix
.nextLib:
 inc [idx]
 jmp .libLoop
.tryLcRead:
 if defined OFFSET_LOADER_CHANGE
 cmp byte [baseA],0
 je .fallbackBase
 ; Modern NeoForge stores its version in arguments.game --fml.neoForgeVersion
 stdcall LcReadVersion,[ctx],addr baseA,addr loaderA,addr loaderKind
 end if
.stripPrefix:
 cmp [loaderKind],2
 je .doStrip
 cmp [loaderKind],3
 jne .fallbackBase
.doStrip:
 cmp byte [baseA],0
 je .fallbackBase
 stdcall PkStripForgePrefix,addr baseA,addr loaderA
.fallbackBase:
 cmp byte [baseA],0
 jne .detectDataDir
 stdcall JsonGet,[ctx],[root],liKeyId
 stdcall JsonString,[ctx],eax,addr baseA,64
.detectDataDir:
 ; Determine whether this version has isolated game data or uses shared .minecraft root.
 ; Always prefer a directory whose mods/ folder actually contains files over empty folders!
 mov [isolated],1
 invoke lstrcpyW,liTmpPathW,[verDirW]
 invoke lstrcatW,liTmpPathW,liGameSubW
 stdcall LiSubDirHasFiles,liTmpPathW,liModsSubW
 test eax,eax
 jnz .dataFound
 stdcall LiSubDirHasFiles,[verDirW],liModsSubW
 test eax,eax
 jnz .useVerDir
 ; If verDir has no mod files, check shared .minecraft\mods before falling back to empty folders!
 stdcall LiSubDirHasFiles,[mcRootW],liModsSubW
 test eax,eax
 jnz .useSharedMc
 ; No mods in either location: check <ver>\game, then <ver> data dirs/files, then shared .minecraft.
 invoke lstrcpyW,liTmpPathW,[verDirW]
 invoke lstrcatW,liTmpPathW,liGameSubW
 stdcall LiIsDir,liTmpPathW
 test eax,eax
 jnz .dataFound
 stdcall LiSubDirHasFiles,[verDirW],liConfigSubW
 test eax,eax
 jnz .useVerDir
 stdcall LiSubDirHasFiles,[verDirW],liSavesSubW
 test eax,eax
 jnz .useVerDir
 stdcall LiSubDirHasFiles,[verDirW],liResSubW
 test eax,eax
 jnz .useVerDir
 stdcall LiSubDirHasFiles,[verDirW],liShaderSubW
 test eax,eax
 jnz .useVerDir
 stdcall LiHasSubFile,[verDirW],liOptionsSubW
 test eax,eax
 jnz .useVerDir
.useSharedMc:
 cmp [mcRootW],0
 je .useVerDir
 mov esi,[mcRootW]
 cmp word [esi],0
 je .useVerDir
 mov [isolated],0
 invoke lstrcpyW,liTmpPathW,[mcRootW]
 jmp .dataFound
.useVerDir:
 invoke lstrcpyW,liTmpPathW,[verDirW]
.dataFound:
 mov eax,[liCount]
 imul eax,LI_STRIDE
 lea edi,[liItems+eax]
 mov dword [edi+LI_TYPE],LI_TYPE_PCL
 mov eax,[loaderKind]
 mov dword [edi+LI_LOADER_KIND],eax
 mov eax,[isolated]
 mov dword [edi+LI_ISOLATED],eax
 invoke WideCharToMultiByte,65001,0,[leafW],-1,liTmpA,128,0,0
 lea eax,[edi+LI_NAME_A]
 invoke lstrcpyA,eax,liTmpA
 lea eax,[edi+LI_BASE_A]
 mov byte [baseA+63],0
 invoke lstrcpyA,eax,addr baseA
 lea eax,[edi+LI_LOADER_A]
 mov byte [loaderA+63],0
 invoke lstrcpyA,eax,addr loaderA
 lea eax,[edi+LI_INHERITS_A]
 invoke lstrcpyA,eax,addr inheritsA
 lea eax,[edi+LI_SRC_DIR_W]
 invoke lstrcpyW,eax,[verDirW]
 lea eax,[edi+LI_DATA_DIR_W]
 invoke lstrcpyW,eax,liTmpPathW
 lea eax,[edi+LI_VER_LEAF_W]
 invoke lstrcpyW,eax,[leafW]
 cmp [mcRootW],0
 je @f
 cmp word [liCacheRootW],0
 jne @f
 invoke lstrcpyW,liCacheRootW,[mcRootW]
@@:
 inc [liCount]
 mov [ok],1
.done:
 cmp [ctx],0
 je @f
 stdcall JsonFree,[ctx]
@@:
 stdcall FreeMem,[text]
 mov eax,[ok]
 ret
endp

; Scan <mcRoot>\versions for subfolders containing <ver>.json.
proc LiScanPclDir uses ebx esi edi,verRootW,mcRootW
 locals
  find WIN32_FIND_DATAW
  pattern rw 1024
  child rw 1024
  fh dd ?
 endl
 mov [fh],-1
 invoke lstrlenW,[verRootW]
 cmp eax,900
 ja .done
 invoke lstrcpyW,addr pattern,[verRootW]
 invoke lstrcatW,addr pattern,liWildW
 invoke FindFirstFileW,addr pattern,addr find
 cmp eax,-1
 je .done
 mov [fh],eax
.next:
 stdcall LiCancelled
 test eax,eax
 jnz .close
 test [find.dwFileAttributes],FILE_ATTRIBUTE_DIRECTORY
 jz .adv
 cmp word [find.cFileName],'.'
 je .adv
 invoke lstrlenW,[verRootW]
 mov ebx,eax
 invoke lstrlenW,addr find.cFileName
 add eax,ebx
 cmp eax,460
 ja .adv
 invoke lstrcpyW,addr child,[verRootW]
 invoke lstrcatW,addr child,liSlashW
 invoke lstrcatW,addr child,addr find.cFileName
 stdcall LiInspectPclVersion,addr child,addr find.cFileName,[mcRootW]
.adv:
 invoke FindNextFileW,[fh],addr find
 test eax,eax
 jnz .next
.close:
 invoke FindClose,[fh]
.done:
 mov eax,[liCount]
 ret
endp

; Parse InstanceDir= from prismlauncher.cfg / multimc.cfg if present.
proc LiReadPrismCustomInstDir uses ebx esi edi,cfgPathW,baseRootW,outDirW
 locals
  text dd ?
  valA rb 512
  valW rw 512
  ok dd ?
 endl
 mov [text],0
 mov [ok],0
 stdcall LiIsFile,[cfgPathW]
 test eax,eax
 jz .done
 stdcall EReadFile,[cfgPathW]
 test eax,eax
 jz .done
 mov [text],eax
 mov esi,eax
.line:
 cmp byte [esi],0
 je .done
 stdcall YggPrefixI,esi,liCfgInstDir
 test eax,eax
 jnz .found
.skipLine:
 lodsb
 test al,al
 jz .done
 cmp al,10
 jne .skipLine
 jmp .line
.found:
 mov esi,eax
 lea edi,[valA]
 xor ecx,ecx
.cp:
 lodsb
 test al,al
 jz .endVal
 cmp al,10
 je .endVal
 cmp al,13
 je .endVal
 cmp ecx,500
 jae .endVal
 stosb
 inc ecx
 jmp .cp
.endVal:
 mov byte [edi],0
 cmp byte [valA],0
 je .done
 invoke MultiByteToWideChar,65001,0,addr valA,-1,addr valW,512
 test eax,eax
 jz .done
 ; Normalize '/' to '\' (Prism Qt cfg writes forward slashes on Windows)
 lea esi,[valW]
.normSl:
 mov ax,[esi]
 test ax,ax
 jz .normDone
 cmp ax,'/'
 jne @f
 mov word [esi],92
@@:
 add esi,2
 jmp .normSl
.normDone:
 ; Relative path -> prepend baseRootW
 cmp word [valW+2],':'
 je .abs
 invoke lstrcpyW,[outDirW],[baseRootW]
 invoke lstrcatW,[outDirW],liSlashW
 invoke lstrcatW,[outDirW],addr valW
 jmp .check
.abs:
 invoke lstrcpyW,[outDirW],addr valW
.check:
 stdcall LiIsDir,[outDirW]
 mov [ok],eax
.done:
 stdcall FreeMem,[text]
 mov eax,[ok]
 ret
endp

; Auto-detect Prism / MultiMC or PCL / HMCL / .minecraft launcher root and populate liItems[].
proc LiScanRoot uses ebx esi edi,rawRootW
 locals
  probe rw 1024
  parent rw 1024
  grand rw 1024
  leaf rw 128
 endl
 mov [liCount],0
 mov [liDetectedKind],0
 mov [liSelected],-1
 mov word [liCacheRootW],0
 stdcall SetStatusA,liMsgScanning
 stdcall LiCleanRoot,[rawRootW],liScanRootW
 test eax,eax
 jz .badRoot
 ; 1. Prism / MultiMC root (<root>\instances)
 invoke lstrcpyW,addr probe,liScanRootW
 invoke lstrcatW,addr probe,liInstancesW
 stdcall LiIsDir,addr probe
 test eax,eax
 jz .tryPrismCfg
 stdcall LiScanPrismDir,addr probe,liScanRootW
 test eax,eax
 jz .tryPrismCfg
 mov [liDetectedKind],LI_TYPE_PRISM
 jmp .found
.tryPrismCfg:
 invoke lstrcpyW,addr probe,liScanRootW
 invoke lstrcatW,addr probe,liPrismCfgW
 stdcall LiReadPrismCustomInstDir,addr probe,liScanRootW,addr parent
 test eax,eax
 jnz .scanCustomPrism
 invoke lstrcpyW,addr probe,liScanRootW
 invoke lstrcatW,addr probe,liMmcCfgW
 stdcall LiReadPrismCustomInstDir,addr probe,liScanRootW,addr parent
 test eax,eax
 jz .trySinglePrism
.scanCustomPrism:
 stdcall LiScanPrismDir,addr parent,liScanRootW
 test eax,eax
 jz .trySinglePrism
 mov [liDetectedKind],LI_TYPE_PRISM
 jmp .found
.trySinglePrism:
 ; 2. Single Prism instance folder (<root>\mmc-pack.json)
 stdcall LiHasSubFile,liScanRootW,liMmcJsonW
 test eax,eax
 jz .tryPrismInstancesDirect
 mov word [grand],0
 stdcall LiParentDir,liScanRootW,addr parent
 test eax,eax
 jz @f
 stdcall LiParentDir,addr parent,addr grand
@@:
 stdcall LiInspectPrismInstance,liScanRootW,addr grand
 test eax,eax
 jz .tryPrismInstancesDirect
 mov [liDetectedKind],LI_TYPE_PRISM
 jmp .found
.tryPrismInstancesDirect:
 ; 3. User directly selected the Prism "instances" directory
 mov word [parent],0
 stdcall LiParentDir,liScanRootW,addr parent
 stdcall LiScanPrismDir,liScanRootW,addr parent
 test eax,eax
 jz .tryPclRoot
 mov [liDetectedKind],LI_TYPE_PRISM
 jmp .found
.tryPclRoot:
 ; 4. PCL / HMCL / portable OFFSET root (<root>\.minecraft\versions)
 invoke lstrcpyW,addr parent,liScanRootW
 invoke lstrcatW,addr parent,liDotMcW
 invoke lstrcpyW,addr probe,addr parent
 invoke lstrcatW,addr probe,liVersionsW
 stdcall LiIsDir,addr probe
 test eax,eax
 jz .tryMcRoot
 stdcall LiScanPclDir,addr probe,addr parent
 test eax,eax
 jz .tryMcRoot
 mov [liDetectedKind],LI_TYPE_PCL
 jmp .found
.tryMcRoot:
 ; 5. Direct .minecraft directory (<root>\versions)
 invoke lstrcpyW,addr probe,liScanRootW
 invoke lstrcatW,addr probe,liVersionsW
 stdcall LiIsDir,addr probe
 test eax,eax
 jz .trySingleVersion
 stdcall LiScanPclDir,addr probe,liScanRootW
 test eax,eax
 jz .trySingleVersion
 mov [liDetectedKind],LI_TYPE_PCL
 jmp .found
.trySingleVersion:
 ; 6. Single version directory (<root>\<leaf>.json)
 stdcall LiLeafName,liScanRootW,addr leaf
 test eax,eax
 jz .none
 mov word [grand],0
 stdcall LiParentDir,liScanRootW,addr parent
 test eax,eax
 jz @f
 stdcall LiParentDir,addr parent,addr grand
@@:
 stdcall LiInspectPclVersion,liScanRootW,addr leaf,addr grand
 test eax,eax
 jz .none
 mov [liDetectedKind],LI_TYPE_PCL
.found:
 mov [liSelected],0
 mov eax,liMsgFoundFmt
 if defined OFFSET_I18N
 stdcall LangTrA,eax
 end if
 cinvoke wsprintfA,liStatusBufA,eax,[liCount]
 stdcall SetStatusA,liStatusBufA
 mov eax,1
 ret
.badRoot:
 stdcall SetStatusA,liMsgBadRoot
 xor eax,eax
 ret
.none:
 stdcall SetStatusA,liMsgNoneFound
 xor eax,eax
 ret
endp

; Copy one regular file if destination does not yet exist (OneDrive-safe).
proc LiCopyMissingFile uses ebx esi edi,srcW,dstW
 locals
  parent rw 1024
 endl
 stdcall LiIsFile,[srcW]
 test eax,eax
 jz .bad
 invoke GetFileAttributesW,[dstW]
 cmp eax,-1
 jne .ok
 stdcall LiParentDir,[dstW],addr parent
 test eax,eax
 jz .bad
 stdcall EnsureDirectory,addr parent
 test eax,eax
 jz .bad
 invoke CopyFileW,[srcW],[dstW],1
 test eax,eax
 jz .bad
 inc [liCopiedFiles]
.ok:
 mov eax,1
 ret
.bad:
 xor eax,eax
 ret
endp

; Return 1 ONLY for sensitive credentials / private OFFSET state (checked at all depths).
; Never skips modpack content such as kubejs/assets, config/*/cache, screenshots, or .fabric!
proc LiSkipSensitive uses ebx esi edi,nameW
 mov esi,[nameW]
 cmp word [esi],'.'
 jne .acct
 add esi,2
 mov edi,.dotOffset
 mov ecx,6
.offLoop:
 lodsw
 or ax,20h
 test ah,ah
 jnz .acct
 cmp al,[edi]
 jne .acct
 inc edi
 loop .offLoop
 jmp .skip
.acct:
 mov esi,[nameW]
 mov edi,.acctPre
 mov ecx,14
.acctLoop:
 lodsw
 or ax,20h
 test ah,ah
 jnz .ygg
 cmp al,[edi]
 jne .ygg
 inc edi
 loop .acctLoop
 cmp word [esi],'.'
 je .skip
.ygg:
 mov esi,[nameW]
 mov edi,.yggPre
 mov ecx,16
.yggLoop:
 lodsw
 or ax,20h
 test ah,ah
 jnz .known
 cmp al,[edi]
 jne .known
 inc edi
 loop .yggLoop
 cmp word [esi],'.'
 je .skip
.known:
 xor ebx,ebx
.loop:
 cmp ebx,(liSensNamesEnd-liSensNames)/4
 jae .keep
 invoke lstrcmpiW,[nameW],dword [liSensNames+ebx*4]
 test eax,eax
 jz .skip
 inc ebx
 jmp .loop
.keep:
 xor eax,eax
 ret
.skip:
 mov eax,1
 ret
.dotOffset db 'offset',0
.acctPre db 'offset.account',0
.yggPre db 'offset.yggdrasil',0
endp

; Check if a root-level (depth == 0) launcher-core directory/file should be skipped.
; Game data (mods, config, defaultconfigs, kubejs, scripts, saves, resourcepacks, shaderpacks,
; screenshots, options.txt, servers.dat, etc.) is ALWAYS copied verbatim.
proc LiSkipRootEntry uses ebx esi edi,nameW,verLeafW
 invoke lstrcmpiW,[nameW],liRootVersionsW
 test eax,eax
 jz .skip
 invoke lstrcmpiW,[nameW],liRootLibsW
 test eax,eax
 jz .skip
 invoke lstrcmpiW,[nameW],liRootAssetsW
 test eax,eax
 jz .skip
 invoke lstrcmpiW,[nameW],liRootLogsW
 test eax,eax
 jz .skip
 invoke lstrcmpiW,[nameW],liRootCrashW
 test eax,eax
 jz .skip
 invoke lstrcmpiW,[nameW],liPclDirW
 test eax,eax
 jz .skip
 invoke lstrcmpiW,[nameW],liHmclDirW
 test eax,eax
 jz .skip
 invoke lstrcmpiW,[nameW],liNativesDirW
 test eax,eax
 jz .skip
 invoke lstrcmpiW,[nameW],liRuntimeDirW
 test eax,eax
 jz .skip
 invoke lstrcmpiW,[nameW],liLauncherProfW
 test eax,eax
 jz .skip
 invoke lstrcmpiW,[nameW],liOffsetIniW
 test eax,eax
 jz .skip
 invoke lstrcmpiW,[nameW],liOffsetExeW
 test eax,eax
 jz .skip
 ; Skip offset-natives* directories
 invoke lstrlenW,[nameW]
 cmp eax,14
 jb .chkExt
 mov esi,[nameW]
 mov edi,liTmpPath3W
 mov ecx,14
 rep movsw
 mov word [edi],0
 invoke lstrcmpiW,liTmpPath3W,liOffsetNatPreW
 test eax,eax
 jz .skip
.chkExt:
 ; Skip executable/script extensions at root level
 invoke lstrlenW,[nameW]
 cmp eax,4
 jb .chkVer
 mov esi,[nameW]
 lea edi,[esi+eax*2-8]
 invoke lstrcmpiW,edi,liExeExtW
 test eax,eax
 jz .skip
 invoke lstrcmpiW,edi,liBatExtW
 test eax,eax
 jz .skip
 invoke lstrcmpiW,edi,liCmdExtW
 test eax,eax
 jz .skip
 invoke lstrcmpiW,edi,liPs1ExtW
 test eax,eax
 jz .skip
 invoke lstrcmpiW,edi,liVbsExtW
 test eax,eax
 jz .skip
.chkVer:
 ; Skip <verLeaf>.json, <verLeaf>.jar, and <verLeaf>-natives when copying from a PCL version dir
 cmp [verLeafW],0
 je .keep
 invoke lstrcpyW,liTmpPath3W,[verLeafW]
 invoke lstrcatW,liTmpPath3W,liJsonExtW
 invoke lstrcmpiW,[nameW],liTmpPath3W
 test eax,eax
 jz .skip
 invoke lstrcpyW,liTmpPath3W,[verLeafW]
 invoke lstrcatW,liTmpPath3W,liJarExtW
 invoke lstrcmpiW,[nameW],liTmpPath3W
 test eax,eax
 jz .skip
 invoke lstrcpyW,liTmpPath3W,[verLeafW]
 invoke lstrcatW,liTmpPath3W,liNatDashSuffixW
 invoke lstrcmpiW,[nameW],liTmpPath3W
 test eax,eax
 jz .skip
.keep:
 xor eax,eax
 ret
.skip:
 mov eax,1
 ret
endp

; Direct verbatim recursive directory copy for source launcher version files
; (mods, config, defaultconfigs, kubejs/assets, saves, resourcepacks, shaderpacks, options.txt...).
; Supports >260-char paths (\\?\), preserves empty directories, tolerates OneDrive / top-level
; junctions and locked files (session.lock), while never copying sensitive credentials.
proc LiCopyTree uses ebx esi edi,srcDirW,dstDirW,verLeafW,depth,noOverwrite
 locals
  find WIN32_FIND_DATAW
  subSrc rw 1024
  subDst rw 1024
  fh dd ?
  ok dd ?
 endl
 mov [fh],-1
 mov [ok],0
 cmp [depth],48
 ja .emptyOk
 stdcall LiCancelled
 test eax,eax
 jnz .done
 stdcall LiIsDir,[srcDirW]
 test eax,eax
 jz .emptyOk
 invoke lstrlenW,[srcDirW]
 cmp eax,1000
 ja .emptyOk
 invoke lstrlenW,[dstDirW]
 cmp eax,1000
 ja .emptyOk
 stdcall LiMakeWinPathW,[srcDirW],liWinSrcW
 invoke lstrcatW,liWinSrcW,liWildW
 invoke FindFirstFileW,liWinSrcW,addr find
 cmp eax,-1
 jne .opened
 invoke GetLastError
 cmp eax,2
 je .emptyOk
 cmp eax,3
 je .emptyOk
 cmp eax,18
 je .emptyOk
 jmp .done
.opened:
 mov [fh],eax
.entry:
 stdcall LiCancelled
 test eax,eax
 jnz .done
 cmp word [find.cFileName],'.'
 jne .chkSkip
 cmp word [find.cFileName+2],0
 je .next
 cmp word [find.cFileName+2],'.'
 jne .chkSkip
 cmp word [find.cFileName+4],0
 je .next
.chkSkip:
 ; Allow OneDrive cloud files/folders and top-level junctions (e.g. symlinked mods/);
 ; only skip deep symlink/mount-point directories to prevent cycles.
 test [find.dwFileAttributes],FILE_ATTRIBUTE_DIRECTORY
 jz .skipFileChk
 test [find.dwFileAttributes],400h
 jz .skipFileChk
 cmp [depth],2
 jb .skipFileChk
 cmp [find.dwReserved0],0A000000Ch
 je .next
 cmp [find.dwReserved0],0A0000003h
 je .next
.skipFileChk:
 stdcall LiSkipSensitive,addr find.cFileName
 test eax,eax
 jnz .next
 cmp [depth],0
 jne .buildPaths
 stdcall LiSkipRootEntry,addr find.cFileName,[verLeafW]
 test eax,eax
 jnz .next
.buildPaths:
 invoke lstrlenW,[srcDirW]
 mov ebx,eax
 invoke lstrlenW,addr find.cFileName
 add eax,ebx
 cmp eax,1010
 ja .next
 invoke lstrlenW,[dstDirW]
 mov ebx,eax
 invoke lstrlenW,addr find.cFileName
 add eax,ebx
 cmp eax,1010
 ja .next
 invoke lstrcpyW,addr subSrc,[srcDirW]
 invoke lstrcatW,addr subSrc,liSlashW
 invoke lstrcatW,addr subSrc,addr find.cFileName
 invoke lstrcpyW,addr subDst,[dstDirW]
 invoke lstrcatW,addr subDst,liSlashW
 invoke lstrcatW,addr subDst,addr find.cFileName
 test [find.dwFileAttributes],FILE_ATTRIBUTE_DIRECTORY
 jz .copyFile
 stdcall LiEnsureDirLong,addr subDst
 mov eax,[depth]
 inc eax
 stdcall LiCopyTree,addr subSrc,addr subDst,[verLeafW],eax,[noOverwrite]
 test eax,eax
 jz .done
 jmp .next
.copyFile:
 stdcall LiEnsureDirLong,[dstDirW]
 test eax,eax
 jz .done
 stdcall LiMakeWinPathW,addr subSrc,liWinSrcW
 stdcall LiMakeWinPathW,addr subDst,liWinDstW
 invoke CopyFileW,liWinSrcW,liWinDstW,[noOverwrite]
 test eax,eax
 jnz .copiedOk
 invoke GetLastError
 cmp [noOverwrite],0
 je .chkCopyErr
 cmp eax,80
 je .next
 cmp eax,183
 je .next
.chkCopyErr:
 cmp eax,32
 je .next
 cmp eax,33
 je .next
 cmp eax,5
 jne .done
 cmp [noOverwrite],0
 jne .next
 invoke SetFileAttributesW,liWinDstW,FILE_ATTRIBUTE_NORMAL
 invoke CopyFileW,liWinSrcW,liWinDstW,0
 test eax,eax
 jz .done
.copiedOk:
 inc [liCopiedFiles]
 inc [liDataFiles]
.next:
 invoke FindNextFileW,[fh],addr find
 test eax,eax
 jnz .entry
.emptyOk:
 mov [ok],1
.done:
 cmp [fh],-1
 je @f
 invoke FindClose,[fh]
@@:
 mov eax,[ok]
 ret
endp

; Convert slash-separated relative ASCII path to backslash UTF-16 and copy from srcRoot -> dstRoot.
proc LiCopyRelArtifact uses esi edi,relA,subDirW,srcRootW,dstRootW
 locals
  relW rw 512
  srcW rw 1024
  dstW rw 1024
 endl
 stdcall PSafePath,[relA]
 test eax,eax
 jz .bad
 invoke MultiByteToWideChar,65001,8,[relA],-1,addr relW,512
 test eax,eax
 jz .bad
 lea esi,[relW]
.slash:
 mov ax,[esi]
 test ax,ax
 jz .build
 cmp ax,'/'
 jne @f
 mov word [esi],92
@@:
 add esi,2
 jmp .slash
.build:
 invoke lstrcpyW,addr srcW,[srcRootW]
 invoke lstrcatW,addr srcW,[subDirW]
 invoke lstrcatW,addr srcW,liSlashW
 invoke lstrcatW,addr srcW,addr relW
 invoke lstrcpyW,addr dstW,[dstRootW]
 invoke lstrcatW,addr dstW,[subDirW]
 invoke lstrcatW,addr dstW,liSlashW
 invoke lstrcatW,addr dstW,addr relW
 stdcall LiCopyMissingFile,addr srcW,addr dstW
 ret
.bad:
 xor eax,eax
 ret
endp

; Invoke callback(relPathA, arg1, arg2) for every Forge/NeoForge/OFFSET runtime JAR
; stored outside version.json's libraries[] array (offsetRuntime + --fml.* processor outputs).
proc LiWalkExtraRuntimeLibs uses ebx esi edi,ctx,root,cbProc,arg1,arg2
 locals
  list dd ?
  cnt dd ?
  idx dd ?
  mcA rb 128
  mcpA rb 128
  neoFormA rb 128
  forgeA rb 128
  neoA rb 128
  relA rb 512
 endl
 ; 1. offsetRuntime[] array (created by OFFSET LoaderChange)
 stdcall JsonGet,[ctx],[root],liKeyRuntime
 test eax,eax
 jz .fmlFlags
 mov [list],eax
 stdcall JsonCount,[ctx],eax
 mov [cnt],eax
 mov [idx],0
.rtLoop:
 mov eax,[idx]
 cmp eax,[cnt]
 jae .fmlFlags
 stdcall JsonAt,[ctx],[list],[idx]
 stdcall JsonGet,[ctx],eax,liKeyPath
 stdcall JsonString,[ctx],eax,addr relA,512
 test eax,eax
 jz .rtNext
 stdcall [cbProc],addr relA,[arg1],[arg2]
.rtNext:
 inc [idx]
 jmp .rtLoop
.fmlFlags:
 if defined OFFSET_LOADER_CHANGE
 mov byte [mcA],0
 mov byte [mcpA],0
 mov byte [neoFormA],0
 mov byte [forgeA],0
 mov byte [neoA],0
 stdcall LcGameFlag,[ctx],liFlagMcA,addr mcA
 stdcall LcGameFlag,[ctx],liFlagMcpA,addr mcpA
 stdcall LcGameFlag,[ctx],liFlagNeoFormA,addr neoFormA
 stdcall LcGameFlag,[ctx],liFlagForgeA,addr forgeA
 stdcall LcGameFlag,[ctx],liFlagNeoA,addr neoA
 ; 2. Minecraft client-{srg,extra,slim} from mcVersion + mcpVersion
 cmp byte [mcA],0
 je .chkNeoVer
 cmp byte [mcpA],0
 je .chkNeoForm
 cinvoke wsprintfA,addr relA,liFmtMcSrgA,addr mcA,addr mcpA,addr mcA,addr mcpA
 stdcall [cbProc],addr relA,[arg1],[arg2]
 cinvoke wsprintfA,addr relA,liFmtMcExtraA,addr mcA,addr mcpA,addr mcA,addr mcpA
 stdcall [cbProc],addr relA,[arg1],[arg2]
 cinvoke wsprintfA,addr relA,liFmtMcSlimA,addr mcA,addr mcpA,addr mcA,addr mcpA
 stdcall [cbProc],addr relA,[arg1],[arg2]
.chkNeoForm:
 cmp byte [neoFormA],0
 je .chkForgeVer
 cinvoke wsprintfA,addr relA,liFmtMcSrgA,addr mcA,addr neoFormA,addr mcA,addr neoFormA
 stdcall [cbProc],addr relA,[arg1],[arg2]
 cinvoke wsprintfA,addr relA,liFmtMcExtraA,addr mcA,addr neoFormA,addr mcA,addr neoFormA
 stdcall [cbProc],addr relA,[arg1],[arg2]
 cinvoke wsprintfA,addr relA,liFmtMcSlimA,addr mcA,addr neoFormA,addr mcA,addr neoFormA
 stdcall [cbProc],addr relA,[arg1],[arg2]
.chkForgeVer:
 cmp byte [forgeA],0
 je .chkNeoVer
 ; 3. Forge FML runtime jars (forge-client, forge-universal, fmlcore, javafmllanguage, lowcodelanguage, mclanguage)
 cinvoke wsprintfA,addr relA,liFmtFgClientA,addr mcA,addr forgeA,addr mcA,addr forgeA
 stdcall [cbProc],addr relA,[arg1],[arg2]
 cinvoke wsprintfA,addr relA,liFmtFgUnivA,addr mcA,addr forgeA,addr mcA,addr forgeA
 stdcall [cbProc],addr relA,[arg1],[arg2]
 cinvoke wsprintfA,addr relA,liFmtFgCoreA,addr mcA,addr forgeA,addr mcA,addr forgeA
 stdcall [cbProc],addr relA,[arg1],[arg2]
 cinvoke wsprintfA,addr relA,liFmtFgJavaA,addr mcA,addr forgeA,addr mcA,addr forgeA
 stdcall [cbProc],addr relA,[arg1],[arg2]
 cinvoke wsprintfA,addr relA,liFmtFgLowA,addr mcA,addr forgeA,addr mcA,addr forgeA
 stdcall [cbProc],addr relA,[arg1],[arg2]
 cinvoke wsprintfA,addr relA,liFmtFgMcLangA,addr mcA,addr forgeA,addr mcA,addr forgeA
 stdcall [cbProc],addr relA,[arg1],[arg2]
 ; Also cover legacy NeoForge 1.20.1 (47.1.x under net/neoforged)
 cinvoke wsprintfA,addr relA,liFmtNeoLgCliA,addr mcA,addr forgeA,addr mcA,addr forgeA
 stdcall [cbProc],addr relA,[arg1],[arg2]
 cinvoke wsprintfA,addr relA,liFmtNeoLgUnivA,addr mcA,addr forgeA,addr mcA,addr forgeA
 stdcall [cbProc],addr relA,[arg1],[arg2]
 cinvoke wsprintfA,addr relA,liFmtNeoLgCoreA,addr mcA,addr forgeA,addr mcA,addr forgeA
 stdcall [cbProc],addr relA,[arg1],[arg2]
 cinvoke wsprintfA,addr relA,liFmtNeoLgJavaA,addr mcA,addr forgeA,addr mcA,addr forgeA
 stdcall [cbProc],addr relA,[arg1],[arg2]
 cinvoke wsprintfA,addr relA,liFmtNeoLgLowA,addr mcA,addr forgeA,addr mcA,addr forgeA
 stdcall [cbProc],addr relA,[arg1],[arg2]
 cinvoke wsprintfA,addr relA,liFmtNeoLgMcA,addr mcA,addr forgeA,addr mcA,addr forgeA
 stdcall [cbProc],addr relA,[arg1],[arg2]
.chkNeoVer:
 cmp byte [neoA],0
 je .done
 ; 4. Modern NeoForge runtime jars (neoforge-client, neoforge-universal, minecraft-client-patched)
 cinvoke wsprintfA,addr relA,liFmtNeoClientA,addr neoA,addr neoA
 stdcall [cbProc],addr relA,[arg1],[arg2]
 cinvoke wsprintfA,addr relA,liFmtNeoUnivA,addr neoA,addr neoA
 stdcall [cbProc],addr relA,[arg1],[arg2]
 cinvoke wsprintfA,addr relA,liFmtNeoPatchA,addr neoA,addr neoA
 stdcall [cbProc],addr relA,[arg1],[arg2]
 end if
.done:
 ret
endp

; Callback adapter for LiCopyVersionLibrariesAndAssets -> LiCopyRelArtifact
proc LiCopyExtraCb,relA,srcMcRootW,dstStageW
 stdcall LiCopyRelArtifact,[relA],liLibrariesW,[srcMcRootW],[dstStageW]
 ret
endp

; Copy existing native DLL folder (offset-natives or <leaf>-natives) into dstVerDir\offset-natives.
; Returns 1 if a native dir was found and copied, 0 otherwise.
proc LiCopyVersionNatives uses ebx esi edi,srcVerDirW,leafW,dstVerDirW
 locals
  srcNat rw 1024
  dstNat rw 1024
 endl
 invoke lstrcpyW,addr dstNat,[dstVerDirW]
 invoke lstrcatW,addr dstNat,eNativesSuffix
 ; Try <srcVerDir>\offset-natives first
 invoke lstrcpyW,addr srcNat,[srcVerDirW]
 invoke lstrcatW,addr srcNat,eNativesSuffix
 stdcall LiIsDir,addr srcNat
 test eax,eax
 jnz .doCopy
 ; Try <srcVerDir>\<leaf>-natives (PCL / HMCL / Vanilla naming)
 invoke lstrcpyW,addr srcNat,[srcVerDirW]
 invoke lstrcatW,addr srcNat,liSlashW
 invoke lstrcatW,addr srcNat,[leafW]
 invoke lstrcatW,addr srcNat,liNatDashSuffixW
 stdcall LiIsDir,addr srcNat
 test eax,eax
 jz .none
.doCopy:
 stdcall LiCopyTree,addr srcNat,addr dstNat,0,1,0
 mov eax,1
 ret
.none:
 xor eax,eax
 ret
endp

; Copy all libraries & assets referenced by jsonPathW from srcMcRootW to dstStageW.
; Tracks liMissingLibs and liMissingAssets so caller knows if network fallback is needed.
proc LiCopyVersionLibrariesAndAssets uses ebx esi edi,jsonPathW,srcMcRootW,dstStageW
 locals
  text dd ?
  ctx dd ?
  root dd ?
  list dd ?
  cnt dd ?
  idx dd ?
  lib dd ?
  dls dd ?
  art dd ?
  cls dd ?
  idxText dd ?
  idxCtx dd ?
  idxRoot dd ?
  objs dd ?
  objCnt dd ?
  objIdx dd ?
  hashA rb 64
  relA rb 128
  idxSrcW rw 1024
  idxDstW rw 1024
  idxIdW rw 128
  ok dd ?
 endl
 mov [text],0
 mov [ctx],0
 mov [idxText],0
 mov [idxCtx],0
 mov [liMissingLibs],0
 mov [liMissingAssets],0
 mov [liHasNatives],0
 mov [ok],0
 cmp [srcMcRootW],0
 je .noCache
 mov esi,[srcMcRootW]
 cmp word [esi],0
 jne .readJson
.noCache:
 mov [liMissingLibs],1
 mov [liMissingAssets],1
 mov eax,1
 ret
.readJson:
 stdcall EReadFile,[jsonPathW]
 test eax,eax
 jz .done
 mov [text],eax
 stdcall JsonParse,eax
 test eax,eax
 jz .done
 mov [ctx],eax
 stdcall JsonRoot,eax
 test eax,eax
 jz .done
 mov [root],eax
 ; 1. Copy referenced libraries
 stdcall JsonGet,[ctx],[root],liKeyLibraries
 test eax,eax
 jz .assets
 mov [list],eax
 stdcall JsonCount,[ctx],eax
 mov [cnt],eax
 mov [idx],0
.libLoop:
 mov eax,[idx]
 cmp eax,[cnt]
 jae .assets
 stdcall LiCancelled
 test eax,eax
 jnz .done
 stdcall JsonAt,[ctx],[list],[idx]
 mov [lib],eax
 stdcall EAllowed,[ctx],eax
 test eax,eax
 jz .nextLib
 stdcall JsonGet,[ctx],[lib],liKeyDownloads
 mov [dls],eax
 stdcall JsonGet,[ctx],eax,liKeyArtifact
 mov [art],eax
 test eax,eax
 jz .tryMavenName
 stdcall JsonGet,[ctx],eax,liKeyPath
 stdcall JsonString,[ctx],eax,liTmpA,1024
 test eax,eax
 jz .tryMavenName
 stdcall LiCopyRelArtifact,liTmpA,liLibrariesW,[srcMcRootW],[dstStageW]
 test eax,eax
 jnz .chkNative
 inc [liMissingLibs]
 jmp .chkNative
.tryMavenName:
 stdcall JsonGet,[ctx],[lib],liKeyName
 stdcall JsonString,[ctx],eax,pName,512
 test eax,eax
 jz .chkNative
 stdcall PMavenParse,pName
 test eax,eax
 jz .chkNative
 stdcall PMavenPath
 test eax,eax
 jz .chkNative
 stdcall LiCopyRelArtifact,pRel,liLibrariesW,[srcMcRootW],[dstStageW]
 test eax,eax
 jnz .chkNative
 inc [liMissingLibs]
.chkNative:
 cmp [dls],0
 je .nextLib
 stdcall JsonGet,[ctx],[dls],liKeyClassifiers
 test eax,eax
 jz .nextLib
 mov [cls],eax
 stdcall JsonGet,[ctx],eax,liKeyNatWin
 test eax,eax
 jnz .copyNat
 stdcall JsonGet,[ctx],[cls],liKeyNatWin64
 test eax,eax
 jz .nextLib
.copyNat:
 mov [liHasNatives],1
 stdcall JsonGet,[ctx],eax,liKeyPath
 stdcall JsonString,[ctx],eax,liTmpA,1024
 test eax,eax
 jz .nextLib
 stdcall LiCopyRelArtifact,liTmpA,liLibrariesW,[srcMcRootW],[dstStageW]
.nextLib:
 inc [idx]
 jmp .libLoop
.assets:
 ; 1b. Copy Forge/NeoForge/OFFSET FML runtime JARs stored outside libraries[]
 stdcall LiWalkExtraRuntimeLibs,[ctx],[root],LiCopyExtraCb,[srcMcRootW],[dstStageW]
 ; 2. Copy referenced asset index + objects
 stdcall JsonGet,[ctx],[root],liKeyAssetIdx
 test eax,eax
 jz .doneOk
 stdcall JsonGet,[ctx],eax,liKeyId
 stdcall JsonString,[ctx],eax,liTmp2A,128
 test eax,eax
 jz .doneOk
 invoke MultiByteToWideChar,65001,8,liTmp2A,-1,addr idxIdW,128
 test eax,eax
 jz .doneOk
 invoke lstrcpyW,addr idxSrcW,[srcMcRootW]
 invoke lstrcatW,addr idxSrcW,liIndexesW
 invoke lstrcatW,addr idxSrcW,addr idxIdW
 invoke lstrcatW,addr idxSrcW,liJsonExtW
 invoke lstrcpyW,addr idxDstW,[dstStageW]
 invoke lstrcatW,addr idxDstW,liIndexesW
 invoke lstrcatW,addr idxDstW,addr idxIdW
 invoke lstrcatW,addr idxDstW,liJsonExtW
 stdcall LiCopyMissingFile,addr idxSrcW,addr idxDstW
 test eax,eax
 jz .missAssetIdx
 stdcall EReadFile,addr idxSrcW
 test eax,eax
 jz .doneOk
 mov [idxText],eax
 stdcall JsonParse,eax
 test eax,eax
 jz .doneOk
 mov [idxCtx],eax
 stdcall JsonRoot,eax
 test eax,eax
 jz .doneOk
 mov [idxRoot],eax
 stdcall JsonGet,[idxCtx],[idxRoot],liKeyObjects
 test eax,eax
 jz .doneOk
 mov [objs],eax
 stdcall JsonCount,[idxCtx],eax
 mov [objCnt],eax
 mov [objIdx],0
.objLoop:
 mov eax,[objIdx]
 cmp eax,[objCnt]
 jae .doneOk
 stdcall LiCancelled
 test eax,eax
 jnz .done
 stdcall JsonValueAt,[idxCtx],[objs],[objIdx]
 test eax,eax
 jz .nextObj
 stdcall JsonGet,[idxCtx],eax,liKeyHash
 stdcall JsonString,[idxCtx],eax,addr hashA,64
 cmp eax,40
 jne .nextObj
 ; Build objects/<hh>/<hash>
 mov al,byte [hashA]
 mov byte [relA],al
 mov al,byte [hashA+1]
 mov byte [relA+1],al
 mov byte [relA+2],'/'
 lea eax,[relA+3]
 invoke lstrcpyA,eax,addr hashA
 invoke MultiByteToWideChar,65001,8,addr relA,-1,addr idxIdW,128
 test eax,eax
 jz .nextObj
 ; Convert '/' to '\'
 mov word [idxIdW+4],92
 invoke lstrcpyW,addr idxSrcW,[srcMcRootW]
 invoke lstrcatW,addr idxSrcW,liObjectsW
 invoke lstrcatW,addr idxSrcW,addr idxIdW
 invoke lstrcpyW,addr idxDstW,[dstStageW]
 invoke lstrcatW,addr idxDstW,liObjectsW
 invoke lstrcatW,addr idxDstW,addr idxIdW
 stdcall LiCopyMissingFile,addr idxSrcW,addr idxDstW
 test eax,eax
 jnz .nextObj
 inc [liMissingAssets]
.nextObj:
 inc [objIdx]
 jmp .objLoop
.missAssetIdx:
 inc [liMissingAssets]
.doneOk:
 mov [ok],1
.done:
 cmp [idxCtx],0
 je @f
 stdcall JsonFree,[idxCtx]
@@:
 stdcall FreeMem,[idxText]
 cmp [ctx],0
 je @f
 stdcall JsonFree,[ctx]
@@:
 stdcall FreeMem,[text]
 mov eax,[ok]
 ret
endp

; Check if a PCL/.minecraft version folder is directly standalone-launchable by OFFSET.
; Rejects unmerged HMCL/PCL2 patches[] profiles whose top-level mainClass is still Vanilla
; when a modloader was detected, so LiImportIndex installs the real modloader cleanly!
proc LiCheckDirectStandalone uses ebx esi edi,verDirW,leafW,expectedLoaderKind
 locals
  pathW rw 1024
  mainA rb 256
  libNameA rb 256
  text dd ?
  ctx dd ?
  root dd ?
  list dd ?
  cnt dd ?
  idx dd ?
  lib dd ?
  needTopLoader dd ?
  hasTopLoader dd ?
  ok dd ?
 endl
 mov [text],0
 mov [ctx],0
 mov [needTopLoader],0
 mov [hasTopLoader],0
 mov [ok],0
 ; Must have <ver>.jar
 invoke lstrcpyW,addr pathW,[verDirW]
 invoke lstrcatW,addr pathW,liSlashW
 invoke lstrcatW,addr pathW,[leafW]
 invoke lstrcatW,addr pathW,liJarExtW
 stdcall LiIsFile,addr pathW
 test eax,eax
 jz .done
 ; Open <ver>.json
 invoke lstrcpyW,addr pathW,[verDirW]
 invoke lstrcatW,addr pathW,liSlashW
 invoke lstrcatW,addr pathW,[leafW]
 invoke lstrcatW,addr pathW,liJsonExtW
 stdcall EReadFile,addr pathW
 test eax,eax
 jz .done
 mov [text],eax
 stdcall JsonParse,eax
 test eax,eax
 jz .done
 mov [ctx],eax
 stdcall JsonRoot,eax
 test eax,eax
 jz .done
 mov [root],eax
 ; Must NOT inherit another version
 stdcall JsonGet,[ctx],[root],liKeyInherits
 test eax,eax
 jnz .done
 ; Must have modern arguments (jvm or game) OR legacy minecraftArguments, plus mainClass
 stdcall JsonGet,[ctx],[root],liKeyArguments
 test eax,eax
 jnz .chkMain
 stdcall JsonGet,[ctx],[root],liKeyMcArgs
 test eax,eax
 jz .done
.chkMain:
 stdcall JsonGet,[ctx],[root],liKeyMain
 test eax,eax
 jz .done
 stdcall JsonString,[ctx],eax,addr mainA,256
 test eax,eax
 jz .done
 ; Critical: if a modloader was detected (e.g. via HMCL/PCL2 patches[]) yet top-level
 ; mainClass is still Vanilla net.minecraft.client.main.Main, this profile is NOT merged!
 ; Must return 0 so LiImportIndex installs the real Forge/Fabric/NeoForge/Quilt loader.
 cmp [expectedLoaderKind],0
 je .chkLibs
 invoke lstrcmpiA,addr mainA,liVanillaMainA
 test eax,eax
 jz .done
 ; If HMCL/PCL2 patches[] is present alongside a modloader, require top-level
 ; libraries or --fml.* flags to actually contain the merged modloader (not vanilla-only).
 stdcall JsonGet,[ctx],[root],liKeyPatches
 test eax,eax
 jz .chkLibs
 mov [needTopLoader],1
.chkLibs:
 ; Every allowed library must have downloads.artifact.path, classifiers, or a valid Maven name
 stdcall JsonGet,[ctx],[root],liKeyLibraries
 test eax,eax
 jz .done
 mov [list],eax
 stdcall JsonCount,[ctx],eax
 test eax,eax
 jz .done
 mov [cnt],eax
 mov [idx],0
.libLoop:
 mov eax,[idx]
 cmp eax,[cnt]
 jae .verifyTopLoader
 stdcall JsonAt,[ctx],[list],eax
 mov [lib],eax
 stdcall EAllowed,[ctx],eax
 test eax,eax
 jz .nextLib
 cmp [needTopLoader],0
 je .chkLibShape
 cmp [hasTopLoader],0
 jne .chkLibShape
 stdcall JsonGet,[ctx],[lib],liKeyName
 stdcall JsonString,[ctx],eax,addr libNameA,256
 test eax,eax
 jz .chkLibShape
 xor ebx,ebx
.topPrefLoop:
 cmp ebx,4
 jae .topModernForge
 stdcall VsPrefix,addr libNameA,dword [pePrefixes+ebx*4]
 test eax,eax
 jnz .markTopLoader
 inc ebx
 jmp .topPrefLoop
.topModernForge:
 stdcall VsPrefix,addr libNameA,vsForgeFmlA
 test eax,eax
 jnz .markTopLoader
 stdcall VsPrefix,addr libNameA,vsNeoLegacyA
 test eax,eax
 jz .chkLibShape
.markTopLoader:
 mov [hasTopLoader],1
.chkLibShape:
 stdcall JsonGet,[ctx],[lib],liKeyDownloads
 test eax,eax
 jz .chkNameOnly
 mov ebx,eax
 stdcall JsonGet,[ctx],ebx,liKeyArtifact
 test eax,eax
 jnz .hasArt
 ; Natives-only entry with classifiers is also valid
 stdcall JsonGet,[ctx],ebx,liKeyClassifiers
 test eax,eax
 jz .chkNameOnly
 jmp .nextLib
.hasArt:
 stdcall JsonGet,[ctx],eax,liKeyPath
 test eax,eax
 jnz .nextLib
.chkNameOnly:
 stdcall JsonGet,[ctx],[lib],liKeyName
 test eax,eax
 jz .done
.nextLib:
 inc [idx]
 jmp .libLoop
.verifyTopLoader:
 cmp [needTopLoader],0
 je .good
 cmp [hasTopLoader],0
 jne .good
 if defined OFFSET_LOADER_CHANGE
 stdcall LcGameFlag,[ctx],liFlagForgeA,addr libNameA
 test eax,eax
 jnz .good
 stdcall LcGameFlag,[ctx],liFlagNeoA,addr libNameA
 test eax,eax
 jnz .good
 end if
 jmp .done
.good:
 mov [ok],1
.done:
 cmp [ctx],0
 je @f
 stdcall JsonFree,[ctx]
@@:
 stdcall FreeMem,[text]
 mov eax,[ok]
 ret
endp

; Copy version JSON to dstJsonW, rewriting top-level "id" string value to newIdA if needed.
proc LiCopyAndRewriteId uses ebx esi edi,srcJsonW,dstJsonW,newIdA
 locals
  text dd ?
  ctx dd ?
  root dd ?
  idTok dd ?
  outBuf dd ?
  fh dd ?
  wrote dd ?
  prefixLen dd ?
  suffixPtr dd ?
  suffixLen dd ?
  newLen dd ?
  totalLen dd ?
  ok dd ?
 endl
 mov [text],0
 mov [ctx],0
 mov [outBuf],0
 mov [fh],-1
 mov [ok],0
 stdcall EReadFile,[srcJsonW]
 test eax,eax
 jz .done
 mov [text],eax
 stdcall JsonParse,eax
 test eax,eax
 jz .done
 mov [ctx],eax
 stdcall JsonRoot,eax
 test eax,eax
 jz .done
 mov [root],eax
 stdcall JsonGet,[ctx],[root],liKeyId
 test eax,eax
 jz .done
 cmp dword [eax],J_STR
 jne .done
 mov [idTok],eax
 stdcall JsonString,[ctx],eax,liTmp2A,128
 invoke lstrcmpA,liTmp2A,[newIdA]
 test eax,eax
 jnz .rewrite
 ; ID already matches: direct copy
 invoke CopyFileW,[srcJsonW],[dstJsonW],0
 mov [ok],eax
 jmp .done
.rewrite:
 mov esi,[idTok]
 mov eax,[esi+4] ; start of id string content inside [text]
 sub eax,[text]
 mov [prefixLen],eax
 mov edx,[esi+4]
 add edx,[esi+8]
 mov [suffixPtr],edx
 invoke lstrlenA,edx
 mov [suffixLen],eax
 invoke lstrlenA,[newIdA]
 mov [newLen],eax
 add eax,[prefixLen]
 add eax,[suffixLen]
 mov [totalLen],eax
 inc eax
 mov ebx,eax
 invoke GetProcessHeap
 invoke HeapAlloc,eax,0,ebx
 test eax,eax
 jz .done
 mov [outBuf],eax
 mov edi,eax
 mov esi,[text]
 mov ecx,[prefixLen]
 rep movsb
 mov esi,[newIdA]
 mov ecx,[newLen]
 rep movsb
 mov esi,[suffixPtr]
 mov ecx,[suffixLen]
 rep movsb
 mov byte [edi],0
 invoke CreateFileW,[dstJsonW],GENERIC_WRITE,0,0,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,0
 cmp eax,-1
 je .done
 mov [fh],eax
 invoke WriteFile,[fh],[outBuf],[totalLen],addr wrote,0
 test eax,eax
 jz .done
 mov eax,[wrote]
 cmp eax,[totalLen]
 jne .done
 mov [ok],1
.done:
 cmp [fh],-1
 je @f
 invoke CloseHandle,[fh]
@@:
 stdcall FreeMem,[outBuf]
 cmp [ctx],0
 je @f
 stdcall JsonFree,[ctx]
@@:
 stdcall FreeMem,[text]
 mov eax,[ok]
 ret
endp

; Produce an ASCII-safe OFFSET version id (VsSafeId) from nameA.
proc LiMakeSafeVersionId uses esi edi,nameA,baseA,outIdA
 stdcall VsSafeId,[nameA]
 test eax,eax
 jz .sanitize
 invoke lstrcpyA,[outIdA],[nameA]
 ret
.sanitize:
 mov esi,[nameA]
 mov edi,[outIdA]
 xor ecx,ecx
.loop:
 lodsb
 test al,al
 jz .endClean
 cmp ecx,80
 jae .endClean
 cmp al,'0'
 jb .dash
 cmp al,'9'
 jbe .put
 cmp al,'A'
 jb .dash
 cmp al,'Z'
 jbe .put
 cmp al,'_'
 je .put
 cmp al,'a'
 jb .dash
 cmp al,'z'
 jbe .put
 cmp al,'-'
 je .put
 cmp al,'.'
 je .put
.dash:
 mov al,'-'
.put:
 stosb
 inc ecx
 jmp .loop
.endClean:
 mov byte [edi],0
 ; Strip leading/trailing dots or dashes
 mov esi,[outIdA]
.trimLead:
 mov al,[esi]
 cmp al,'-'
 je .advL
 cmp al,'.'
 je .advL
 jmp .copyTrim
.advL:
 inc esi
 jmp .trimLead
.copyTrim:
 cmp esi,[outIdA]
 je .trimEnd
 invoke lstrcpyA,[outIdA],esi
.trimEnd:
 invoke lstrlenA,[outIdA]
 mov edi,[outIdA]
.trimR:
 test eax,eax
 jz .chkValid
 cmp byte [edi+eax-1],'.'
 je .cutR
 cmp byte [edi+eax-1],'-'
 je .cutR
 jmp .chkValid
.cutR:
 dec eax
 mov byte [edi+eax],0
 jmp .trimR
.chkValid:
 stdcall VsSafeId,[outIdA]
 test eax,eax
 jnz .done
 ; Fallback: base version or 'imported-mc'
 cmp [baseA],0
 je .defId
 stdcall VsSafeId,[baseA]
 test eax,eax
 jz .defId
 invoke lstrcpyA,[outIdA],[baseA]
 ret
.defId:
 invoke lstrcpyA,[outIdA],liFallbackIdA
.done:
 ret
endp

; Recursively remove staging / modpack folder without following symlinks (long-path safe).
proc LiRemoveTree uses ebx esi edi,dirW,depth
 locals
  find WIN32_FIND_DATAW
  child rw 1024
  fh dd ?
 endl
 mov [fh],-1
 cmp [depth],48
 ja .done
 stdcall LiMakeWinPathW,[dirW],liWinSrcW
 invoke GetFileAttributesW,liWinSrcW
 cmp eax,-1
 je .done
 test eax,400h
 jnz .done
 test eax,FILE_ATTRIBUTE_DIRECTORY
 jz .done
 invoke lstrcatW,liWinSrcW,liWildW
 invoke FindFirstFileW,liWinSrcW,addr find
 cmp eax,-1
 je .rmDir
 mov [fh],eax
.loop:
 cmp word [find.cFileName],'.'
 jne .del
 cmp word [find.cFileName+2],0
 je .next
 cmp word [find.cFileName+2],'.'
 jne .del
 cmp word [find.cFileName+4],0
 je .next
.del:
 invoke lstrlenW,[dirW]
 mov ebx,eax
 invoke lstrlenW,addr find.cFileName
 add eax,ebx
 cmp eax,1010
 ja .next
 invoke lstrcpyW,addr child,[dirW]
 invoke lstrcatW,addr child,liSlashW
 invoke lstrcatW,addr child,addr find.cFileName
 test [find.dwFileAttributes],400h
 jnz .next
 test [find.dwFileAttributes],FILE_ATTRIBUTE_DIRECTORY
 jz .file
 mov eax,[depth]
 inc eax
 stdcall LiRemoveTree,addr child,eax
 jmp .next
.file:
 stdcall LiMakeWinPathW,addr child,liWinDstW
 invoke SetFileAttributesW,liWinDstW,FILE_ATTRIBUTE_NORMAL
 invoke DeleteFileW,liWinDstW
.next:
 invoke FindNextFileW,[fh],addr find
 test eax,eax
 jnz .loop
 invoke FindClose,[fh]
.rmDir:
 stdcall LiMakeWinPathW,[dirW],liWinDstW
 invoke SetFileAttributesW,liWinDstW,FILE_ATTRIBUTE_NORMAL
 invoke RemoveDirectoryW,liWinDstW
.done:
 ret
endp

; Import selected item liItems[index] into <packRoot>\<targetFolderW> as a standalone OFFSET instance.
proc LiImportIndex uses ebx esi edi,index,targetFolderW
 locals
  savedGame rw 1024
  savedVer rb 128
  verIdW rw 128
  dstVerDir rw 1024
  srcJson rw 1024
  dstJson rw 1024
  srcJar rw 1024
  dstJar rw 1024
  rec dd ?
  ok dd ?
 endl
 mov [ok],0
 mov [liResult],0
 mov [liCopiedFiles],0
 mov eax,[index]
 cmp eax,[liCount]
 jae .badSel
 imul eax,LI_STRIDE
 lea esi,[liItems+eax]
 mov [rec],esi
 invoke lstrcpyW,addr savedGame,gameDir
 invoke lstrcpyA,addr savedVer,selectedVersion
 stdcall PackImportLeafSafe,[targetFolderW]
 test eax,eax
 jz .badDest
 stdcall EnsureDirectory,packRoot
 test eax,eax
 jz .badDest
 invoke lstrcpyW,pkDestination,packRoot
 invoke lstrcatW,pkDestination,liSlashW
 invoke lstrcatW,pkDestination,[targetFolderW]
 ; Destination must not already exist
 invoke GetFileAttributesW,pkDestination
 cmp eax,-1
 jne .badDest
 invoke lstrcpyW,pkStage,pkDestination
 invoke lstrcatW,pkStage,pkStageSuffix
 invoke GetFileAttributesW,pkStage
 cmp eax,-1
 jne .badDest
 stdcall EnsureDirectory,pkStage
 test eax,eax
 jz .badDest
 stdcall SetStatusA,liMsgImportStart
 mov esi,[rec]
 lea eax,[esi+LI_NAME_A]
 invoke lstrcpyA,packInstalledName,eax
 stdcall PkQuoteInstalledName
 mov [pkSkippedCount],0
 ; Branch: PCL direct standalone vs Prism / Loader-normalized import
 cmp dword [esi+LI_TYPE],LI_TYPE_PCL
 jne .loaderInstall
 lea eax,[esi+LI_SRC_DIR_W]
 lea ebx,[esi+LI_VER_LEAF_W]
 stdcall LiCheckDirectStandalone,eax,ebx,dword [esi+LI_LOADER_KIND]
 test eax,eax
 jz .loaderInstall
 ; ---- Direct complete standalone import (100% offline-capable!) ----
 mov esi,[rec]
 lea eax,[esi+LI_NAME_A]
 lea ebx,[esi+LI_BASE_A]
 stdcall LiMakeSafeVersionId,eax,ebx,packInstalledVersion
 ; If name had no safe ASCII (e.g. Chinese folder name) and fell back to bare baseA while
 ; a modloader is present, label the version id <base>-<loader>-<ver> instead of bare <base>!
 mov esi,[rec]
 mov edx,dword [esi+LI_LOADER_KIND]
 test edx,edx
 jz .idReady
 cmp edx,4
 ja .idReady
 lea eax,[esi+LI_BASE_A]
 invoke lstrcmpiA,packInstalledVersion,eax
 test eax,eax
 jnz .idReady
 mov ecx,dword [liLoaderTagsA+edx*4]
 lea ebx,[esi+LI_BASE_A]
 lea eax,[esi+LI_LOADER_A]
 cmp byte [eax],0
 je .idNoVer
 cinvoke wsprintfA,liTmp2A,liFmtLoaderIdA,ebx,ecx,eax
 jmp .chkLoaderId
.idNoVer:
 cinvoke wsprintfA,liTmp2A,liFmtLoaderNoVA,ebx,ecx
.chkLoaderId:
 stdcall VsSafeId,liTmp2A
 test eax,eax
 jz .idReady
 invoke lstrcpyA,packInstalledVersion,liTmp2A
.idReady:
 invoke MultiByteToWideChar,65001,8,packInstalledVersion,-1,addr verIdW,128
 test eax,eax
 jz .fail
 invoke lstrcpyW,addr dstVerDir,pkStage
 invoke lstrcatW,addr dstVerDir,eVersions
 invoke lstrcatW,addr dstVerDir,addr verIdW
 stdcall EnsureDirectory,addr dstVerDir
 test eax,eax
 jz .fail
 ; Source JSON & JAR
 mov esi,[rec]
 lea eax,[esi+LI_SRC_DIR_W]
 invoke lstrcpyW,addr srcJson,eax
 invoke lstrcatW,addr srcJson,liSlashW
 lea eax,[esi+LI_VER_LEAF_W]
 invoke lstrcatW,addr srcJson,eax
 invoke lstrcpyW,addr srcJar,addr srcJson
 invoke lstrcatW,addr srcJson,liJsonExtW
 invoke lstrcatW,addr srcJar,liJarExtW
 ; Destination JSON & JAR
 invoke lstrcpyW,addr dstJson,addr dstVerDir
 invoke lstrcatW,addr dstJson,liSlashW
 invoke lstrcatW,addr dstJson,addr verIdW
 invoke lstrcpyW,addr dstJar,addr dstJson
 invoke lstrcatW,addr dstJson,liJsonExtW
 invoke lstrcatW,addr dstJar,liJarExtW
 stdcall LiCopyAndRewriteId,addr srcJson,addr dstJson,packInstalledVersion
 test eax,eax
 jz .fail
 invoke CopyFileW,addr srcJar,addr dstJar,0
 test eax,eax
 jz .fail
 stdcall SetStatusA,liMsgCopyLibs
 stdcall LiCopyVersionLibrariesAndAssets,addr srcJson,liCacheRootW,pkStage
 test eax,eax
 jz .fail
 ; Copy extracted natives if present in source version folder; if classifiers exist and no
 ; natives dir was copied, trigger EInstallLibraries so EExtractNative unpacks LWJGL DLLs.
 mov esi,[rec]
 lea eax,[esi+LI_SRC_DIR_W]
 lea ebx,[esi+LI_VER_LEAF_W]
 stdcall LiCopyVersionNatives,eax,ebx,addr dstVerDir
 test eax,eax
 jnz .chkMissing
 cmp [liHasNatives],0
 je .chkMissing
 inc [liMissingLibs]
.chkMissing:
 ; If any library or asset was missing locally, fetch/extract only missing ones via Engine
 cmp [liMissingLibs],0
 jne .fetchMissing
 cmp [liMissingAssets],0
 je .copyGameData
.fetchMissing:
 invoke lstrcpyW,gameDir,pkStage
 invoke lstrcpyA,selectedVersion,packInstalledVersion
 lea eax,[savedGame]
 mov [mcsPackCache],eax
 stdcall EValidateVersion
 test eax,eax
 jz .fetchDone
 stdcall EBuildPaths
 stdcall ELoadMetadata
 test eax,eax
 jz .fetchDone
 cmp [liMissingLibs],0
 je .chkMissingAssets
 stdcall EInstallLibraries
 test eax,eax
 jz .fetchFail
.chkMissingAssets:
 cmp [liMissingAssets],0
 je .fetchDone
 stdcall EInstallAssets
 test eax,eax
 jz .fetchFail
.fetchDone:
 mov [mcsPackCache],0
 stdcall ECleanup
 jmp .copyGameData
.fetchFail:
 mov [mcsPackCache],0
 stdcall ECleanup
 jmp .fail
.loaderInstall:
 ; ---- Prism instance OR inherited/non-standalone PCL version ----
 mov esi,[rec]
 lea eax,[esi+LI_BASE_A]
 cmp byte [eax],0
 je .fail
 invoke lstrcpyA,pkBase,eax
 mov eax,dword [esi+LI_LOADER_KIND]
 mov [pkLoaderKind],eax
 lea eax,[esi+LI_LOADER_A]
 invoke lstrcpyA,pkLoader,eax
 ; Point mcsPackCache at source launcher root so official libraries/assets copy locally!
 cmp word [liCacheRootW],0
 jne .useSrcCache
 lea eax,[savedGame]
 jmp .setCache
.useSrcCache:
 mov eax,liCacheRootW
.setCache:
 mov [mcsPackCache],eax
 stdcall PkInstallGame
 mov [mcsPackCache],0
 test eax,eax
 jz .fail
.copyGameData:
 stdcall LiCancelled
 test eax,eax
 jnz .cancel
 stdcall SetStatusA,liMsgCopyData
 mov [liDataFiles],0
 mov esi,[rec]
 lea eax,[esi+LI_DATA_DIR_W]
 lea ebx,[esi+LI_VER_LEAF_W]
 cmp dword [esi+LI_TYPE],LI_TYPE_PRISM
 jne @f
 xor ebx,ebx
@@:
 ; 1. Direct verbatim copy of primary version/instance data folder (mods, config, kubejs, saves, etc.)
 stdcall LiCopyTree,eax,pkStage,ebx,0,0
 test eax,eax
 jz .fail
 ; 2. Merge-copy complementary source folders so split files (e.g. Prism .minecraft + minecraft,
 ;    or PCL shared .minecraft\mods + version-local versions\<ver>\config & saves) are NEVER missed!
 mov esi,[rec]
 cmp dword [esi+LI_TYPE],LI_TYPE_PRISM
 jne .mergePclData
 ; Prism: also merge the alternate game folder (.minecraft <-> minecraft) without overwriting primary
 lea eax,[esi+LI_SRC_DIR_W]
 invoke lstrcpyW,liTmpPathW,eax
 invoke lstrcatW,liTmpPathW,liDotMcW
 lea ebx,[esi+LI_DATA_DIR_W]
 invoke lstrcmpiW,liTmpPathW,ebx
 test eax,eax
 jnz .prismMergeAlt
 lea eax,[esi+LI_SRC_DIR_W]
 invoke lstrcpyW,liTmpPathW,eax
 invoke lstrcatW,liTmpPathW,liAltMcW
.prismMergeAlt:
 stdcall LiIsDir,liTmpPathW
 test eax,eax
 jz .modsChecked
 stdcall LiCopyTree,liTmpPathW,pkStage,0,0,1
 jmp .modsChecked
.mergePclData:
 cmp dword [esi+LI_ISOLATED],0
 jne .pclIsolatedMerge
 ; Shared .minecraft was primary: ALSO overlay versions\<ver>\ and versions\<ver>\game\
 ; so version-specific config, saves, kubejs, options.txt, etc. are copied directly too!
 lea eax,[esi+LI_SRC_DIR_W]
 lea ebx,[esi+LI_VER_LEAF_W]
 stdcall LiCopyTree,eax,pkStage,ebx,0,0
 mov esi,[rec]
 lea eax,[esi+LI_SRC_DIR_W]
 invoke lstrcpyW,liTmpPathW,eax
 invoke lstrcatW,liTmpPathW,liGameSubW
 stdcall LiIsDir,liTmpPathW
 test eax,eax
 jz .modsChecked
 stdcall LiCopyTree,liTmpPathW,pkStage,0,0,0
 jmp .modsChecked
.pclIsolatedMerge:
 ; Isolated version was primary: if pkStage\mods or pkStage\config is still empty,
 ; copy shared .minecraft\mods or .minecraft\config so nothing is left behind.
 cmp word [liCacheRootW],0
 je .modsChecked
 stdcall LiSubDirHasFiles,pkStage,liModsSubW
 test eax,eax
 jnz .chkPclConfig
 invoke lstrcpyW,liTmpPathW,liCacheRootW
 invoke lstrcatW,liTmpPathW,liModsSubW
 stdcall LiDirHasFiles,liTmpPathW
 test eax,eax
 jz .chkPclConfig
 invoke lstrcpyW,liTmpPath2W,pkStage
 invoke lstrcatW,liTmpPath2W,liModsSubW
 stdcall LiCopyTree,liTmpPathW,liTmpPath2W,0,1,1
.chkPclConfig:
 stdcall LiSubDirHasFiles,pkStage,liConfigSubW
 test eax,eax
 jnz .modsChecked
 invoke lstrcpyW,liTmpPathW,liCacheRootW
 invoke lstrcatW,liTmpPathW,liConfigSubW
 stdcall LiDirHasFiles,liTmpPathW
 test eax,eax
 jz .modsChecked
 invoke lstrcpyW,liTmpPath2W,pkStage
 invoke lstrcatW,liTmpPath2W,liConfigSubW
 stdcall LiCopyTree,liTmpPathW,liTmpPath2W,0,1,1
.modsChecked:
 stdcall LiCountMods,pkStage
 mov [liImportedMods],eax
 stdcall LiCancelled
 test eax,eax
 jnz .cancel
 ; Publish .offset-pack.json + atomic rename stage -> pkDestination
 stdcall PkPublish
 test eax,eax
 jz .fail
 mov [ok],1
 mov [liResult],1
 mov eax,liMsgImportDoneMods
 if defined OFFSET_I18N
 stdcall LangTrA,eax
 end if
 cinvoke wsprintfA,liStatusBufA,eax,[liImportedMods],[liDataFiles]
 stdcall SetStatusA,liStatusBufA
 jmp .restore
.cancel:
 stdcall SetStatusA,liMsgCancel
 jmp .cleanupStage
.badSel:
 stdcall SetStatusA,liMsgNeedSelect
 xor eax,eax
 ret
.badDest:
 stdcall SetStatusA,pkMsgDestination
 jmp .restore
.fail:
 stdcall SetStatusA,liMsgImportFail
.cleanupStage:
 cmp word [pkStage],0
 je .restore
 stdcall LiRemoveTree,pkStage,0
.restore:
 invoke lstrcpyW,gameDir,addr savedGame
 invoke lstrcpyA,selectedVersion,addr savedVer
 mov eax,[ok]
 ret
endp
