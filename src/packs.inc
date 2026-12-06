; Original OFFSET modpack installer. Pure native x86 assembly + ZIP64/Inflate.
; Installs into a private sibling stage, atomically publishes a new instance.
PK_ZMAX = 65536
PK_ARCHIVE_MAX = 07FFFF000h ; ~2 GiB ZIP32 safe ceiling (supports full bundles with assets & launcher)
PK_ENTRY_MAX = 2147483647
PK_FMAX = 4096
PK_FPATH = 0
PK_FURL = 512
PK_FHASH = 2560
PK_FPROJECT = 2604
PK_FID = 2608
PK_FTOKEN = 2612
PK_FITEM = 2616
PK_FWNAME = 2620
PK_FSHA512 = PK_FWNAME+1024
PK_FCLASS = PK_FSHA512+132
PK_FDIST = PK_FCLASS+4
PK_FRESOLVED = PK_FDIST+4
PK_FWEB = PK_FRESOLVED+4
PK_FSIZE = PK_FWEB+256

PK_BLOCKED_MAX = 64
PK_B_NAME = 0
PK_B_URL  = 256
PK_B_PROJ = 768
PK_B_FILE = 772
PK_B_SIZE = 776

section '.packd' data readable writeable
pkZipCount dd 0
pkFileCount dd 0
pkLoaderKind dd 0
pkFormat dd 0
pkContext dd 0
pkText dd 0
pkZip dd 0
pkZipBytes dd 0
pkManifest dd 0
pkZipTotal dd 0
packLastError dd 0
pkSkipMissing dd 0
pkSkippedCount dd 0
pkBlockedCount dd 0
pkLastBlockedProj dd 0
pkLastBlockedFile dd 0
pkKeyFormat db 'formatVersion',0
pkKeyGame db 'game',0
pkKeyName db 'name',0
pkKeyFiles db 'files',0
pkKeyPath db 'path',0
pkKeyHash db 'hashes',0
pkKeySha db 'sha1',0
pkKeyDownloads db 'downloads',0
pkKeyDeps db 'dependencies',0
pkKeyMinecraft db 'minecraft',0
pkKeyEnv db 'env',0
pkKeyClient db 'client',0
pkKeyLoaderFabric db 'fabric-loader',0
pkKeyLoaderForge db 'forge',0
pkKeyLoaderNeo db 'neoforge',0
pkKeyLoaderQuilt db 'quilt-loader',0
pkKeyManifestType db 'manifestType',0
pkKeyManifestVersion db 'manifestVersion',0
pkKeyVersion db 'version',0
pkKeyModLoaders db 'modLoaders',0
pkKeyId db 'id',0
pkKeyOverrides db 'overrides',0
pkKeyRequired db 'required',0
pkKeyProject db 'projectID',0
pkKeyFile db 'fileID',0
pkGame db 'minecraft',0
pkModpack db 'minecraftModpack',0
pkRequired db 'required',0
pkOptional db 'optional',0
pkUnsupported db 'unsupported',0
pkMrManifest db 'modrinth.index.json',0
pkCfManifest db 'manifest.json',0
pkDefaultOverrides db 'overrides',0
pkClientOverrides db 'client-overrides',0
pkForgePrefix db 'forge-',0
pkNeoPrefix db 'neoforge-',0
pkFabricPrefix db 'fabric-',0
pkQuiltPrefix db 'quilt-',0
pkCfFileFmt db '%s%u/files/%u',0
pkCfProjectFmt db '%s%u',0
pkCfMirror db 'https://mod.mcimirror.top/curseforge/v1/mods/',0
pkCfBatchModsMirror db 'https://mod.mcimirror.top/curseforge/v1/mods',0
pkCfBatchFilesMirror db 'https://mod.mcimirror.top/curseforge/v1/mods/files',0
pkMcimMethodPost du 'POST',0
pkMcimPostHeaders du 'Content-Type: application/json',13,10,'Accept: application/json',13,10,'User-Agent: OFFSET/1.2.0 (native Minecraft launcher)',13,10,0
pkCfKData db 'data',0
pkCfKId db 'id',0
pkCfKGame db 'gameId',0
pkCfKClass db 'classId',0
pkCfKDistribution db 'allowModDistribution',0
pkCfKAvailable db 'isAvailable',0
pkCfKMod db 'modId',0
pkCfKFileName db 'fileName',0
pkCfKDownload db 'downloadUrl',0
pkCfKHashes db 'hashes',0
pkCfKAlgo db 'algo',0
pkCfKValue db 'value',0
pkCfKEarly db 'isEarlyAccessContent',0
pkCfKServer db 'isServerPack',0
pkCfKLinks db 'links',0
pkCfKWebUrl db 'websiteUrl',0
pkCfWebPrefix db 'https://www.curseforge.com/',0
pkCfDlFmt db '%s/download/%u',0
pkCfProjFileFmt db 'https://www.curseforge.com/projects/%u/files/%u',0
pkCfProjOnlyFmt db 'https://www.curseforge.com/projects/%u',0
pkMcimResponse dd 0
pkMcimContext dd 0
pkMcimRoot dd 0
pkBatchModPrefix db '{"modIds":[',0
pkBatchFilePrefix db '{"fileIds":[',0
pkBatchEnd db ']}',0
pkBatchNumFmt db '%u',0
pkBatchComma db ',',0
pkAppData du 'APPDATA',0
pkUserProfile du 'USERPROFILE',0
pkDownloadsDir du '\Downloads',0
pkExtraModsSuffix du '\extra-mods',0
pkMissingFileSuffix du '\missing-mods.txt',0
pkPrismDir du '\PrismLauncher\instances\',0
pkPrismGame du '\minecraft\',0
pkManualFmt db '未找到 %s：请放入根目录 extra-mods 或下载目录，或开启「跳过无法下载的模组」后重试（CurseForge %u / %u）。',0
pkMsgDoneSkipped db '整合包安装完成，已跳过 %u 个无法下载的模组（清单见实例目录 missing-mods.txt，可手动放入 mods）。',0
pkMsgBlockedAuto db '发现 %u 个无法自动下载的模组，已准备自动打开下载网页（下载到「下载」或根目录 extra-mods 后可继续导入）。',0
pkMsgModrinthFallback db '正在通过 Modrinth 补充校验受限模组…',0
pkSkipHeader db 0EFh,0BBh,0BFh,'# OFFSET Launcher - Skipped / Missing Mods (未自动下载的模组清单)',13,10
 db '# 请通过下方链接手动下载，放入本实例的 mods/ 目录，或放入启动器根目录 extra-mods/ 后重新导入。',13,10
 db '# Download manually and place into this instance''s mods/ folder (or root extra-mods/).',13,10,13,10,0
pkSkipCfLineFmt db '- %s',13,10,'  Download: %s',13,10,0
pkSkipCfUnresolvedFmt db '- CurseForge Project %u / File %u (metadata unavailable)',13,10,'  Download: https://www.curseforge.com/projects/%u/files/%u',13,10,0
pkSkipUrlLineFmt db '- %s',13,10,'  URL: %s',13,10,0
pkSkipPlainLineFmt db '- %s',13,10,0
pkExtJarW du '.jar',0
pkExtZipW du '.zip',0
pkExtLitemodW du '.litemod',0
pkCfModsPrefix db 'mods/',0
pkCfResourcePrefix db 'resourcepacks/',0
pkCfShaderPrefix db 'shaderpacks/',0
pkCfDataPrefix db 'datapacks/',0
pkCfSavesPrefix db 'saves/',0
pkHttpsPrefix db 'https://',0
pkEmpty db 0
pkSlash du '\',0
pkStageSuffix du '.offset-stage',0
pkOwnerSuffix du '\.offset-pack-stage',0
pkExtractSuffix du '\.offset-archive',0
pkLogSuffix du '\.offset-pack-extract.log',0
pkMarkerSuffix du '\.offset-pack.json',0
pkStar du '\*',0
pkMarkerPrefix db '{"complete":true,"name":',0
pkMarkerMiddle db ',"version":"',0
pkMarkerEnd db '"}',0
pkOwnedVersions du 'versions',0
pkOwnedLibraries du 'libraries',0
pkOwnedAssets du 'assets',0
pkOwnedProfiles du 'launcher_profiles.json',0
pkOwnedStore du 'launcher_profiles_microsoft_store.json',0
pkDeviceCon du 'CON',0
pkDevicePrn du 'PRN',0
pkDeviceAux du 'AUX',0
pkDeviceNul du 'NUL',0
pkDeviceIn du 'CONIN$',0
pkDeviceOut du 'CONOUT$',0
pkMsgStart db '正在安装整合包…',0
pkMsgArchive db '整合包压缩文件无效、路径不安全或超过支持范围。',0
pkMsgManifest db '整合包清单无效，或包含暂不支持的依赖。',0
pkMsgDestination db '实例目录已存在，或临时目录不属于本整合包。',0
pkMsgResolve db '正在核对整合包依赖（%u/%u）…',0
pkMsgFiles db '正在安装整合包文件（%u/%u）…',0
pkMsgBlocked db '无法验证 CurseForge 项目 %u 的文件 %u，请检查来源和文件版本。',0
pkMsgNetwork db '整合包文件下载或校验失败，临时缓存已保留。',0
pkMsgOverride db '整合包配置复制失败，临时缓存已保留。',0
pkMsgDone db '整合包安装完成，可选择并启动。',0
pkMsgCancel db '整合包安装已取消，临时缓存已保留。',0
packInstalledVersion rb 128
packInstalledName rb 256
pkNameRaw rb 2048
pkBase rb 128
pkLoader rb 128
pkOverrides rb 512
pkStage rw 1024
pkDestination rw 1024
packExtraModsRoot rw 1024
pkArchive rw 1024
pkExtract rw 1024
pkPath rw 2048
pkSource rw 2048
pkWide rw 512
pkComponent rw 256
pkValue rb 4096
pkValue2 rb 2048
pkArchiveHash rb 41
pkMarker rb 4096
pkMcimUrl rb 8192
pkMcimWideUrl rw 8192
pkBatchBody rb 8192
pkBatchIds rd 128
pkSkippedLog rb 32768
pkBlockedItems rb PK_B_SIZE*PK_BLOCKED_MAX
pkZipNames rd PK_ZMAX
pkZipRecords rb PK_ZMAX*PZ_REC_STRIDE
pkDownloadNames rd PK_FMAX
pkFiles rb PK_FMAX*PK_FSIZE

section '.packc' code readable executable
 nop

; Strict bounded JSON string; rejects decoded NUL aliases.
proc PkString uses ebx,ctx,token,dest,capacity
 stdcall JsonString,[ctx],[token],[dest],[capacity]
 test eax,eax
 jz .bad
 cmp eax,[capacity]
 jae .bad
 mov ebx,eax
 invoke lstrlenA,[dest]
 cmp eax,ebx
 jne .bad
 mov eax,1
 ret
.bad: xor eax,eax
 ret
endp

; Case-insensitive UTF-16 prefix match (length in WCHARs). Returns pointer
; past prefix in EAX on match, or 0 on mismatch.
proc PkWidePrefixI uses esi edi,strW,prefixW,lenW
 mov esi,[strW]
 mov edi,[prefixW]
 mov ecx,[lenW]
 test ecx,ecx
 jz .match
.loop:
 mov ax,[esi]
 mov dx,[edi]
 cmp ax,'A'
 jb .aOk
 cmp ax,'Z'
 ja .aOk
 add ax,32
.aOk:
 cmp dx,'A'
 jb .dOk
 cmp dx,'Z'
 ja .dOk
 add dx,32
.dOk:
 cmp ax,dx
 jne .no
 add esi,2
 add edi,2
 dec ecx
 jnz .loop
.match:
 mov eax,esi
 ret
.no:
 xor eax,eax
 ret
endp

; Case-insensitive ASCII prefix match. Returns 1 if source starts with prefix.
proc PkPrefixI uses esi edi,source,prefix
 mov esi,[source]
 mov edi,[prefix]
.loop:
 mov al,[edi]
 test al,al
 jz .yes
 mov dl,[esi]
 cmp al,'A'
 jb .aOk
 cmp al,'Z'
 ja .aOk
 add al,32
.aOk:
 cmp dl,'A'
 jb .dOk
 cmp dl,'Z'
 ja .dOk
 add dl,32
.dOk:
 cmp al,dl
 jne .no
 inc esi
 inc edi
 jmp .loop
.yes: mov eax,1
 ret
.no: xor eax,eax
 ret
endp

; Strip redundant "<mcVersion>-" prefix from a Forge/NeoForge loader string
; (e.g. "1.20.1-47.2.0" -> "47.2.0"), matching Prism Launcher normalization.
proc PkStripForgePrefix uses ebx esi edi,baseA,loaderA
 invoke lstrlenA,[baseA]
 test eax,eax
 jz .done
 mov ebx,eax
 mov esi,[loaderA]
 mov edi,[baseA]
 mov ecx,ebx
 repe cmpsb
 jne .done
 cmp byte [esi],'-'
 jne .done
 inc esi
 cmp byte [esi],0
 je .done
 invoke lstrcpyA,[loaderA],esi
.done:
 ret
endp

