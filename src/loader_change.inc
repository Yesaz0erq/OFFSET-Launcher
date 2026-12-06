; Original per-profile loader transaction. One worker at a time.
; Load is read-only. Fetch/Apply/Restore are synchronous, with no UI messages.
section '.lcdata' data readable writeable
lcKind dd 0
lcBackupReady dd 0
lcResult dd 0
lcSerial dd 0
lcFailureReason dd 0
lcScratchSeed dd 0
lcScratchSuffix du '\.offset-loader-change\',0
lcWildW du '\*',0
lcTagFormat db '%08X-%08X-%08X',0
lcScratchFormat db '%08X',0
lcNativeFormat db 'offset-natives-%s',0
lcPendingPrefixW du '\offset-loader-pending-',0
lcKeyNative db 'offsetNatives',0
lcKeyBefore db 'offsetLoaderBefore',0
lcKeyBeforeJar db 'offsetLoaderBeforeJar',0
lcKeyRuntime db 'offsetLoaderArtifacts',0
lcTrueLiteral db 'true',0
lcNeoFormFlagA db '--fml.neoFormVersion',0
lcRuntimeCoreFormat db 'net/neoforged/neoforge/%s/neoforge-%s-%s.jar',0
lcRuntimeMcFormat db 'net/minecraft/client/%s-%s/client-%s-%s-%s.jar',0
lcRuntimeClientA db 'client',0
lcRuntimeUniversalA db 'universal',0
lcRuntimeSrgA db 'srg',0
lcRuntimeExtraA db 'extra',0
lcRuntimeArrayOpen db '[',0
lcRuntimePathOpen db '{"path":',0
lcRuntimeHashOpen db ',"sha1":',0
lcHistoryFormat db 'offset-loader-before-%s.json',0
lcHistoryJarFormat db 'offset-loader-before-%s.jar',0
lcHistoryPrefixA db 'offset-loader-before-',0
lcMsgInvalid db 'This profile cannot change its loader safely.',0
lcMsgPreparing db 'Preparing loader change...',0
lcMsgChanged db 'Loader changed.',0
lcMsgRestored db 'Previous loader restored.',0
lcMsgFailed db 'Loader change failed. The original profile was preserved.',0
lcMsgCancelled db 'Loader change cancelled. The original profile was preserved.',0
lcMsgConflict db 'A shared library differs from the expected file. The original profile was preserved.',0
lcMsgBackup db 'The previous loader could not be restored.',0
lcMsgListed db 'Loader versions ready.',0
lcMsgNoVersions db 'No compatible loader versions found.',0
lcNeoFlagA db '--fml.neoForgeVersion',0
lcForgeFlagA db '--fml.forgeVersion',0
lcForgeGroupFlagA db '--fml.forgeGroup',0
lcNeoGroupA db 'net.neoforged',0
lcMcFlagA db '--fml.mcVersion',0
lcBootstrapA db 'cpw.mods.bootstraplauncher.BootstrapLauncher',0

lcBaseA rb 128
lcVersionA rb 128
lcTargetBaseA rb 128
lcTargetKind dd 0
lcBackupBaseA rb 128
lcBackupKind dd 0
lcSavedVersionA rb 128
lcRecord rb VS_SIZE
lcSourceA rb 128
lcTargetA rb 128
lcTagA rb 128
lcScratchLeafA rb 16
lcNativeNameA rb 128
lcHistoryLeafA rb 128
lcHistoryJarLeafA rb 128
lcBaseHashA rb 64
lcNewBaseHashA rb 64
lcOldHashA rb 64
lcRootW rw 1024
lcSavedRootW rw 1024
lcSavedJavaW rw 1024
lcScratchW rw 1024
lcProfileW rw 2048
lcSourceJsonW rw 2048
lcSourceJarW rw 2048
lcBaseJsonW rw 2048
lcBaseJarW rw 2048
lcBackupW rw 2048
lcBackupJarW rw 2048
lcHistoryW rw 2048
lcHistoryJarW rw 2048
lcPendingW rw 2048
lcPendingJarW rw 2048
lcNativeTargetW rw 2048
lcNativeStageW rw 2048

section '.lccode' code readable executable
 nop

; Decode a single consistent core loader version, without guessing from IDs.
proc LcReadVersion uses ebx esi edi,ctx,base,version,kindOut
 locals
  root dd ?
  list dd ?
  count dd ?
  index dd ?
  kind dd ?
  found dd ?
  value rb 512
  candidate rb 128
  neo rb 128
  mc rb 128
 endl
 mov [found],0
 stdcall JsonRoot,[ctx]
 mov [root],eax
 stdcall JsonGet,[ctx],eax,pLibsKey
 mov [list],eax
 stdcall PIsArray,[ctx],eax
 test eax,eax
 jz .bad
 stdcall JsonCount,[ctx],[list]
 cmp eax,4096
 ja .bad
 mov [count],eax
 mov [index],0
.loop:
 mov eax,[index]
 cmp eax,[count]
 jae .done
 stdcall JsonAt,[ctx],[list],eax
 stdcall JsonGet,[ctx],eax,pNameKey
 stdcall VsString,[ctx],eax,addr value,512
 test eax,eax
 jz .bad
 lea esi,[value]
 mov [kind],1
 mov edi,vsFabricA
 stdcall VsPrefix,esi,edi
 test eax,eax
 jnz .match
 mov [kind],2
 mov edi,vsForgeA
 stdcall VsPrefix,esi,edi
 test eax,eax
 jnz .match
 mov edi,vsForgeFmlA
 stdcall VsPrefix,esi,edi
 test eax,eax
 jnz .match
 mov [kind],3
 mov edi,vsNeoA
 stdcall VsPrefix,esi,edi
 test eax,eax
 jnz .match
 mov edi,vsNeoLegacyA
 stdcall VsPrefix,esi,edi
 test eax,eax
 jnz .match
 mov [kind],4
 mov edi,vsQuiltA
 stdcall VsPrefix,esi,edi
 test eax,eax
 jz .next
.match:
 invoke lstrlenA,edi
 add esi,eax
 cmp [kind],2
 je .stripBase
 cmp edi,vsNeoLegacyA
 jne .suffix
.stripBase:
 ; Forge / legacy NeoForge 1.20.1 Maven versions prefix <mc>- before the loader version.
 invoke lstrlenA,[base]
 mov ecx,eax
 mov edi,[base]
 repe cmpsb
 jne .bad
 cmp byte [esi],'-'
 jne .bad
 inc esi
.suffix:
 lea edi,[candidate]
 xor ecx,ecx
.copy:
 mov al,[esi]
 test al,al
 jz .copied
 cmp al,':'
 je .copied
 cmp al,'@'
 je .copied
 cmp ecx,120
 jae .bad
 mov [edi+ecx],al
 inc esi
 inc ecx
 jmp .copy
.copied:
 mov byte [edi+ecx],0
 stdcall LoaderSafeId,edi
 test eax,eax
 jz .bad
 cmp [found],0
 je .first
 mov eax,[kind]
 cmp eax,[found]
 jne .bad
 invoke lstrcmpA,edi,[version]
 test eax,eax
 jnz .bad
 jmp .next
.first:
 invoke lstrcpyA,[version],edi
 mov eax,[kind]
 mov [found],eax
.next:
 inc [index]
 jmp .loop
.done:
 ; Current NeoForge stores its version in game arguments, without a NeoForge
 ; Maven library. Require the official bootstrap entry point and Minecraft flag.
 stdcall LcGameFlag,[ctx],lcNeoFlagA,addr neo
 cmp eax,-1
 je .bad
 test eax,eax
 jz .withoutNeo
 stdcall LoaderSafeId,addr neo
 test eax,eax
 jz .bad
 stdcall LcGameFlag,[ctx],lcMcFlagA,addr mc
 cmp eax,1
 jne .bad
 invoke lstrcmpA,addr mc,[base]
 test eax,eax
 jnz .bad
 stdcall JsonGet,[ctx],[root],pMainKey
 stdcall VsString,[ctx],eax,addr mc,128
 test eax,eax
 jz .bad
 invoke lstrcmpA,addr mc,lcBootstrapA
 test eax,eax
 jnz .bad
 cmp [found],0
 je .neoFirst
 cmp [found],3
 jne .bad
 invoke lstrcmpA,addr neo,[version]
 test eax,eax
 jnz .bad
 jmp .withoutNeo
