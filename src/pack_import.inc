; Read-only import inspection and common launcher-instance archive metadata.
; Matches Prism Launcher format detection, component handling, and INI parsing.
; No launcher configuration or third-party command is executed during import.
PK_MANIFEST_MAX = 8388608
section '.pimpd' data readable writeable
packInspectReady dd 0
packInspectFormat dd 0
packInspectLoaderKind dd 0
packInspectFiles dd 0
packInspectBytes dd 0
pkManifestIndex dd 0
pkCaptureSize dd 0
pkEmbeddedCount dd 0
pkMcbbsManifest db 'mcbbs.packmeta',0
pkMmcManifest db 'mmc-pack.json',0
pkInstanceCfg db 'instance.cfg',0
pkMinecraftDir db '.minecraft',0
pkMinecraftAlt db 'minecraft',0
pkMmcDefaultName db 'Imported instance',0
pkKeyComponents db 'components',0
pkKeyUid db 'uid',0
pkKeyCachedVersion db 'cachedVersion',0
pkKeyDependencyOnly db 'dependencyOnly',0
pkKeyCachedDependencyOnly db 'cachedDependencyOnly',0
pkKeyCachedVolatile db 'cachedVolatile',0
pkKeyDisabled db 'disabled',0
pkUidMinecraft db 'net.minecraft',0
pkUidFabric db 'net.fabricmc.fabric-loader',0
pkUidForge db 'net.minecraftforge',0
pkUidNeo db 'net.neoforged',0
pkUidQuilt db 'org.quiltmc.quilt-loader',0
pkUidLwjgl db 'org.lwjgl',0
pkUidLwjgl3 db 'org.lwjgl3',0
pkUidIntermediary db 'net.fabricmc.intermediary',0
pkUidQuiltHashed db 'org.quiltmc.hashed',0
pkUidJava db 'net.minecraft.java',0
pkCfgName db 'name',0
pkCfgGeneral db '[General]',0
pkMsgInspect db '正在识别整合包…',0
pkMsgChanged db '整合包文件已改变，请重新选择文件。',0
packInspectName rb 256
packInspectBase rb 128
packInspectLoader rb 128
packInspectHash rb 41
pkArchivePrefix rb 512
pkManifestPathW rw 512
pkInspectArchiveW rw 1024
pkNameCandidate rb 256
pkInspectHashPending rb 41
pkMmcDataPrefix rb 512

section '.pimpc' code readable executable
 nop

; Manifest priority when multiple descriptors coexist (Prism-compatible):
; 4 (MCBBS) > 3 (Prism/MultiMC) > 1 (Modrinth) > 2 (CurseForge).
proc PkManifestPriority,kind
 mov eax,[kind]
 cmp eax,4
 je .p4
 cmp eax,3
 je .p3
 cmp eax,1
 je .p2
 cmp eax,2
 je .p1
 xor eax,eax
 ret
.p4: mov eax,4
 ret
.p3: mov eax,3
 ret
.p2: mov eax,2
 ret
.p1: mov eax,1
 ret
endp

; ZIP names have already been decoded, normalized, and validated.
; Root manifests win over wrapped manifests. When wrapped, exactly one common
; wrapper directory is accepted (macOS metadata was already filtered out).
proc PkDetectArchive uses ebx esi edi
 local pass:DWORD,index:DWORD,chosen:DWORD,kind:DWORD,prefixLength:DWORD,bestPrio:DWORD
 mov [pkManifest],0
 mov byte [pkArchivePrefix],0
 mov word [pkManifestPathW],0
 mov [pass],0
.pass:
 mov [chosen],-1
 mov [bestPrio],0
 mov [index],0
.loop:
 mov eax,[index]
 cmp eax,[pkZipCount]
 jae .found
 imul ebx,eax,PZ_REC_STRIDE
 add ebx,pkZipRecords
 cmp dword [ebx+PZ_REC_DIR],0
 jne .next
 mov eax,[ebx+PZ_REC_NAME]
 invoke WideCharToMultiByte,65001,0,eax,-1,pkValue,4096,0,0
 test eax,eax
 jz .bad
 mov esi,pkValue
 mov edi,esi
 mov [prefixLength],0