; Normalize a relative manifest/override path:
; - Convert '\' to '/'
; - Strip leading './' and collapse '//'
; - Strip trailing '/'
proc PkNormalizeRelPath uses ebx esi edi,srcA,dstA,cap
 mov esi,[srcA]
 mov edi,[dstA]
 mov ebx,[cap]
 cmp ebx,2
 jb .bad
 dec ebx
.stripLead:
 cmp byte [esi],'.'
 jne .copy
 cmp byte [esi+1],'/'
 je .skipLead
 cmp byte [esi+1],92
 jne .copy
.skipLead:
 add esi,2
 jmp .stripLead
.copy:
 xor ecx,ecx
 xor edx,edx
.loop:
 lodsb
 test al,al
 jz .trimEnd
 cmp al,92
 jne .notBack
 mov al,'/'
.notBack:
 cmp al,'/'
 jne .store
 test edx,edx
 jnz .loop
 mov edx,1
 jmp .put
.store:
 xor edx,edx
.put:
 cmp ecx,ebx
 jae .bad
 stosb
 inc ecx
 jmp .loop
.trimEnd:
 test ecx,ecx
 jz .finish
 cmp byte [edi-1],'/'
 jne .finish
 dec edi
 dec ecx
 jmp .trimEnd
.finish:
 mov byte [edi],0
 test ecx,ecx
 jz .bad
 mov eax,1
 ret
.bad:
 mov edi,[dstA]
 mov byte [edi],0
 xor eax,eax
 ret
endp

; One Windows path component, including DOS-device and trailing-dot checks.
proc PkComponentSafe uses ebx esi edi,source,length
 mov ecx,[length]
 test ecx,ecx
 jz .bad
 cmp ecx,255
 ja .bad
 mov esi,[source]
 lea edi,[pkComponent]
 xor ebx,ebx
.copy:
 lodsw
 cmp ax,32
 jb .bad
 cmp ax,127
 je .bad
 cmp ax,':'
 je .bad
 cmp ax,92
 je .bad
 cmp ax,'*'
 je .bad
 cmp ax,'?'
 je .bad
 cmp ax,'"'
 je .bad
 cmp ax,'<'
 je .bad
 cmp ax,'>'
 je .bad
 cmp ax,'|'
 je .bad
 cmp ax,'.'
 jne .stem
 test ebx,ebx
 jnz .stem
 mov ebx,1
 mov word [edi],0
.stem:
 test ebx,ebx
 jnz .next
 stosw
.next:
 dec ecx
 jnz .copy
 cmp word [esi-2],'.'
 je .bad
 cmp word [esi-2],' '
 je .bad
 test ebx,ebx
 jnz .devices
 mov word [edi],0
.devices:
 invoke lstrcmpiW,pkComponent,pkDeviceCon
 test eax,eax
 jz .bad
 invoke lstrcmpiW,pkComponent,pkDevicePrn
 test eax,eax
 jz .bad
 invoke lstrcmpiW,pkComponent,pkDeviceAux
 test eax,eax
 jz .bad
 invoke lstrcmpiW,pkComponent,pkDeviceNul
 test eax,eax
 jz .bad
 invoke lstrcmpiW,pkComponent,pkDeviceIn
 test eax,eax
 jz .bad
 invoke lstrcmpiW,pkComponent,pkDeviceOut
 test eax,eax
 jz .bad
 invoke lstrlenW,pkComponent
 cmp eax,4
 jne .good
 mov ax,[pkComponent+6]
 cmp ax,'1'
 jb .super
 cmp ax,'9'
 jbe .port
.super:
 cmp ax,00B9h
 je .port
 cmp ax,00B2h
 je .port
 cmp ax,00B3h
 jne .good
.port:
 mov ax,[pkComponent]
 or ax,20h
 cmp ax,'c'
 jne .lpt
 mov ax,[pkComponent+2]
 or ax,20h
 cmp ax,'o'
 jne .good
 mov ax,[pkComponent+4]
 or ax,20h
 cmp ax,'m'
 je .bad
.lpt:
 mov ax,[pkComponent]
 or ax,20h
 cmp ax,'l'
 jne .good
 mov ax,[pkComponent+2]
 or ax,20h
 cmp ax,'p'
 jne .good
 mov ax,[pkComponent+4]
 or ax,20h
 cmp ax,'t'
 je .bad
.good: mov eax,1
 ret
.bad: xor eax,eax
 ret
endp

; UTF-8 relative paths, no slash aliases, empty/dot components or NT devices.
; A single final slash is permitted only for archive pkDirectoryArg records.
proc PkSafePath uses ebx esi edi,path,pkDirectoryArg
 invoke lstrlenA,[path]
 cmp eax,511
 ja .bad
 test eax,eax
 jz .bad
 invoke MultiByteToWideChar,65001,8,[path],-1,pkWide,512
 test eax,eax
 jz .bad
 mov esi,pkWide
 mov edi,esi
 xor ebx,ebx
.scan:
 lodsw
 test ax,ax
 jz .last
 cmp ax,'/'
 je .component
 inc ebx
 jmp .scan
.component:
 stdcall PkComponentSafe,edi,ebx
 test eax,eax
 jz .bad
 mov edi,esi
 xor ebx,ebx
 jmp .scan
.last:
 test ebx,ebx
 jnz .checkLast
 cmp [pkDirectoryArg],1
 jne .bad
 cmp edi,pkWide
 je .bad
 mov eax,1
 ret
.checkLast:
 stdcall PkComponentSafe,edi,ebx
 ret
.bad: xor eax,eax
 ret
endp

; Returns 1 if path's top-level component is launcher-owned (versions, libraries,
; assets, launcher_profiles*.json, .offset-*). Caller must validate PkSafePath first.
proc PkIsOwnedPath uses esi edi,path
 invoke MultiByteToWideChar,65001,8,[path],-1,pkWide,512
 test eax,eax
 jz .owned
 mov esi,pkWide
 mov edi,pkComponent
.root:
 lodsw
 cmp ax,'/'
 je .pkEnd
 test ax,ax
 je .pkEnd
 stosw
 jmp .root
.pkEnd:
 mov word [edi],0
 invoke lstrcmpiW,pkComponent,pkOwnedVersions
 test eax,eax
 jz .owned
 invoke lstrcmpiW,pkComponent,pkOwnedLibraries
 test eax,eax
 jz .owned
 invoke lstrcmpiW,pkComponent,pkOwnedAssets
 test eax,eax
 jz .owned
 invoke lstrcmpiW,pkComponent,pkOwnedProfiles
 test eax,eax
 jz .owned
 invoke lstrcmpiW,pkComponent,pkOwnedStore
 test eax,eax
 jz .owned
 cmp word [pkComponent],'.'
 jne .notOwned
 mov esi,pkComponent+2
 mov edi,.offset
 mov ecx,7
.prefix:
 lodsw
 or ax,20h
 cmp al,[edi]
 jne .notOwned
 inc edi
 loop .prefix
.owned:
 mov eax,1
 ret
.offset db 'offset-',0
.notOwned:
 xor eax,eax
 ret
endp

; Payload cannot supply launcher-owned versions, caches or configuration.
proc PkPayloadSafe,path
 stdcall PkSafePath,[path],0
 test eax,eax
 jz .bad
 stdcall PkIsOwnedPath,[path]
 test eax,eax
 jnz .bad
 mov eax,1
 ret
.bad: xor eax,eax
 ret
endp

; Sorted pointers into stable record storage. Return a matching pointer, or
; zero on a miss. On insertion only the pointer suffix moves.
proc PkNameIndex uses ebx esi edi,table,count,nameW,insert
 local low:DWORD,high:DWORD
 mov [low],0
 mov eax,[count]
 mov [high],eax
 mov esi,[table]
.search:
 mov ebx,[low]
 cmp ebx,[high]
 jae .miss
 add ebx,[high]
 shr ebx,1
 mov edi,[esi+ebx*4]
 invoke lstrcmpiW,[nameW],edi
 test eax,eax
 jz .found
 js .left
 inc ebx
 mov [low],ebx
 jmp .search
.left:
 mov [high],ebx
 jmp .search
.found:
 mov eax,edi
 ret
.miss:
 cmp [insert],0
 je .zero
 mov ecx,[count]
 lea edi,[esi+ecx*4]
 sub ecx,ebx
 lea esi,[edi-4]
 std
 rep movsd
 cld
 mov eax,[nameW]
 mov [edi],eax
.zero:
 xor eax,eax
 ret
endp

; Check an existing private stage recursively before writing anything into it.
; Reject all reparse points; this also checks parents used for continuation.
proc PkTreeSafe uses ebx esi edi,pkDirectoryArg,depth
 locals
  find WIN32_FIND_DATAW
  handle dd ?
  mask rw 2048
  result dd ?
 endl
 mov [result],0
 cmp [depth],48
 ja .done
 invoke GetFileAttributesW,[pkDirectoryArg]
 cmp eax,-1
 je .done
 test eax,400h
 jnz .done
 test eax,FILE_ATTRIBUTE_DIRECTORY
 jz .done
 invoke lstrlenW,[pkDirectoryArg]
 cmp eax,1500
 ja .done
 invoke lstrcpyW,addr mask,[pkDirectoryArg]
 invoke lstrcatW,addr mask,pkStar
 invoke FindFirstFileW,addr mask,addr find
 cmp eax,-1
 je .empty
 mov [handle],eax
.entry:
 cmp word [find.cFileName],'.'
 jne .check
 cmp word [find.cFileName+2],0
 je .next
 cmp word [find.cFileName+2],'.'
 jne .check
 cmp word [find.cFileName+4],0
 je .next
.check:
 test [find.dwFileAttributes],400h
 jnz .close
 test [find.dwFileAttributes],FILE_ATTRIBUTE_DIRECTORY
 jz .next
 invoke lstrcpyW,addr mask,[pkDirectoryArg]
 invoke lstrcatW,addr mask,pkSlash
 invoke lstrcatW,addr mask,addr find.cFileName
 mov eax,[depth]
 inc eax
 stdcall PkTreeSafe,addr mask,eax
 test eax,eax
 jz .close
.next:
 invoke FindNextFileW,[handle],addr find
 test eax,eax
 jnz .entry
 invoke GetLastError
 cmp eax,18
 jne .close
 mov [result],1
.close:
 invoke FindClose,[handle]
 jmp .done
.empty:
 invoke GetLastError
 cmp eax,2
 jne .done
 mov [result],1
.done:
 mov eax,[result]
 ret
endp

; Resolve target to a full path; existing final instances are never replaced.
; Resume only a stage carrying the exact archive SHA1 owner marker.
proc PkAncestorsSafe uses ebx esi edi,path
 local copy rw 1024
 invoke lstrlenW,[path]
 cmp eax,1024
 jae .bad
 invoke lstrcpyW,addr copy,[path]
 lea esi,[copy]
 cmp word [esi+2],':'
 jne .bad
 cmp word [esi+4],92
 jne .bad
 lea edi,[esi+6]
.loop:
 mov ax,[edi]
 test ax,ax
 jz .last
 cmp ax,92
 jne .next
 mov word [edi],0
 invoke GetFileAttributesW,esi
 mov word [edi],92
 cmp eax,-1
 je .bad
 test eax,400h
 jnz .bad
 test eax,FILE_ATTRIBUTE_DIRECTORY
 jz .bad
.next:
 add edi,2
 jmp .loop
.last:
 invoke GetFileAttributesW,esi
 cmp eax,-1
 je .bad
 test eax,400h
 jnz .bad
 test eax,FILE_ATTRIBUTE_DIRECTORY
 jz .bad
 mov eax,1
 ret
.bad: xor eax,eax
 ret
endp

; Match the worker's exact 40-byte ownership marker without traversing the stage.
proc PackStageMatches uses ebx,stageW,hashA
 locals
  marker rw 1024
  text rb 41
  got dd ?
 endl
 stdcall VsDirectoryChain,[stageW],0
 test eax,eax
 jz .bad
 invoke lstrcpyW,addr marker,[stageW]
 invoke lstrcatW,addr marker,pkOwnerSuffix
 stdcall VsRegularFile,addr marker
 test eax,eax
 jz .bad
 invoke CreateFileW,addr marker,GENERIC_READ,FILE_SHARE_READ,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0
 cmp eax,-1
 je .bad
 mov ebx,eax
 invoke ReadFile,ebx,addr text,41,addr got,0
 push eax
 invoke CloseHandle,ebx
 pop eax
 test eax,eax
 jz .bad
 cmp [got],40
 jne .bad
 mov byte [text+40],0
 invoke lstrcmpA,addr text,[hashA]
 test eax,eax
 jnz .bad
 mov eax,1
 ret
.bad:
 xor eax,eax
 ret
endp

proc PkPrepareStage uses ebx esi edi,destination
 local parent rw 1024
 invoke GetFullPathNameW,[destination],1024,pkDestination,0
 test eax,eax
 jz .bad
 cmp eax,850
 ja .bad
 invoke GetFileAttributesW,pkDestination
 cmp eax,-1
 jne .bad
 invoke lstrcpyW,pkStage,pkDestination
 invoke lstrcatW,pkStage,pkStageSuffix
 invoke lstrcpyW,pkExtract,pkStage
 invoke lstrcatW,pkExtract,pkExtractSuffix
 invoke lstrcpyW,addr parent,pkDestination
 lea esi,[parent]
 invoke lstrlenW,esi
 lea edi,[esi+eax*2]