.neoFirst:
 invoke lstrcpyA,[version],addr neo
 mov [found],3
.withoutNeo:
 ; Modern Forge (1.17-1.20.1+) also stores its version in --fml.forgeVersion.
 cmp [found],0
 jne .hasLoaderCheck
 stdcall LcGameFlag,[ctx],lcForgeFlagA,addr neo
 cmp eax,1
 jne .hasLoaderCheck
 stdcall LoaderSafeId,addr neo
 test eax,eax
 jz .hasLoaderCheck
 stdcall LcGameFlag,[ctx],lcMcFlagA,addr mc
 cmp eax,1
 jne .hasLoaderCheck
 invoke lstrcmpA,addr mc,[base]
 test eax,eax
 jnz .hasLoaderCheck
 invoke lstrcpyA,[version],addr neo
 mov [found],2
 stdcall LcGameFlag,[ctx],lcForgeGroupFlagA,addr mc
 cmp eax,1
 jne .hasLoaderCheck
 invoke lstrcmpiA,addr mc,lcNeoGroupA
 test eax,eax
 jnz .hasLoaderCheck
 mov [found],3
.hasLoaderCheck:
 mov eax,[found]
 test eax,eax
 jnz .hasLoader
 mov edx,[version]
 mov byte [edx],0
.hasLoader:
 mov edx,[kindOut]
 mov [edx],eax
 mov eax,1
 ret
.bad:
 xor eax,eax
 ret
endp

; 0 absent, 1 unique string value, -1 duplicate/truncated/invalid flag value.
proc LcGameFlag uses ebx,ctx,flag,destination
 local list:DWORD,count:DWORD,index:DWORD,found:DWORD,value[128]:BYTE
 mov [found],0
 stdcall JsonRoot,[ctx]
 stdcall JsonGet,[ctx],eax,pArgsKey
 stdcall JsonGet,[ctx],eax,pGameKey
 mov [list],eax
 stdcall JsonCount,[ctx],eax
 cmp eax,4096
 ja .bad
 mov [count],eax
 mov [index],0
.loop:
 mov eax,[index]
 cmp eax,[count]
 jae .done
 stdcall JsonAt,[ctx],[list],eax
 stdcall VsString,[ctx],eax,addr value,128
 test eax,eax
 jz .next
 invoke lstrcmpA,addr value,[flag]
 test eax,eax
 jnz .next
 cmp [found],0
 jne .bad
 inc [index]
 mov eax,[index]
 cmp eax,[count]
 jae .bad
 stdcall JsonAt,[ctx],[list],eax
 stdcall VsString,[ctx],eax,[destination],128
 test eax,eax
 jz .bad
 mov [found],1
.next:
 inc [index]
 jmp .loop
.done:
 mov eax,[found]
 ret
.bad:
 mov eax,-1
 ret
endp

; Profiles accepted here are standalone vanilla or launcher-normalized JSON documents.
proc LcCheckProfile uses ebx,ctx,id,base,hashOut
 local root:DWORD,value[128]:BYTE
 stdcall JsonRoot,[ctx]
 mov ebx,eax
 mov [root],eax
 stdcall JsonGet,[ctx],ebx,pVersionKey
 stdcall VsString,[ctx],eax,addr value,128
 test eax,eax
 jz .bad
 invoke lstrcmpA,addr value,[id]
 test eax,eax
 jnz .bad
 stdcall JsonGet,[ctx],ebx,pInheritKey
 test eax,eax
 jnz .bad
 stdcall JsonGet,[ctx],ebx,pBaseKey
 test eax,eax
 jz .vanillaCheck
 stdcall VsString,[ctx],eax,addr value,128
 test eax,eax
 jz .bad
 invoke lstrcmpA,addr value,[base]
 test eax,eax
 jnz .bad
 jmp .mainCheck
.vanillaCheck:
 invoke lstrcmpA,[id],[base]
 test eax,eax
 jnz .bad
.mainCheck:
 stdcall JsonGet,[ctx],[root],pMainKey
 stdcall VsString,[ctx],eax,addr value,128
 test eax,eax
 jz .bad
 stdcall JsonGet,[ctx],[root],pDownloadsKey
 stdcall JsonGet,[ctx],eax,pClientKey
 stdcall JsonGet,[ctx],eax,pShaKey
 stdcall VsString,[ctx],eax,[hashOut],64
 test eax,eax
 jz .bad
 stdcall PIsHash,[hashOut]
 ret
.bad:
 xor eax,eax
 ret
endp

proc LoaderChangeLoad uses ebx,rootPath,id
 locals
  text dd ?
  ctx dd ?
  version rb 128
  jarLeaf rb 128
  kind dd ?
  hash rb 64
  path rw 2048
 endl
 mov [text],0
 mov [ctx],0
 mov [lcKind],0
 mov [lcBackupReady],0
 mov [lcBackupKind],0
 mov byte [lcBaseA],0
 mov byte [lcVersionA],0
 mov byte [lcBackupBaseA],0
 mov word [lcBackupJarW],0
 stdcall MemoryDetect
 stdcall VsRead,[rootPath],[id],lcRecord,1
 test eax,eax
 jz .bad
 invoke lstrcpyW,lcRootW,lcRecord+VS_ROOT
 invoke lstrlenW,lcRootW
 cmp eax,650
 ja .bad
 invoke lstrcpyA,lcSourceA,[id]
 invoke lstrcpyA,lcBaseA,lcRecord+VS_BASE
 stdcall LoaderSafeId,lcBaseA
 test eax,eax
 jz .bad
 invoke lstrcpyW,lcProfileW,lcRecord+VS_PROFILE
 stdcall LcPath,lcProfileW,lcSourceA,pJsonW,lcSourceJsonW
 stdcall LcPath,lcProfileW,lcSourceA,pJarW,lcSourceJarW
 stdcall EReadFile,lcSourceJsonW
 test eax,eax
 jz .bad
 mov [text],eax
 stdcall JsonParse,eax
 test eax,eax
 jz .bad
 mov [ctx],eax
 stdcall LcCheckProfile,eax,lcSourceA,lcBaseA,lcBaseHashA
 test eax,eax
 jz .bad
 stdcall LcReadVersion,[ctx],lcBaseA,lcVersionA,lcKind
 test eax,eax
 jz .bad
 ; Check optional rollback pointer (supports both same-MC and cross-MC rollbacks).
 stdcall JsonRoot,[ctx]
 mov ebx,eax
 stdcall JsonGet,[ctx],ebx,lcKeyBeforeJar
 test eax,eax
 jz .checkJsonBackup
 stdcall VsString,[ctx],eax,addr jarLeaf,128
 test eax,eax
 jz .checkJsonBackup
 stdcall LcBeforeJarValid,addr jarLeaf
 test eax,eax
 jz .checkJsonBackup
 invoke MultiByteToWideChar,65001,8,addr jarLeaf,-1,addr path,128
 test eax,eax
 jz .checkJsonBackup
 invoke lstrcpyW,lcBackupJarW,lcProfileW
 invoke lstrcatW,lcBackupJarW,pSlashW
 invoke lstrcatW,lcBackupJarW,addr path
.checkJsonBackup:
 stdcall JsonGet,[ctx],ebx,lcKeyBefore
 test eax,eax
 jz .good
 stdcall VsString,[ctx],eax,addr version,128
 test eax,eax
 jz .good
 stdcall LcBeforeValid,addr version
 test eax,eax
 jz .good
 invoke MultiByteToWideChar,65001,8,addr version,-1,addr path,128
 test eax,eax
 jz .good
 invoke lstrcpyW,lcBackupW,lcProfileW
 invoke lstrcatW,lcBackupW,pSlashW
 invoke lstrcatW,lcBackupW,addr path
 stdcall JsonFree,[ctx]
 mov [ctx],0
 stdcall FreeMem,[text]
 mov [text],0
 stdcall VsRegularFile,lcBackupW
 test eax,eax
 jz .good
 stdcall EReadFile,lcBackupW
 test eax,eax
 jz .good
 mov [text],eax
 stdcall JsonParse,eax
 test eax,eax
 jz .good
 mov [ctx],eax
 ; Determine backup's base version (offsetBase or id for vanilla).
 stdcall JsonRoot,[ctx]
 stdcall JsonGet,[ctx],eax,pBaseKey
 test eax,eax
 jz .bkBaseId
 stdcall VsString,[ctx],eax,lcBackupBaseA,128
 test eax,eax
 jnz .bkValidate