.depth:
 lodsb
 test al,al
 jz .basename
 cmp al,'/'
 jne .depth
 cmp [prefixLength],0
 jne .next
 mov edi,esi
 mov eax,esi
 sub eax,pkValue
 mov [prefixLength],eax
 jmp .depth
.basename:
 cmp [pass],0
 jne .wrapped
 cmp [prefixLength],0
 jne .next
 jmp .identify
.wrapped:
 cmp [prefixLength],0
 je .next
.identify:
 mov [kind],1
 invoke lstrcmpiA,edi,pkMrManifest
 test eax,eax
 jz .candidate
 mov [kind],2
 invoke lstrcmpiA,edi,pkCfManifest
 test eax,eax
 jz .candidate
 mov [kind],3
 invoke lstrcmpiA,edi,pkMmcManifest
 test eax,eax
 jz .candidate
 mov [kind],4
 invoke lstrcmpiA,edi,pkMcbbsManifest
 test eax,eax
 jnz .next
.candidate:
 ; In wrapped pass, require all candidates to belong to the same wrapper prefix.
 cmp [chosen],-1
 je .choose
 cmp [pass],0
 je .comparePrio
 invoke lstrlenA,pkArchivePrefix
 cmp eax,[prefixLength]
 jne .bad
 mov esi,pkValue
 mov edi,pkArchivePrefix
 mov ecx,eax
 repe cmpsb
 jne .bad
.comparePrio:
 stdcall PkManifestPriority,[kind]
 cmp eax,[bestPrio]
 jbe .next
.choose:
 stdcall PkManifestPriority,[kind]
 mov [bestPrio],eax
 mov eax,[index]
 mov [chosen],eax
 mov [pkManifestIndex],eax
 mov eax,[kind]
 mov [pkManifest],eax
 mov eax,[ebx+PZ_REC_NAME]
 invoke lstrcpyW,pkManifestPathW,eax
 mov esi,pkValue
 mov edi,pkArchivePrefix
 mov ecx,[prefixLength]
 rep movsb
 mov byte [edi],0
.next:
 inc [index]
 jmp .loop
.found:
 cmp [chosen],-1
 jne .verifyWrapper
 cmp [pass],0
 jne .bad
 mov [pass],1
 jmp .pass
.verifyWrapper:
 cmp [pass],0
 je .good
 invoke MultiByteToWideChar,65001,8,pkArchivePrefix,-1,pkWide,512
 test eax,eax
 jz .bad
 dec eax
 mov [prefixLength],eax
 xor ebx,ebx
.wrapperLoop:
 cmp ebx,[pkZipCount]
 jae .good
 imul esi,ebx,PZ_REC_STRIDE
 add esi,pkZipRecords
 mov esi,[esi+PZ_REC_NAME]
 mov edi,pkWide
 mov ecx,[prefixLength]
 repe cmpsw
 jne .bad
 inc ebx
 jmp .wrapperLoop
.good:
 mov eax,1
 ret
.bad:
 mov [pkManifest],0
 xor eax,eax
 ret
endp

; Look up a normalized UTF-8 path in pkZipNames in O(log N) + O(1) index recovery.
proc PkFindEntry uses ebx esi,nameA
 invoke MultiByteToWideChar,65001,8,[nameA],-1,pkWide,512
 test eax,eax
 jz .bad
 stdcall PkNameIndex,pkZipNames,[pkZipCount],pkWide,0
 test eax,eax
 jz .bad
 mov ebx,[eax-4]
 imul esi,ebx,PZ_REC_STRIDE
 add esi,pkZipRecords
 cmp dword [esi+PZ_REC_DIR],0
 jne .bad
 mov eax,ebx
 ret
.bad:
 or eax,-1
 ret
endp