.parent:
 cmp edi,esi
 jbe .bad
 sub edi,2
 cmp word [edi],92
 jne .parent
 mov word [edi],0
 stdcall PkAncestorsSafe,addr parent
 test eax,eax
 jz .bad
 invoke GetFileAttributesW,pkStage
 cmp eax,-1
 jne .resume
 invoke CreateDirectoryW,pkStage,0
 test eax,eax
 jz .bad
 invoke lstrcpyW,pkPath,pkStage
 invoke lstrcatW,pkPath,pkOwnerSuffix
 stdcall PkWriteNew,pkPath,pkArchiveHash
 test eax,eax
 jz .bad
 jmp .ready
.resume:
 stdcall PkTreeSafe,pkStage,0
 test eax,eax
 jz .bad
 stdcall PackStageMatches,pkStage,pkArchiveHash
 test eax,eax
 jz .bad
.ready:
 mov eax,1
 ret
.bad: xor eax,eax
 ret
endp

proc PkWriteNew uses ebx,path,text
 local file:DWORD,written:DWORD,size:DWORD
 invoke lstrlenA,[text]
 mov [size],eax
 invoke CreateFileW,[path],GENERIC_WRITE,FILE_SHARE_READ,0,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,0
 cmp eax,-1
 je .bad
 mov [file],eax
 invoke WriteFile,eax,[text],[size],addr written,0
 mov ebx,eax
 invoke CloseHandle,[file]
 test ebx,ebx
 jz .bad
 mov eax,[written]
 cmp eax,[size]
 jne .bad
 mov eax,1
 ret
.bad: xor eax,eax
 ret
endp

; Native ZIP streaming eliminates the tar.exe intermediate unpack step;
; keep PkExtractArchive as an archive-readiness check for callers & tests.
proc PkExtractArchive
 cmp [pkZipCount],0
 je .bad
 cmp word [pkArchive],0
 je .bad
 mov eax,1
 ret
.bad: xor eax,eax
 ret
endp

; Accept any valid HTTPS download URL (matching Prism Launcher: all Modrinth
; pack downloads are verified against their cryptographic SHA-1/SHA-512 hash).
proc PkTrustedUrl uses esi,url
 stdcall PkPrefixI,[url],pkHttpsPrefix
 test eax,eax
 jz .bad
 mov esi,[url]
 add esi,8
 xor ecx,ecx
.host:
 lodsb
 test al,al
 jz .bad
 cmp al,'/'
 je .hostEnd
 cmp al,'@'
 je .bad
 cmp al,33
 jb .bad
 cmp al,126
 ja .bad
 inc ecx
 cmp ecx,253
 jae .bad
 jmp .host
.hostEnd:
 test ecx,ecx
 jz .bad
 xor ecx,ecx
.path:
 lodsb
 test al,al
 jz .good
 cmp al,32
 jb .bad
 cmp al,127
 je .bad
 cmp al,'\'
 je .bad
 cmp al,'#'
 je .bad
 inc ecx
 cmp ecx,2000
 jae .bad
 jmp .path
.good: mov eax,1
 ret
.bad: xor eax,eax
 ret
endp

; Register file path in pkDownloadNames. Returns 1=added, 2=duplicate, 0=invalid.
proc PkFileUnique uses ebx esi,index
 mov ebx,[index]
 imul ebx,PK_FSIZE
 add ebx,pkFiles
 stdcall PkPayloadSafe,ebx
 test eax,eax
 jz .bad
 lea esi,[ebx+PK_FWNAME]
 invoke lstrcpyW,esi,pkWide
 stdcall PkNameIndex,pkDownloadNames,[index],esi,1
 test eax,eax
 jnz .dup
 mov eax,1
 ret
.dup:
 mov eax,2
 ret
.bad: xor eax,eax
 ret
endp

proc PkReadDependencies uses ebx esi edi,root
 local deps:DWORD,token:DWORD,index:DWORD
 stdcall JsonGet,[pkContext],[root],pkKeyDeps
 mov [deps],eax
 stdcall JsonCount,[pkContext],eax
 test eax,eax
 jz .bad
 cmp eax,16
 ja .bad
 stdcall JsonGet,[pkContext],[deps],pkKeyMinecraft
 stdcall PkString,[pkContext],eax,pkBase,128
 test eax,eax
 jz .bad
 stdcall LoaderSafeId,pkBase
 test eax,eax
 jz .bad
 mov [index],0
 mov [pkLoaderKind],0
 mov byte [pkLoader],0
.loop:
 mov eax,[index]
 cmp eax,4
 jae .good
 mov eax,[.keys+eax*4]
 stdcall JsonGet,[pkContext],[deps],eax
 test eax,eax
 jz .next
 cmp [pkLoaderKind],0
 jne .bad
 mov [token],eax
 stdcall PkString,[pkContext],eax,pkLoader,128
 test eax,eax
 jz .bad
 stdcall LoaderSafeId,pkLoader
 test eax,eax
 jz .bad
 mov eax,[index]
 inc eax
 mov [pkLoaderKind],eax
.next:
 inc [index]
 jmp .loop
.keys dd pkKeyLoaderFabric,pkKeyLoaderForge,pkKeyLoaderNeo,pkKeyLoaderQuilt
.good:
 cmp [pkLoaderKind],2
 je .strip
 cmp [pkLoaderKind],3
 jne .accepted
.strip:
 stdcall PkStripForgePrefix,pkBase,pkLoader
.accepted: mov eax,1
 ret
.bad: xor eax,eax
 ret
endp

proc PkReadMr uses ebx esi edi,root
 local list:DWORD,count:DWORD,index:DWORD,item:DWORD,urls:DWORD,urlIndex:DWORD,hasHash:DWORD
 stdcall JsonGet,[pkContext],[root],pkKeyFormat
 stdcall JsonInt,[pkContext],eax
 cmp eax,1
 jne .bad
 stdcall JsonGet,[pkContext],[root],pkKeyGame
 stdcall PkString,[pkContext],eax,pkValue,4096
 test eax,eax
 jz .bad
 invoke lstrcmpiA,pkValue,pkGame
 test eax,eax
 jnz .bad
 stdcall PkReadDependencies,[root]
 test eax,eax
 jz .bad
 invoke lstrcpyA,pkOverrides,pkDefaultOverrides
 stdcall JsonGet,[pkContext],[root],pkKeyFiles
 mov [list],eax
 stdcall PIsArray,[pkContext],eax
 test eax,eax
 jz .bad
 stdcall JsonCount,[pkContext],[list]
 cmp eax,PK_FMAX
 ja .bad
 mov [count],eax
 mov [index],0
 mov [pkFileCount],0
 stdcall JsonAt,[pkContext],[list],0
 mov [item],eax
.loop:
 mov eax,[index]
 cmp eax,[count]
 jae .good
 ; env and env.client are both optional in the Modrinth mrpack spec (default: required).
 stdcall JsonGet,[pkContext],[item],pkKeyEnv
 test eax,eax
 jz .file
 stdcall JsonGet,[pkContext],eax,pkKeyClient
 test eax,eax
 jz .file
 stdcall PkString,[pkContext],eax,pkValue,4096
 test eax,eax
 jz .file
 invoke lstrcmpiA,pkValue,pkUnsupported
 test eax,eax
 jz .next
.file:
 mov ebx,[pkFileCount]
 imul ebx,PK_FSIZE
 add ebx,pkFiles
 mov dword [ebx+PK_FRESOLVED],1
 mov byte [ebx+PK_FURL],0
 mov byte [ebx+PK_FHASH],0
 mov byte [ebx+PK_FSHA512],0
 stdcall JsonGet,[pkContext],[item],pkKeyPath
 stdcall PkString,[pkContext],eax,pkValue,512
 test eax,eax
 jz .bad
 stdcall PkNormalizeRelPath,pkValue,ebx,512
 test eax,eax
 jz .bad
 stdcall PkFileUnique,[pkFileCount]
 test eax,eax
 jz .bad
 cmp eax,2
 je .next                       ; deduplicate identical path
 mov [hasHash],0
 stdcall JsonGet,[pkContext],[item],pkKeyHash
 mov esi,eax
 test esi,esi
 jz .bad
 stdcall JsonGet,[pkContext],esi,pkKeySha
 test eax,eax
 jz .trySha512
 lea edi,[ebx+PK_FHASH]
 stdcall PkString,[pkContext],eax,edi,41
 test eax,eax
 jz .bad
 stdcall ModIsSha1,edi
 test eax,eax
 jz .bad
 mov [hasHash],1
.trySha512:
 stdcall JsonGet,[pkContext],esi,psSha512
 test eax,eax
 jz .checkHash
 lea edi,[ebx+PK_FSHA512]
 stdcall PkString,[pkContext],eax,edi,129
 test eax,eax
 jz .bad
 stdcall ModIsHexDigest,edi,128
 test eax,eax
 jz .bad
 mov [hasHash],1
.checkHash:
 cmp [hasHash],0
 je .bad
 stdcall JsonGet,[pkContext],[item],pkKeyDownloads
 mov [urls],eax
 mov [ebx+PK_FTOKEN],eax
 mov edx,[item]
 mov [ebx+PK_FITEM],edx
 ; Empty downloads array is allowed when the file is supplied via overrides.
 stdcall JsonCount,[pkContext],[urls]
 test eax,eax
 jz .next
 mov [urlIndex],0
.urls:
 cmp [urlIndex],16
 jae .bad
 stdcall JsonAt,[pkContext],[urls],[urlIndex]
 test eax,eax
 jz .bad
 lea edi,[ebx+PK_FURL]
 stdcall PkString,[pkContext],eax,edi,2048
 test eax,eax
 jz .nextUrl
 stdcall PkTrustedUrl,edi
 test eax,eax
 jnz .accepted
.nextUrl:
 inc [urlIndex]
 jmp .urls
.accepted:
 inc [pkFileCount]
.next:
 stdcall JsonNext,[pkContext],[item]
 mov [item],eax
 inc [index]
 jmp .loop
.good: mov eax,1
 ret
.bad: xor eax,eax
 ret
endp

proc PkReadCf uses ebx esi edi,root
 local mc:DWORD,list:DWORD,count:DWORD,index:DWORD,item:DWORD,primary:DWORD
 stdcall JsonGet,[pkContext],[root],pkKeyManifestType
 stdcall PkString,[pkContext],eax,pkValue,4096
 test eax,eax
 jz .bad
 invoke lstrcmpiA,pkValue,pkModpack
 test eax,eax
 jnz .bad
 stdcall JsonGet,[pkContext],[root],pkKeyManifestVersion
 test eax,eax
 jz .overrides
 stdcall JsonInt,[pkContext],eax
 cmp eax,1
 jne .bad
.overrides:
 invoke lstrcpyA,pkOverrides,pkDefaultOverrides
 stdcall JsonGet,[pkContext],[root],pkKeyOverrides
 test eax,eax
 jz .minecraft
 stdcall JsonString,[pkContext],eax,pkValue,512
 test eax,eax
 jz .emptyOverrides
 cmp eax,512
 jae .bad
 stdcall PkNormalizeRelPath,pkValue,pkOverrides,512
 test eax,eax
 jz .emptyOverrides
 stdcall PkSafePath,pkOverrides,0
 test eax,eax
 jz .bad
 jmp .minecraft
.emptyOverrides:
 mov byte [pkOverrides],0
.minecraft:
 stdcall JsonGet,[pkContext],[root],pkKeyMinecraft
 mov [mc],eax
 stdcall JsonGet,[pkContext],eax,pkKeyVersion
 stdcall PkString,[pkContext],eax,pkBase,128
 test eax,eax
 jz .bad
 stdcall LoaderSafeId,pkBase
 test eax,eax
 jz .bad
 mov [pkLoaderKind],0
 mov byte [pkLoader],0
 stdcall JsonGet,[pkContext],[mc],pkKeyModLoaders
 mov [list],eax
 stdcall JsonCount,[pkContext],eax
 cmp eax,16
 ja .bad
 test eax,eax
 jz .files
 mov [count],eax
 cmp eax,1
 je .single
 mov [primary],0
 xor ebx,ebx
.select:
 stdcall JsonAt,[pkContext],[list],ebx
 mov esi,eax
 stdcall JsonGet,[pkContext],esi,.primaryKey
 stdcall JsonBool,[pkContext],eax
 cmp eax,1
 jne .advance
 cmp [primary],0
 jne .advance
 mov [primary],esi
.advance:
 inc ebx
 cmp ebx,[count]
 jb .select
 mov eax,[primary]
 test eax,eax
 jnz .chosen
 ; Prism fallback: if no modLoader has primary:true, pick the first entry.
.single:
 stdcall JsonAt,[pkContext],[list],0
 jmp .chosen