.bkBaseId:
 invoke lstrcpyA,lcBackupBaseA,lcSourceA
.bkValidate:
 stdcall LcCheckProfile,[ctx],lcSourceA,lcBackupBaseA,addr hash
 test eax,eax
 jz .good
 stdcall LcReadVersion,[ctx],lcBackupBaseA,addr version,addr kind
 test eax,eax
 jz .good
 mov eax,[kind]
 mov [lcBackupKind],eax
 invoke lstrcmpiA,addr hash,lcBaseHashA
 test eax,eax
 jz .bkReady
 cmp word [lcBackupJarW],0
 je .good
 stdcall VsRegularFile,lcBackupJarW
 test eax,eax
 jz .good
 stdcall VerifySha1,lcBackupJarW,addr hash
 test eax,eax
 jz .good
.bkReady:
 mov [lcBackupReady],1
.good:
 mov ebx,1
 jmp .free
.bad:
 mov [lcKind],0
 mov [lcBackupReady],0
 xor ebx,ebx
.free:
 stdcall JsonFree,[ctx]
 stdcall FreeMem,[text]
 mov eax,ebx
 ret
endp

proc LcPath,parent,id,extension,destination
 local wide[128]:WORD
 invoke MultiByteToWideChar,65001,8,[id],-1,addr wide,128
 test eax,eax
 jz .done
 invoke lstrcpyW,[destination],[parent]
 invoke lstrcatW,[destination],pSlashW
 invoke lstrcatW,[destination],addr wide
 invoke lstrcatW,[destination],[extension]
 mov eax,1
.done:
 ret
endp

proc LoaderChangeFetch,rootPath,id
 stdcall LoaderChangeLoad,[rootPath],[id]
 test eax,eax
 jz .bad
 stdcall LoaderFetchVersions,lcBaseA,[lcKind]
 mov [lcResult],eax
 test eax,eax
 jnz .listed
 cmp [engineCancel],0
 je .return
 stdcall SetStatusA,lcMsgCancelled
 jmp .return
.listed:
 mov eax,lcMsgListed
 cmp [loaderVersionCount],0
 jne .status
 mov eax,lcMsgNoVersions
.status:
 stdcall SetStatusA,eax
.return:
 mov eax,[lcResult]
 ret
.bad:
 mov [loaderVersionCount],0
 mov [lcResult],0
 stdcall SetStatusA,lcMsgInvalid
 xor eax,eax
 ret
endp

proc LcTag uses ebx
 inc [lcSerial]
 invoke GetCurrentProcessId
 mov ebx,eax
 invoke GetTickCount
 mov edx,eax
 xor edx,ebx
 xor edx,[lcSerial]
 mov [lcScratchSeed],edx
 cinvoke wsprintfA,lcTagA,lcTagFormat,ebx,eax,[lcSerial]
 cinvoke wsprintfA,lcHistoryLeafA,lcHistoryFormat,lcTagA
 cinvoke wsprintfA,lcHistoryJarLeafA,lcHistoryJarFormat,lcTagA
 ret
endp

; Keep the staging basename short. Java supports long paths that native Win32
; callers cannot reopen without policy changes. CREATE_NEW ownership is still
; guaranteed by CreateDirectory and bounded collision retries.
proc LcCreateScratch uses ebx
 local base[1024]:WORD,wide[16]:WORD,attempt:DWORD
 mov [attempt],0
 invoke lstrcpyW,addr base,lcRootW
 invoke lstrcatW,addr base,lcScratchSuffix
 stdcall VsDirectoryChain,addr base,1
 test eax,eax
 jz .bad
 stdcall EnsureDirectory,addr base
 test eax,eax
 jz .bad
.try:
 mov ebx,[lcScratchSeed]
 add ebx,[attempt]
 cinvoke wsprintfA,lcScratchLeafA,lcScratchFormat,ebx
 invoke MultiByteToWideChar,65001,8,lcScratchLeafA,-1,addr wide,16
 invoke lstrcpyW,lcScratchW,addr base
 invoke lstrcatW,lcScratchW,addr wide
 invoke CreateDirectoryW,lcScratchW,0
 test eax,eax
 jnz .good
 invoke GetLastError
 cmp eax,183
 jne .bad
 inc [attempt]
 cmp [attempt],32
 jb .try
.bad:
 xor eax,eax
 ret
.good:
 mov eax,1
 ret
endp

; Recursively remove a scratch directory without traversing reparse points.
proc LcDeleteTree uses ebx esi edi,dirW,depth
 locals
  handle dd ?
  pattern rw 2048
  child rw 2048
  fd WIN32_FIND_DATAW
 endl
 cmp [depth],16
 ja .done
 invoke GetFileAttributesW,[dirW]
 cmp eax,-1
 je .done
 test eax,0400h
 jnz .done
 test eax,FILE_ATTRIBUTE_DIRECTORY
 jz .done
 invoke lstrcpyW,addr pattern,[dirW]
 invoke lstrcatW,addr pattern,lcWildW
 invoke FindFirstFileW,addr pattern,addr fd
 cmp eax,-1
 je .remove
 mov [handle],eax
.next:
 cmp word [fd.cFileName],'.'
 jne .entry
 cmp word [fd.cFileName+2],0
 je .advance
 cmp word [fd.cFileName+2],'.'
 jne .entry
 cmp word [fd.cFileName+4],0
 je .advance
.entry:
 invoke lstrlenW,[dirW]
 mov ebx,eax
 invoke lstrlenW,addr fd.cFileName
 add eax,ebx
 cmp eax,2040
 jae .advance
 invoke lstrcpyW,addr child,[dirW]
 invoke lstrcatW,addr child,pSlashW
 invoke lstrcatW,addr child,addr fd.cFileName
 test [fd.dwFileAttributes],0400h
 jnz .advance
 test [fd.dwFileAttributes],FILE_ATTRIBUTE_DIRECTORY
 jz .file
 mov eax,[depth]
 inc eax
 stdcall LcDeleteTree,addr child,eax
 jmp .advance
.file:
 invoke SetFileAttributesW,addr child,FILE_ATTRIBUTE_NORMAL
 invoke DeleteFileW,addr child
.advance:
 invoke FindNextFileW,[handle],addr fd
 test eax,eax
 jnz .next
 invoke FindClose,[handle]
.remove:
 invoke SetFileAttributesW,[dirW],FILE_ATTRIBUTE_NORMAL
 invoke RemoveDirectoryW,[dirW]
.done:
 ret
endp

proc LcBeforeValid uses esi,value
 stdcall LoaderSafeId,[value]
 test eax,eax
 jz .bad
 stdcall VsPrefix,[value],lcHistoryPrefixA
 test eax,eax
 jz .bad
 invoke lstrlenA,[value]
 cmp eax,26
 jb .bad
 mov esi,[value]
 cmp dword [esi+eax-5],'.jso'
 jne .bad
 cmp byte [esi+eax-1],'n'
 jne .bad
 mov eax,1
 ret
.bad:
 xor eax,eax
 ret
endp

proc LcBeforeJarValid uses esi,value
 stdcall LoaderSafeId,[value]
 test eax,eax
 jz .bad
 stdcall VsPrefix,[value],lcHistoryPrefixA
 test eax,eax
 jz .bad
 invoke lstrlenA,[value]
 cmp eax,25
 jb .bad
 mov esi,[value]
 cmp dword [esi+eax-4],'.jar'
 jne .bad
 mov eax,1
 ret
.bad:
 xor eax,eax
 ret
endp

; Re-serialize metadata, replacing the rollback pointers atomically with
; the main JSON. Supports rewriting id/offsetBase/offsetNormalized for Vanilla
; or cross-MC version upgrades/downgrades, plus optional beforeJar backup leaf.
proc LcStamp,ctx,nativeLeaf,runtimeTable
 stdcall LcStampEx,[ctx],[nativeLeaf],[runtimeTable],0,0,0
 ret