; Read one indexed archive entry directly in memory using native ZIP/Inflate.
; No external tar.exe process, no disk writes, immune to glob characters like [...].
; Returns HeapAlloc UTF-8 NUL-terminated text or 0; caller owns it.
proc PkCaptureEntry uses ebx esi edi,index
 locals
  text   dd ?
  limit  dd ?
  result dd ?
 endl
 mov [text],0
 mov [result],0
 mov eax,[index]
 cmp eax,[pkZipCount]
 jae .done
 imul ebx,eax,PZ_REC_STRIDE
 add ebx,pkZipRecords
 cmp dword [ebx+PZ_REC_DIR],0
 jne .done
 cmp dword [ebx+PZ_REC_SIZE+4],0
 jne .done
 mov eax,[ebx+PZ_REC_SIZE]
 test eax,eax
 jz .done
 cmp eax,PK_MANIFEST_MAX
 ja .done
 mov [limit],eax
 inc eax
 invoke GetProcessHeap
 mov edx,[limit]
 inc edx
 invoke HeapAlloc,eax,8,edx
 test eax,eax
 jz .done
 mov [text],eax
 stdcall PzExtractEntry,[index],0,[text],[limit]
 test eax,eax
 jz .done
 mov eax,[limit]
 mov [pkCaptureSize],eax
 mov esi,[text]
 mov byte [esi+eax],0
 ; Embedded NUL would otherwise hide manifest or INI suffixes from parsing.
 invoke lstrlenA,esi
 cmp eax,[limit]
 jne .done
 mov [result],esi
 mov [text],0
.done:
 stdcall FreeMem,[text]
 mov eax,[result]
 ret
endp

proc PackInspect uses ebx esi edi,archivePathW
 local lock:DWORD,result:DWORD
 mov [packInspectReady],0
 mov [packInspectFormat],0
 mov [packInspectLoaderKind],0
 mov [packInspectFiles],0
 mov [packInspectBytes],0
 mov byte [packInspectName],0
 mov byte [packInspectBase],0
 mov byte [packInspectLoader],0
 mov byte [packInspectHash],0
 mov [pkContext],0
 mov [pkText],0
 mov [lock],-1
 mov [result],0
 stdcall SetStatusA,pkMsgInspect
 invoke GetFullPathNameW,[archivePathW],1024,pkArchive,0
 test eax,eax
 jz .badArchive
 cmp eax,1024
 jae .badArchive
 invoke CreateFileW,pkArchive,GENERIC_READ,FILE_SHARE_READ,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0
 cmp eax,-1
 je .badArchive
 mov [lock],eax
 stdcall PkReadZip,pkArchive
 test eax,eax
 jz .badArchive
 stdcall Sha1File,pkArchive,pkInspectHashPending
 test eax,eax
 jz .badArchive
 stdcall PkCaptureEntry,[pkManifestIndex]
 test eax,eax
 jz .badManifest
 mov [pkText],eax
 stdcall PkParseManifestText
 test eax,eax
 jz .badManifest
 cmp [engineCancel],0
 jne .done
 cmp [modCancel],0
 jne .done
 invoke lstrcpyA,packInspectName,packInstalledName
 invoke lstrcpyA,packInspectBase,pkBase
 invoke lstrcpyA,packInspectLoader,pkLoader
 invoke lstrcpyA,packInspectHash,pkInspectHashPending
 invoke lstrcpyW,pkInspectArchiveW,pkArchive
 mov eax,[pkFormat]
 mov [packInspectFormat],eax
 mov eax,[pkLoaderKind]
 mov [packInspectLoaderKind],eax
 mov eax,[pkFileCount]
 add eax,[pkEmbeddedCount]
 mov [packInspectFiles],eax
 mov eax,[pkZipTotal]
 cmp [pkZipTotalHi],0
 je .bytesOk
 or eax,-1
.bytesOk:
 mov [packInspectBytes],eax
 mov [packInspectReady],1
 mov [result],1
 jmp .done
.badArchive:
 stdcall SetStatusA,pkMsgArchive
 jmp .done
.badManifest:
 stdcall SetStatusA,pkMsgManifest