.primaryKey db 'primary',0
.chosen:
 stdcall JsonGet,[pkContext],eax,pkKeyId
 stdcall PkString,[pkContext],eax,pkValue,4096
 test eax,eax
 jz .bad
 mov esi,pkValue
 mov edi,pkForgePrefix
 mov ebx,2
 stdcall PkPrefixI,esi,edi
 test eax,eax
 jnz .loader
 mov edi,pkNeoPrefix
 mov ebx,3
 stdcall PkPrefixI,esi,edi
 test eax,eax
 jnz .loader
 mov edi,pkFabricPrefix
 mov ebx,1
 stdcall PkPrefixI,esi,edi
 test eax,eax
 jnz .loader
 mov edi,pkQuiltPrefix
 mov ebx,4
 stdcall PkPrefixI,esi,edi
 test eax,eax
 jz .bad
.loader:
 invoke lstrlenA,edi
 add esi,eax
 invoke lstrlenA,esi
 cmp eax,127
 ja .bad
 invoke lstrcpyA,pkLoader,esi
 cmp ebx,2
 je .stripCfLoader
 cmp ebx,3
 jne .validateLoader
.stripCfLoader:
 stdcall PkStripForgePrefix,pkBase,pkLoader
.validateLoader:
 stdcall LoaderSafeId,pkLoader
 test eax,eax
 jz .bad
 mov [pkLoaderKind],ebx
.files:
 mov [pkFileCount],0
 stdcall JsonGet,[pkContext],[root],pkKeyFiles
 test eax,eax
 jz .good
 mov [list],eax
 stdcall PIsArray,[pkContext],eax
 test eax,eax
 jz .bad
 stdcall JsonCount,[pkContext],[list]
 cmp eax,PK_FMAX
 ja .bad
 mov [count],eax
 mov [index],0
 stdcall JsonAt,[pkContext],[list],0
 mov [item],eax
.loop:
 mov eax,[index]
 cmp eax,[count]
 jae .good
 ; CurseForge spec / Prism: "required" is optional and defaults to true.
 stdcall JsonGet,[pkContext],[item],pkKeyRequired
 test eax,eax
 jz .addFile
 stdcall JsonBool,[pkContext],eax
 test eax,eax
 jz .next
.addFile:
 stdcall PkAddCfFile,[item]
 test eax,eax
 jz .bad
.next:
 stdcall JsonNext,[pkContext],[item]
 mov [item],eax
 inc [index]
 jmp .loop
.good: mov eax,1
 ret
.bad: xor eax,eax
 ret
endp

; Add a CurseForge (projectID, fileID) record, deduplicating identical pairs.
proc PkAddCfFile uses ebx esi edi,item
 local proj:DWORD,fid:DWORD
 stdcall JsonGet,[pkContext],[item],pkKeyProject
 stdcall JsonInt,[pkContext],eax
 test eax,eax
 jle .bad
 mov [proj],eax
 stdcall JsonGet,[pkContext],[item],pkKeyFile
 stdcall JsonInt,[pkContext],eax
 test eax,eax
 jle .bad
 mov [fid],eax
 ; Skip exact duplicate (projectID, fileID) entries present in some manifests.
 xor esi,esi
.dedup:
 cmp esi,[pkFileCount]
 jae .append
 imul edi,esi,PK_FSIZE
 add edi,pkFiles
 mov eax,[edi+PK_FPROJECT]
 cmp eax,[proj]
 jne .nextDedup
 mov eax,[edi+PK_FID]
 cmp eax,[fid]
 je .ok
.nextDedup:
 inc esi
 jmp .dedup
.append:
 mov ebx,[pkFileCount]
 cmp ebx,PK_FMAX
 jae .bad
 imul ebx,PK_FSIZE
 add ebx,pkFiles
 mov edi,ebx
 xor eax,eax
 mov ecx,PK_FSIZE/4
 rep stosd
 mov eax,[proj]
 mov [ebx+PK_FPROJECT],eax
 mov eax,[fid]
 mov [ebx+PK_FID],eax
 mov dword [ebx+PK_FDIST],1
 inc [pkFileCount]
.ok:
 mov eax,1
 ret
.bad:
 xor eax,eax
 ret
endp

proc PkCloseManifest
 cmp [pkContext],0
 je .text
 stdcall JsonFree,[pkContext]
 mov [pkContext],0
.text:
 stdcall FreeMem,[pkText]
 mov [pkText],0
 ret
endp

proc PkReadManifest uses ebx
 local result:DWORD
 mov [result],0
 stdcall PkCaptureEntry,[pkManifestIndex]
 test eax,eax
 jz .done
 mov [pkText],eax
 stdcall PkParseManifestText
 mov [result],eax
.done:
 mov eax,[result]
 ret
endp

proc PkParseManifestText uses ebx
 local result:DWORD
 mov [result],0
 mov [pkEmbeddedCount],0
 mov eax,[pkText]
 cmp word [eax],0BBEFh
 jne .parse
 cmp byte [eax+2],0BFh
 jne .parse
 add eax,3
.parse:
 stdcall JsonParse,eax
 test eax,eax
 jz .done
 mov [pkContext],eax
 stdcall JsonRoot,eax
 mov ebx,eax
 cmp [pkManifest],3
 je .mmc
 stdcall JsonGet,[pkContext],ebx,pkKeyName
 mov edx,eax
 stdcall JsonRaw,[pkContext],edx,pkNameRaw,2048
 test eax,eax
 jz .fallbackName
 cmp eax,2048
 jae .fallbackName
 stdcall JsonGet,[pkContext],ebx,pkKeyName
 stdcall PkString,[pkContext],eax,packInstalledName,256
 test eax,eax
 jnz .dispatch
.fallbackName:
 stdcall PkFallbackArchiveName
.dispatch:
 mov eax,[pkManifest]
 mov [pkFormat],eax
 cmp eax,1
 jne .cf
 stdcall PkReadMr,ebx
 jmp .parsed
.cf:
 cmp eax,4
 je .mcbbs
 stdcall JsonGet,[pkContext],ebx,pkKeyAddons
 test eax,eax
 jz .curse
.mcbbs:
 mov [pkFormat],4
 stdcall PkReadMcbbs,ebx
 jmp .parsed
.curse:
 stdcall PkReadCf,ebx
 jmp .parsed
.mmc:
 mov [pkFormat],3
 stdcall PkReadMmc,ebx
.parsed:
 test eax,eax
 jz .done
 stdcall PkValidatePayload,pkOverrides
 test eax,eax
 jz .done
 cmp [pkFormat],1
 jne .accepted
 stdcall PkValidatePayload,pkClientOverrides
.accepted:
 mov [result],eax
.done:
 cmp [result],0
 jne .keepContext
 stdcall PkCloseManifest
.keepContext:
 mov eax,[result]
 ret
endp

; Map CurseForge classId to target instance subdirectory (matching Prism Launcher).
; Returns folder prefix pointer, 1 for skippable customization, or 0 for unsupported.
proc PkCfFolderForClass,classId
 mov eax,[classId]
 cmp eax,6                      ; Mods
 je .mods
 cmp eax,6145                   ; Addons
 je .mods
 cmp eax,12                     ; Resource Packs
 je .res
 cmp eax,6552                   ; Shaders
 je .shader
 cmp eax,6945                   ; Data Packs
 je .datapacks
 cmp eax,17                     ; Worlds
 je .saves
 cmp eax,4546                   ; Customization (skipped cleanly)
 je .skip
 xor eax,eax
 ret
.mods: mov eax,pkCfModsPrefix
 ret
.res: mov eax,pkCfResourcePrefix
 ret
.shader: mov eax,pkCfShaderPrefix
 ret
.datapacks: mov eax,pkCfDataPrefix
 ret
.saves: mov eax,pkCfSavesPrefix
 ret
.skip: mov eax,1
 ret
endp

; Validate a CurseForge fileName basename and extension for its target folder.
proc PkCfSafeFileName uses esi,nameA,folder
 stdcall PkSafePath,[nameA],0
 test eax,eax
 jz .bad
 mov esi,[nameA]
.noSlash:
 lodsb
 test al,al
 jz .checkExt
 cmp al,'/'
 je .bad
 jmp .noSlash
.checkExt:
 invoke lstrlenA,[nameA]
 cmp eax,5
 jb .bad
 cmp eax,255
 ja .bad
 mov esi,[nameA]
 add esi,eax
 ; Check .jar / .zip (and .litemod for mods/).
 sub esi,4
 invoke lstrcmpiA,esi,.jar
 test eax,eax
 jz .extJar
 invoke lstrcmpiA,esi,.zip
 test eax,eax
 jz .good
 cmp [folder],pkCfModsPrefix
 jne .bad
 invoke lstrlenA,[nameA]
 cmp eax,9
 jb .bad
 mov esi,[nameA]
 add esi,eax
 sub esi,8
 invoke lstrcmpiA,esi,.litemod
 test eax,eax
 jz .good
 jmp .bad
.extJar:
 cmp [folder],pkCfSavesPrefix
 je .bad
.good:
 mov eax,1
 ret
.bad:
 xor eax,eax
 ret
.jar db '.jar',0
.zip db '.zip',0
.litemod db '.litemod',0
endp

; Keyless public MCIM JSON helper for importing local CurseForge .zip modpacks.
proc PkMcimCleanup
 cmp [pkMcimContext],0
 je .resp
 stdcall JsonFree,[pkMcimContext]
 mov [pkMcimContext],0
.resp:
 stdcall FreeMem,[pkMcimResponse]
 mov [pkMcimResponse],0
 mov [pkMcimRoot],0
 ret
endp

proc PkMcimRequest,methodW,bodyA
 stdcall PkMcimCleanup
 cmp [modCancel],0
 jne .bad
 cmp [engineCancel],0
 jne .bad
 invoke MultiByteToWideChar,65001,8,pkMcimUrl,-1,pkMcimWideUrl,8192
 test eax,eax
 jz .bad
 xor eax,eax
 cmp [methodW],0
 je .send
 mov eax,pkMcimPostHeaders
.send:
 stdcall HttpRequest,pkMcimWideUrl,[methodW],eax,[bodyA]
 mov [pkMcimResponse],eax
 cmp [modCancel],0
 jne .bad
 cmp [engineCancel],0
 jne .bad
 cmp [httpStatus],200
 jne .bad
 cmp [pkMcimResponse],0
 je .bad
 stdcall JsonParse,[pkMcimResponse]
 test eax,eax
 jz .bad
 mov [pkMcimContext],eax
 stdcall JsonRoot,eax
 mov [pkMcimRoot],eax
 mov eax,1
 ret
.bad:
 stdcall PkMcimCleanup
 xor eax,eax
 ret
endp

; Apply parsed CurseForge file metadata JSON object [item] to pkFiles[index].
; Requires [ebx+PK_FCLASS] and [ebx+PK_FDIST] to be populated first.
proc PkApplyCfFileMeta uses ebx esi edi,index,item
 local folder:DWORD,hashes:DWORD,count:DWORD,hashIndex:DWORD,found:DWORD,avail:DWORD
 mov ebx,[index]
 imul ebx,PK_FSIZE
 add ebx,pkFiles
 stdcall PkCfFolderForClass,dword [ebx+PK_FCLASS]
 test eax,eax
 jz .bad
 cmp eax,1
 je .skipEntry
 mov [folder],eax
 stdcall JsonGet,[pkMcimContext],[item],pkCfKId
 stdcall JsonInt,[pkMcimContext],eax
 cmp eax,[ebx+PK_FID]
 jne .bad
 stdcall JsonGet,[pkMcimContext],[item],pkCfKMod
 stdcall JsonInt,[pkMcimContext],eax
 cmp eax,[ebx+PK_FPROJECT]
 jne .bad
 stdcall JsonGet,[pkMcimContext],[item],pkCfKServer
 stdcall JsonBool,[pkMcimContext],eax
 cmp eax,1
 je .bad
 stdcall JsonGet,[pkMcimContext],[item],pkCfKEarly
 stdcall JsonBool,[pkMcimContext],eax
 cmp eax,1
 je .bad
 stdcall JsonGet,[pkMcimContext],[item],pkCfKAvailable
 stdcall JsonBool,[pkMcimContext],eax
 mov [avail],eax
 mov byte [ebx+PK_FURL],0
 cmp dword [ebx+PK_FDIST],0
 je .name
 stdcall JsonGet,[pkMcimContext],[item],pkCfKDownload
 lea edi,[ebx+PK_FURL]
 stdcall PkString,[pkMcimContext],eax,edi,2048
 test eax,eax
 jz .localOnly
 stdcall ModTrustedUrl,edi,1
 test eax,eax
 jnz .name
.localOnly:
 mov byte [edi],0
.name:
 ; Allow archived files (isAvailable==0) if a valid downloadUrl is present.
 cmp [avail],0
 jne .readName
 cmp byte [ebx+PK_FURL],0
 je .bad
.readName:
 stdcall JsonGet,[pkMcimContext],[item],pkCfKFileName
 stdcall PkString,[pkMcimContext],eax,pkValue,4096
 test eax,eax
 jz .bad
 stdcall PkCfSafeFileName,pkValue,[folder]
 test eax,eax
 jz .bad
 invoke lstrcpyA,ebx,[folder]
 stdcall ModAppend,ebx,512,pkValue
 test eax,eax
 jz .bad
 stdcall PkFileUnique,[index]
 test eax,eax
 jz .bad
 cmp eax,2
 je .skipEntry
 mov byte [ebx+PK_FHASH],0
 stdcall JsonGet,[pkMcimContext],[item],pkCfKHashes
 mov [hashes],eax
 stdcall JsonCount,[pkMcimContext],eax
 mov [count],eax
 mov [hashIndex],0
 mov [found],0
