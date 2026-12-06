; Original game-content export. Source profiles/settings are only read.
PE_MAX = 16381
PE_NAME = 0
PE_PATH = 512
PE_BYTES = 4608
PE_ENTRY = 4612

section '.pexpd' data readable writeable
peReady dd 0
peFileCount dd 0
peTotalBytes dd 0
peFormat dd 1
peIncludeSaves dd 0
peIncludeMods dd 1
peIncludeConfig dd 1
peIncludeResources dd 1
peIncludeServers dd 0
peLoaderKind dd 0
peManifestBytes dd 0
peCfgBytes dd 0
peMetaBytes dd 0
peListCount dd 0
peSourceAvailable dd 0
peNameA db 'Exported pack',0,242 dup(0)
peVersionLabelA db '1.0.0',0,122 dup(0)
peSlashW du '\',0
peSlashA db '/',0
peFindSuffix du '\*',0
peTempFormat du '.offset-export-%08X.tmp',0
peMrExt du '.mrpack',0
peZipExt du '.zip',0
peEmptyW dw 0
peEmptyA db 0
peNewline db 13,10,0
peMore db '...',13,10,0
peMsgScan db '正在整理导出内容…',0
peMsgSource db '源版本无效，或包含不安全路径、过大文件。',0
peMsgMetadata db '整合包名称、版本号或作者无效。',0
peMsgDestination db '请选择源实例以外的新文件，扩展名须匹配导出格式。',0
peMsgWrite db '正在生成整合包…',0
peMsgFailed db '整合包导出失败，源实例未更改。',0
peMsgDone db '整合包已导出。',0
peMsgCancel db '整合包导出已取消。',0
peDirMods du 'mods',0
peDirConfig du 'config',0
peDirDefault du 'defaultconfigs',0
peDirKube du 'kubejs',0
peDirScripts du 'scripts',0
peDirResources du 'resources',0
peDirResourcepacks du 'resourcepacks',0
peDirShaderpacks du 'shaderpacks',0
peDirDatapacks du 'datapacks',0
peDirBooks du 'patchouli_books',0
peDirPackmenu du 'packmenu',0
peDirGlobalPacks du 'global_packs',0
peDirGlobalData du 'global_data_packs',0
peDirGlobalResources du 'global_resource_packs',0
peDirSchematics du 'schematics',0
peDirStructures du 'structures',0
peDirSaves du 'saves',0
peFileOptions du 'options.txt',0
peFileOptionsOf du 'optionsof.txt',0
peFileOptionsShaders du 'optionsshaders.txt',0
peFileServers du 'servers.dat',0
peAllowDirs dd peDirMods,peDirConfig,peDirDefault,peDirKube,peDirScripts,peDirPackmenu
peResourceDirs dd peDirResources,peDirResourcepacks,peDirShaderpacks,peDirDatapacks,peDirBooks
 dd peDirGlobalPacks,peDirGlobalData,peDirGlobalResources,peDirSchematics,peDirStructures
peSaveDirs dd peDirSaves
peAllowDirsEnd:
peAllowFiles dd peFileOptions,peFileOptionsOf,peFileOptionsShaders
peSkipLogs du 'logs',0
peSkipCrash du 'crash-reports',0
peSkipCache du 'cache',0
peSkipCaches du 'caches',0
peSkipDotCache du '.cache',0
peSkipVersions du 'versions',0
peSkipAssets du 'assets',0
peSkipLibraries du 'libraries',0
peSkipScreenshots du 'screenshots',0
peSkipDownloads du 'downloads',0
peSkipFabric du '.fabric',0
peSkipForge du '.forge',0
peSkipQuilt du '.quilt',0
peSkipAccounts du 'accounts.json',0
peSkipLauncherAccounts du 'launcher_accounts.json',0
peSkipTokens du 'tokens.json',0
peSkipAuth du 'auth.json',0
peSkipCredentials du 'credentials.json',0
peSkipSession du 'session.json',0
peSkipCf du 'offset.cfkey',0
peSkipAccount du 'offset.account',0
peSkipAccountNew du 'offset.account.new',0
peSkipYgg du 'offset.yggdrasil',0
peSkipSingleToken du 'token.json',0
peSkipTokenText du 'token.txt',0
peSkipAccess du 'accesstoken.json',0
peSkipRefresh du 'refreshtoken.json',0
peSkipEnv du '.env',0
peSkipUserCache du 'usercache.json',0
peSkipNames dd peSkipLogs,peSkipCrash,peSkipCache,peSkipCaches,peSkipDotCache,peSkipVersions,peSkipAssets,peSkipLibraries,peSkipScreenshots,peSkipDownloads,peSkipFabric,peSkipForge,peSkipQuilt,peSkipAccounts,peSkipLauncherAccounts,peSkipTokens,peSkipAuth,peSkipCredentials,peSkipSession,peSkipCf
 dd peSkipSingleToken,peSkipTokenText,peSkipAccess,peSkipRefresh,peSkipEnv,peSkipUserCache
 dd peSkipAccount,peSkipAccountNew,peSkipYgg