.done:
 stdcall PkCloseManifest
 cmp [lock],-1
 je .return
 invoke CloseHandle,[lock]
.return:
 cmp [engineCancel],0
 jne .cancelled
 cmp [modCancel],0
 je .result
.cancelled:
 mov [packInspectReady],0
 mov [result],0
 stdcall SetStatusA,pkMsgCancel
.result:
 mov eax,[result]
 ret
endp

; Derive a fallback pack name from the archive basename (stripped of extension).
proc PkFallbackArchiveName uses ebx esi edi
 invoke lstrcpyA,packInstalledName,pkMmcDefaultName
 mov esi,pkArchive
 mov edi,esi
.findSlash:
 lodsw
 test ax,ax
 jz .found
 cmp ax,92
 je .mark
 cmp ax,'/'
 jne .findSlash
.mark:
 mov edi,esi
 jmp .findSlash
.found:
 invoke WideCharToMultiByte,65001,0,edi,-1,pkValue,256,0,0
 test eax,eax
 jz .done
 ; Strip trailing .zip / .mrpack extension if present.
 invoke lstrlenA,pkValue
 mov ecx,eax
 lea esi,[pkValue+ecx]
.findDot:
 cmp esi,pkValue
 jbe .copy
 dec esi
 cmp byte [esi],'.'
 jne .findDot
 cmp esi,pkValue
 je .copy
 mov byte [esi],0
.copy:
 cmp byte [pkValue],0
 je .done
 invoke lstrcpyA,packInstalledName,pkValue
.done:
 stdcall PkQuoteInstalledName
 ret
endp

; JSON-quote packInstalledName into pkNameRaw for the .offset-pack.json marker.
proc PkQuoteInstalledName uses esi edi
 mov esi,packInstalledName
 mov edi,pkNameRaw
 mov al,'"'
 stosb
.quote:
 lodsb
 test al,al
 jz .close
 cmp al,32
 jb .space
 cmp al,'"'
 je .escape
 cmp al,92
 jne .copy
.escape:
 mov byte [edi],92
 inc edi
.copy:
 stosb
 jmp .quote
.space:
 mov al,' '
 stosb
 jmp .quote
.close:
 mov al,'"'
 stosb
 mov byte [edi],0
 mov eax,1
 ret
endp

; Prism and MultiMC export the same versioned component-list structure.
; Matches Prism PackProfile: skips disabled, runtime, intermediary, and volatile
; components; falls back to cachedVersion; supports optional instance.cfg.
proc PkReadMmc uses ebx esi edi,root
 locals
  list dd ?
  count dd ?
  index dd ?
  item dd ?
  cfg dd ?
  result dd ?
 endl
 mov [cfg],0
 mov [result],0
 mov byte [pkBase],0
 mov byte [pkLoader],0
 mov [pkLoaderKind],0
 mov [pkFileCount],0
 mov [pkEmbeddedCount],0
 stdcall JsonGet,[pkContext],[root],pkKeyFormat
 stdcall JsonInt,[pkContext],eax
 cmp eax,1
 jne .done
 stdcall JsonGet,[pkContext],[root],pkKeyComponents
 test eax,eax
 jz .done
 mov [list],eax
 stdcall JsonCount,[pkContext],eax
 test eax,eax
 jz .done
 cmp eax,64
 ja .done
 mov [count],eax
 mov [index],0
.component:
 mov eax,[index]
 cmp eax,[count]
 jae .componentsDone
 stdcall JsonAt,[pkContext],[list],eax
 mov [item],eax
 ; Skip disabled components (Prism allows disabled entries in mmc-pack.json).
 stdcall JsonGet,[pkContext],eax,pkKeyDisabled
 test eax,eax
 jz .uid
 stdcall JsonBool,[pkContext],eax
 cmp eax,1
 je .next
