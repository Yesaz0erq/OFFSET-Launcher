; HMCL/PCL local MCBBS archives. Embedded addons are verified before install.
section '.bbsd' data readable writeable
pkKeyAddons db 'addons',0
pkKeyType db 'type',0
pkAddon db 'addon',0
pkCurse db 'curse',0
pkAddonHash db 'hash',0
pkBbsGame db 'game',0
pkBbsFabric db 'fabric',0
pkBbsQuilt db 'quilt',0
pkBbsIds dd pkBbsGame,pkBbsFabric,pkKeyLoaderForge,pkKeyLoaderNeo,pkBbsQuilt
pkAddonHashes rd PK_ZMAX

section '.bbsc' code readable executable
 nop
proc PkReadMcbbs uses ebx esi edi,root
 local list:DWORD,count:DWORD,item:DWORD
 stdcall JsonGet,[pkContext],[root],pkKeyManifestType
 stdcall PkString,[pkContext],eax,pkValue,4096
 test eax,eax
 jz .bad
 invoke lstrcmpA,pkValue,pkModpack
 test eax,eax
 jnz .bad
 stdcall JsonGet,[pkContext],[root],pkKeyManifestVersion
 stdcall JsonInt,[pkContext],eax
 dec eax
 cmp eax,1
 ja .bad
 stdcall JsonGet,[pkContext],[root],peKeyLibraries
 stdcall JsonCount,[pkContext],eax
 test eax,eax
 jnz .bad
 invoke lstrcpyA,pkOverrides,pkDefaultOverrides
 mov byte [pkBase],0
 mov byte [pkLoader],0
 mov [pkLoaderKind],0
 mov [pkFileCount],0
 mov edi,pkAddonHashes
 mov ecx,[pkZipCount]
 xor eax,eax
 rep stosd
 stdcall JsonGet,[pkContext],[root],pkKeyAddons
 mov [list],eax
 stdcall JsonCount,[pkContext],eax
 cmp eax,32
 ja .bad
 mov [count],eax
 xor esi,esi
.component:
 cmp esi,[count]
 jae .files
 stdcall JsonAt,[pkContext],[list],esi
 mov [item],eax
 stdcall JsonGet,[pkContext],eax,pkKeyId
 stdcall PkString,[pkContext],eax,pkValue,4096
 test eax,eax
 jz .bad
 xor ebx,ebx
.id:
 invoke lstrcmpiA,pkValue,dword [pkBbsIds+ebx*4]
 test eax,eax
 jz .version
 inc ebx
 cmp ebx,5
 jb .id
 ; Ignore informational/optional addons (e.g. optifine, fabric-api) instead of failing.
 jmp .nextComp
.version:
 mov edi,pkBase
 test ebx,ebx
 jz .read
 mov edi,pkLoader
 cmp [pkLoaderKind],0
 jne .bad
 mov [pkLoaderKind],ebx
.read:
 cmp byte [edi],0
 jne .bad
 stdcall JsonGet,[pkContext],[item],pkKeyVersion
 stdcall PkString,[pkContext],eax,edi,128
 test eax,eax
 jz .bad
 stdcall LoaderSafeId,edi
 test eax,eax
 jz .bad
.nextComp:
 inc esi
 jmp .component
.files:
 cmp byte [pkBase],0
 je .bad
 ; Strip redundant "<mcVersion>-" prefix from Forge/NeoForge version if present.
 cmp [pkLoaderKind],2
 je .stripLoader
 cmp [pkLoaderKind],3
 jne .readFiles
.stripLoader:
 stdcall PkStripForgePrefix,pkBase,pkLoader
.readFiles:
 stdcall JsonGet,[pkContext],[root],pkKeyFiles
 test eax,eax
 jz .good
 mov [list],eax
 stdcall PIsArray,[pkContext],eax
 test eax,eax
 jz .bad
 stdcall JsonCount,[pkContext],[list]
 cmp eax,PK_ZMAX+PK_FMAX
 ja .bad
 mov [count],eax
 stdcall JsonAt,[pkContext],[list],0
 mov [item],eax
.file:
 cmp [count],0
 je .good
 stdcall JsonGet,[pkContext],[item],pkKeyType
 stdcall PkString,[pkContext],eax,pkValue,4096
 test eax,eax
 jz .bad
 invoke lstrcmpiA,pkValue,pkCurse
 test eax,eax
 jnz .embedded
 ; Respect optional required=false on CurseForge entries inside MCBBS manifests.
 stdcall JsonGet,[pkContext],[item],pkKeyRequired
 test eax,eax
 jz .addCurse
 stdcall JsonBool,[pkContext],eax
 test eax,eax
 jz .next
.addCurse:
 cmp [pkFileCount],PK_FMAX
 jae .bad
 stdcall PkAddCfFile,[item]
 test eax,eax
 jz .bad
 jmp .next
.embedded:
 invoke lstrcmpiA,pkValue,pkAddon
 test eax,eax
 jnz .next
 stdcall JsonGet,[pkContext],[item],pkKeyPath
 stdcall PkString,[pkContext],eax,pkValue,512
 test eax,eax
 jz .bad
 stdcall PkNormalizeRelPath,pkValue,pkValue2,512
 test eax,eax
 jz .bad
 stdcall PkSafePath,pkValue2,0
 test eax,eax
 jz .bad
 stdcall PkIsOwnedPath,pkValue2
 test eax,eax
 jnz .next
 invoke lstrcpyA,pkValue,pkArchivePrefix
 stdcall ModAppend,pkValue,4096,peOverridePrefix
 stdcall ModAppend,pkValue,4096,pkValue2
 stdcall PkFindEntry,pkValue
 cmp eax,-1
 je .bad
 mov ebx,eax
 cmp dword [pkAddonHashes+ebx*4],0
 jne .next
 stdcall JsonGet,[pkContext],[item],pkAddonHash
 test eax,eax
 jz .next
 mov [pkAddonHashes+ebx*4],eax
 stdcall PkString,[pkContext],eax,pkValue,41
 test eax,eax
 jz .clearHash
 stdcall ModIsSha1,pkValue
 test eax,eax
 jz .bad
 jmp .next
.clearHash:
 mov dword [pkAddonHashes+ebx*4],0
.next:
 stdcall JsonNext,[pkContext],[item]
 mov [item],eax
 dec [count]
 jmp .file
.good:
 mov eax,1
 ret
.bad:
 xor eax,eax
 ret
endp

proc PkVerifyAddons uses ebx esi
 xor ebx,ebx
.loop:
 cmp ebx,[pkZipCount]
 jae .good
 cmp [engineCancel],0
 jne .bad
 cmp [modCancel],0
 jne .bad
 mov eax,[pkAddonHashes+ebx*4]
 test eax,eax
 jz .next
 stdcall PkString,[pkContext],eax,pkValue,41
 test eax,eax
 jz .bad
 ; Stream-verify SHA-1 directly from the ZIP archive without disk duplication.
 stdcall PzVerifyEntrySha1,ebx,pkValue
 test eax,eax
 jz .bad
.next:
 inc ebx
 jmp .loop
.good:
 mov eax,1
 ret
.bad:
 xor eax,eax
 ret
endp