endp

proc LcStampEx uses ebx esi edi,ctx,nativeLeaf,runtimeTable,targetIdA,targetBaseA,beforeJarLeaf
 local count:DWORD,index:DWORD,wrote:DWORD,key:DWORD
 mov [pOutput],0
 mov [pLength],0
 mov [pFailed],0
 mov [wrote],0
 invoke GetProcessHeap
 invoke HeapAlloc,eax,HEAP_ZERO_MEMORY,P_CAP
 test eax,eax
 jz .bad
 mov [pOutput],eax
 stdcall PAdd,pObjectOpen
 stdcall JsonRoot,[ctx]
 mov ebx,eax
 stdcall JsonCount,[ctx],ebx
 mov [count],eax
 mov [index],0
.loop:
 mov eax,[index]
 cmp eax,[count]
 jae .fields
 stdcall JsonKeyAt,[ctx],ebx,eax
 mov [key],eax
 stdcall VsString,[ctx],eax,pKey,256
 test eax,eax
 jz .bad
 invoke lstrcmpA,pKey,lcKeyBefore
 test eax,eax
 jz .next
 invoke lstrcmpA,pKey,lcKeyBeforeJar
 test eax,eax
 jz .next
 cmp [targetIdA],0
 je .chkNative
 invoke lstrcmpA,pKey,pVersionKey
 test eax,eax
 jz .next
 invoke lstrcmpA,pKey,pBaseKey
 test eax,eax
 jz .next
 invoke lstrcmpA,pKey,pNormalizedKey
 test eax,eax
 jz .next
.chkNative:
 cmp [nativeLeaf],0
 je .emit
 invoke lstrcmpA,pKey,lcKeyNative
 test eax,eax
 jz .next
 invoke lstrcmpA,pKey,lcKeyRuntime
 test eax,eax
 jz .next
.emit:
 cmp [wrote],0
 je .first
 stdcall PAdd,pComma
.first:
 stdcall PToken,[ctx],[key]
 stdcall PAdd,pColon
 stdcall JsonValueAt,[ctx],ebx,[index]
 stdcall PToken,[ctx],eax
 inc [wrote]
.next:
 inc [index]
 jmp .loop
.fields:
 cmp [targetIdA],0
 je .emitBefore
 cmp [wrote],0
 je .noCommaId
 stdcall PAdd,pComma
.noCommaId:
 stdcall PQuoted,pVersionKey
 stdcall PAdd,pColon
 stdcall PQuoted,[targetIdA]
 stdcall PAdd,pComma
 stdcall PQuoted,pBaseKey
 stdcall PAdd,pColon
 stdcall PQuoted,[targetBaseA]
 stdcall PAdd,pComma
 stdcall PQuoted,pNormalizedKey
 stdcall PAdd,pColon
 stdcall PAdd,lcTrueLiteral
 inc [wrote]
.emitBefore:
 cmp [wrote],0
 je .noCommaBefore
 stdcall PAdd,pComma
.noCommaBefore:
 stdcall PQuoted,lcKeyBefore
 stdcall PAdd,pColon
 stdcall PQuoted,lcHistoryLeafA
 cmp [beforeJarLeaf],0
 je .emitNative
 stdcall PAdd,pComma
 stdcall PQuoted,lcKeyBeforeJar
 stdcall PAdd,pColon
 stdcall PQuoted,[beforeJarLeaf]
.emitNative:
 cmp [nativeLeaf],0
 je .close
 stdcall PAdd,pComma
 stdcall PQuoted,lcKeyNative
 stdcall PAdd,pColon
 stdcall PQuoted,[nativeLeaf]
 cmp [runtimeTable],0
 je .close
 stdcall PAdd,pComma
 stdcall PQuoted,lcKeyRuntime
 stdcall PAdd,pColon
 stdcall PAdd,[runtimeTable]
.close:
 stdcall PAdd,pClose
 cmp [pFailed],0
 jne .bad
 mov eax,[pOutput]
 mov [pOutput],0
 ret
.bad:
 stdcall FreeMem,[pOutput]
 mov [pOutput],0
 xor eax,eax
 ret
endp

; Official NeoForge installers generate these runtime JARs outside the
; profile's library array. FML resolves their Maven paths dynamically; keep
; them out of the bootstrap classpath and record their actual local hashes.
proc LcRuntimeItem uses ebx esi edi,relative
 local wide[1100]:WORD,path[2048]:WORD,parent[2048]:WORD,hash[64]:BYTE
 stdcall PSafePath,[relative]
 test eax,eax
 jz .bad
 invoke MultiByteToWideChar,65001,8,[relative],-1,addr wide,1100
 test eax,eax
 jz .bad
 lea esi,[wide]
.slashes:
 mov ax,[esi]
 test ax,ax
 jz .path
 cmp ax,'/'
 jne .advance
 mov word [esi],92
.advance:
 add esi,2
 jmp .slashes
.path:
 invoke lstrcpyW,addr path,gameDir
 invoke lstrcatW,addr path,pLibrariesW
 invoke lstrcatW,addr path,addr wide
 invoke lstrcpyW,addr parent,addr path
 invoke lstrlenW,addr parent
 lea edi,[parent+eax*2]
.parent:
 cmp word [edi],92
 je .parentReady
 sub edi,2
 jmp .parent
.parentReady:
 mov word [edi],0
 stdcall VsDirectoryChain,addr parent,0
 test eax,eax
 jz .bad
 stdcall VsRegularFile,addr path
 test eax,eax
 jz .bad
 stdcall Sha1File,addr path,addr hash
 test eax,eax
 jz .bad
 stdcall PAdd,lcRuntimePathOpen
 stdcall PQuoted,[relative]
 stdcall PAdd,lcRuntimeHashOpen
 stdcall PQuoted,addr hash
 stdcall PAdd,pClose
 cmp [pFailed],0
 jne .bad
 mov eax,1
 ret
.bad:
 xor eax,eax
 ret
endp

proc LcBuildRuntimeTable uses ebx,childCtx
 local form[128]:BYTE,relative[1024]:BYTE
 stdcall LcGameFlag,[childCtx],lcNeoFormFlagA,addr form
 cmp eax,1
 jne .badEarly
 stdcall LoaderSafeId,addr form
 test eax,eax
 jz .badEarly
 mov [pOutput],0
 mov [pLength],0
 mov [pFailed],0
 invoke GetProcessHeap
 invoke HeapAlloc,eax,HEAP_ZERO_MEMORY,P_CAP
 test eax,eax
 jz .badEarly
 mov [pOutput],eax
 stdcall PAdd,lcRuntimeArrayOpen
 cinvoke wsprintfA,addr relative,lcRuntimeCoreFormat,lcTargetA,lcTargetA,lcRuntimeClientA
 stdcall LcRuntimeItem,addr relative
 test eax,eax
 jz .bad
 stdcall PAdd,pComma
 cinvoke wsprintfA,addr relative,lcRuntimeCoreFormat,lcTargetA,lcTargetA,lcRuntimeUniversalA
 stdcall LcRuntimeItem,addr relative
 test eax,eax
 jz .bad
 stdcall PAdd,pComma
 cinvoke wsprintfA,addr relative,lcRuntimeMcFormat,lcTargetBaseA,addr form,lcTargetBaseA,addr form,lcRuntimeSrgA
 stdcall LcRuntimeItem,addr relative
 test eax,eax
 jz .bad
 stdcall PAdd,pComma
 cinvoke wsprintfA,addr relative,lcRuntimeMcFormat,lcTargetBaseA,addr form,lcTargetBaseA,addr form,lcRuntimeExtraA
 stdcall LcRuntimeItem,addr relative
 test eax,eax
 jz .bad
 stdcall PAdd,pArrayClose
 cmp [pFailed],0
 jne .bad
 mov eax,[pOutput]
 mov [pOutput],0
 ret
.bad:
 stdcall FreeMem,[pOutput]
 mov [pOutput],0
.badEarly:
 xor eax,eax
 ret
endp