peSkipNamesEnd:
peKeyLibraries db 'libraries',0
peKeyName db 'name',0
peKeyId db 'id',0
pePrefixes dd pePrefixFabric,pePrefixForge,pePrefixNeo,pePrefixQuilt
pePrefixFabric db 'net.fabricmc:fabric-loader:',0
pePrefixForge db 'net.minecraftforge:forge:',0
pePrefixNeo db 'net.neoforged:neoforge:',0
pePrefixQuilt db 'org.quiltmc:quilt-loader:',0
peMrName db 'modrinth.index.json',0
peCfName db 'manifest.json',0
peMmcName db 'mmc-pack.json',0
peCfgName db 'instance.cfg',0
peMetaName db 'offset-export.json',0
peOverridePrefix db 'overrides/',0
peMmcPrefix db '.minecraft/',0
peMrStart db '{"formatVersion":1,"game":"minecraft","name":',0
peMrVersion db ',"versionId":',0
peMrDeps db ',"dependencies":{"minecraft":"',0
peCfStart db '{"manifestType":"minecraftModpack","manifestVersion":1,"name":',0
peCfVersion db ',"version":',0
peCfAuthor db ',"author":',0
peCfMc db ',"minecraft":{"version":"',0
peCfLoaders db '","modLoaders":[',0
peCfLoaderStart db '{"id":"',0
peCfLoaderEnd db '","primary":true}',0
peCfEnd db ']},"overrides":"overrides","files":[',0
peBbsStart db '{"manifestType":"minecraftModpack","manifestVersion":2,"name":',0
peBbsGame db ',"addons":[{"id":"game","version":"',0
peBbsLoader db ',{"id":"',0
peFilesStart db '],"files":[',0
peManifestNames dd peMrName,peCfName,peMmcName,pkMcbbsManifest
peMmcStart db '{"formatVersion":1,"components":[{"uid":"net.minecraft","version":"',0
peMmcLoaderStart db ',{"uid":"',0
peMmcLoaderVersion db '","version":"',0
peMmcComponentEnd db '"}',0
peMmcEnd db ']}',0
peCfgStart db '[General]',10,'InstanceType=OneSix',10,'name=',0
peMetaStart db '{"formatVersion":1,"generator":"OFFSET","name":',0
peMetaFullStart db '{"formatVersion":1,"generator":"OFFSET","bundle":"standalone","name":',0
peMetaVersion db ',"version":',0
peMetaAuthor db ',"author":',0
peMetaEnd db '}',0
peBundleExeA db 'OFFSET.exe',0
peBundleIniA db 'offset.ini',0
peBundleVerPreA db '.minecraft/versions/',0
peBundleLibPreA db '.minecraft/libraries/',0
peBundleIdxPreA db '.minecraft/assets/indexes/',0
peBundleObjPreA db '.minecraft/assets/objects/',0
peBundleJsonA db '.json',0
peBundleJarA db '.jar',0
peObjSubW du '\assets\objects',0
peBundleIniFmtW du '[Launcher]',13,10,'Version=%s',13,10,'MemoryMiB=%u',13,10,'Online=0',13,10,0
peMsgBundle db '正在打包启动器、游戏核心、依赖库与资源…',0
peBundleIniBytes dd 0
peMrLoaderKeys dd peMrFabric,peMrForge,peMrNeo,peMrQuilt
peMrFabric db '","fabric-loader":"',0
peMrForge db '","forge":"',0
peMrNeo db '","neoforge":"',0
peMrQuilt db '","quilt-loader":"',0
peCfLoaderPrefixes dd peCfFabric,peCfForge,peCfNeo,peCfQuilt
peCfFabric db 'fabric-',0
peCfForge db 'forge-',0
peCfNeo db 'neoforge-',0
peCfQuilt db 'quilt-',0
peMmcUids dd peMmcFabric,peMmcForge,peMmcNeo,peMmcQuilt
peMmcFabric db 'net.fabricmc.fabric-loader',0
peMmcForge db 'net.minecraftforge',0
peMmcNeo db 'net.neoforged',0
peMmcQuilt db 'org.quiltmc.quilt-loader',0
peCloseDeps db '"},"files":[',0
peQuoteA db '"',0
peBraceA db '}',0
peCommaA db ',',0
peJsonSuffix du '.json',0
peAuthorA rb 256
peVersionA rb 128
peBaseA rb 128
peLoaderA rb 128
peRootW rw 1024
peDataDirW rw 2048
peDestW rw 2048
peTempW rw 2048
peArchiveNameA rb 512
peSummaryA rb 32768
peProfile rb VS_SIZE
peSortedNames rd PE_MAX
peRecords rb PE_MAX*PE_ENTRY
pePathW rw 2048
pePath2W rw 2048
peRelativeW rw 512
peComponentW rw 512
peTextA rb 4096
peText2A rb 2048
peManifestA rb PK_MANIFEST_MAX
peCfgA rb 2048
peMetaA rb 2048
peCompanionA rb 8192
peQuotedName rb 1024
peQuotedVersion rb 512
peQuotedAuthor rb 1024
peSelfExeW rw 1024
peBundleIniW rw 512


section '.pexpc' code readable executable
 nop

; True only for bounded well-formed UTF-8 display text, never controls.
proc PeValidText uses esi,text,capacity,emptyAllowed
 mov esi,[text]
 xor eax,eax
.length:
 cmp eax,[capacity]
 jae .bad
 cmp byte [esi+eax],0
 je .lengthDone
 inc eax
 jmp .length
.lengthDone:
 test eax,eax
 jnz .utf
 mov eax,[emptyAllowed]
 ret
.utf:
 invoke MultiByteToWideChar,65001,8,[text],-1,peComponentW,512
 test eax,eax
 jz .bad
 mov esi,[text]
.scan:
 lodsb
 test al,al
 jz .good
 cmp al,32
 jb .bad
 cmp al,127
 je .bad
 jmp .scan
.good:
 mov eax,1
 ret
.bad:
 xor eax,eax
 ret
endp

; Return 1 to omit a sensitive/cache component, at every tree depth.
proc PeSkipName uses ebx esi edi,nameW
 mov esi,[nameW]
 cmp word [esi],'.'
 jne .names
 add esi,2
 mov edi,.offset
 mov ecx,6
.prefix:
 lodsw
 or ax,20h
 cmp al,[edi]
 jne .names
 inc edi
 loop .prefix
 jmp .skip
.offset db 'offset',0
.names:
 ; Account cache transactions are also private at every tree depth.
 mov esi,[nameW]
 mov edi,.account
 mov ecx,14
.accountPrefix:
 lodsw
 or ax,20h
 test ah,ah
 jnz .yggCheck
 cmp al,[edi]
 jne .yggCheck
 inc edi
 loop .accountPrefix
 cmp word [esi],'.'
 je .skip
.yggCheck:
 mov esi,[nameW]
 mov edi,.yggPrefix
 mov ecx,16
.yggLoop:
 lodsw
 or ax,20h
 test ah,ah
 jnz .knownNames
 cmp al,[edi]
 jne .knownNames
 inc edi
 loop .yggLoop
 cmp word [esi],'.'
 je .skip
.knownNames:
 xor ebx,ebx
.loop:
 cmp ebx,(peSkipNamesEnd-peSkipNames)/4
 jae .suffix
 invoke lstrcmpiW,[nameW],dword [peSkipNames+ebx*4]
 test eax,eax
 jz .skip
 inc ebx
 jmp .loop
.suffix:
 invoke lstrlenW,[nameW]
 mov esi,[nameW]
 cmp eax,4
 jb .keep
 lea edi,[esi+eax*2-8]
 invoke lstrcmpiW,edi,.log
 test eax,eax
 jz .skip
 invoke lstrlenW,[nameW]
 cmp eax,7
 jb .crashName
 mov esi,[nameW]
 lea edi,[esi+eax*2-14]
 invoke lstrcmpiW,edi,.logGz
 test eax,eax
 jz .skip
.crashName:
 mov esi,[nameW]
 cmp word [esi],'h'
 jne .keep
 cmp word [esi+2],'s'
 jne .keep
 cmp word [esi+4],'_'
 je .skip
.keep:
 xor eax,eax
 ret
.skip:
 mov eax,1
 ret
.log du '.log',0
.logGz du '.log.gz',0
.account db 'offset.account',0
.yggPrefix db 'offset.yggdrasil',0
endp