.hash:
 mov eax,[hashIndex]
 cmp eax,[count]
 jae .hashDone
 stdcall JsonAt,[pkMcimContext],[hashes],eax
 mov esi,eax
 stdcall JsonGet,[pkMcimContext],eax,pkCfKAlgo
 stdcall JsonInt,[pkMcimContext],eax
 cmp eax,1
 jne .nextHash
 stdcall JsonGet,[pkMcimContext],esi,pkCfKValue
 lea edi,[ebx+PK_FHASH]
 stdcall PkString,[pkMcimContext],eax,edi,41
 test eax,eax
 jz .bad
 stdcall ModIsSha1,edi
 test eax,eax
 jz .bad
 mov [found],1
.nextHash:
 inc [hashIndex]
 jmp .hash
.hashDone:
 ; Require SHA-1 for blocked/local-only files; allow missing SHA-1 only if CDN URL is present.
 cmp [found],1
 je .resolved
 cmp byte [ebx+PK_FURL],0
 je .bad
.resolved:
 mov dword [ebx+PK_FRESOLVED],1
 mov eax,1
 ret
.skipEntry:
 mov byte [ebx+PK_FPATH],0
 mov dword [ebx+PK_FRESOLVED],2
 mov eax,1
 ret
.bad:
 xor eax,eax
 ret
endp

; Prism-style batch resolution via keyless public MCIM mirror (POST /v1/mods & /v1/mods/files).
proc PkBatchResolveCf uses ebx esi edi
 locals
  startIdx   dd ?
  batchCnt   dd ?
  i          dd ?
  list       dd ?
  listCnt    dd ?
  item       dd ?
  itemId     dd ?
  modId      dd ?
  classId    dd ?
  dist       dd ?
  numBuf     rb 16
  webBuf     rb 256
 endl
 cmp [pkFileCount],0
 je .done
.phase1:
 mov [startIdx],0
.modBatch:
 mov eax,[startIdx]
 cmp eax,[pkFileCount]
 jae .phase2
 cmp [engineCancel],0
 jne .done
 cmp [modCancel],0
 jne .done
 mov [batchCnt],0
 invoke lstrcpyA,pkBatchBody,pkBatchModPrefix
 mov esi,[startIdx]
.collectMods:
 cmp esi,[pkFileCount]
 jae .sendMods
 cmp [batchCnt],100
 jae .sendMods
 imul ebx,esi,PK_FSIZE
 add ebx,pkFiles
 cmp dword [ebx+PK_FCLASS],0
 jne .nextCollectMod
 mov edx,[ebx+PK_FPROJECT]
 xor ecx,ecx
.dupMod:
 cmp ecx,[batchCnt]
 jae .addModId
 cmp [pkBatchIds+ecx*4],edx
 je .nextCollectMod
 inc ecx
 jmp .dupMod
.addModId:
 mov eax,[batchCnt]
 mov [pkBatchIds+eax*4],edx
 test eax,eax
 jz .noModComma
 stdcall ModAppend,pkBatchBody,8192,pkBatchComma
.noModComma:
 cinvoke wsprintfA,addr numBuf,pkBatchNumFmt,edx
 stdcall ModAppend,pkBatchBody,8192,addr numBuf
 inc [batchCnt]
.nextCollectMod:
 inc esi
 jmp .collectMods
.sendMods:
 mov [startIdx],esi
 cmp [batchCnt],0
 je .phase2
 stdcall ModAppend,pkBatchBody,8192,pkBatchEnd
 stdcall PkFileProgress,pkMsgResolve,0
 invoke lstrcpyA,pkMcimUrl,pkCfBatchModsMirror
 stdcall PkMcimRequest,pkMcimMethodPost,pkBatchBody
 test eax,eax
 jz .phase2
 stdcall JsonGet,[pkMcimContext],[pkMcimRoot],pkCfKData
 mov [list],eax
 stdcall JsonCount,[pkMcimContext],eax
 mov [listCnt],eax
 mov [i],0
.parseMods:
 mov eax,[i]
 cmp eax,[listCnt]
 jae .modsBatchDone
 stdcall JsonAt,[pkMcimContext],[list],eax
 mov [item],eax
 stdcall JsonGet,[pkMcimContext],eax,pkCfKGame
 stdcall JsonInt,[pkMcimContext],eax
 cmp eax,432
 jne .nextParsedMod
 stdcall JsonGet,[pkMcimContext],[item],pkCfKId
 stdcall JsonInt,[pkMcimContext],eax
 mov [modId],eax
 stdcall JsonGet,[pkMcimContext],[item],pkCfKClass
 stdcall JsonInt,[pkMcimContext],eax
 mov [classId],eax
 stdcall JsonGet,[pkMcimContext],[item],pkCfKDistribution
 stdcall JsonBool,[pkMcimContext],eax
 mov [dist],eax
 mov byte [webBuf],0
 stdcall JsonGet,[pkMcimContext],[item],pkCfKLinks
 test eax,eax
 jz .stampStart
 stdcall JsonGet,[pkMcimContext],eax,pkCfKWebUrl
 test eax,eax
 jz .stampStart
 stdcall PkString,[pkMcimContext],eax,addr webBuf,256
 test eax,eax
 jz .clearWeb
 stdcall PkSafeCfWebUrl,addr webBuf
 test eax,eax
 jnz .stampStart
.clearWeb:
 mov byte [webBuf],0
.stampStart:
 xor esi,esi
.stampMod:
 cmp esi,[pkFileCount]
 jae .nextParsedMod
 imul edi,esi,PK_FSIZE
 add edi,pkFiles
 mov eax,[edi+PK_FPROJECT]
 cmp eax,[modId]
 jne .nextStampMod
 mov eax,[classId]
 mov [edi+PK_FCLASS],eax
 mov eax,[dist]
 mov [edi+PK_FDIST],eax
 cmp byte [webBuf],0
 je .nextStampMod
 lea eax,[edi+PK_FWEB]
 invoke lstrcpyA,eax,addr webBuf
.nextStampMod:
 inc esi
 jmp .stampMod
.nextParsedMod:
 inc [i]
 jmp .parseMods
.modsBatchDone:
 stdcall PkMcimCleanup
 jmp .modBatch

.phase2:
 stdcall PkMcimCleanup
 mov [startIdx],0
.fileBatch:
 mov eax,[startIdx]
 cmp eax,[pkFileCount]
 jae .done
 cmp [engineCancel],0
 jne .done
 cmp [modCancel],0
 jne .done
 mov [batchCnt],0
 invoke lstrcpyA,pkBatchBody,pkBatchFilePrefix
 mov esi,[startIdx]
.collectFiles:
 cmp esi,[pkFileCount]
 jae .sendFiles
 cmp [batchCnt],100
 jae .sendFiles
 imul ebx,esi,PK_FSIZE
 add ebx,pkFiles
 cmp dword [ebx+PK_FRESOLVED],0
 jne .nextCollectFile
 cmp dword [ebx+PK_FCLASS],0
 je .nextCollectFile
 mov edx,[ebx+PK_FID]
 cmp [batchCnt],0
 je .noFileComma
 stdcall ModAppend,pkBatchBody,8192,pkBatchComma
.noFileComma:
 cinvoke wsprintfA,addr numBuf,pkBatchNumFmt,edx
 stdcall ModAppend,pkBatchBody,8192,addr numBuf
 inc [batchCnt]
.nextCollectFile:
 inc esi
 jmp .collectFiles
.sendFiles:
 mov [startIdx],esi
 cmp [batchCnt],0
 je .done
 stdcall ModAppend,pkBatchBody,8192,pkBatchEnd
 mov eax,[startIdx]
 dec eax
 stdcall PkFileProgress,pkMsgResolve,eax
 invoke lstrcpyA,pkMcimUrl,pkCfBatchFilesMirror
 stdcall PkMcimRequest,pkMcimMethodPost,pkBatchBody
 test eax,eax
 jz .done
 stdcall JsonGet,[pkMcimContext],[pkMcimRoot],pkCfKData
 mov [list],eax
 stdcall JsonCount,[pkMcimContext],eax
 mov [listCnt],eax
 mov [i],0
.parseFiles:
 mov eax,[i]
 cmp eax,[listCnt]
 jae .filesBatchDone
 stdcall JsonAt,[pkMcimContext],[list],eax
 mov [item],eax
 stdcall JsonGet,[pkMcimContext],eax,pkCfKId
 stdcall JsonInt,[pkMcimContext],eax
 mov [itemId],eax
 stdcall JsonGet,[pkMcimContext],[item],pkCfKMod
 stdcall JsonInt,[pkMcimContext],eax
 mov [modId],eax
 xor esi,esi
.matchFile:
 cmp esi,[pkFileCount]
 jae .nextParsedFile
 imul edi,esi,PK_FSIZE
 add edi,pkFiles
 cmp dword [edi+PK_FRESOLVED],0
 jne .nextMatchFile
 mov eax,[edi+PK_FID]
 cmp eax,[itemId]
 jne .nextMatchFile
 mov eax,[edi+PK_FPROJECT]
 cmp eax,[modId]
 jne .nextMatchFile
 stdcall PkApplyCfFileMeta,esi,[item]
 jmp .nextParsedFile
.nextMatchFile:
 inc esi
 jmp .matchFile
.nextParsedFile:
 inc [i]
 jmp .parseFiles
.filesBatchDone:
 stdcall PkMcimCleanup
 jmp .fileBatch
.done:
 stdcall PkMcimCleanup
 ret
endp

; Individual fallback keyless MCIM resolver with transient error retry.
proc PkResolveCf uses ebx esi edi,index
 local item:DWORD,result:DWORD,tries:DWORD
 mov [result],0
 mov ebx,[index]
 imul ebx,PK_FSIZE
 add ebx,pkFiles
 cmp dword [ebx+PK_FRESOLVED],0
 jne .already
 cmp dword [ebx+PK_FCLASS],0
 jne .fetchFile
 mov [tries],3
.tryProj:
 cinvoke wsprintfA,pkMcimUrl,pkCfProjectFmt,pkCfMirror,dword [ebx+PK_FPROJECT]
 stdcall PkMcimRequest,0,0
 test eax,eax
 jnz .gotProj
 cmp [engineCancel],0
 jne .cleanup
 cmp [modCancel],0
 jne .cleanup
 dec [tries]
 jz .cleanup
 invoke Sleep,500
 jmp .tryProj
.gotProj:
 stdcall JsonGet,[pkMcimContext],[pkMcimRoot],pkCfKData
 mov [item],eax
 stdcall JsonGet,[pkMcimContext],eax,pkCfKId
 stdcall JsonInt,[pkMcimContext],eax
 cmp eax,[ebx+PK_FPROJECT]
 jne .done
 stdcall JsonGet,[pkMcimContext],[item],pkCfKGame
 stdcall JsonInt,[pkMcimContext],eax
 cmp eax,432
 jne .done
 stdcall JsonGet,[pkMcimContext],[item],pkCfKDistribution
 stdcall JsonBool,[pkMcimContext],eax
 mov [ebx+PK_FDIST],eax
 stdcall JsonGet,[pkMcimContext],[item],pkCfKClass
 stdcall JsonInt,[pkMcimContext],eax
 mov [ebx+PK_FCLASS],eax
 mov byte [ebx+PK_FWEB],0
 stdcall JsonGet,[pkMcimContext],[item],pkCfKLinks
 test eax,eax
 jz .projClean
 stdcall JsonGet,[pkMcimContext],eax,pkCfKWebUrl
 test eax,eax
 jz .projClean
 lea edi,[ebx+PK_FWEB]
 stdcall PkString,[pkMcimContext],eax,edi,256
 test eax,eax
 jz .projWebBad
 stdcall PkSafeCfWebUrl,edi
 test eax,eax
 jnz .projClean
.projWebBad:
 mov byte [ebx+PK_FWEB],0
.projClean:
 stdcall PkMcimCleanup
.fetchFile:
 stdcall PkCfFolderForClass,dword [ebx+PK_FCLASS]
 test eax,eax
 jz .done
 cmp eax,1
 je .skipMod
 mov [tries],3
.tryFile:
 cinvoke wsprintfA,pkMcimUrl,pkCfFileFmt,pkCfMirror,dword [ebx+PK_FPROJECT],dword [ebx+PK_FID]
 stdcall PkMcimRequest,0,0
 test eax,eax
 jnz .gotFile
 cmp [engineCancel],0
 jne .cleanup
 cmp [modCancel],0
 jne .cleanup
 dec [tries]
 jz .cleanup
 invoke Sleep,500
 jmp .tryFile
.gotFile:
 stdcall JsonGet,[pkMcimContext],[pkMcimRoot],pkCfKData
 stdcall PkApplyCfFileMeta,[index],eax
 mov [result],eax
 jmp .done