proc LcPromoteRuntime uses ebx,ctx
 local list:DWORD,index:DWORD,count:DWORD
 stdcall JsonRoot,[ctx]
 stdcall JsonGet,[ctx],eax,lcKeyRuntime
 test eax,eax
 jz .good
 mov [list],eax
 stdcall PIsArray,[ctx],eax
 test eax,eax
 jz .bad
 stdcall JsonCount,[ctx],[list]
 cmp eax,16
 ja .bad
 mov [count],eax
 mov [index],0
.loop:
 mov eax,[index]
 cmp eax,[count]
 jae .good
 stdcall JsonAt,[ctx],[list],eax
 stdcall LcPromoteArtifact,[ctx],eax,1
 test eax,eax
 jz .bad
 inc [index]
 jmp .loop
.good:
 mov eax,1
 ret
.bad:
 xor eax,eax
 ret
endp

; Pure read-only launch/restore validation, independent of transaction globals.
proc LcVerifyRuntimeArtifacts uses ebx esi edi,ctx,rootPath
 locals
  list dd ?
  count dd ?
  index dd ?
  artifact dd ?
  relative rb 1024
  hash rb 64
  wide rw 1100
  path rw 2048
  parent rw 2048
 endl
 stdcall JsonRoot,[ctx]
 stdcall JsonGet,[ctx],eax,lcKeyRuntime
 test eax,eax
 jz .good
 mov [list],eax
 stdcall PIsArray,[ctx],eax
 test eax,eax
 jz .bad
 stdcall JsonCount,[ctx],[list]
 cmp eax,16
 ja .bad
 mov [count],eax
 mov [index],0
 invoke lstrlenW,[rootPath]
 cmp eax,1000
 ja .bad
.loop:
 mov eax,[index]
 cmp eax,[count]
 jae .good
 stdcall JsonAt,[ctx],[list],eax
 mov [artifact],eax
 stdcall JsonGet,[ctx],eax,pPathKey
 stdcall VsString,[ctx],eax,addr relative,1024
 test eax,eax
 jz .bad
 stdcall PSafePath,addr relative
 test eax,eax
 jz .bad
 stdcall JsonGet,[ctx],[artifact],pShaKey
 stdcall VsString,[ctx],eax,addr hash,64
 test eax,eax
 jz .bad
 stdcall PIsHash,addr hash
 test eax,eax
 jz .bad
 invoke MultiByteToWideChar,65001,8,addr relative,-1,addr wide,1100
 test eax,eax
 jz .bad
 lea esi,[wide]
.slashes:
 mov ax,[esi]
 test ax,ax
 jz .path
 cmp ax,'/'
 jne .advance
 mov word [esi],92
.advance:
 add esi,2
 jmp .slashes
.path:
 invoke lstrcpyW,addr path,[rootPath]
 invoke lstrcatW,addr path,pLibrariesW
 invoke lstrcatW,addr path,addr wide
 invoke lstrcpyW,addr parent,addr path
 invoke lstrlenW,addr parent
 lea edi,[parent+eax*2]
.parent:
 cmp word [edi],92
 je .parentReady
 sub edi,2
 jmp .parent
.parentReady:
 mov word [edi],0
 stdcall VsDirectoryChain,addr parent,0
 test eax,eax
 jz .bad
 stdcall VsRegularFile,addr path
 test eax,eax
 jz .bad
 stdcall VerifySha1,addr path,addr hash
 test eax,eax
 jz .bad
 inc [index]
 jmp .loop
.good:
 mov eax,1
 ret
.bad:
 xor eax,eax
 ret
endp

; Shared cache promotion never overwrites an existing library, even on failure.
proc LcPromoteArtifact uses ebx esi edi,ctx,artifact,copyNew
 locals
  rel rb 4096
  hash rb 64
  wide rw 2048
  source rw 2048
  dest rw 2048
  parent rw 2048
 endl
 stdcall JsonGet,[ctx],[artifact],pPathKey
 stdcall VsString,[ctx],eax,addr rel,4096
 test eax,eax
 jz .bad
 stdcall PSafePath,addr rel
 test eax,eax
 jz .bad
 invoke MultiByteToWideChar,65001,8,addr rel,-1,addr wide,1100
 test eax,eax
 jz .bad
 lea esi,[wide]
.slashes:
 mov ax,[esi]
 test ax,ax
 jz .paths
 cmp ax,'/'
 jne .advance
 mov word [esi],92
.advance:
 add esi,2
 jmp .slashes
.paths:
 invoke lstrcpyW,addr source,lcScratchW
 invoke lstrcatW,addr source,pLibrariesW
 invoke lstrcatW,addr source,addr wide
 invoke lstrcpyW,addr dest,lcRootW
 invoke lstrcatW,addr dest,pLibrariesW
 invoke lstrcatW,addr dest,addr wide
 stdcall JsonGet,[ctx],[artifact],pShaKey
 stdcall VsString,[ctx],eax,addr hash,64
 test eax,eax
 jz .bad
 stdcall PIsHash,addr hash
 test eax,eax
 jz .bad
 invoke lstrcpyW,addr parent,addr dest
 invoke lstrlenW,addr parent
 lea edi,[parent+eax*2]
.parent:
 cmp word [edi],92
 je .parentReady
 sub edi,2
 jmp .parent
.parentReady:
 mov word [edi],0
 stdcall VsDirectoryChain,addr parent,1
 test eax,eax
 jz .bad
 cmp [copyNew],2
 je .seed
 invoke GetFileAttributesW,addr dest
 cmp eax,-1
 je .new
 test eax,400h or FILE_ATTRIBUTE_DIRECTORY
 jnz .bad
 stdcall VerifySha1,addr dest,addr hash
 test eax,eax
 jz .conflict
 mov eax,1
 ret
.new:
 cmp [copyNew],0
 je .bad
 stdcall VsRegularFile,addr source
 test eax,eax
 jz .bad
 stdcall VerifySha1,addr source,addr hash
 test eax,eax
 jz .bad
 stdcall EnsureDirectory,addr parent
 test eax,eax
 jz .bad
 invoke CopyFileW,addr source,addr dest,1
 test eax,eax
 jz .bad
 stdcall VerifySha1,addr dest,addr hash
 ret
.seed:
 ; Seed scratch only from independently verified shared-cache bytes. Copies
 ; keep even an official installer from modifying the shared source via links.
 invoke GetFileAttributesW,addr dest
 cmp eax,-1
 je .seedMissing
 test eax,400h or FILE_ATTRIBUTE_DIRECTORY
 jnz .bad
 stdcall VerifySha1,addr dest,addr hash
 test eax,eax
 jz .conflict
 invoke GetFileAttributesW,addr source
 cmp eax,-1
 je .seedCopy
 test eax,400h or FILE_ATTRIBUTE_DIRECTORY
 jnz .bad
 stdcall VerifySha1,addr source,addr hash
 ret
.seedCopy:
 invoke lstrcpyW,addr parent,addr source
 invoke lstrlenW,addr parent
 lea edi,[parent+eax*2]
.seedParent:
 cmp word [edi],92
 je .seedReady
 sub edi,2
 jmp .seedParent
.seedReady:
 mov word [edi],0
 stdcall VsDirectoryChain,addr parent,1
 test eax,eax
 jz .bad
 stdcall EnsureDirectory,addr parent
 test eax,eax
 jz .bad
 invoke CopyFileW,addr dest,addr source,1
 ret
.seedMissing:
 mov eax,1
 ret
.conflict:
 mov [lcFailureReason],lcMsgConflict
 stdcall SetStatusA,lcMsgConflict
.bad:
 xor eax,eax
 ret
endp

; Validate the exact artifacts that the engine uses on this platform.
proc LcLibraries uses ebx esi edi,ctx,copyNew
 locals
  list dd ?
  count dd ?
  index dd ?
  lib dd ?
  downloads dd ?
  classifier rb 512
  key rb 512
 endl
 stdcall JsonRoot,[ctx]
 stdcall JsonGet,[ctx],eax,pLibsKey
 mov [list],eax
 stdcall PIsArray,[ctx],eax
 test eax,eax
 jz .bad
 stdcall JsonCount,[ctx],[list]
 cmp eax,4096
 ja .bad
 mov [count],eax
 mov [index],0