proc PeLoadProfile uses ebx esi edi
 locals
  text dd ?
  ctx dd ?
  root dd ?
  list dd ?
  count dd ?
  index dd ?
  result dd ?
 endl
 mov [text],0
 mov [ctx],0
 mov [result],0
 stdcall VsRead,peRootW,peVersionA,peProfile,1
 test eax,eax
 jz .done
 invoke lstrcpyW,peDataDirW,peProfile+VS_DATA
 invoke lstrcpyA,peBaseA,peProfile+VS_BASE
 mov eax,dword [peProfile+VS_LOADER]
 mov [peLoaderKind],eax
 mov byte [peLoaderA],0
 test eax,eax
 jz .good
 cmp eax,4
 ja .done
 invoke lstrcpyW,pePathW,peProfile+VS_PROFILE
 invoke lstrcatW,pePathW,peSlashW
 invoke MultiByteToWideChar,65001,8,peVersionA,-1,peComponentW,512
 invoke lstrcatW,pePathW,peComponentW
 invoke lstrcatW,pePathW,peJsonSuffix
 stdcall EReadFile,pePathW
 test eax,eax
 jz .done
 mov [text],eax
 stdcall JsonParse,eax
 test eax,eax
 jz .done
 mov [ctx],eax
 stdcall JsonRoot,eax
 mov [root],eax
 stdcall JsonGet,[ctx],eax,peKeyId
 stdcall PkString,[ctx],eax,peTextA,4096
 test eax,eax
 jz .done
 invoke lstrcmpA,peTextA,peVersionA
 test eax,eax
 jnz .done
 if defined OFFSET_LOADER_CHANGE
 ; Export the actual loader after an in-place change. Modern NeoForge may
 ; identify its version only in official game arguments.
 stdcall LcReadVersion,[ctx],peBaseA,peLoaderA,peLoaderKind
 test eax,eax
 jz .done
 jmp .good
 end if
 stdcall JsonGet,[ctx],[root],peKeyLibraries
 mov [list],eax
 stdcall JsonCount,[ctx],eax
 cmp eax,4096
 ja .done
 mov [count],eax
 mov [index],0
.library:
 mov eax,[index]
 cmp eax,[count]
 jae .found
 stdcall JsonAt,[ctx],[list],eax
 stdcall JsonGet,[ctx],eax,peKeyName
 stdcall PkString,[ctx],eax,peTextA,4096
 test eax,eax
 jz .next
 mov eax,[peLoaderKind]
 dec eax
 mov edi,[pePrefixes+eax*4]
 stdcall VsPrefix,peTextA,edi
 test eax,eax
 jz .next
 invoke lstrlenA,edi
 lea esi,[peTextA+eax]
 mov edi,peText2A
 xor ecx,ecx
.version:
 lodsb
 test al,al
 jz .terminate
 cmp al,':'
 je .terminate
 cmp ecx,127
 jae .done
 stosb
 inc ecx
 jmp .version
.terminate:
 mov byte [edi],0
 mov esi,peText2A
 cmp [peLoaderKind],2
 jne .validate
 stdcall VsPrefix,esi,peBaseA
 test eax,eax
 jz .validate
 invoke lstrlenA,peBaseA
 cmp byte [esi+eax],'-'
 jne .validate
 lea esi,[esi+eax+1]
.validate:
 stdcall LoaderSafeId,esi
 test eax,eax
 jz .done
 invoke lstrlenA,esi
 cmp eax,127
 ja .done
 cmp byte [peLoaderA],0
 je .copy
 invoke lstrcmpA,peLoaderA,esi
 test eax,eax
 jnz .done
 jmp .next
.copy:
 invoke lstrcpyA,peLoaderA,esi
.next:
 inc [index]
 jmp .library
.found:
 cmp byte [peLoaderA],0
 je .done
.good:
 mov [result],1
.done:
 cmp [ctx],0
 je .free
 stdcall JsonFree,[ctx]
.free:
 stdcall FreeMem,[text]
 mov eax,[result]
 ret
endp

; The allowlist is applied only at the data root. Sensitive/cache names are
; omitted recursively. Reparse entries in included content fail closed.
proc PeWalk uses ebx esi edi,relativeW,depth
 locals
  find WIN32_FIND_DATAW
  handle dd ?
  path rw 2048
  child rw 512
  archiveA rb 512
  result dd ?
  index dd ?
 endl
 mov [result],0
 mov [handle],-1
 cmp [depth],40
 ja .done
 cmp [engineCancel],0
 jne .done
 cmp [modCancel],0
 jne .done
 invoke lstrcpyW,addr path,peDataDirW
 invoke lstrlenW,addr path
 mov ebx,eax
 invoke lstrlenW,[relativeW]
 add eax,ebx
 cmp eax,1950
 ja .done
 mov esi,[relativeW]
 cmp word [esi],0
 je .wildcard
 invoke lstrcatW,addr path,peSlashW
 invoke lstrcatW,addr path,[relativeW]
.wildcard:
 stdcall VsDirectoryChain,addr path,0
 test eax,eax
 jz .done
 invoke lstrcatW,addr path,peFindSuffix
 invoke FindFirstFileW,addr path,addr find
 cmp eax,-1
 jne .found
 invoke GetLastError
 cmp eax,2
 je .empty
 cmp eax,18
 je .empty
 jmp .done
.found:
 mov [handle],eax
.entry:
 cmp [engineCancel],0
 jne .done
 cmp [modCancel],0
 jne .done
 cmp word [find.cFileName],'.'
 jne .skipNames
 cmp word [find.cFileName+2],0
 je .next
 cmp word [find.cFileName+2],'.'
 jne .skipNames
 cmp word [find.cFileName+4],0
 je .next
.skipNames:
 stdcall PeSkipName,addr find.cFileName
 test eax,eax
 jnz .next
 cmp [depth],0
 jne .included
 test [find.dwFileAttributes],FILE_ATTRIBUTE_DIRECTORY
 jz .rootFile
 mov [index],0
.dirAllow:
 mov eax,[index]
 cmp eax,(peAllowDirsEnd-peAllowDirs)/4
 jae .next
 invoke lstrcmpiW,addr find.cFileName,dword [peAllowDirs+eax*4]
 test eax,eax
 jnz .dirNext
 mov eax,[index]
 cmp eax,(peSaveDirs-peAllowDirs)/4
 je .saveFlag
 test eax,eax
 jz .modFlag
 cmp eax,(peResourceDirs-peAllowDirs)/4
 jae .resourceFlag
 cmp [peIncludeConfig],1
 jne .next
 jmp .included
.modFlag:
 cmp [peIncludeMods],1
 jne .next
 jmp .included
.resourceFlag:
 cmp [peIncludeResources],1
 jne .next
 jmp .included
.saveFlag:
 cmp [peIncludeSaves],1
 jne .next
 jmp .included