.skipMod:
 mov byte [ebx+PK_FPATH],0
 mov dword [ebx+PK_FRESOLVED],2
.already:
 mov [result],1
.done:
 cmp [result],0
 jne .cleanup
 mov eax,[ebx+PK_FPROJECT]
 mov [pkLastBlockedProj],eax
 mov eax,[ebx+PK_FID]
 mov [pkLastBlockedFile],eax
 stdcall LangTrA,pkMsgBlocked
 cinvoke wsprintfA,pkValue,eax,dword [ebx+PK_FPROJECT],dword [ebx+PK_FID]
 stdcall SetStatusA,pkValue
.cleanup:
 stdcall PkMcimCleanup
 mov eax,[result]
 ret
endp

; Return 1 if [nameW] ends with .jar, .zip, or .litemod (case-insensitive).
proc PkIsModExtW uses esi,nameW
 invoke lstrlenW,[nameW]
 mov esi,[nameW]
 cmp eax,5
 jb .no
 lea edx,[esi+eax*2-8]
 push eax
 invoke lstrcmpiW,edx,pkExtJarW
 test eax,eax
 pop eax
 jz .yes
 push eax
 lea edx,[esi+eax*2-8]
 invoke lstrcmpiW,edx,pkExtZipW
 test eax,eax
 pop eax
 jz .yes
 cmp eax,9
 jb .no
 lea edx,[esi+eax*2-16]
 invoke lstrcmpiW,edx,pkExtLitemodW
 test eax,eax
 jz .yes
.no:
 xor eax,eax
 ret
.yes:
 mov eax,1
 ret
endp

; Copy [srcW] -> [dstW] if [srcW] is a regular non-reparse file with a valid ZIP header.
; Used only when manifest provides no SHA-1 hash for a local mod lookup.
proc PkCopyIfValidZip uses ebx esi,srcW,dstW
 local hFile:DWORD,sig:DWORD,got:DWORD,parent[2048]:WORD
 stdcall VsRegularFile,[srcW]
 test eax,eax
 jz .bad
 invoke CreateFileW,[srcW],GENERIC_READ,FILE_SHARE_READ,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0
 cmp eax,-1
 je .bad
 mov [hFile],eax
 mov [sig],0
 mov [got],0
 invoke ReadFile,eax,addr sig,4,addr got,0
 mov ebx,eax
 invoke CloseHandle,[hFile]
 test ebx,ebx
 jz .bad
 cmp [got],4
 jne .bad
 cmp [sig],04034B50h
 je .copy
 cmp [sig],06054B50h
 jne .bad
.copy:
 invoke lstrcpyW,addr parent,[dstW]
 invoke lstrlenW,addr parent
 lea esi,[parent+eax*2]
 lea ecx,[parent]
.findSlash:
 cmp esi,ecx
 jbe .doCopy
 sub esi,2
 cmp word [esi],92
 je .cut
 cmp word [esi],'/'
 jne .findSlash
.cut:
 mov word [esi],0
 stdcall EnsureDirectory,addr parent
.doCopy:
 invoke CopyFileW,[srcW],[dstW],0
 test eax,eax
 jz .bad
 mov eax,1
 ret
.bad:
 xor eax,eax
 ret
endp

; Check if the modpack ZIP itself already bundles [relPathA] inside overrides/ (or client-overrides/).
proc PkOverrideHasFile uses ebx esi edi,relPathA
 local candW[1024]:WORD,pass:DWORD,pfx:DWORD
 cmp [pkZipCount],0
 je .no
 mov [pass],0
.tryPrefix:
 mov eax,pkOverrides
 cmp [pass],0
 je .havePfx
 cmp [pkFormat],1
 jne .no
 mov eax,pkClientOverrides
.havePfx:
 mov [pfx],eax
 cmp byte [eax],0
 je .nextPass
 invoke lstrcpyA,pkValue,pkArchivePrefix
 stdcall ModAppend,pkValue,4096,[pfx]
 test eax,eax
 jz .nextPass
 stdcall ModAppend,pkValue,4096,.fwdSlash
 stdcall ModAppend,pkValue,4096,[relPathA]
 test eax,eax
 jz .nextPass
 invoke MultiByteToWideChar,65001,8,pkValue,-1,addr candW,1024
 test eax,eax
 jz .nextPass
 xor esi,esi
.scanZip:
 cmp esi,[pkZipCount]
 jae .nextPass
 imul ebx,esi,PZ_REC_STRIDE
 add ebx,pkZipRecords
 cmp dword [ebx+PZ_REC_DIR],0
 jne .nextZip
 invoke lstrcmpiW,dword [ebx+PZ_REC_NAME],addr candW
 test eax,eax
 jz .yes
.nextZip:
 inc esi
 jmp .scanZip
.nextPass:
 inc [pass]
 cmp [pass],2
 jb .tryPrefix
.no:
 xor eax,eax
 ret
.yes:
 mov eax,1
 ret
.fwdSlash db '/',0
endp

; Search directory [dirW] for [baseNameW] (exact match, plus SHA-1 scan across
; .jar/.zip/.litemod files when [expectedShaA] != 0 so renamed downloads still match).
proc PkFindInDir uses ebx esi edi,dirW,baseNameW,expectedShaA
 locals
  candW rw 2048
  pattern rw 2048
  hFind dd ?
  scanned dd ?
  fd WIN32_FIND_DATAW
 endl
 mov eax,[dirW]
 test eax,eax
 jz .no
 cmp word [eax],0
 je .no
 stdcall VsDirectoryChain,[dirW],0
 test eax,eax
 jz .no
 ; Pass 1: Fast exact basename check
 invoke lstrcpyW,addr candW,[dirW]
 invoke lstrcatW,addr candW,pkSlash
 invoke lstrcatW,addr candW,[baseNameW]
 cmp [expectedShaA],0
 je .exactNoHash
 stdcall CopyVerifiedFile,addr candW,pkPath,[expectedShaA]
 test eax,eax
 jnz .yes
 jmp .hashScan
.exactNoHash:
 stdcall PkCopyIfValidZip,addr candW,pkPath
 test eax,eax
 jnz .yes
 jmp .no
.hashScan:
 ; Pass 2: Scan regular mod files in [dirW] by SHA-1 (handles renamed / "(1)" files).
 invoke lstrcpyW,addr pattern,[dirW]
 invoke lstrcatW,addr pattern,pkStar
 invoke FindFirstFileW,addr pattern,addr fd
 cmp eax,-1
 je .no
 mov [hFind],eax
 mov [scanned],0
.scanLoop:
 cmp [engineCancel],0
 jne .closeNo
 cmp [modCancel],0
 jne .closeNo
 test [fd.dwFileAttributes],400h or FILE_ATTRIBUTE_DIRECTORY
 jnz .scanNext
 stdcall PkIsModExtW,addr fd.cFileName
 test eax,eax
 jz .scanNext
 inc [scanned]
 cmp [scanned],512
 ja .closeNo
 invoke lstrcpyW,addr candW,[dirW]
 invoke lstrcatW,addr candW,pkSlash
 invoke lstrcatW,addr candW,addr fd.cFileName
 stdcall CopyVerifiedFile,addr candW,pkPath,[expectedShaA]
 test eax,eax
 jnz .closeYes
.scanNext:
 invoke FindNextFileW,[hFind],addr fd
 test eax,eax
 jnz .scanLoop
.closeNo:
 invoke FindClose,[hFind]
.no:
 xor eax,eax
 ret
.closeYes:
 invoke FindClose,[hFind]
.yes:
 mov eax,1
 ret
endp

; A local copy may satisfy even a file whose author disabled CDN distribution.
; Checks: (1) existing stage, (2) root extra-mods/, (3) archiveDir/extra-mods/,
; (4) beside archive, (5) %USERPROFILE%\Downloads, (6) gameDir/extra-mods/,
; (7) Prism Launcher instance. Matches exact name AND SHA-1 of renamed JARs.
proc PkUseLocalFile uses ebx esi edi,record
 locals
  baseNameW dd ?
  shaPtr dd ?
  dirBuf rw 2048
 endl
 mov ebx,[record]
 xor eax,eax
 cmp byte [ebx+PK_FHASH],0
 je .shaSet
 lea eax,[ebx+PK_FHASH]
.shaSet:
 mov [shaPtr],eax
 test eax,eax
 jz .extractBase
 stdcall VerifySha1,pkPath,eax
 test eax,eax
 jnz .yes
.extractBase:
 lea esi,[ebx+PK_FWNAME]
 mov [baseNameW],esi
.findLastSlash:
 lodsw
 test ax,ax
 jz .tryExtraRoot
 cmp ax,'/'
 jne .findLastSlash
 mov [baseNameW],esi
 jmp .findLastSlash
.tryExtraRoot:
 ; 1. Dedicated launcher root extra-mods\ directory
 cmp word [packExtraModsRoot],0
 je .tryArchive
 stdcall PkFindInDir,packExtraModsRoot,[baseNameW],[shaPtr]
 test eax,eax
 jnz .yes
.tryArchive:
 ; 2. <archiveDir>\extra-mods\ and <archiveDir>\
 invoke lstrcpyW,addr dirBuf,pkArchive
 invoke lstrlenW,addr dirBuf
 lea edi,[dirBuf+eax*2]
 lea ecx,[dirBuf]
.parent:
 cmp edi,ecx
 jbe .downloads
 sub edi,2
 cmp word [edi],92
 jne .parent
 mov word [edi],0
 ; Try <archiveDir>\extra-mods first
 invoke lstrcpyW,pkSource,addr dirBuf
 invoke lstrcatW,pkSource,pkExtraModsSuffix
 stdcall PkFindInDir,pkSource,[baseNameW],[shaPtr]
 test eax,eax
 jnz .yes
 ; Try <archiveDir> directly (beside the .zip / .mrpack)
 stdcall PkFindInDir,addr dirBuf,[baseNameW],[shaPtr]
 test eax,eax
 jnz .yes
.downloads:
 ; 3. %USERPROFILE%\Downloads (both exact filename and SHA-1 scan)
 invoke GetEnvironmentVariableW,pkUserProfile,addr dirBuf,1024
 test eax,eax
 jz .tryGameExtra
 cmp eax,1024
 jae .tryGameExtra
 invoke lstrcatW,addr dirBuf,pkDownloadsDir
 stdcall PkFindInDir,addr dirBuf,[baseNameW],[shaPtr]
 test eax,eax
 jnz .yes
.tryGameExtra:
 ; 4. <gameDir>\extra-mods\ (when gameDir differs from launcher root)
 cmp word [gameDir],0
 je .prism
 invoke lstrcpyW,addr dirBuf,gameDir
 invoke lstrcatW,addr dirBuf,pkExtraModsSuffix
 stdcall PkFindInDir,addr dirBuf,[baseNameW],[shaPtr]
 test eax,eax
 jnz .yes
.prism:
 cmp [shaPtr],0
 je .no
 invoke MultiByteToWideChar,65001,8,packInstalledName,-1,pkWide,512
 test eax,eax
 jz .no
 dec eax
 stdcall PkComponentSafe,pkWide,eax
 test eax,eax
 jz .no
 mov esi,pkWide
.name:
 lodsw
 cmp ax,'/'
 je .no
 test ax,ax
 jnz .name
 invoke GetEnvironmentVariableW,pkAppData,pkSource,1024
 test eax,eax
 jz .no
 cmp eax,1024
 jae .no
 invoke lstrcatW,pkSource,pkPrismDir
 invoke lstrcatW,pkSource,pkWide
 invoke lstrcatW,pkSource,pkPrismGame
 lea eax,[ebx+PK_FWNAME]
 invoke lstrcatW,pkSource,eax
 stdcall CopyVerifiedFile,pkSource,pkPath,[shaPtr]
 test eax,eax
 jnz .yes
.no:
 xor eax,eax
 ret
.yes:
 mov eax,1
 ret
endp