.loop:
 cmp [engineCancel],0
 jne .bad
 mov eax,[index]
 cmp eax,[count]
 jae .good
 stdcall JsonAt,[ctx],[list],eax
 mov [lib],eax
 stdcall EAllowed,[ctx],eax
 test eax,eax
 jz .next
 stdcall JsonGet,[ctx],[lib],pDownloadsKey
 mov [downloads],eax
 stdcall JsonGet,[ctx],eax,pArtifactKey
 test eax,eax
 jz .native
 stdcall LcPromoteArtifact,[ctx],eax,[copyNew]
 test eax,eax
 jz .bad
.native:
 stdcall JsonGet,[ctx],[lib],eKeyNatives
 stdcall JsonGet,[ctx],eax,eKeyWindows
 test eax,eax
 jz .next
 stdcall VsString,[ctx],eax,addr classifier,512
 test eax,eax
 jz .bad
 lea esi,[classifier]
 lea edi,[key]
.key:
 mov al,[esi]
 test al,al
 jz .keyEnd
 cmp dword [esi],'${ar'
 jne .char
 cmp dword [esi+4],'ch}'
 jne .char
 mov word [edi],'64'
 add edi,2
 add esi,7
 jmp .key
.char:
 mov [edi],al
 inc edi
 inc esi
 jmp .key
.keyEnd:
 mov byte [edi],0
 stdcall JsonGet,[ctx],[downloads],pClassifiersKey
 stdcall JsonGet,[ctx],eax,addr key
 test eax,eax
 jz .bad
 stdcall LcPromoteArtifact,[ctx],eax,[copyNew]
 test eax,eax
 jz .bad
.next:
 inc [index]
 jmp .loop
.good:
 mov eax,1
 ret
.bad:
 xor eax,eax
 ret
endp

; Last metadata publication is a single same-volume rename. Historical backup
; names are CREATE_NEW and remain available if later changes or restores fail.
proc LcWriteNew uses ebx esi,path,text
 local file:DWORD,written:DWORD,length:DWORD
 invoke lstrlenA,[text]
 mov [length],eax
 invoke CreateFileW,[path],GENERIC_WRITE,0,0,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,0
 cmp eax,-1
 je .bad
 mov [file],eax
 invoke WriteFile,eax,[text],[length],addr written,0
 mov ebx,eax
 invoke CloseHandle,[file]
 test ebx,ebx
 jz .removeOwned
 mov eax,[written]
 cmp eax,[length]
 jne .removeOwned
 mov eax,1
 ret
.removeOwned:
 invoke DeleteFileW,[path]
.bad:
 xor eax,eax
 ret
endp

proc LcPublish uses ebx,text
 local wide[128]:WORD,currentHash[64]:BYTE,owned:DWORD
 mov [owned],0
 cmp [engineCancel],0
 jne .bad
 ; Refuse an externally edited source since the preparation started.
 stdcall Sha1File,lcSourceJsonW,addr currentHash
 test eax,eax
 jz .bad
 invoke lstrcmpiA,addr currentHash,lcOldHashA
 test eax,eax
 jnz .bad
 invoke MultiByteToWideChar,65001,8,lcHistoryLeafA,-1,addr wide,128
 invoke lstrcpyW,lcHistoryW,lcProfileW
 invoke lstrcatW,lcHistoryW,pSlashW
 invoke lstrcatW,lcHistoryW,addr wide
 invoke MultiByteToWideChar,65001,8,lcTagA,-1,addr wide,128
 invoke lstrcpyW,lcPendingW,lcProfileW
 invoke lstrcatW,lcPendingW,lcPendingPrefixW
 invoke lstrcatW,lcPendingW,addr wide
 invoke lstrcatW,lcPendingW,pJsonW
 ; CREATE_NEW leaves any foreign pending file untouched, including cleanup.
 stdcall LcWriteNew,lcPendingW,[text]
 test eax,eax
 jz .bad
 mov [owned],1
 invoke CopyFileW,lcSourceJsonW,lcHistoryW,1
 test eax,eax
 jz .clean
 cmp [engineCancel],0
 jne .clean
 ; The replacement JSON contains the unique backup's basename. Thus active
 ; metadata and its rollback pointer change together in this single rename.
 invoke MoveFileExW,lcPendingW,lcSourceJsonW,9
 test eax,eax
 jz .clean
 mov eax,1
 ret
.clean:
 cmp [owned],0
 je .bad
 invoke DeleteFileW,lcPendingW
.bad:
 xor eax,eax
 ret
endp
; Ensure target Minecraft base version JSON and client JAR exist in lcRootW.
; Reuses already-verified local base files, or installs them cleanly via EInstallCore.
proc LcEnsureBase uses ebx esi edi,targetBaseA
 locals
  dir rw 2048
  text dd ?
  ctx dd ?
  hash rb 64
  ok dd ?
 endl
 mov [text],0
 mov [ctx],0
 mov [ok],0
 stdcall LdProfilePaths,[targetBaseA],addr dir,lcBaseJsonW
 test eax,eax
 jz .done
 stdcall LcPath,addr dir,[targetBaseA],pJarW,lcBaseJarW
 test eax,eax
 jz .done
 ; Fast path: already downloaded and hash-verified in lcRootW\versions\<targetBaseA>.
 stdcall VsRegularFile,lcBaseJsonW
 test eax,eax
 jz .download
 stdcall VsRegularFile,lcBaseJarW
 test eax,eax
 jz .download
 stdcall EReadFile,lcBaseJsonW
 test eax,eax
 jz .download
 mov [text],eax
 stdcall JsonParse,eax
 test eax,eax
 jz .downloadFree
 mov [ctx],eax
 stdcall JsonRoot,eax
 stdcall JsonGet,[ctx],eax,pDownloadsKey
 stdcall JsonGet,[ctx],eax,pClientKey
 stdcall JsonGet,[ctx],eax,pShaKey
 stdcall VsString,[ctx],eax,addr hash,64
 test eax,eax
 jz .downloadFree
 stdcall VerifySha1,lcBaseJarW,addr hash
 test eax,eax
 jz .downloadFree
 mov [ok],1
 jmp .done
.downloadFree:
 stdcall JsonFree,[ctx]
 mov [ctx],0
 stdcall FreeMem,[text]
 mov [text],0
.download:
 invoke lstrcpyA,lcSavedVersionA,selectedVersion
 invoke lstrcpyA,selectedVersion,[targetBaseA]
 stdcall EInstallCore
 mov ebx,eax
 stdcall ECleanup
 invoke lstrcpyA,selectedVersion,lcSavedVersionA
 test ebx,ebx
 jz .done
 stdcall VsRegularFile,lcBaseJsonW
 test eax,eax
 jz .done
 stdcall VsRegularFile,lcBaseJarW
 test eax,eax
 jz .done
 mov [ok],1
.done:
 stdcall JsonFree,[ctx]
 stdcall FreeMem,[text]
 mov eax,[ok]
 ret
endp

; Atomically back up lcSourceJarW -> lcHistoryJarLeafA and replace lcSourceJarW with srcJarW.
proc LcSwapJar uses ebx,srcJarW,expectedSha1
 local wide[128]:WORD
 invoke MultiByteToWideChar,65001,8,lcHistoryJarLeafA,-1,addr wide,128
 test eax,eax
 jz .bad
 invoke lstrcpyW,lcHistoryJarW,lcProfileW
 invoke lstrcatW,lcHistoryJarW,pSlashW
 invoke lstrcatW,lcHistoryJarW,addr wide
 invoke MultiByteToWideChar,65001,8,lcTagA,-1,addr wide,128
 invoke lstrcpyW,lcPendingJarW,lcProfileW
 invoke lstrcatW,lcPendingJarW,lcPendingPrefixW
 invoke lstrcatW,lcPendingJarW,addr wide
 invoke lstrcatW,lcPendingJarW,pJarW
 invoke CopyFileW,[srcJarW],lcPendingJarW,1
 test eax,eax
 jz .bad
 stdcall VerifySha1,lcPendingJarW,[expectedSha1]
 test eax,eax
 jz .cleanPending
 invoke CopyFileW,lcSourceJarW,lcHistoryJarW,1
 test eax,eax
 jz .cleanPending
 cmp [engineCancel],0
 jne .cleanPending
 invoke MoveFileExW,lcPendingJarW,lcSourceJarW,9
 test eax,eax
 jz .cleanPending
 mov eax,1
 ret