.dirNext:
 inc [index]
 jmp .dirAllow
.rootFile:
 ; servers.dat has its own content switch; other root files follow Config.
 invoke lstrcmpiW,addr find.cFileName,peFileServers
 test eax,eax
 jnz .rootConfig
 cmp [peIncludeServers],1
 jne .next
 jmp .included
.rootConfig:
 cmp [peIncludeConfig],1
 jne .next
 mov [index],0
.fileAllow:
 mov eax,[index]
 cmp eax,3
 jae .next
 invoke lstrcmpiW,addr find.cFileName,dword [peAllowFiles+eax*4]
 test eax,eax
 jz .included
 inc [index]
 jmp .fileAllow
.included:
 test [find.dwFileAttributes],400h
 jnz .done
 invoke lstrcpyW,addr child,[relativeW]
 cmp word [child],0
 je .childName
 invoke lstrcatW,addr child,peSlashW
.childName:
 invoke lstrlenW,addr child
 mov ebx,eax
 invoke lstrlenW,addr find.cFileName
 add eax,ebx
 cmp eax,500
 ja .done
 invoke lstrcatW,addr child,addr find.cFileName
 test [find.dwFileAttributes],FILE_ATTRIBUTE_DIRECTORY
 jz .file
 mov eax,[depth]
 inc eax
 stdcall PeWalk,addr child,eax
 test eax,eax
 jz .done
 jmp .next
.file:
 cmp [find.nFileSizeHigh],0
 jne .done
 cmp [find.nFileSizeLow],PK_ENTRY_MAX
 ja .done
 mov eax,[find.nFileSizeLow]
 add eax,[peTotalBytes]
 jc .done
 cmp eax,2147483647
 ja .done
 mov [peTotalBytes],eax
 cmp [peFileCount],PE_MAX
 jae .done
 invoke WideCharToMultiByte,65001,0,addr child,-1,addr archiveA,501,0,0
 test eax,eax
 jz .done
 lea esi,[archiveA]
.slashes:
 lodsb
 test al,al
 jz .safe
 cmp al,92
 jne .slashes
 mov byte [esi-1],'/'
 jmp .slashes
.safe:
 stdcall PkPayloadSafe,addr archiveA
 test eax,eax
 jz .done
 mov eax,[peFileCount]
 imul ebx,eax,PE_ENTRY
 add ebx,peRecords
 invoke lstrcpyA,ebx,addr archiveA
 lea edi,[ebx+PE_PATH]
 invoke lstrcpyW,edi,peDataDirW
 invoke lstrcatW,edi,peSlashW
 invoke lstrcatW,edi,addr child
 mov eax,[find.nFileSizeLow]
 mov [ebx+PE_BYTES],eax
 lea eax,[ebx+PE_PATH]
 stdcall PkNameIndex,peSortedNames,[peFileCount],eax,1
 test eax,eax
 jnz .done
 cmp [peFileCount],60
 jae .count
 stdcall ModAppend,peSummaryA,32768,addr archiveA
 stdcall ModAppend,peSummaryA,32768,peNewline
.count:
 inc [peFileCount]
.next:
 invoke FindNextFileW,[handle],addr find
 test eax,eax
 jnz .entry
 invoke GetLastError
 cmp eax,18
 jne .done
.empty:
 mov [result],1
.done:
 cmp [handle],-1
 je .return
 invoke FindClose,[handle]
.return:
 mov eax,[result]
 ret
endp

proc PackExportInspect uses ebx,rootW,idA,includeSaves
 mov [peReady],0
 mov [peFileCount],0
 mov [peTotalBytes],0
 mov byte [peSummaryA],0
 cmp [includeSaves],1
 ja .bad
 invoke lstrlenW,[rootW]
 cmp eax,1024
 jae .bad
 invoke lstrlenA,[idA]
 cmp eax,128
 jae .bad
 invoke lstrcpyW,peRootW,[rootW]
 invoke lstrcpyA,peVersionA,[idA]
 mov eax,[includeSaves]
 mov [peIncludeSaves],eax
 stdcall SetStatusA,peMsgScan
 stdcall PeLoadProfile
 test eax,eax
 jz .bad
 stdcall PeWalk,peEmptyW,0
 test eax,eax
 jz .bad
 cmp [peFileCount],60
 jbe .ready
 stdcall ModAppend,peSummaryA,32768,peMore
.ready:
 mov [peReady],1
 mov eax,1
 ret
.bad:
 stdcall SetStatusA,peMsgSource
 cmp [engineCancel],0
 jne .cancel
 cmp [modCancel],0
 je .return
.cancel:
 stdcall SetStatusA,peMsgCancel
.return:
 xor eax,eax
 ret
endp

proc PeQuote uses ebx esi edi,source,dest,capacity
 mov esi,[source]
 mov edi,[dest]
 mov ebx,[capacity]
 cmp ebx,3
 jb .bad
 mov byte [edi],'"'
 inc edi
 sub ebx,2
.loop:
 lodsb
 test al,al
 jz .close
 cmp al,'"'
 je .escape
 cmp al,92
 jne .copy
.escape:
 cmp ebx,2
 jbe .bad
 mov byte [edi],92
 inc edi
 dec ebx
.copy:
 cmp ebx,1
 jbe .bad
 stosb
 dec ebx
 jmp .loop
.close:
 mov byte [edi],'"'
 mov byte [edi+1],0
 mov eax,1
 ret
.bad:
 xor eax,eax
 ret
endp

; The files array is filled while each selected source file is pinned.
proc PeMakeManifest
 cmp [peFormat],4
 jne .header
 ; HMCL ships the same embedded payload with a CurseForge companion.
 mov [peFormat],2
 stdcall PeBuildHeader
 mov [peFormat],4
 test eax,eax
 jz .done
 invoke lstrcpyA,peCompanionA,peManifestA
 stdcall ModAppend,peCompanionA,8192,psEnd
 test eax,eax
 jz .done
.header:
 stdcall PeBuildHeader
.done:
 ret
endp

proc PeBuildHeader uses ebx esi edi
 stdcall PeValidText,peNameA,256,0
 test eax,eax
 jz .bad
 stdcall PeValidText,peVersionLabelA,128,0
 test eax,eax
 jz .bad
 stdcall PeValidText,peAuthorA,256,1
 test eax,eax
 jz .bad
 cmp [peFormat],1
 jb .bad
 cmp [peFormat],5
 ja .bad
 stdcall PeQuote,peNameA,peQuotedName,1024
 test eax,eax
 jz .bad
 stdcall PeQuote,peVersionLabelA,peQuotedVersion,512
 test eax,eax
 jz .bad
 stdcall PeQuote,peAuthorA,peQuotedAuthor,1024
 test eax,eax
 jz .bad
 mov eax,peMetaStart
 cmp [peFormat],5
 jne @f
 mov eax,peMetaFullStart