.uid:
 mov eax,[item]
 stdcall JsonGet,[pkContext],eax,pkKeyUid
 stdcall PkString,[pkContext],eax,pkValue,4096
 test eax,eax
 jz .done
 invoke lstrcmpiA,pkValue,pkUidMinecraft
 test eax,eax
 jz .minecraft
 mov ebx,1
 invoke lstrcmpiA,pkValue,pkUidFabric
 test eax,eax
 jz .loader
 mov ebx,2
 invoke lstrcmpiA,pkValue,pkUidForge
 test eax,eax
 jz .loader
 mov ebx,3
 invoke lstrcmpiA,pkValue,pkUidNeo
 test eax,eax
 jz .loader
 mov ebx,4
 invoke lstrcmpiA,pkValue,pkUidQuilt
 test eax,eax
 jz .loader
 ; Standard runtime/intermediary components (LWJGL, Fabric Intermediary,
 ; Quilt Hashed, Java runtime) are managed by OFFSET's profile normalizer.
 invoke lstrcmpiA,pkValue,pkUidLwjgl3
 test eax,eax
 jz .next
 invoke lstrcmpiA,pkValue,pkUidLwjgl
 test eax,eax
 jz .next
 invoke lstrcmpiA,pkValue,pkUidIntermediary
 test eax,eax
 jz .next
 invoke lstrcmpiA,pkValue,pkUidQuiltHashed
 test eax,eax
 jz .next
 invoke lstrcmpiA,pkValue,pkUidJava
 test eax,eax
 jz .next
 ; Any other component marked dependencyOnly / cachedDependencyOnly / cachedVolatile
 ; is safely elided instead of aborting the modpack import.
 stdcall JsonGet,[pkContext],[item],pkKeyDependencyOnly
 stdcall JsonBool,[pkContext],eax
 cmp eax,1
 je .next
 stdcall JsonGet,[pkContext],[item],pkKeyCachedDependencyOnly
 stdcall JsonBool,[pkContext],eax
 cmp eax,1
 je .next
 stdcall JsonGet,[pkContext],[item],pkKeyCachedVolatile
 stdcall JsonBool,[pkContext],eax
 cmp eax,1
 je .next
 ; Ignore other non-essential Prism metadata components instead of failing.
 jmp .next
.minecraft:
 stdcall PkMmcVersion,[item]
 test eax,eax
 jz .done
 cmp byte [pkBase],0
 jne .next
 invoke lstrlenA,pkValue2
 cmp eax,127
 ja .done
 invoke lstrcpyA,pkBase,pkValue2
 jmp .next
.loader:
 stdcall PkMmcVersion,[item]
 test eax,eax
 jz .done
 cmp [pkLoaderKind],0
 jne .done
 invoke lstrlenA,pkValue2
 cmp eax,127
 ja .done
 mov [pkLoaderKind],ebx
 invoke lstrcpyA,pkLoader,pkValue2
.next:
 inc [index]
 jmp .component
.componentsDone:
 cmp byte [pkBase],0
 je .done
 cmp [pkLoaderKind],2
 je .stripMmcLoader
 cmp [pkLoaderKind],3
 jne .checkPatches
.stripMmcLoader:
 stdcall PkStripForgePrefix,pkBase,pkLoader
.checkPatches:
 ; Only reject patches/ or jarmods/ if they actually contain files.
 invoke lstrcpyA,pkValue,pkArchivePrefix
 stdcall ModAppend,pkValue,4096,.patches
 test eax,eax
 jz .done
 stdcall PkHasFilePrefix,pkValue
 test eax,eax
 jnz .done
 invoke lstrcpyA,pkValue,pkArchivePrefix
 stdcall ModAppend,pkValue,4096,.jarmods
 stdcall PkHasFilePrefix,pkValue
 test eax,eax
 jnz .done
 ; instance.cfg is optional (fall back to archive filename if missing).
 invoke lstrcpyA,pkValue,pkArchivePrefix
 stdcall ModAppend,pkValue,4096,pkInstanceCfg
 stdcall PkFindEntry,pkValue
 cmp eax,-1
 je .noCfg
 stdcall PkCaptureEntry,eax
 test eax,eax
 jz .noCfg
 mov [cfg],eax
 stdcall PkReadCfg,eax
 test eax,eax
 jz .noCfg
 jmp .chooseDataDir