.cleanPending:
 invoke DeleteFileW,lcPendingJarW
.bad:
 xor eax,eax
 ret
endp

; Legacy same-base loader change entry point; forwards to LoaderChangeApplyEx.
proc LoaderChangeApply,rootPath,id,targetVersion
 stdcall LoaderChangeLoad,[rootPath],[id]
 test eax,eax
 jz .bad
 stdcall LoaderChangeApplyEx,[rootPath],[id],lcBaseA,[lcKind],[targetVersion]
 ret
.bad:
 xor eax,eax
 ret
endp

; Prism-style full component upgrade/downgrade: changes Minecraft base version,
; loader kind (0=Vanilla, 1=Fabric, 2=Forge, 3=NeoForge, 4=Quilt), and/or loader version,
; preserving saves/config/mods/settings with atomic JSON+JAR rollback backup.
proc LoaderChangeApplyEx uses ebx esi edi,rootPath,id,targetBaseA,targetKind,targetVersion
 locals
  baseText dd ?
  baseCtx dd ?
  childText dd ?
  childCtx dd ?
  merged dd ?
  mergedCtx dd ?
  stamped dd ?
  stampedCtx dd ?
  runtimeTable dd ?
  switched dd ?
  needJarSwap dd ?
  beforeJarPtr dd ?
  targetId rb 128
  version rb 128
  detected dd ?
  wide rw 128
  path rw 2048
  dir rw 2048
 endl
 mov [baseText],0
 mov [baseCtx],0
 mov [childText],0
 mov [childCtx],0
 mov [merged],0
 mov [mergedCtx],0
 mov [stamped],0
 mov [stampedCtx],0
 mov [runtimeTable],0
 mov [switched],0
 mov [needJarSwap],0
 mov [beforeJarPtr],0
 mov [lcResult],0
 mov [lcFailureReason],0
 mov word [lcScratchW],0
 cmp [targetKind],4
 ja .done
 stdcall LoaderSafeId,[targetBaseA]
 test eax,eax
 jz .done
 invoke lstrcpyA,lcTargetBaseA,[targetBaseA]
 mov eax,[targetKind]
 mov [lcTargetKind],eax
 mov byte [lcTargetA],0
 cmp [targetKind],0
 je .loadSrc
 stdcall LoaderSafeId,[targetVersion]
 test eax,eax
 jz .done
 invoke lstrcpyA,lcTargetA,[targetVersion]
.loadSrc:
 stdcall LoaderChangeLoad,[rootPath],[id]
 test eax,eax
 jz .done
 ; Reject true no-op (same base, same loader kind, and same loader version).
 invoke lstrcmpA,lcTargetBaseA,lcBaseA
 test eax,eax
 jnz .changed
 mov eax,[lcTargetKind]
 cmp eax,[lcKind]
 jne .changed
 cmp eax,0
 je .done
 invoke lstrcmpA,lcTargetA,lcVersionA
 test eax,eax
 jz .done
.changed:
 cmp [engineCancel],0
 jne .done
 stdcall SetStatusA,lcMsgPreparing
 stdcall Sha1File,lcSourceJsonW,lcOldHashA
 test eax,eax
 jz .done
 stdcall VerifySha1,lcSourceJarW,lcBaseHashA
 test eax,eax
 jz .done
 stdcall LcTag
 invoke lstrcpyW,lcSavedRootW,gameDir
 invoke lstrcpyW,lcSavedJavaW,javaPath
 mov [switched],1
 invoke lstrcpyW,gameDir,lcRootW
 ; Ensure target Minecraft base version exists and is verified in lcRootW.
 stdcall LcEnsureBase,lcTargetBaseA
 test eax,eax
 jz .done
 stdcall LdProfilePaths,lcTargetBaseA,addr dir,lcBaseJsonW
 test eax,eax
 jz .done
 stdcall VsDirectoryChain,addr dir,0
 test eax,eax
 jz .done
 stdcall LcPath,addr dir,lcTargetBaseA,pJarW,lcBaseJarW
 stdcall VsRegularFile,lcBaseJsonW
 test eax,eax
 jz .done
 stdcall VsRegularFile,lcBaseJarW
 test eax,eax
 jz .done
 stdcall EReadFile,lcBaseJsonW
 test eax,eax
 jz .done
 mov [baseText],eax
 stdcall JsonParse,eax
 test eax,eax
 jz .done
 mov [baseCtx],eax
 stdcall JsonRoot,eax
 mov ebx,eax
 stdcall JsonGet,[baseCtx],ebx,pInheritKey
 test eax,eax
 jnz .done
 stdcall JsonGet,[baseCtx],ebx,pVersionKey
 stdcall VsString,[baseCtx],eax,addr version,128
 test eax,eax
 jz .done
 invoke lstrcmpA,addr version,lcTargetBaseA
 test eax,eax
 jnz .done
 stdcall JsonGet,[baseCtx],ebx,pDownloadsKey
 stdcall JsonGet,[baseCtx],eax,pClientKey
 stdcall JsonGet,[baseCtx],eax,pShaKey
 stdcall VsString,[baseCtx],eax,lcNewBaseHashA,64
 test eax,eax
 jz .done
 stdcall VerifySha1,lcBaseJarW,lcNewBaseHashA
 test eax,eax
 jz .done
 ; Check whether the client JAR actually needs to be swapped.
 invoke lstrcmpiA,lcNewBaseHashA,lcBaseHashA
 test eax,eax
 jz .makeScratch
 mov [needJarSwap],1
 mov [beforeJarPtr],lcHistoryJarLeafA
.makeScratch:
 stdcall LcCreateScratch
 test eax,eax
 jz .done
 invoke lstrcpyW,gameDir,lcScratchW
 stdcall LdProfilePaths,lcTargetBaseA,addr dir,addr path
 test eax,eax
 jz .done
 stdcall EnsureDirectory,addr dir
 test eax,eax
 jz .done
 invoke CopyFileW,lcBaseJsonW,addr path,1
 test eax,eax
 jz .done
 stdcall LcPath,addr dir,lcTargetBaseA,pJarW,addr path
 invoke CopyFileW,lcBaseJarW,addr path,1
 test eax,eax
 jz .done
 cmp word [lcRecord+VS_JAVA],0
 je .javaReady
 invoke lstrcpyW,javaPath,lcRecord+VS_JAVA
.javaReady:
 cinvoke wsprintfA,lcNativeNameA,lcNativeFormat,lcTagA
 cmp [lcTargetKind],0
 je .vanillaTarget
 ; ---- Loader target: run LoaderInstall + ProfileMerge ----
 stdcall LoaderInstall,lcTargetBaseA,[lcTargetKind],lcTargetA,addr targetId
 test eax,eax
 jz .done
 stdcall LdProfilePaths,addr targetId,addr dir,addr path
 test eax,eax
 jz .done
 stdcall VsDirectoryChain,addr dir,0
 test eax,eax
 jz .done
 stdcall VsRegularFile,addr path
 test eax,eax
 jz .done
 stdcall EReadFile,addr path
 test eax,eax
 jz .done
 mov [childText],eax
 stdcall JsonParse,eax
 test eax,eax
 jz .done
 mov [childCtx],eax
 stdcall LdValidateProfile,eax,lcTargetBaseA,addr version
 test eax,eax
 jz .done
 invoke lstrcmpA,addr version,addr targetId
 test eax,eax
 jnz .done
 stdcall LcReadVersion,[childCtx],lcTargetBaseA,addr version,addr detected
 test eax,eax
 jz .done
 mov eax,[detected]
 cmp eax,[lcTargetKind]
 jne .done
 invoke lstrcmpA,addr version,lcTargetA
 test eax,eax
 jnz .done
 cmp [lcTargetKind],3
 jne .merge
 stdcall LcBuildRuntimeTable,[childCtx]
 test eax,eax
 jz .done
 mov [runtimeTable],eax