@@:
 invoke lstrcpyA,peMetaA,eax
 stdcall ModAppend,peMetaA,2048,peQuotedName
 stdcall ModAppend,peMetaA,2048,peMetaVersion
 stdcall ModAppend,peMetaA,2048,peQuotedVersion
 stdcall ModAppend,peMetaA,2048,peMetaAuthor
 stdcall ModAppend,peMetaA,2048,peQuotedAuthor
 stdcall ModAppend,peMetaA,2048,peMetaEnd
 test eax,eax
 jz .bad
 invoke lstrlenA,peMetaA
 mov [peMetaBytes],eax
 mov [peListCount],0
 cmp [peFormat],5
 je .standalone
 cmp [peFormat],4
 je .mcbbs
 cmp [peFormat],2
 je .curseforge
 cmp [peFormat],3
 je .prism
 invoke lstrcpyA,peManifestA,peMrStart
 stdcall ModAppend,peManifestA,8192,peQuotedName
 stdcall ModAppend,peManifestA,8192,peMrVersion
 stdcall ModAppend,peManifestA,8192,peQuotedVersion
 stdcall ModAppend,peManifestA,8192,peMrDeps
 stdcall ModAppend,peManifestA,8192,peBaseA
 mov eax,[peLoaderKind]
 test eax,eax
 jz .mrEnd
 dec eax
 stdcall ModAppend,peManifestA,8192,dword [peMrLoaderKeys+eax*4]
 stdcall ModAppend,peManifestA,8192,peLoaderA
.mrEnd:
 stdcall ModAppend,peManifestA,8192,peCloseDeps
 jmp .finish
.curseforge:
 invoke lstrcpyA,peManifestA,peCfStart
 jmp .identity
.mcbbs:
 invoke lstrcpyA,peManifestA,peBbsStart
.identity:
 stdcall ModAppend,peManifestA,8192,peQuotedName
 stdcall ModAppend,peManifestA,8192,peCfVersion
 stdcall ModAppend,peManifestA,8192,peQuotedVersion
 stdcall ModAppend,peManifestA,8192,peCfAuthor
 stdcall ModAppend,peManifestA,8192,peQuotedAuthor
 cmp [peFormat],4
 jne .cfMinecraft
 stdcall ModAppend,peManifestA,8192,peBbsGame
 stdcall ModAppend,peManifestA,8192,peBaseA
 stdcall ModAppend,peManifestA,8192,peMmcComponentEnd
 mov ebx,[peLoaderKind]
 test ebx,ebx
 jz .bbsFiles
 stdcall ModAppend,peManifestA,8192,peBbsLoader
 stdcall ModAppend,peManifestA,8192,dword [pkBbsIds+ebx*4]
 stdcall ModAppend,peManifestA,8192,peMmcLoaderVersion
 stdcall ModAppend,peManifestA,8192,peLoaderA
 stdcall ModAppend,peManifestA,8192,peMmcComponentEnd
.bbsFiles:
 stdcall ModAppend,peManifestA,8192,peFilesStart
 jmp .finish
.cfMinecraft:
 stdcall ModAppend,peManifestA,8192,peCfMc
 stdcall ModAppend,peManifestA,8192,peBaseA
 stdcall ModAppend,peManifestA,8192,peCfLoaders
 mov ebx,[peLoaderKind]
 test ebx,ebx
 jz .cfEnd
 stdcall ModAppend,peManifestA,8192,peCfLoaderStart
 dec ebx
 stdcall ModAppend,peManifestA,8192,dword [peCfLoaderPrefixes+ebx*4]
 stdcall ModAppend,peManifestA,8192,peLoaderA
 stdcall ModAppend,peManifestA,8192,peCfLoaderEnd
.cfEnd:
 stdcall ModAppend,peManifestA,8192,peCfEnd
 jmp .finish
.prism:
 ; Qt INI uses backslash escapes and @-typed values. Plain display names
 ; without those delimiters are emitted unchanged and round-trip in OFFSET.
 mov esi,peNameA
 cmp byte [esi],'@'
 je .bad
 cmp byte [esi],' '
 je .bad
.cfgSafe:
 lodsb
 test al,al
 jz .cfgEnd
 cmp al,92
 je .bad
 cmp al,'"'
 je .bad
 jmp .cfgSafe
.cfgEnd:
 cmp byte [esi-2],' '
 je .bad
 invoke lstrcpyA,peCfgA,peCfgStart
 stdcall ModAppend,peCfgA,2048,peNameA
 stdcall ModAppend,peCfgA,2048,peNewline
 invoke lstrlenA,peCfgA
 mov [peCfgBytes],eax
 invoke lstrcpyA,peManifestA,peMmcStart
 stdcall ModAppend,peManifestA,8192,peBaseA
 stdcall ModAppend,peManifestA,8192,peMmcComponentEnd
 mov ebx,[peLoaderKind]
 test ebx,ebx
 jz .mmcEnd
 stdcall ModAppend,peManifestA,8192,peMmcLoaderStart
 dec ebx
 stdcall ModAppend,peManifestA,8192,dword [peMmcUids+ebx*4]
 stdcall ModAppend,peManifestA,8192,peMmcLoaderVersion
 stdcall ModAppend,peManifestA,8192,peLoaderA
 stdcall ModAppend,peManifestA,8192,peMmcComponentEnd
.mmcEnd:
 stdcall ModAppend,peManifestA,8192,peMmcEnd
.finish:
 test eax,eax
 jz .bad
 invoke lstrlenA,peManifestA
 mov [peManifestBytes],eax
 mov eax,1
 ret
.standalone:
 ; Build portable UTF-16LE offset.ini (BOM + Version + MemoryMiB + Online=0; no personal paths/tokens).
 mov word [peBundleIniW],0FEFFh
 invoke MultiByteToWideChar,65001,8,peVersionA,-1,peComponentW,128
 test eax,eax
 jz .bad
 mov eax,dword [peProfile+VS_MEMORY]
 test eax,eax
 jnz @f
 mov eax,[memoryMb]
@@:
 cmp eax,512
 jae @f
 mov eax,4096
@@:
 cinvoke wsprintfW,peBundleIniW+2,peBundleIniFmtW,peComponentW,eax
 invoke lstrlenW,peBundleIniW+2
 inc eax ; include leading BOM word
 shl eax,1
 mov [peBundleIniBytes],eax
 mov [peManifestBytes],0
 mov eax,1
 ret
.bad:
 xor eax,eax
 ret
endp