.noCfg:
 stdcall PkFallbackArchiveName
.chooseDataDir:
 ; Prefer whichever of .minecraft/ or minecraft/ actually contains files.
 invoke lstrcpyA,pkOverrides,pkMinecraftDir
 invoke lstrcpyA,pkValue,pkArchivePrefix
 stdcall ModAppend,pkValue,4096,pkMinecraftDir
 stdcall ModAppend,pkValue,4096,.slash
 stdcall PkHasFilePrefix,pkValue
 mov ebx,eax
 invoke lstrcpyA,pkValue,pkArchivePrefix
 stdcall ModAppend,pkValue,4096,pkMinecraftAlt
 stdcall ModAppend,pkValue,4096,.slash
 stdcall PkHasFilePrefix,pkValue
 test ebx,ebx
 jnz .accepted
 test eax,eax
 jz .accepted
 invoke lstrcpyA,pkOverrides,pkMinecraftAlt
.accepted:
 mov [result],1
.done:
 stdcall FreeMem,[cfg]
 mov eax,[result]
 ret
.patches db 'patches/',0
.jarmods db 'jarmods/',0
.slash db '/',0
endp

; Prefer explicit version; fall back to cachedVersion (as Prism PackProfile does).
proc PkMmcVersion,item
 stdcall JsonGet,[pkContext],[item],pkKeyVersion
 stdcall PkString,[pkContext],eax,pkValue2,2048
 test eax,eax
 jnz .validate
 stdcall JsonGet,[pkContext],[item],pkKeyCachedVersion
 stdcall PkString,[pkContext],eax,pkValue2,2048
 test eax,eax
 jz .done
.validate:
 stdcall LoaderSafeId,pkValue2
.done:
 ret
endp

; True when any indexed entry starts with prefixA (case-insensitive).
proc PkHasPrefix uses ebx esi edi,prefixA
 local prefix[512]:WORD,length:DWORD
 invoke MultiByteToWideChar,65001,8,[prefixA],-1,addr prefix,512
 test eax,eax
 jz .no
 dec eax
 mov [length],eax
 xor ebx,ebx
.loop:
 cmp ebx,[pkZipCount]
 jae .no
 imul esi,ebx,PZ_REC_STRIDE
 add esi,pkZipRecords
 stdcall PkWidePrefixI,dword [esi+PZ_REC_NAME],addr prefix,[length]
 test eax,eax
 jnz .yes
 inc ebx
 jmp .loop
.yes:
 mov eax,1
 ret
.no:
 xor eax,eax
 ret
endp

; True when any indexed FILE (non-directory) entry starts with prefixA.
proc PkHasFilePrefix uses ebx esi edi,prefixA
 local prefix[512]:WORD,length:DWORD
 invoke MultiByteToWideChar,65001,8,[prefixA],-1,addr prefix,512
 test eax,eax
 jz .no
 dec eax
 mov [length],eax
 xor ebx,ebx
.loop:
 cmp ebx,[pkZipCount]
 jae .no
 imul esi,ebx,PZ_REC_STRIDE
 add esi,pkZipRecords
 cmp dword [esi+PZ_REC_DIR],0
 jne .next
 stdcall PkWidePrefixI,dword [esi+PZ_REC_NAME],addr prefix,[length]
 test eax,eax
 jnz .yes
.next:
 inc ebx
 jmp .loop
.yes:
 mov eax,1
 ret
.no:
 xor eax,eax
 ret
endp

; Validate every indexed data payload before downloading any game files.
; Launcher-owned files (versions/, libraries/, assets/, launcher_profiles.json)
; inside overrides/.minecraft are safely skipped during copy (as Prism does)
; rather than aborting the entire modpack import.
proc PkValidatePayload uses ebx esi edi,prefixA
 local prefix[512]:WORD,length:DWORD,index:DWORD,count:DWORD
 mov eax,[prefixA]
 cmp byte [eax],0
 je .emptyOk
 invoke lstrcpyA,pkValue,pkArchivePrefix
 stdcall ModAppend,pkValue,4096,[prefixA]
 test eax,eax
 jz .bad
 invoke MultiByteToWideChar,65001,8,pkValue,-1,addr prefix,512
 test eax,eax
 jz .bad
 dec eax
 mov [length],eax
 mov [index],0
 mov [count],0