; Automatically rescue CurseForge distribution-blocked mods by querying Modrinth
; in batches via SHA-1 (POST https://api.modrinth.com/v2/version_files).
proc PkFallbackModrinthBatch uses ebx esi edi
 locals
  startIdx dd ?
  batchCnt dd ?
  endIdx dd ?
  resp dd ?
  ctx dd ?
  root dd ?
  tmpFile rb MF_SIZE
 endl
 mov [startIdx],0
.batchLoop:
 mov eax,[startIdx]
 cmp eax,[pkFileCount]
 jae .done
 cmp [engineCancel],0
 jne .done
 cmp [modCancel],0
 jne .done
 mov [batchCnt],0
 invoke lstrcpyA,pkBatchBody,muJsonHashesOpen
 mov esi,[startIdx]
.collect:
 cmp esi,[pkFileCount]
 jae .send
 cmp [batchCnt],48
 jae .send
 imul ebx,esi,PK_FSIZE
 add ebx,pkFiles
 cmp dword [ebx+PK_FRESOLVED],1
 jne .nextCollect
 cmp byte [ebx+PK_FURL],0
 jne .nextCollect
 cmp byte [ebx+PK_FHASH],0
 je .nextCollect
 cmp [batchCnt],0
 je .noComma
 stdcall ModAppend,pkBatchBody,8192,mrTransComma
.noComma:
 stdcall ModAppend,pkBatchBody,8192,mrTransQuote
 lea eax,[ebx+PK_FHASH]
 stdcall ModAppend,pkBatchBody,8192,eax
 stdcall ModAppend,pkBatchBody,8192,mrTransQuote
 inc [batchCnt]
.nextCollect:
 inc esi
 jmp .collect
.send:
 mov [endIdx],esi
 cmp [batchCnt],0
 je .advance
 stdcall ModAppend,pkBatchBody,8192,muJsonAlgoClose
 stdcall SetStatusA,pkMsgModrinthFallback
 stdcall HttpRequest,muUrlVerFiles,mrMethodPost,mrPostHeader,pkBatchBody
 mov [resp],eax
 test eax,eax
 jz .advance
 cmp [httpStatus],200
 jne .freeResp
 stdcall JsonParse,[resp]
 mov [ctx],eax
 test eax,eax
 jz .freeResp
 stdcall JsonRoot,eax
 mov [root],eax
 mov esi,[startIdx]
.applyLoop:
 cmp esi,[endIdx]
 jae .freeCtx
 imul ebx,esi,PK_FSIZE
 add ebx,pkFiles
 cmp dword [ebx+PK_FRESOLVED],1
 jne .nextApply
 cmp byte [ebx+PK_FURL],0
 jne .nextApply
 cmp byte [ebx+PK_FHASH],0
 je .nextApply
 lea eax,[ebx+PK_FHASH]
 stdcall JsonGet,[ctx],[root],eax
 test eax,eax
 jz .nextApply
 stdcall MuExtractPrimaryFile,[ctx],eax,addr tmpFile
 test eax,eax
 jz .nextApply
 lea eax,[ebx+PK_FHASH]
 lea edx,[tmpFile+MF_SHA1]
 invoke lstrcmpiA,eax,edx
 test eax,eax
 jnz .nextApply
 lea edi,[ebx+PK_FURL]
 invoke lstrcpyA,edi,addr tmpFile+MF_URL
.nextApply:
 inc esi
 jmp .applyLoop
.freeCtx:
 stdcall JsonFree,[ctx]
.freeResp:
 stdcall FreeMem,[resp]
.advance:
 mov eax,[endIdx]
 mov [startIdx],eax
 jmp .batchLoop
.done:
 ret
endp

; Validate a CurseForge mod websiteUrl (must start with https://www.curseforge.com/
; and contain only safe URL characters). Strips trailing '/' in place.
proc PkSafeCfWebUrl uses esi,urlA
 stdcall PkPrefixI,[urlA],pkCfWebPrefix
 test eax,eax
 jz .bad
 invoke lstrlenA,[urlA]
 cmp eax,28
 jb .bad
 cmp eax,220
 ja .bad
 mov esi,[urlA]
.chk:
 lodsb
 test al,al
 jz .trim
 cmp al,33
 jb .bad
 cmp al,126
 ja .bad
 cmp al,'"'
 je .bad
 cmp al,'<'
 je .bad
 cmp al,'>'
 je .bad
 cmp al,'\'
 je .bad
 cmp al,'#'
 je .bad
 jmp .chk
.trim:
 sub esi,2
 cmp byte [esi],'/'
 jne .ok
 mov byte [esi],0
.ok:
 mov eax,1
 ret
.bad:
 xor eax,eax
 ret
endp

; Build Prism-Launcher-style browser direct download URL for a mod record.
; Prefers <websiteUrl>/download/<fileId> (auto-starts CurseForge download countdown),
; falling back to https://www.curseforge.com/projects/<pid>/files/<fid> or HTTPS URL.
proc PkBuildManualUrl uses ebx,record,destA
 mov ebx,[record]
 mov eax,[destA]
 mov byte [eax],0
 cmp byte [ebx+PK_FWEB],0
 je .tryProjFile
 cmp dword [ebx+PK_FID],0
 je .copyWebOnly
 lea eax,[ebx+PK_FWEB]
 cinvoke wsprintfA,[destA],pkCfDlFmt,eax,dword [ebx+PK_FID]
 mov eax,1
 ret
.copyWebOnly:
 lea eax,[ebx+PK_FWEB]
 invoke lstrcpyA,[destA],eax
 mov eax,1
 ret
.tryProjFile:
 cmp dword [ebx+PK_FPROJECT],0
 je .tryUrl
 cmp dword [ebx+PK_FID],0
 je .projOnly
 cinvoke wsprintfA,[destA],pkCfProjFileFmt,dword [ebx+PK_FPROJECT],dword [ebx+PK_FID]
 mov eax,1
 ret
.projOnly:
 cinvoke wsprintfA,[destA],pkCfProjOnlyFmt,dword [ebx+PK_FPROJECT]
 mov eax,1
 ret
.tryUrl:
 cmp byte [ebx+PK_FURL],0
 je .none
 lea eax,[ebx+PK_FURL]
 stdcall PkTrustedUrl,eax
 test eax,eax
 jz .none
 lea eax,[ebx+PK_FURL]
 invoke lstrlenA,eax
 cmp eax,500
 jae .none
 lea eax,[ebx+PK_FURL]
 invoke lstrcpyA,[destA],eax
 mov eax,1
 ret
.none:
 xor eax,eax
 ret
endp

; Collect a blocked/un-downloadable mod into pkBlockedItems so all missing mods can
; be auto-opened in the browser together (Prism Launcher BlockedModsDialog workflow).
proc PkRecordBlocked uses ebx esi edi,record
 local urlBuf[512]:BYTE
 mov ebx,[record]
 cmp dword [ebx+PK_FPROJECT],0
 je .addSlot
 mov eax,[ebx+PK_FPROJECT]
 mov [pkLastBlockedProj],eax
 mov eax,[ebx+PK_FID]
 mov [pkLastBlockedFile],eax
.addSlot:
 mov eax,[pkBlockedCount]
 cmp eax,PK_BLOCKED_MAX
 jae .incOnly
 imul edi,eax,PK_B_SIZE
 add edi,pkBlockedItems
 mov byte [edi+PK_B_NAME],0
 mov byte [edi+PK_B_URL],0
 mov eax,[ebx+PK_FPROJECT]
 mov [edi+PK_B_PROJ],eax
 mov eax,[ebx+PK_FID]
 mov [edi+PK_B_FILE],eax
 ; Extract basename from PK_FPATH, or fallback to "CurseForge <pid> / <fid>".
 cmp byte [ebx+PK_FPATH],0
 je .fallbackName
 mov esi,ebx
 mov edx,ebx
.findBase:
 lodsb
 test al,al
 jz .copyBase
 cmp al,'/'
 jne .findBase
 mov edx,esi
 jmp .findBase
.copyBase:
 mov esi,edx
 invoke lstrlenA,esi
 cmp eax,255
 jb @f
 mov eax,254
@@:
 lea edx,[edi+PK_B_NAME]
 push edi
 mov edi,edx
 mov ecx,eax
 rep movsb
 mov byte [edi],0
 pop edi
 jmp .makeUrl
.fallbackName:
 lea edx,[edi+PK_B_NAME]
 cinvoke wsprintfA,edx,.cfFallbackFmt,dword [ebx+PK_FPROJECT],dword [ebx+PK_FID]
.makeUrl:
 lea edx,[edi+PK_B_URL]
 stdcall PkBuildManualUrl,ebx,edx
.incOnly:
 inc [pkBlockedCount]
 ret
.cfFallbackFmt db 'CurseForge %u / %u',0
endp

; Record a skipped/missing mod into pkSkippedLog so missing-mods.txt can be written.
proc PkRecordSkipped uses ebx,record
 local urlBuf[512]:BYTE
 mov ebx,[record]
 inc [pkSkippedCount]
 cmp dword [ebx+PK_FPROJECT],0
 je .skipNoProj
 mov eax,[ebx+PK_FPROJECT]
 mov [pkLastBlockedProj],eax
 mov eax,[ebx+PK_FID]
 mov [pkLastBlockedFile],eax
.skipNoProj:
 stdcall PkBuildManualUrl,ebx,addr urlBuf
 cmp dword [ebx+PK_FPROJECT],0
 je .nonCf
 cmp byte [ebx+PK_FPATH],0
 je .cfUnresolved
 cinvoke wsprintfA,pkValue,pkSkipCfLineFmt,ebx,addr urlBuf
 jmp .append
.cfUnresolved:
 cinvoke wsprintfA,pkValue,pkSkipCfUnresolvedFmt,dword [ebx+PK_FPROJECT],dword [ebx+PK_FID],dword [ebx+PK_FPROJECT],dword [ebx+PK_FID]
 jmp .append
.nonCf:
 cmp byte [urlBuf],0
 je .plain
 cinvoke wsprintfA,pkValue,pkSkipUrlLineFmt,ebx,addr urlBuf
 jmp .append
.plain:
 cinvoke wsprintfA,pkValue,pkSkipPlainLineFmt,ebx
.append:
 stdcall ModAppend,pkSkippedLog,32768,pkValue
 ret
endp

; Write <pkStage>\missing-mods.txt when any mods were skipped during import.
proc PkWriteSkippedManifest uses ebx
 local hFile:DWORD,written:DWORD,len:DWORD
 cmp [pkSkippedCount],0
 je .ok
 invoke lstrcpyW,pkPath,pkStage
 invoke lstrcatW,pkPath,pkMissingFileSuffix
 invoke CreateFileW,pkPath,GENERIC_WRITE,FILE_SHARE_READ,0,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,0
 cmp eax,-1
 je .ok
 mov [hFile],eax
 invoke lstrlenA,pkSkipHeader
 mov [len],eax
 invoke WriteFile,[hFile],pkSkipHeader,[len],addr written,0
 invoke lstrlenA,pkSkippedLog
 mov [len],eax
 invoke WriteFile,[hFile],pkSkippedLog,[len],addr written,0
 invoke CloseHandle,[hFile]
.ok:
 mov eax,1
 ret
endp

proc PkFileProgress,message,index
 stdcall LangTrA,[message]
 mov edx,[index]
 inc edx
 cinvoke wsprintfA,pkValue,eax,edx,[pkFileCount]
 stdcall SetStatusA,pkValue
 ret
endp

; Download with up to 3 attempts on transient network failures.
proc PkDownloadRetry uses ebx,urlA,pathW,expectedSha1A
 mov ebx,3
.try:
 cmp [engineCancel],0
 jne .bad
 cmp [modCancel],0
 jne .bad
 stdcall HttpDownload,[urlA],[pathW],[expectedSha1A]
 test eax,eax
 jnz .ok
 dec ebx
 jz .bad
 invoke Sleep,600
 jmp .try
.ok:
 mov eax,1
 ret
.bad:
 xor eax,eax
 ret
endp

proc PkDownloadFiles uses ebx esi edi
 local urlIndex:DWORD,urls:DWORD,expectedSha:DWORD
 mov [pkSkippedCount],0
 mov [pkBlockedCount],0
 mov byte [pkSkippedLog],0
 mov [pkLastBlockedProj],0
 mov [pkLastBlockedFile],0
 ; Ensure the dedicated root extra-mods directory exists so users can drop mods easily.
 cmp word [packExtraModsRoot],0
 je .chkFmt
 stdcall EnsureDirectory,packExtraModsRoot
.chkFmt:
 cmp [pkFormat],1
 je .downloadStart
 cmp [pkFileCount],0
 je .good
 ; Batch-resolve CurseForge metadata first (Prism Launcher approach).
 stdcall PkBatchResolveCf
 xor esi,esi
.resolve:
 cmp esi,[pkFileCount]
 jae .cfModrinthFallback
 cmp [engineCancel],0
 jne .bad
 cmp [modCancel],0
 jne .bad
 imul ebx,esi,PK_FSIZE
 add ebx,pkFiles
 cmp dword [ebx+PK_FRESOLVED],0
 jne .nextResolve
 stdcall PkFileProgress,pkMsgResolve,esi
 stdcall PkResolveCf,esi
 test eax,eax
 jnz .nextResolve
 ; Unresolvable / deleted CurseForge entry: either skip or collect as blocked while finishing other mods.
 cmp [pkSkipMissing],0
 jne .skipUnresolved
 stdcall PkRecordBlocked,ebx
 jmp .markResolvedSkip
.skipUnresolved:
 stdcall PkRecordSkipped,ebx
.markResolvedSkip:
 mov dword [ebx+PK_FRESOLVED],2
.nextResolve:
 inc esi
 jmp .resolve
.cfModrinthFallback:
 ; Automatically find official Modrinth CDN mirrors for blocked CurseForge mods via SHA-1.
 stdcall PkFallbackModrinthBatch
.downloadStart:
 xor esi,esi
.download:
 cmp esi,[pkFileCount]
 jae .good
 cmp [engineCancel],0
 jne .bad
 cmp [modCancel],0
 jne .bad
 imul ebx,esi,PK_FSIZE
 add ebx,pkFiles
 cmp dword [ebx+PK_FRESOLVED],2
 je .nextFile
 cmp byte [ebx+PK_FPATH],0
 je .nextFile
 stdcall PkFileProgress,pkMsgFiles,esi
 stdcall PkPayloadSafe,ebx
 test eax,eax
 jz .bad
 invoke lstrcpyW,pkPath,pkStage
 invoke lstrcatW,pkPath,pkSlash
 invoke lstrcatW,pkPath,pkWide
 ; Prepare expected SHA-1 pointer (0 if unavailable).
 xor eax,eax
 cmp byte [ebx+PK_FHASH],0
 je .shaReady
 lea eax,[ebx+PK_FHASH]
.shaReady:
 mov [expectedSha],eax
 ; Always check local extra-mods / archive / Downloads first when no URL or non-Modrinth.
 cmp [pkFormat],1
 je .fetch
 stdcall PkUseLocalFile,ebx
 test eax,eax
 jnz .fileDone
 cmp byte [ebx+PK_FURL],0
 jne .fetch
 ; If the modpack archive already ships this file in overrides/, skip download cleanly!
 stdcall PkOverrideHasFile,ebx
 test eax,eax
 jnz .nextFile
 jmp .manual
.fetch:
 lea eax,[ebx+PK_FURL]
 stdcall PkDownloadRetry,eax,pkPath,[expectedSha]
 test eax,eax
 jnz .fileDone
 ; Before failing a download, check if local extra-mods or overrides/ already provides it.
 stdcall PkUseLocalFile,ebx
 test eax,eax
 jnz .fileDone
 stdcall PkOverrideHasFile,ebx
 test eax,eax
 jnz .nextFile
 cmp [pkFormat],1
 jne .network
 mov eax,[ebx+PK_FTOKEN]
 mov [urls],eax
 mov [urlIndex],0
.fallback:
 cmp [engineCancel],0
 jne .bad
 cmp [modCancel],0
 jne .bad
 cmp [urlIndex],16
 jae .network
 stdcall JsonAt,[pkContext],[urls],[urlIndex]
 test eax,eax
 jz .network
 inc [urlIndex]
 stdcall PkString,[pkContext],eax,pkValue,4096
 test eax,eax
 jz .fallback
 stdcall PkTrustedUrl,pkValue
 test eax,eax
 jz .fallback
 lea eax,[ebx+PK_FURL]
 invoke lstrcmpA,eax,pkValue
 test eax,eax
 jz .fallback
 stdcall PkDownloadRetry,pkValue,pkPath,[expectedSha]
 test eax,eax
 jz .fallback
.fileDone:
 cmp [pkFormat],1
 jne .source
 cmp byte [ebx+PK_FSHA512],0
 je .source
 stdcall DigestFile,pkPath,pkValue2,800Eh,64
 test eax,eax
 jz .sha512Bad
 lea eax,[ebx+PK_FSHA512]
 invoke lstrcmpiA,eax,pkValue2
 test eax,eax
 jnz .sha512Bad
.source:
 stdcall PkRememberSource,ebx
.nextFile:
 inc esi
 jmp .download
.sha512Bad:
 invoke DeleteFileW,pkPath
 jmp .network
.good:
 cmp [pkBlockedCount],0
 je .allDone
 stdcall LangTrA,pkMsgBlockedAuto
 cinvoke wsprintfA,pkValue,eax,[pkBlockedCount]
 stdcall SetStatusA,pkValue
 xor eax,eax
 ret
.allDone:
 mov eax,1
 ret
.manual:
 cmp [pkSkipMissing],0
 jne .skipThisMod
 stdcall PkRecordBlocked,ebx
 jmp .nextFile
.network:
 cmp [engineCancel],0
 jne .bad
 cmp [modCancel],0
 jne .bad
 cmp [pkSkipMissing],0
 jne .skipThisMod
 stdcall PkRecordBlocked,ebx
 jmp .nextFile
.bad: xor eax,eax
 ret
.skipThisMod:
 stdcall PkRecordSkipped,ebx
 jmp .nextFile
endp

; Stream-extract explicitly indexed override files directly from pkArchive into
; pkStage (eliminating intermediate .offset-archive disk duplication).
; Launcher-owned files (versions/, libraries/, assets/, launcher_profiles.json)
; inside overrides/.minecraft are skipped safely.
proc PkCopyOverrides uses ebx esi edi,prefix
 local widePrefix rw 512
 local prefixLength:DWORD,index:DWORD
 mov eax,[prefix]
 cmp byte [eax],0
 je .good
 invoke lstrcpyA,pkValue,pkArchivePrefix
 stdcall ModAppend,pkValue,4096,[prefix]
 test eax,eax
 jz .bad
 invoke MultiByteToWideChar,65001,8,pkValue,-1,addr widePrefix,512
 test eax,eax
 jz .bad
 dec eax
 mov [prefixLength],eax
 mov [index],0
.loop:
 mov eax,[index]
 cmp eax,[pkZipCount]
 jae .good
 cmp [engineCancel],0
 jne .bad
 cmp [modCancel],0
 jne .bad
 imul ebx,eax,PZ_REC_STRIDE
 add ebx,pkZipRecords
 cmp dword [ebx+PZ_REC_DIR],0
 jne .next
 mov esi,[ebx+PZ_REC_NAME]
 stdcall PkWidePrefixI,esi,addr widePrefix,[prefixLength]
 test eax,eax
 jz .next
 mov esi,eax
 cmp word [esi],'/'
 jne .next
 add esi,2
 invoke WideCharToMultiByte,65001,0,esi,-1,pkValue,4096,0,0
 test eax,eax
 jz .bad
 stdcall PkSafePath,pkValue,0
 test eax,eax
 jz .bad
 stdcall PkIsOwnedPath,pkValue
 test eax,eax
 jnz .next                      ; skip launcher-owned entries safely
 invoke lstrcpyW,pkPath,pkStage
 invoke lstrcatW,pkPath,pkSlash
 invoke lstrcatW,pkPath,esi
 ; Create only the payload file's parent directory.
 invoke lstrcpyW,pkSource,pkPath
 invoke lstrlenW,pkSource
 lea edi,[pkSource+eax*2]
.parent:
 sub edi,2
 cmp word [edi],'/'
 je .split
 cmp word [edi],92
 jne .parent
.split:
 mov word [edi],0
 stdcall EnsureDirectory,pkSource
 test eax,eax
 jz .bad
 stdcall PzExtractEntry,[index],pkPath,0,0
 test eax,eax
 jz .bad
.next:
 inc [index]
 jmp .loop
.good: mov eax,1
 ret
.bad: xor eax,eax
 ret
endp

proc PkInstallGame uses ebx esi edi
 invoke lstrcpyW,gameDir,pkStage
 invoke lstrcpyA,selectedVersion,pkBase
 stdcall EInstallCore
 mov ebx,eax
 stdcall ECleanup
 test ebx,ebx
 jz .bad
 cmp [pkLoaderKind],0
 je .plain
 stdcall LoaderInstall,pkBase,[pkLoaderKind],pkLoader,packInstalledVersion
 test eax,eax
 jz .bad
 stdcall ProfileNormalize,packInstalledVersion,pkBase
 test eax,eax
 jz .bad
 invoke lstrcpyA,selectedVersion,packInstalledVersion
 stdcall EValidateVersion
 test eax,eax
 jz .bad
 stdcall EBuildPaths
 stdcall ELoadMetadata
 test eax,eax
 jz .bad
 stdcall EInstallLibraries
 mov ebx,eax
 stdcall ECleanup
 test ebx,ebx
 jz .retInstall
 ; Remove the temporary orphan vanilla base folder (versions/<pkBase>) now that the
 ; normalized modloader profile is 100% standalone, so the pack never offers an accidental
 ; modless vanilla version in the launcher dropdown or version manager.
 invoke lstrcmpiA,packInstalledVersion,pkBase
 test eax,eax
 jz .retInstall
 invoke MultiByteToWideChar,65001,8,pkBase,-1,pkWide,512
 test eax,eax
 jz .retInstall
 invoke lstrcpyW,pkPath,pkStage
 invoke lstrcatW,pkPath,eVersions
 invoke lstrcatW,pkPath,pkWide
 stdcall LiRemoveTree,pkPath,0
.retInstall:
 mov eax,ebx
 ret
.plain:
 invoke lstrcpyA,packInstalledVersion,pkBase
 mov eax,1
 ret
.bad:
 stdcall ECleanup
 xor eax,eax
 ret
endp

proc PkPublish uses ebx
 invoke lstrcpyA,pkMarker,pkMarkerPrefix
 stdcall ModAppend,pkMarker,4096,pkNameRaw
 test eax,eax
 jz .bad
 stdcall ModAppend,pkMarker,4096,pkMarkerMiddle
 stdcall ModAppend,pkMarker,4096,packInstalledVersion
 stdcall ModAppend,pkMarker,4096,pkMarkerEnd
 test eax,eax
 jz .bad
 invoke lstrcpyW,pkPath,pkStage
 invoke lstrcatW,pkPath,pkMarkerSuffix
 stdcall LdWriteFile,pkPath,pkMarker
 test eax,eax
 jz .bad
 stdcall PkWriteSkippedManifest
 mov ebx,20
.rename:
 cmp [engineCancel],0
 jne .bad
 invoke MoveFileExW,pkStage,pkDestination,0
 test eax,eax
 jnz .ok
 invoke GetLastError
 mov [packLastError],eax
 cmp eax,5
 je .retry
 cmp eax,32
 jne .bad
.retry:
 dec ebx
 jz .bad
 invoke Sleep,100
 jmp .rename
.bad:
 xor eax,eax
.ok:
 ret
endp

proc PackInstall,archivePathW,destinationW
 stdcall PackInstallChecked,[archivePathW],[destinationW],0
 ret
endp

proc PackInstallChecked uses ebx esi edi,archivePathW,destinationW,expectedSha1A
 locals
  savedGame rw 1024
  savedVersion rb 128
  result dd ?
  archiveLock dd ?
 endl
 mov [result],0
 mov [archiveLock],-1
 mov [packLastError],0
 mov [pkContext],0
 mov [pkText],0
 mov byte [packInstalledVersion],0
 mov byte [packInstalledName],0
 invoke lstrcpyW,addr savedGame,gameDir
 invoke lstrcpyA,addr savedVersion,selectedVersion
 stdcall SetStatusA,pkMsgStart
 invoke GetFullPathNameW,[archivePathW],1024,pkArchive,0
 test eax,eax
 jz .archive
 cmp eax,1024
 jae .archive
 invoke CreateFileW,pkArchive,GENERIC_READ,FILE_SHARE_READ,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0
 cmp eax,-1
 je .archive
 mov [archiveLock],eax
 stdcall PkReadZip,pkArchive
 test eax,eax
 jz .archive
 stdcall Sha1File,pkArchive,pkArchiveHash
 test eax,eax
 jz .archive
 cmp [expectedSha1A],0
 je .checked
 invoke lstrcmpA,pkArchiveHash,[expectedSha1A]
 test eax,eax
 jnz .changed
.checked:
 cmp [engineCancel],0
 jne .done
 stdcall PkPrepareStage,[destinationW]
 test eax,eax
 jz .destination
 stdcall PkExtractArchive
 test eax,eax
 jz .archive
 stdcall PkReadManifest
 test eax,eax
 jz .manifest
 cmp [pkFormat],4
 jne .download
 stdcall PkVerifyAddons
 test eax,eax
 jz .manifest
.download:
 stdcall PkDownloadFiles
 test eax,eax
 jz .done
 lea eax,[savedGame]
 mov [mcsPackCache],eax
 stdcall PkInstallGame
 mov [mcsPackCache],0
 test eax,eax
 jz .done
 stdcall PkCopyOverrides,pkOverrides
 test eax,eax
 jz .override
 cmp [pkFormat],1
 jne .publish
 stdcall PkCopyOverrides,pkClientOverrides
 test eax,eax
 jz .override
.publish:
 cmp [engineCancel],0
 jne .done
 stdcall PkPublish
 test eax,eax
 jz .destination
 mov [result],1
 cmp [pkSkippedCount],0
 je .doneNormal
 stdcall LangTrA,pkMsgDoneSkipped
 cinvoke wsprintfA,pkValue,eax,[pkSkippedCount]
 stdcall SetStatusA,pkValue
 jmp .done
.doneNormal:
 stdcall SetStatusA,pkMsgDone
 jmp .done
.archive:
 stdcall SetStatusA,pkMsgArchive
 jmp .done
.destination:
 stdcall SetStatusA,pkMsgDestination
 jmp .done
.manifest:
 stdcall SetStatusA,pkMsgManifest
 jmp .done
.changed:
 stdcall SetStatusA,pkMsgChanged
 jmp .done
.override:
 stdcall SetStatusA,pkMsgOverride
.done:
 stdcall PkCloseManifest
 stdcall PzFreeZip
 cmp [archiveLock],-1
 je .restore
 invoke CloseHandle,[archiveLock]
.restore:
 invoke lstrcpyW,gameDir,addr savedGame
 invoke lstrcpyA,selectedVersion,addr savedVersion
 cmp [engineCancel],0
 je .return
 stdcall SetStatusA,pkMsgCancel
 mov [result],0
.return:
 mov eax,[result]
 ret
endp

include 'pack_zip.inc'
include 'pack_import.inc'
include 'pack_mcbbs.inc'
include 'pack_sources.inc'