; Helper: add one file from peRootW + subDirW + relA into ZIP under zipPreA + relA (deduplicated).
proc PeBundleAddRel uses ebx esi edi,relA,subDirW,zipPreA
 locals
  relW rw 512
  srcW rw 1024
  zipA rb 512
 endl
 stdcall PSafePath,[relA]
 test eax,eax
 jz .ok
 invoke lstrcpyA,addr zipA,[zipPreA]
 stdcall ModAppend,addr zipA,512,[relA]
 test eax,eax
 jz .ok
 stdcall ExZipHasEntry,addr zipA
 test eax,eax
 jnz .ok
 invoke MultiByteToWideChar,65001,8,[relA],-1,addr relW,512
 test eax,eax
 jz .ok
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
 invoke lstrcpyW,addr srcW,peProfile+VS_ROOT
 invoke lstrcatW,addr srcW,[subDirW]
 invoke lstrcatW,addr srcW,peSlashW
 invoke lstrcatW,addr srcW,addr relW
 stdcall PackUiRegularFile,addr srcW
 test eax,eax
 jz .ok
 stdcall ExZipAddFile,addr zipA,addr srcW
 ret
.ok:
 mov eax,1
 ret
endp

; Callback adapter for LiWalkExtraRuntimeLibs -> PeBundleAddRel
proc PeBundleExtraCb,relA,subDirW,zipPreA
 stdcall PeBundleAddRel,[relA],[subDirW],[zipPreA]
 ret
endp

; Recursively bundle <dirW> into ZIP under <zipPrefixA> (e.g. .minecraft/versions/<ver>/offset-natives/).
proc PeBundleDirTree uses ebx esi edi,dirW,zipPrefixA,depth
 locals
  find WIN32_FIND_DATAW
  pat rw 1024
  child rw 1024
  nameA rb 256
  entryA rb 512
  fh dd ?
 endl
 mov [fh],-1
 cmp [depth],8
 ja .ok
 stdcall PackUiDirectory,[dirW]
 test eax,eax
 jz .ok
 invoke lstrcpyW,addr pat,[dirW]
 invoke lstrcatW,addr pat,liWildW
 invoke FindFirstFileW,addr pat,addr find
 cmp eax,-1
 je .ok
 mov [fh],eax
.loop:
 cmp [engineCancel],0
 jne .fail
 cmp [modCancel],0
 jne .fail
 cmp word [find.cFileName],'.'
 jne .proc
 cmp word [find.cFileName+2],0
 je .next
 cmp word [find.cFileName+2],'.'
 jne .proc
 cmp word [find.cFileName+4],0
 je .next
.proc:
 test [find.dwFileAttributes],400h
 jnz .next
 invoke WideCharToMultiByte,65001,0,addr find.cFileName,-1,addr nameA,256,0,0
 test eax,eax
 jz .next
 invoke lstrcpyW,addr child,[dirW]
 invoke lstrcatW,addr child,peSlashW
 invoke lstrcatW,addr child,addr find.cFileName
 invoke lstrcpyA,addr entryA,[zipPrefixA]
 stdcall ModAppend,addr entryA,512,addr nameA
 test eax,eax
 jz .next
 test [find.dwFileAttributes],FILE_ATTRIBUTE_DIRECTORY
 jz .file
 stdcall ModAppend,addr entryA,512,peSlashA
 test eax,eax
 jz .next
 mov eax,[depth]
 inc eax
 stdcall PeBundleDirTree,addr child,addr entryA,eax
 test eax,eax
 jz .fail
 jmp .next
.file:
 stdcall ExZipHasEntry,addr entryA
 test eax,eax
 jnz .next
 stdcall ExZipAddFile,addr entryA,addr child
 test eax,eax
 jz .fail
.next:
 invoke FindNextFileW,[fh],addr find
 test eax,eax
 jnz .loop
 invoke FindClose,[fh]
.ok:
 mov eax,1
 ret
.fail:
 cmp [fh],-1
 je @f
 invoke FindClose,[fh]
@@:
 xor eax,eax
 ret
endp

; Bundle OFFSET.exe, portable offset.ini, version JSON+JAR, referenced libraries and assets.
proc PeAddStandaloneBundle uses ebx esi edi
 locals
  verJsonW rw 1024
  verJarW rw 1024
  idxPathW rw 1024
  verW rw 128
  idxIdW rw 128
  zipA rb 512
  hashA rb 64
  relA rb 128
  text dd ?
  ctx dd ?
  root dd ?
  list dd ?
  cnt dd ?
  idx dd ?
  lib dd ?
  dls dd ?
  cls dd ?
  idxText dd ?
  idxCtx dd ?
  idxRoot dd ?
  objs dd ?
  objCnt dd ?
  objIdx dd ?
  ok dd ?
 endl
 mov [text],0
 mov [ctx],0
 mov [idxText],0
 mov [idxCtx],0
 mov [ok],0
 stdcall SetStatusA,peMsgBundle
 ; 1. Add OFFSET.exe (current running launcher executable)
 invoke GetModuleFileNameW,0,peSelfExeW,1024
 test eax,eax
 jz .done
 cmp eax,1020
 jae .done
 stdcall ExZipAddFile,peBundleExeA,peSelfExeW
 test eax,eax
 jz .done
 ; 2. Add portable offset.ini
 stdcall ExZipAddMemory,peBundleIniA,peBundleIniW,[peBundleIniBytes]
 test eax,eax
 jz .done
 ; 3. Add .minecraft/versions/<ver>/<ver>.json and .jar
 invoke MultiByteToWideChar,65001,8,peVersionA,-1,addr verW,128
 test eax,eax
 jz .done
 invoke lstrcpyW,addr verJsonW,peProfile+VS_PROFILE
 invoke lstrcatW,addr verJsonW,peSlashW
 invoke lstrcatW,addr verJsonW,addr verW
 invoke lstrcpyW,addr verJarW,addr verJsonW
 invoke lstrcatW,addr verJsonW,peJsonSuffix
 invoke lstrcatW,addr verJarW,liJarExtW
 invoke lstrcpyA,addr zipA,peBundleVerPreA
 stdcall ModAppend,addr zipA,512,peVersionA
 stdcall ModAppend,addr zipA,512,peSlashA
 stdcall ModAppend,addr zipA,512,peVersionA
 stdcall ModAppend,addr zipA,512,peBundleJsonA
 test eax,eax
 jz .done
 stdcall ExZipAddFile,addr zipA,addr verJsonW
 test eax,eax
 jz .done
 invoke lstrcpyA,addr zipA,peBundleVerPreA
 stdcall ModAppend,addr zipA,512,peVersionA
 stdcall ModAppend,addr zipA,512,peSlashA
 stdcall ModAppend,addr zipA,512,peVersionA
 stdcall ModAppend,addr zipA,512,peBundleJarA
 test eax,eax
 jz .done
 stdcall PackUiRegularFile,addr verJarW
 test eax,eax
 jz .parseVer
 stdcall ExZipAddFile,addr zipA,addr verJarW
 test eax,eax
 jz .done