.merge:
 stdcall ProfileMerge,[baseCtx],[childCtx],lcSourceA
 test eax,eax
 jz .done
 mov [merged],eax
 stdcall JsonParse,[merged]
 test eax,eax
 jz .done
 mov [mergedCtx],eax
 stdcall LcCheckProfile,eax,lcSourceA,lcTargetBaseA,addr version
 test eax,eax
 jz .done
 invoke lstrcmpiA,addr version,lcNewBaseHashA
 test eax,eax
 jnz .done
 stdcall LcStampEx,[mergedCtx],lcNativeNameA,[runtimeTable],0,0,[beforeJarPtr]
 test eax,eax
 jz .done
 jmp .stampedReady
.vanillaTarget:
 ; ---- Vanilla target: stamp base JSON directly with lcSourceA + offsetBase ----
 stdcall LcStampEx,[baseCtx],lcNativeNameA,0,lcSourceA,lcTargetBaseA,[beforeJarPtr]
 test eax,eax
 jz .done
.stampedReady:
 mov [stamped],eax
 stdcall JsonParse,eax
 test eax,eax
 jz .done
 mov [stampedCtx],eax
 ; EInstallLibraries is confined to scratch, including native extraction.
 stdcall ECleanup
 mov eax,[stampedCtx]
 mov [eMeta],eax
 stdcall JsonRoot,eax
 mov [eRoot],eax
 stdcall LcLibraries,[stampedCtx],2
 test eax,eax
 jz .releaseEngine
 stdcall LdProfilePaths,lcSourceA,addr dir,addr path
 stdcall EnsureDirectory,addr dir
 invoke lstrcpyW,eNativePath,addr dir
 invoke lstrcatW,eNativePath,eNativesSuffix
 stdcall EnsureDirectory,eNativePath
 test eax,eax
 jz .releaseEngine
 stdcall EInstallLibraries
 test eax,eax
 jz .releaseEngine
 stdcall VsDirectoryChain,eNativePath,0
 test eax,eax
 jz .releaseEngine
 invoke lstrcpyW,lcNativeStageW,eNativePath
 mov [eMeta],0
 mov [eRoot],0
 stdcall LcLibraries,[stampedCtx],1
 test eax,eax
 jz .done
 stdcall LcPromoteRuntime,[stampedCtx]
 test eax,eax
 jz .done
 stdcall LcVerifyRuntimeArtifacts,[stampedCtx],lcRootW
 test eax,eax
 jz .done
 invoke MultiByteToWideChar,65001,8,lcNativeNameA,-1,addr wide,128
 invoke lstrcpyW,lcNativeTargetW,lcProfileW
 invoke lstrcatW,lcNativeTargetW,pSlashW
 invoke lstrcatW,lcNativeTargetW,addr wide
 cmp [engineCancel],0
 jne .done
 invoke MoveFileExW,lcNativeStageW,lcNativeTargetW,8
 test eax,eax
 jz .done
 cmp [needJarSwap],0
 je .publishJson
 stdcall LcSwapJar,lcBaseJarW,lcNewBaseHashA
 test eax,eax
 jz .done
.publishJson:
 stdcall LcPublish,[stamped]
 mov [lcResult],eax
 jmp .done
.releaseEngine:
 mov [eMeta],0
 mov [eRoot],0
.done:
 cmp [switched],0
 je .free
 invoke lstrcpyW,gameDir,lcSavedRootW
 invoke lstrcpyW,javaPath,lcSavedJavaW
 cmp word [lcScratchW],0
 je .free
 stdcall LcDeleteTree,lcScratchW,0
 mov word [lcScratchW],0
.free:
 stdcall JsonFree,[baseCtx]
 stdcall JsonFree,[childCtx]
 stdcall JsonFree,[mergedCtx]
 stdcall JsonFree,[stampedCtx]
 stdcall FreeMem,[baseText]
 stdcall FreeMem,[childText]
 stdcall FreeMem,[merged]
 stdcall FreeMem,[stamped]
 stdcall FreeMem,[runtimeTable]
 cmp [lcResult],1
 je .success
 mov eax,lcMsgFailed
 cmp [lcFailureReason],0
 je .failureStatus
 mov eax,[lcFailureReason]
.failureStatus:
 cmp [engineCancel],0
 je .status
 mov eax,lcMsgCancelled
 jmp .status
.success:
 mov eax,lcMsgChanged
.status:
 stdcall SetStatusA,eax
 mov eax,[lcResult]
 ret
endp

proc LoaderChangeRestore uses ebx,rootPath,id
 locals
  text dd ?
  ctx dd ?
  stamped dd ?
  root dd ?
  kind dd ?
  needJarSwap dd ?
  beforeJarPtr dd ?
  backupHash rb 64
  version rb 128
  wide rw 128
  path rw 2048
 endl
 mov [text],0
 mov [ctx],0
 mov [stamped],0
 mov [needJarSwap],0
 mov [beforeJarPtr],0
 mov [lcResult],0
 mov [lcFailureReason],0
 stdcall LoaderChangeLoad,[rootPath],[id]
 test eax,eax
 jz .done
 cmp [lcBackupReady],1
 jne .done
 stdcall SetStatusA,lcMsgPreparing
 stdcall VerifySha1,lcSourceJarW,lcBaseHashA
 test eax,eax
 jz .done
 stdcall EReadFile,lcBackupW
 test eax,eax
 jz .done
 mov [text],eax
 stdcall JsonParse,eax
 test eax,eax
 jz .done
 mov [ctx],eax
 stdcall LcCheckProfile,eax,lcSourceA,lcBackupBaseA,addr backupHash
 test eax,eax
 jz .done
 invoke lstrcmpiA,addr backupHash,lcBaseHashA
 test eax,eax
 jz .sameJar
 cmp word [lcBackupJarW],0
 je .done
 stdcall VerifySha1,lcBackupJarW,addr backupHash
 test eax,eax
 jz .done
 mov [needJarSwap],1
 mov [beforeJarPtr],lcHistoryJarLeafA
.sameJar:
 stdcall LcReadVersion,[ctx],lcBackupBaseA,addr version,addr kind
 test eax,eax
 jz .done
 stdcall LcLibraries,[ctx],0
 test eax,eax
 jz .done
 stdcall LcVerifyRuntimeArtifacts,[ctx],lcRootW
 test eax,eax
 jz .done
 stdcall JsonRoot,[ctx]
 mov [root],eax
 stdcall JsonGet,[ctx],eax,lcKeyNative
 test eax,eax
 jz .defaultNative
 stdcall VsString,[ctx],eax,addr version,128
 test eax,eax
 jz .done
 stdcall ENativeDirValid,addr version
 test eax,eax
 jz .done
 invoke MultiByteToWideChar,65001,8,addr version,-1,addr wide,128
 invoke lstrcpyW,addr path,lcProfileW
 invoke lstrcatW,addr path,pSlashW
 invoke lstrcatW,addr path,addr wide
 jmp .native
.defaultNative:
 invoke lstrcpyW,addr path,lcProfileW
 invoke lstrcatW,addr path,eNativesSuffix
 stdcall VsDirectoryChain,addr path,1
 test eax,eax
 jz .done
 jmp .nativeReady
.native:
 stdcall VsDirectoryChain,addr path,0
 test eax,eax
 jz .done
.nativeReady:
 stdcall Sha1File,lcSourceJsonW,lcOldHashA
 test eax,eax
 jz .done
 stdcall LcTag
 stdcall LcStampEx,[ctx],0,0,0,0,[beforeJarPtr]
 test eax,eax
 jz .done
 mov [stamped],eax
 cmp [needJarSwap],0
 je .publishRestore
 stdcall LcSwapJar,lcBackupJarW,addr backupHash
 test eax,eax
 jz .done
.publishRestore:
 stdcall LcPublish,[stamped]
 mov [lcResult],eax
.done:
 stdcall JsonFree,[ctx]
 stdcall FreeMem,[text]
 stdcall FreeMem,[stamped]
 mov eax,lcMsgBackup
 cmp [lcResult],0
 jne .restored
 cmp [engineCancel],0
 je .status
 mov eax,lcMsgCancelled
 jmp .status
.restored:
 mov eax,lcMsgRestored
.status:
 stdcall SetStatusA,eax
 mov eax,[lcResult]
 ret
endp