.loop:
 mov eax,[index]
 cmp eax,[pkZipCount]
 jae .good
 imul ebx,eax,PZ_REC_STRIDE
 add ebx,pkZipRecords
 cmp dword [ebx+PZ_REC_DIR],0
 jne .next
 stdcall PkWidePrefixI,dword [ebx+PZ_REC_NAME],addr prefix,[length]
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
 jnz .next
 inc [count]
.next:
 inc [index]
 jmp .loop
.good:
 mov eax,[count]
 add [pkEmbeddedCount],eax
.emptyOk:
 mov eax,1
 ret
.bad:
 xor eax,eax
 ret
endp

; instance.cfg is read as data only. Launch hooks (PreLaunchCommand, etc.) are
; safely ignored and never copied into OFFSET settings. Handles overlong lines
; (such as Prism multi-line notes=), INI sections, and quoted Qt strings.
proc PkReadCfg uses ebx esi edi,text
 locals
  line rb 2048
  key rb 128
  value rb 2048
  haveName dd ?
  inGeneral dd ?
 endl
 mov [haveName],0
 mov [inGeneral],1
 invoke lstrcpyA,packInstalledName,pkMmcDefaultName
 mov esi,[text]
 cmp word [esi],0BBEFh
 jne .line
 cmp byte [esi+2],0BFh
 jne .line
 add esi,3
.line:
 cmp byte [esi],0
 je .done
 lea edi,[line]
 xor ebx,ebx
.read:
 lodsb
 test al,al
 jz .last
 cmp al,10
 je .parse
 cmp al,13
 je .read
 cmp ebx,2046
 jae .drainLine
 stosb
 inc ebx
 jmp .read
.drainLine:
 ; Overlong line (e.g. notes=...): skip remainder safely instead of failing.
 lodsb
 test al,al
 jz .drainEnd
 cmp al,10
 jne .drainLine
 jmp .line
.drainEnd:
 dec esi
 jmp .line
.last:
 dec esi
.parse:
 mov byte [edi],0
 push esi
 lea esi,[line]
 ; Check INI section header [Section].
 cmp byte [esi],'['
 jne .parseKey
 invoke lstrcmpiA,esi,pkCfgGeneral
 test eax,eax
 setz al
 movzx eax,al
 mov [inGeneral],eax
 jmp .skip
.parseKey:
 cmp [inGeneral],0
 je .skip
 lea edi,[key]
 xor ebx,ebx
.key:
 lodsb
 test al,al
 jz .skip
 cmp al,'='
 je .value
 cmp ebx,126
 jae .skip
 stosb
 inc ebx
 jmp .key
.value:
 mov byte [edi],0
 lea edi,[value]
 invoke lstrcpyA,edi,esi
 lea ebx,[key]
 invoke lstrcmpA,ebx,pkCfgName
 test eax,eax
 jnz .skip
 cmp [haveName],0
 jne .skip
 ; Strip surrounding Qt INI double quotes if present.
 invoke lstrlenA,edi
 cmp eax,2
 jb .checkNameLen
 cmp byte [edi],'"'
 jne .checkNameLen
 cmp byte [edi+eax-1],'"'
 jne .checkNameLen
 mov byte [edi+eax-1],0
 inc edi
.checkNameLen:
 invoke lstrlenA,edi
 test eax,eax
 jz .skip
 cmp eax,255
 jbe .validName
 mov byte [edi+255],0
.validName:
 invoke MultiByteToWideChar,65001,8,edi,-1,pkWide,512
 test eax,eax
 jz .skip
 invoke lstrcpyA,packInstalledName,edi
 mov [haveName],1
.skip:
 pop esi
 jmp .line
.done:
 stdcall PkQuoteInstalledName
 ret
endp