.parseVer:
 ; 4. Parse version JSON and bundle referenced libraries
 stdcall EReadFile,addr verJsonW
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
 stdcall JsonGet,[ctx],[root],liKeyLibraries
 test eax,eax
 jz .bundleAssets
 mov [list],eax
 stdcall JsonCount,[ctx],eax
 mov [cnt],eax
 mov [idx],0
.libLoop:
 mov eax,[idx]
 cmp eax,[cnt]
 jae .bundleAssets
 cmp [engineCancel],0
 jne .done
 cmp [modCancel],0
 jne .done
 stdcall JsonAt,[ctx],[list],eax
 mov [lib],eax
 stdcall EAllowed,[ctx],eax
 test eax,eax
 jz .nextLib
 stdcall JsonGet,[ctx],[lib],liKeyDownloads
 mov [dls],eax
 stdcall JsonGet,[ctx],eax,liKeyArtifact
 test eax,eax
 jz .tryMaven
 stdcall JsonGet,[ctx],eax,liKeyPath
 stdcall JsonString,[ctx],eax,peTextA,1024
 test eax,eax
 jz .tryMaven
 stdcall PeBundleAddRel,peTextA,liLibrariesW,peBundleLibPreA
 test eax,eax
 jz .done
 jmp .chkCls
.tryMaven:
 stdcall JsonGet,[ctx],[lib],liKeyName
 stdcall JsonString,[ctx],eax,pName,512
 test eax,eax
 jz .chkCls
 stdcall PMavenParse,pName
 test eax,eax
 jz .chkCls
 stdcall PMavenPath
 test eax,eax
 jz .chkCls
 stdcall PeBundleAddRel,pRel,liLibrariesW,peBundleLibPreA
 test eax,eax
 jz .done
.chkCls:
 cmp [dls],0
 je .nextLib
 stdcall JsonGet,[ctx],[dls],liKeyClassifiers
 test eax,eax
 jz .nextLib
 mov [cls],eax
 stdcall JsonGet,[ctx],eax,liKeyNatWin
 test eax,eax
 jnz .addNat
 stdcall JsonGet,[ctx],[cls],liKeyNatWin64
 test eax,eax
 jz .nextLib
.addNat:
 stdcall JsonGet,[ctx],eax,liKeyPath
 stdcall JsonString,[ctx],eax,peTextA,1024
 test eax,eax
 jz .nextLib
 stdcall PeBundleAddRel,peTextA,liLibrariesW,peBundleLibPreA
 test eax,eax
 jz .done
.nextLib:
 inc [idx]
 jmp .libLoop
.bundleAssets:
 ; 4b. Bundle Forge/NeoForge/OFFSET FML runtime JARs stored outside libraries[]
 stdcall LiWalkExtraRuntimeLibs,[ctx],[root],PeBundleExtraCb,liLibrariesW,peBundleLibPreA
 ; 4c. Bundle extracted natives directory (offset-natives) if present
 invoke lstrcpyW,addr idxPathW,peProfile+VS_PROFILE
 invoke lstrcatW,addr idxPathW,eNativesSuffix
 stdcall PackUiDirectory,addr idxPathW
 test eax,eax
 jz .chkAssets
 invoke lstrcpyA,addr zipA,peBundleVerPreA
 stdcall ModAppend,addr zipA,512,peVersionA
 stdcall ModAppend,addr zipA,512,.natZipSuffix
 test eax,eax
 jz .done
 stdcall PeBundleDirTree,addr idxPathW,addr zipA,0
 test eax,eax
 jz .done
.chkAssets:
 ; 5. Bundle referenced asset index + objects
 stdcall JsonGet,[ctx],[root],liKeyAssetIdx
 test eax,eax
 jz .doneOk
 stdcall JsonGet,[ctx],eax,liKeyId
 stdcall JsonString,[ctx],eax,peText2A,128
 test eax,eax
 jz .doneOk
 invoke MultiByteToWideChar,65001,8,peText2A,-1,addr idxIdW,128
 test eax,eax
 jz .doneOk
 invoke lstrcpyW,addr idxPathW,peProfile+VS_ROOT
 invoke lstrcatW,addr idxPathW,liIndexesW
 invoke lstrcatW,addr idxPathW,addr idxIdW
 invoke lstrcatW,addr idxPathW,peJsonSuffix
 stdcall PackUiRegularFile,addr idxPathW
 test eax,eax
 jz .doneOk
 invoke lstrcpyA,addr zipA,peBundleIdxPreA
 stdcall ModAppend,addr zipA,512,peText2A
 stdcall ModAppend,addr zipA,512,peBundleJsonA
 test eax,eax
 jz .done
 stdcall ExZipAddFile,addr zipA,addr idxPathW
 test eax,eax
 jz .done
 stdcall EReadFile,addr idxPathW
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
 cmp [engineCancel],0
 jne .done
 cmp [modCancel],0
 jne .done
 stdcall JsonValueAt,[idxCtx],[objs],eax
 test eax,eax
 jz .nextObj
 stdcall JsonGet,[idxCtx],eax,liKeyHash
 stdcall JsonString,[idxCtx],eax,addr hashA,64
 cmp eax,40
 jne .nextObj
 mov al,byte [hashA]
 mov byte [relA],al
 mov al,byte [hashA+1]
 mov byte [relA+1],al
 mov byte [relA+2],'/'
 lea eax,[relA+3]
 invoke lstrcpyA,eax,addr hashA
 stdcall PeBundleAddRel,addr relA,peObjSubW,peBundleObjPreA
 test eax,eax
 jz .done
.nextObj:
 inc [objIdx]
 jmp .objLoop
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
.natZipSuffix db '/offset-natives/',0
endp

; Case-insensitive component boundary comparison for canonical Windows paths.
proc PeUnderRoot uses ebx esi edi,pathW,rootW
 locals
  prefix rw 2048
 endl
 invoke lstrlenW,[rootW]
 mov ebx,eax
 invoke lstrlenW,[pathW]
 cmp eax,ebx
 jb .no
 mov esi,[pathW]
 lea edi,[prefix]
 mov ecx,ebx
 rep movsw
 mov word [edi],0
 invoke lstrcmpiW,addr prefix,[rootW]
 test eax,eax
 jnz .no
 mov edi,[rootW]
 cmp word [edi+ebx*2-2],92
 je .yes
 mov esi,[pathW]
 cmp word [esi+ebx*2],0
 je .yes
 cmp word [esi+ebx*2],92
 je .yes
.no:
 xor eax,eax
 ret
.yes:
 mov eax,1
 ret
endp

proc PeDestination uses ebx esi edi
 invoke lstrlenW,peDestW
 test eax,eax
 jz .bad
 cmp eax,1900
 jae .bad
 invoke GetFullPathNameW,peDestW,2048,pePathW,0
 test eax,eax
 jz .bad
 cmp eax,1900
 jae .bad
 invoke lstrcpyW,peDestW,pePathW
 stdcall PeUnderRoot,peDestW,peProfile+VS_ROOT
 test eax,eax
 jnz .bad
 stdcall PeUnderRoot,peDestW,peDataDirW
 test eax,eax
 jnz .bad
 invoke GetFileAttributesW,peDestW
 cmp eax,-1
 jne .bad
 invoke lstrlenW,peDestW
 mov ebx,eax
 mov esi,peZipExt
 cmp [peFormat],1
 jne .extension
 mov esi,peMrExt
.extension:
 invoke lstrlenW,esi
 cmp ebx,eax
 jbe .bad
 sub ebx,eax
 lea edi,[peDestW+ebx*2]
 invoke lstrcmpiW,edi,esi
 test eax,eax
 jnz .bad
 invoke lstrcpyW,pePathW,peDestW
 invoke lstrlenW,pePathW
 lea edi,[pePathW+eax*2]
.parent:
 sub edi,2
 cmp edi,pePathW
 jbe .bad
 cmp word [edi],92
 jne .parent
 lea esi,[edi+2]
 invoke lstrlenW,esi
 stdcall PkComponentSafe,esi,eax
 test eax,eax
 jz .bad
 cmp edi,pePathW+4
 jne .split
 cmp word [pePathW+2],':'
 jne .split
 add edi,2
.split:
 mov word [edi],0
 stdcall VsDirectoryChain,pePathW,0
 ret
.bad:
 xor eax,eax
 ret
endp

proc PackExportBuild uses ebx esi edi
 locals
  root rw 1024
  id rb 128
  saves dd ?
  result dd ?
  index dd ?
  owned dd ?
 endl
 mov [result],0
 mov [owned],0
 invoke lstrcpyW,addr root,peRootW
 invoke lstrcpyA,addr id,peVersionA
 mov eax,[peIncludeSaves]
 mov [saves],eax
 stdcall PackExportInspect,addr root,addr id,[saves]
 test eax,eax
 jz .done
 stdcall PeMakeManifest
 test eax,eax
 jz .metadata
 stdcall PePrepareSources
 stdcall PeDestination
 test eax,eax
 jz .destination
 invoke lstrcpyW,peTempW,peDestW
 invoke GetTickCount
 cinvoke wsprintfW,pePathW,peTempFormat,eax
 invoke lstrcatW,peTempW,pePathW
 stdcall SetStatusA,peMsgWrite
 stdcall ExZipBegin,peTempW
 mov ebx,eax
 mov eax,[exZipOwned]
 mov [owned],eax
 test ebx,ebx
 jz .failed
 cmp [peFormat],3
 jne .meta
 stdcall ExZipAddMemory,peCfgName,peCfgA,[peCfgBytes]
 test eax,eax
 jz .failed
.meta:
 cmp [peFormat],4
 jne .generator
 invoke lstrlenA,peCompanionA
 stdcall ExZipAddMemory,peCfName,peCompanionA,eax
 test eax,eax
 jz .failed
.generator:
 stdcall ExZipAddMemory,peMetaName,peMetaA,[peMetaBytes]
 test eax,eax
 jz .failed
 cmp [peFormat],5
 jne .startPayload
 stdcall PeAddStandaloneBundle
 test eax,eax
 jz .failed
.startPayload:
 mov [index],0
.file:
 mov eax,[index]
 cmp eax,[peFileCount]
 jae .finish
 cmp [engineCancel],0
 jne .failed
 cmp [modCancel],0
 jne .failed
 imul ebx,eax,PE_ENTRY
 add ebx,peRecords
 mov eax,peOverridePrefix
 cmp [peFormat],3
 je .useMcPrefix
 cmp [peFormat],5
 jne .prefix
.useMcPrefix:
 mov eax,peMmcPrefix
.prefix:
 invoke lstrcpyA,peArchiveNameA,eax
 stdcall ModAppend,peArchiveNameA,512,ebx
 test eax,eax
 jz .failed
 lea edi,[ebx+PE_PATH]
 ; Source ancestry is rechecked immediately before the writer pins the file.
 invoke lstrcpyW,pePathW,edi
 invoke lstrlenW,pePathW
 lea esi,[pePathW+eax*2]
.parent:
 sub esi,2
 cmp word [esi],92
 jne .parent
 mov word [esi],0
 stdcall VsDirectoryChain,pePathW,0
 test eax,eax
 jz .failed
 stdcall PeWritePayload,ebx
 test eax,eax
 jz .failed
 inc [index]
 jmp .file
.finish:
 cmp [peFormat],5
 je .finishZip
 cmp [peFormat],3
 je .manifest
 mov eax,[peManifestBytes]
 mov word [peManifestA+eax],7D5Dh
 mov byte [peManifestA+eax+2],0
 add [peManifestBytes],2
.manifest:
 mov eax,[peFormat]
 stdcall ExZipAddMemory,dword [peManifestNames+eax*4-4],peManifestA,[peManifestBytes]
 test eax,eax
 jz .failed
.finishZip:
 stdcall ExZipFinish
 test eax,eax
 jz .failed
 cmp [peFormat],5
 je .verifyStandalone
 ; Reopen the on-disk archive through the importer's normal preflight.
 stdcall PackInspect,peTempW
 test eax,eax
 jz .failed
 jmp .publishExport
.verifyStandalone:
 ; Verify every entry in the written ZIP Central Directory + Local Headers cleanly.
 stdcall PkReadZip,peTempW
 mov ebx,[pkLastZipCount]
 stdcall PzFreeZip
 cmp ebx,[ezCount]
 jne .failed
 cmp ebx,3
 jb .failed
.publishExport:
 cmp [engineCancel],0
 jne .failed
 cmp [modCancel],0
 jne .failed
 invoke MoveFileExW,peTempW,peDestW,0
 test eax,eax
 jz .destination
 mov [owned],0
 mov [result],1
 stdcall SetStatusA,peMsgDone
 jmp .done
.metadata:
 stdcall SetStatusA,peMsgMetadata
 jmp .done
.destination:
 stdcall SetStatusA,peMsgDestination
 jmp .done
.failed:
 stdcall SetStatusA,peMsgFailed
.done:
 stdcall ExZipAbort
 cmp [owned],0
 je .status
 invoke DeleteFileW,peTempW
.status:
 cmp [engineCancel],0
 jne .cancel
 cmp [modCancel],0
 je .return
.cancel:
 stdcall SetStatusA,peMsgCancel
.return:
 mov eax,[result]
 ret
endp

include 'pack_export_zip.inc'
