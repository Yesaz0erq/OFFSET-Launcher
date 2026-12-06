; OFFSET Launcher - original Win32/x86 assembly Yggdrasil / authlib-injector client.
; Supports ALI (X-Authlib-Injector-API-Location) auto-discovery, metadata prefetching,
; multi-character profiles, DPAPI-protected session persistence (passwords are NEVER
; stored on disk), automatic SHA-256-verified authlib-injector.jar caching, and
; third-party skin preview loading.

YGG_MAX_PROFILES = 16
YGG_PROF_NAME    = 0
YGG_PROF_UUID    = 64
YGG_PROF_STRIDE  = 128
YGG_META_MAX     = 48000
YGG_JSON_MAX     = 262144
YGG_CACHE_MAGIC  = 3159474Fh ; 'OGY1'

section '.yggd' data readable writeable
yggReady          dd 0
yggHasSession     dd 0
yggCacheOkay      dd 0
yggProfileCount   dd 0
yggSelectedIndex  dd 0
yggHttpCode       dd 0
yggResult         dd 0
yggInjectorReady  dd 0
yggCacheSerial    dd 0
yggSwitchTarget   dd -1

yggAgentW         du 'OFFSET/1.1.0',0
yggGetW           du 'GET',0
yggPostW          du 'POST',0
yggJsonHeaderW    du 'Content-Type: application/json; charset=utf-8',13,10,'Accept: application/json',13,10,0
yggAcceptHeaderW  du 'Accept: application/json',13,10,0
yggAliHeaderW     du 'X-Authlib-Injector-API-Location',0
yggLocalhostW     du 'localhost',0
yggLoopbackW      du '127.0.0.1',0
yggCacheSuffixW   du '\offset.yggdrasil',0
yggCacheFmtW      du '.part-%08X-%08X-%08X',0
yggInjDirRelW     du '\libraries\moe\yushi\authlib-injector',0
yggInjFileRelW    du '\libraries\moe\yushi\authlib-injector\authlib-injector.jar',0
yggInjDlSuffixW   du '.dl',0
yggInjRelSlashA   db 'libraries/moe/yushi/authlib-injector/authlib-injector.jar',0
yggPresetLittleA  db 'https://littleskin.cn/api/yggdrasil',0
yggPresetLittleW  du 'https://littleskin.cn/api/yggdrasil',0
yggLittleHomeW    du 'https://littleskin.cn',0
yggAliUriPrefixA  db 'authlib-injector:yggdrasil-server:',0
yggHttpsPrefixA   db 'https://',0
yggHttpPrefixA    db 'http://',0
yggSlashStrA      db '/',0
yggAuthPathA      db '/authserver/authenticate',0
yggRefreshPathA   db '/authserver/refresh',0
yggValidatePathA  db '/authserver/validate',0
yggInvalidatePathA db '/authserver/invalidate',0
yggProfilePathA   db '/sessionserver/session/minecraft/profile/',0
yggInjUrl1A       db 'https://authlib-injector.yushi.moe/artifact/latest.json',0
yggInjUrl2A       db 'https://bmclapi2.bangbang93.com/mirrors/authlib-injector/artifact/latest.json',0
yggInjMirrors     dd yggInjUrl1A,yggInjUrl2A

yggB64Table       db 'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/'
yggHexLower       db '0123456789abcdef'
yggCacheEntropy   db 'OFFSET-YGG-V1',0
yggCacheEntropyBlob dd 13,yggCacheEntropy

; JSON field keys
yggKMeta          db 'meta',0
yggKServerName    db 'serverName',0
yggKLinks         db 'links',0
yggKHomepage      db 'homepage',0
yggKRegister      db 'register',0
yggKAccessToken   db 'accessToken',0
yggKClientToken   db 'clientToken',0
yggKSelectedProf  db 'selectedProfile',0
yggKAvailProfs    db 'availableProfiles',0
yggKId            db 'id',0
yggKName          db 'name',0
yggKErrMsg        db 'errorMessage',0
yggKDownloadUrl   db 'download_url',0
yggKChecksums     db 'checksums',0
yggKSha256        db 'sha256',0
yggKProperties    db 'properties',0
yggKValue         db 'value',0
yggKTextures      db 'textures',0
yggKSkin          db 'SKIN',0
yggKUrl           db 'url',0
yggKMetadata      db 'metadata',0
yggKModel         db 'model',0
yggKSlim          db 'slim',0

; JSON request templates
yggAuthPre1       db '{"agent":{"name":"Minecraft","version":1},"username":"',0
yggAuthPre2       db '","password":"',0
yggAuthPre3       db '","clientToken":"',0
yggAuthPre4       db '","requestUser":false}',0
yggRefPre1        db '{"accessToken":"',0
yggRefPre2        db '","clientToken":"',0
yggRefPre3        db '","requestUser":false}',0
yggRefProf1       db '","selectedProfile":{"id":"',0
yggRefProf2       db '","name":"',0
yggRefProf3       db '"},"requestUser":false}',0
yggValClose       db '"}',0

; Status messages (translated via strings.json / LangTrA)
yggMsgDiscover    db 'Connecting to third-party skin server...',0
yggMsgAuth        db 'Signing in to third-party skin server...',0
yggMsgSwitch      db 'Switching character profile...',0
yggMsgRestore     db 'Restoring third-party skin server session...',0
yggMsgBadUrl      db 'Enter a valid HTTPS skin server URL (for example https://littleskin.cn/api/yggdrasil).',0
yggMsgNeedCreds   db 'Enter your skin site email/username and password.',0
yggMsgServerFail  db 'Could not reach the skin server or read valid Yggdrasil metadata.',0
yggMsgBadCreds    db 'Skin server rejected sign-in. Check your email/username and password.',0
yggMsgNoProfile   db 'This skin site account has no character profiles. Create a character on the site first.',0
yggMsgNetwork     db 'Third-party skin server request failed. Check your connection and retry.',0
yggMsgFormat      db 'Skin server returned an invalid or oversized response.',0
yggMsgExpired     db 'Third-party skin session expired. Sign in again on the Account page.',0
yggMsgNeedLogin   db 'Sign in to your third-party skin site on the Account page before launching.',0
yggMsgLogout      db 'Signed out of third-party skin site. Session cleared.',0
yggMsgSwitchFail  db 'Could not switch character directly. Enter your password and click Switch again.',0
yggMsgFetchInj    db 'Downloading authlib-injector component...',0
yggMsgInjFail     db 'Could not download or verify authlib-injector.jar. Check your network and retry.',0
yggMsgCancel      db 'Third-party sign-in cancelled.',0
yggMsgSignedPre   db 'Signed in (Yggdrasil): ',0
yggMsgSwitchedPre db 'Switched character: ',0
yggMsgSkinFail    db 'Could not load skin from third-party skin server.',0

; Trailing uninitialized buffers (virtual size only in PE)
align 4
yggServerInput    rb 512
yggApiRoot        rb 512
yggServerName     rb 128
yggHomepageUrl    rb 512
yggProfileName    rb 64
yggProfileUuid    rb 64
yggClientToken    rb 128
yggAccessToken    rb 4096
yggProfiles       rb YGG_MAX_PROFILES * YGG_PROF_STRIDE
yggPrefetchedB64  rb 65536
yggInjectorPathW  rw 1024
yggCachePathW     rw 1024
yggCacheTempW     rw 1100
yggDisplayA       rb 256
; Transient secret & scratch workspace (wiped via YggWipeSecrets)
yggSecretsStart:
yggLoginUser      rb 256
yggLoginPass      rb 256
yggBodyA          rb 16384
yggEsc1           rb 4096
yggEsc2           rb 4096
yggEsc3           rb 1024
yggErrorMsg       rb 256
yggCachePlain     rb 8192
yggTexB64         rb 8192
yggTexJson        rb 8192
yggSecretsEnd:

section '.yggc' code readable executable
 nop

proc YggCancelled
 if defined authCancel
 cmp [authCancel],0
 jne .yes
 end if
 if defined engineCancel
 cmp [engineCancel],0
 jne .yes
 end if
 xor eax,eax
 ret
.yes:
 mov eax,1
 ret
endp

proc YggWipeSecrets uses edi ecx eax
 xor eax,eax
 mov edi,yggSecretsStart
 mov ecx,yggSecretsEnd-yggSecretsStart
 rep stosb
 ret
endp

proc YggClearSession uses edi ecx eax
 mov [yggReady],0
 mov [yggHasSession],0
 mov [yggProfileCount],0
 mov [yggSelectedIndex],0
 xor eax,eax
 mov edi,yggApiRoot
 mov ecx,512
 rep stosb
 mov edi,yggServerName
 mov ecx,128
 rep stosb
 mov edi,yggHomepageUrl
 mov ecx,512
 rep stosb
 mov edi,yggProfileName
 mov ecx,64
 rep stosb
 mov edi,yggProfileUuid
 mov ecx,64
 rep stosb
 mov edi,yggClientToken
 mov ecx,128
 rep stosb
 mov edi,yggAccessToken
 mov ecx,4096
 rep stosb
 mov edi,yggProfiles
 mov ecx,YGG_MAX_PROFILES*YGG_PROF_STRIDE
 rep stosb
 mov edi,yggPrefetchedB64
 mov ecx,65536
 rep stosb
 ret
endp

proc YggFreeText uses edi ecx eax,ptrBuf
 cmp [ptrBuf],0
 je .done
 invoke lstrlenA,[ptrBuf]
 mov ecx,eax
 mov edi,[ptrBuf]
 xor eax,eax
 rep stosb
 stdcall FreeMem,[ptrBuf]
.done:
 ret
endp

; Case-insensitive ASCII prefix match. Returns pointer right after prefix or 0.
proc YggPrefixI uses esi edi,strA,prefixA
 mov esi,[strA]
 mov edi,[prefixA]
.loop:
 mov al,[edi]
 test al,al
 jz .match
 mov dl,[esi]
 cmp al,'A'
 jb .lowD
 cmp al,'Z'
 ja .lowD
 add al,32
.lowD:
 cmp dl,'A'
 jb .cmp
 cmp dl,'Z'
 ja .cmp
 add dl,32
.cmp:
 cmp al,dl
 jne .no
 inc esi
 inc edi
 jmp .loop
.match:
 mov eax,esi
 ret
.no:
 xor eax,eax
 ret
endp

; Standard RFC 4648 Base64 encode. Returns 1 on success, 0 on capacity overflow.
proc YggBase64Encode uses ebx esi edi,src,srcLen,dst,dstCap
 locals
  rem dd ?
  outLen dd ?
 endl
 mov eax,[srcLen]
 add eax,2
 xor edx,edx
 mov ecx,3
 div ecx
 shl eax,2
 inc eax
 cmp eax,[dstCap]
 ja .bad
 mov esi,[src]
 mov edi,[dst]
 mov eax,[srcLen]
 mov [rem],eax
.loop:
 cmp [rem],3
 jb .tail
 movzx eax,byte [esi]
 shl eax,16
 movzx edx,byte [esi+1]
 shl edx,8
 or eax,edx
 movzx edx,byte [esi+2]
 or eax,edx
 mov ecx,eax
 shr ecx,18
 and ecx,3Fh
 mov bl,[yggB64Table+ecx]
 mov [edi],bl
 mov ecx,eax
 shr ecx,12
 and ecx,3Fh
 mov bl,[yggB64Table+ecx]
 mov [edi+1],bl
 mov ecx,eax
 shr ecx,6
 and ecx,3Fh
 mov bl,[yggB64Table+ecx]
 mov [edi+2],bl
 and eax,3Fh
 mov bl,[yggB64Table+eax]
 mov [edi+3],bl
 add esi,3
 add edi,4
 sub [rem],3
 jmp .loop
.tail:
 cmp [rem],0
 je .finish
 cmp [rem],1
 je .one
 ; 2 bytes remaining -> 3 chars + '='
 movzx eax,byte [esi]
 shl eax,16
 movzx edx,byte [esi+1]
 shl edx,8
 or eax,edx
 mov ecx,eax
 shr ecx,18
 and ecx,3Fh
 mov bl,[yggB64Table+ecx]
 mov [edi],bl
 mov ecx,eax
 shr ecx,12
 and ecx,3Fh
 mov bl,[yggB64Table+ecx]
 mov [edi+1],bl
 mov ecx,eax
 shr ecx,6
 and ecx,3Fh
 mov bl,[yggB64Table+ecx]
 mov [edi+2],bl
 mov byte [edi+3],'='
 add edi,4
 jmp .finish
.one:
 ; 1 byte remaining -> 2 chars + '=='
 movzx eax,byte [esi]
 shl eax,16
 mov ecx,eax
 shr ecx,18
 and ecx,3Fh
 mov bl,[yggB64Table+ecx]
 mov [edi],bl
 mov ecx,eax
 shr ecx,12
 and ecx,3Fh
 mov bl,[yggB64Table+ecx]
 mov [edi+1],bl
 mov byte [edi+2],'='
 mov byte [edi+3],'='
 add edi,4
.finish:
 mov byte [edi],0
 mov eax,1
 ret
.bad:
 cmp [dstCap],0
 je .retBad
 mov edi,[dst]
 mov byte [edi],0
.retBad:
 xor eax,eax
 ret
endp

; Map one Base64 char (in AL) to 0..63, or -1 on invalid.
proc YggB64Val,chVal
 mov eax,[chVal]
 cmp eax,'A'
 jb .checkDigit
 cmp eax,'Z'
 ja .checkLower
 sub eax,'A'
 ret
.checkLower:
 cmp eax,'a'
 jb .checkSpecial
 cmp eax,'z'
 ja .bad
 sub eax,'a'-26
 ret
.checkDigit:
 cmp eax,'0'
 jb .checkSpecial
 cmp eax,'9'
 ja .bad
 sub eax,'0'-52
 ret
.checkSpecial:
 cmp eax,'+'
 je .v62
 cmp eax,'-'
 je .v62
 cmp eax,'/'
 je .v63
 cmp eax,'_'
 je .v63
.bad:
 mov eax,-1
 ret
.v62:
 mov eax,62
 ret
.v63:
 mov eax,63
 ret
endp

; Standard/URL-safe Base64 decode into dst (NUL-terminated). Returns byte count or -1.
proc YggBase64Decode uses ebx esi edi,src,dst,dstCap
 locals
  accum dd ?
  bits dd ?
  written dd ?
  limit dd ?
 endl
 cmp [dstCap],1
 jb .bad
 mov eax,[dstCap]
 dec eax
 mov [limit],eax
 mov [accum],0
 mov [bits],0
 mov [written],0
 mov esi,[src]
 mov edi,[dst]
.next:
 movzx eax,byte [esi]
 test eax,eax
 jz .done
 inc esi
 cmp eax,'='
 je .done
 cmp eax,' '
 je .next
 cmp eax,9
 je .next
 cmp eax,10
 je .next
 cmp eax,13
 je .next
 stdcall YggB64Val,eax
 cmp eax,-1
 je .bad
 mov edx,[accum]
 shl edx,6
 or edx,eax
 mov [accum],edx
 add [bits],6
 cmp [bits],8
 jb .next
 sub [bits],8
 mov ecx,[bits]
 mov eax,[accum]
 shr eax,cl
 mov edx,[written]
 cmp edx,[limit]
 jae .bad
 mov byte [edi+edx],al
 inc [written]
 jmp .next
.done:
 mov edx,[written]
 mov byte [edi+edx],0
 mov eax,edx
 ret
.bad:
 cmp [dstCap],0
 je .retBad
 mov edi,[dst]
 mov byte [edi],0
.retBad:
 mov eax,-1
 ret
endp

; Convert single hex nibble in AL -> 0..15 or -1.
proc YggHexNibble,chVal
 mov eax,[chVal]
 cmp eax,'0'
 jb .bad
 cmp eax,'9'
 jbe .digit
 or eax,32
 cmp eax,'a'
 jb .bad
 cmp eax,'f'
 ja .bad
 sub eax,'a'-10
 ret
.digit:
 sub eax,'0'
 ret
.bad:
 mov eax,-1
 ret
endp

; Validate a URL via WinHttpCrackUrl: HTTPS allowed everywhere, HTTP ONLY on localhost/127.0.0.1.
proc YggValidateUrl uses ebx esi edi,urlA
 locals
  urlW rw 512
  uc rb 60
  hostW rw 256
 endl
 invoke lstrlenA,[urlA]
 cmp eax,8
 jb .bad
 cmp eax,480
 ja .bad
 mov esi,[urlA]
.scan:
 lodsb
 test al,al
 jz .crack
 cmp al,33
 jb .bad
 cmp al,126
 ja .bad
 cmp al,'#'
 je .bad
 jmp .scan
.crack:
 invoke MultiByteToWideChar,65001,8,[urlA],-1,addr urlW,512
 test eax,eax
 jz .bad
 lea edi,[uc]
 xor eax,eax
 mov ecx,15
 rep stosd
 mov dword [uc],60
 mov dword [uc+8],-1
 mov dword [uc+20],-1
 mov dword [uc+32],-1
 mov dword [uc+40],-1
 mov dword [uc+48],-1
 mov dword [uc+56],-1
 invoke WinHttpCrackUrl,addr urlW,0,0,addr uc
 test eax,eax
 jz .bad
 cmp dword [uc+32],0
 jne .bad
 cmp dword [uc+40],0
 jne .bad
 mov ecx,dword [uc+20]
 test ecx,ecx
 jz .bad
 cmp ecx,255
 ja .bad
 cmp dword [uc+12],2 ; HTTPS
 je .ok
 cmp dword [uc+12],1 ; HTTP -> loopback only
 jne .bad
 mov esi,dword [uc+16]
 lea edi,[hostW]
 rep movsw
 mov word [edi],0
 invoke lstrcmpiW,addr hostW,yggLocalhostW
 test eax,eax
 jz .ok
 invoke lstrcmpiW,addr hostW,yggLoopbackW
 test eax,eax
 jz .ok
 jmp .bad
.ok:
 mov eax,1
 ret
.bad:
 xor eax,eax
 ret
endp

; Normalize user-entered skin server URL:
; - trims whitespace
; - unwraps optional authlib-injector:yggdrasil-server:<percent-encoded-url>
; - defaults bare domain/path to https://
; - strips trailing '/'
; - validates HTTPS (or HTTP loopback only)
proc YggNormalizeUrl uses ebx esi edi,srcA,dstA,cap
 locals
  tmp rb 512
  decBuf rb 512
 endl
 cmp [cap],16
 jb .bad
 mov esi,[srcA]
.trimLead:
 mov al,[esi]
 cmp al,' '
 je .skipLead
 cmp al,9
 je .skipLead
 cmp al,10
 je .skipLead
 cmp al,13
 je .skipLead
 jmp .copyTrim
.skipLead:
 inc esi
 jmp .trimLead
.copyTrim:
 lea edi,[tmp]
 mov ecx,500
.cpLoop:
 lodsb
 test al,al
 jz .cpEnd
 dec ecx
 jz .bad
 stosb
 jmp .cpLoop
.cpEnd:
 mov byte [edi],0
.trimTrail:
 lea eax,[tmp]
 cmp edi,eax
 jbe .bad
 mov al,[edi-1]
 cmp al,' '
 je .popTrail
 cmp al,9
 je .popTrail
 cmp al,10
 je .popTrail
 cmp al,13
 je .popTrail
 jmp .checkAliPrefix
.popTrail:
 dec edi
 mov byte [edi],0
 jmp .trimTrail
.checkAliPrefix:
 stdcall YggPrefixI,addr tmp,yggAliUriPrefixA
 test eax,eax
 jz .checkScheme
 ; Percent-decode remainder into decBuf
 mov esi,eax
 lea edi,[decBuf]
 mov ebx,500
.decLoop:
 lodsb
 test al,al
 jz .decEnd
 cmp al,'%'
 jne .decRaw
 movzx eax,byte [esi]
 stdcall YggHexNibble,eax
 cmp eax,-1
 je .bad
 shl eax,4
 mov ecx,eax
 movzx eax,byte [esi+1]
 push ecx
 stdcall YggHexNibble,eax
 pop ecx
 cmp eax,-1
 je .bad
 or al,cl
 add esi,2
.decRaw:
 cmp ebx,1
 jbe .bad
 stosb
 dec ebx
 jmp .decLoop
.decEnd:
 mov byte [edi],0
 invoke lstrcpyA,addr tmp,addr decBuf
.checkScheme:
 stdcall YggPrefixI,addr tmp,yggHttpsPrefixA
 test eax,eax
 jnz .copyOut
 stdcall YggPrefixI,addr tmp,yggHttpPrefixA
 test eax,eax
 jnz .copyOut
 ; Prepend https://
 invoke lstrlenA,addr tmp
 add eax,9
 cmp eax,[cap]
 ja .bad
 invoke lstrcpyA,[dstA],yggHttpsPrefixA
 invoke lstrcatA,[dstA],addr tmp
 jmp .stripSlash
.copyOut:
 invoke lstrlenA,addr tmp
 inc eax
 cmp eax,[cap]
 ja .bad
 invoke lstrcpyA,[dstA],addr tmp
.stripSlash:
 invoke lstrlenA,[dstA]
 mov edi,[dstA]
 add edi,eax
.slashLoop:
 mov eax,edi
 sub eax,[dstA]
 cmp eax,9
 jbe .validate
 cmp byte [edi-1],'/'
 jne .validate
 dec edi
 mov byte [edi],0
 jmp .slashLoop
.validate:
 stdcall YggValidateUrl,[dstA]
 test eax,eax
 jz .bad
 mov eax,1
 ret
.bad:
 mov edi,[dstA]
 cmp [cap],0
 je .retBad
 mov byte [edi],0
.retBad:
 xor eax,eax
 ret
endp

; Resolve an ALI header location (absolute, root-relative, or relative) against baseUrlA.
proc YggResolveAliUrl uses ebx esi edi,baseUrlA,aliA,outA,cap
 locals
  trimmed rb 512
  joined rb 512
 endl
 mov esi,[aliA]
.lead:
 mov al,[esi]
 cmp al,' '
 je .skipLead
 cmp al,9
 je .skipLead
 cmp al,10
 je .skipLead
 cmp al,13
 je .skipLead
 jmp .copy
.skipLead:
 inc esi
 jmp .lead
.copy:
 lea edi,[trimmed]
 mov ecx,500
.cp:
 lodsb
 test al,al
 jz .endCp
 dec ecx
 jz .bad
 stosb
 jmp .cp
.endCp:
 mov byte [edi],0
.trail:
 lea eax,[trimmed]
 cmp edi,eax
 jbe .bad
 mov al,[edi-1]
 cmp al,' '
 je .popT
 cmp al,9
 je .popT
 cmp al,10
 je .popT
 cmp al,13
 je .popT
 jmp .kind
.popT:
 dec edi
 mov byte [edi],0
 jmp .trail
.kind:
 stdcall YggPrefixI,addr trimmed,yggHttpsPrefixA
 test eax,eax
 jnz .direct
 stdcall YggPrefixI,addr trimmed,yggHttpPrefixA
 test eax,eax
 jnz .direct
 cmp byte [trimmed],'/'
 je .rootRel
 ; Relative path -> strip optional './'
 lea esi,[trimmed]
 cmp byte [esi],'.'
 jne .appendRel
 cmp byte [esi+1],'/'
 jne .appendRel
 add esi,2
.appendRel:
 invoke lstrlenA,[baseUrlA]
 mov ebx,eax
 invoke lstrlenA,esi
 add eax,ebx
 add eax,3
 cmp eax,500
 ja .bad
 invoke lstrcpyA,addr joined,[baseUrlA]
 invoke lstrcatA,addr joined,yggSlashStrA
 invoke lstrcatA,addr joined,esi
 stdcall YggNormalizeUrl,addr joined,[outA],[cap]
 ret
.rootRel:
 ; Copy scheme://host[:port] from baseUrlA
 mov esi,[baseUrlA]
 lea edi,[joined]
 xor ebx,ebx
.scanOrigin:
 lodsb
 test al,al
 jz .originDone
 cmp al,'/'
 jne .storeOrig
 inc ebx
 cmp ebx,3
 je .originDone
.storeOrig:
 stosb
 jmp .scanOrigin
.originDone:
 mov byte [edi],0
 invoke lstrlenA,addr joined
 mov ebx,eax
 invoke lstrlenA,addr trimmed
 add eax,ebx
 inc eax
 cmp eax,500
 ja .bad
 invoke lstrcatA,addr joined,addr trimmed
 stdcall YggNormalizeUrl,addr joined,[outA],[cap]
 ret
.direct:
 stdcall YggNormalizeUrl,addr trimmed,[outA],[cap]
 ret
.bad:
 xor eax,eax
 ret
endp

; Extract host name from URL into dstA (fallback serverName).
proc YggExtractHostA uses esi edi,urlA,dstA,cap
 mov esi,[urlA]
 mov edi,[dstA]
 mov ecx,[cap]
 cmp ecx,2
 jb .bad
 dec ecx
.findScheme:
 mov al,[esi]
 test al,al
 jz .bad
 cmp al,':'
 jne .nextS
 cmp byte [esi+1],'/'
 jne .nextS
 cmp byte [esi+2],'/'
 jne .nextS
 add esi,3
 jmp .copyHost
.nextS:
 inc esi
 jmp .findScheme
.copyHost:
 lodsb
 test al,al
 jz .done
 cmp al,'/'
 je .done
 cmp al,':'
 je .done
 test ecx,ecx
 jz .done
 stosb
 dec ecx
 jmp .copyHost
.done:
 mov byte [edi],0
 mov eax,1
 ret
.bad:
 mov edi,[dstA]
 mov byte [edi],0
 xor eax,eax
 ret
endp

; Normalize UUID (32 hex or 36 hyphenated UUID) -> 32 lowercase hex digits.
proc YggNormalizeUuid uses esi edi,srcA,dstA
 mov esi,[srcA]
 mov edi,[dstA]
 xor ecx,ecx
.next:
 lodsb
 test al,al
 jz .finish
 cmp al,'-'
 je .next
 cmp ecx,32
 jae .bad
 cmp al,'0'
 jb .bad
 cmp al,'9'
 jbe .put
 or al,32
 cmp al,'a'
 jb .bad
 cmp al,'f'
 ja .bad
.put:
 stosb
 inc ecx
 jmp .next
.finish:
 cmp ecx,32
 jne .bad
 mov byte [edi],0
 mov eax,1
 ret
.bad:
 mov edi,[dstA]
 mov byte [edi],0
 xor eax,eax
 ret
endp

; Dedicated WinHTTP request for Yggdrasil endpoints and texture downloads.
; Supports HTTPS (and HTTP loopback only), custom X-Authlib-Injector-API-Location capture,
; bounded response, and cancellation checks.
proc YggHttpRequest uses ebx esi edi,urlA,methodW,headersW,bodyA,bodyLen,allowRedirect,outAliA,aliCap,outBytes,maxBytes
 locals
  urlW rw 1024
  uc rb 60
  hostW rw 256
  targetW rw 1024
  aliW rw 512
  session dd ?
  conn dd ?
  req dd ?
  buf dd ?
  total dd ?
  cap dd ?
  got dd ?
  sz dd ?
  policy dd ?
  flags dd ?
  hdrLen dd ?
  res dd ?
 endl
 mov [session],0
 mov [conn],0
 mov [req],0
 mov [buf],0
 mov [total],0
 mov [res],0
 mov [yggHttpCode],0
 cmp [outAliA],0
 je @f
 mov edi,[outAliA]
 mov byte [edi],0
@@:
 cmp [outBytes],0
 je @f
 mov edi,[outBytes]
 mov dword [edi],0
@@:
 stdcall YggCancelled
 test eax,eax
 jnz .done
 stdcall YggValidateUrl,[urlA]
 test eax,eax
 jz .done
 invoke MultiByteToWideChar,65001,8,[urlA],-1,addr urlW,1024
 test eax,eax
 jz .done
 lea edi,[uc]
 xor eax,eax
 mov ecx,15
 rep stosd
 mov dword [uc],60
 mov dword [uc+8],-1
 mov dword [uc+20],-1
 mov dword [uc+32],-1
 mov dword [uc+40],-1
 mov dword [uc+48],-1
 mov dword [uc+56],-1
 invoke WinHttpCrackUrl,addr urlW,0,0,addr uc
 test eax,eax
 jz .done
 mov [flags],00800000h ; WINHTTP_FLAG_SECURE
 cmp dword [uc+12],2
 je .schemeOk
 mov [flags],0 ; loopback HTTP already verified by YggValidateUrl
.schemeOk:
 mov ecx,dword [uc+20]
 mov esi,dword [uc+16]
 lea edi,[hostW]
 rep movsw
 mov word [edi],0
 mov ecx,dword [uc+48]
 mov eax,dword [uc+56]
 add eax,ecx
 cmp eax,1020
 ja .done
 mov esi,dword [uc+44]
 lea edi,[targetW]
 rep movsw
 mov ecx,dword [uc+56]
 mov esi,dword [uc+52]
 rep movsw
 mov word [edi],0
 cmp word [targetW],0
 jne @f
 mov word [targetW],'/'
 mov word [targetW+2],0
@@:
 invoke WinHttpOpen,yggAgentW,0,0,0,0
 test eax,eax
 jz .done
 mov [session],eax
 invoke WinHttpSetTimeouts,eax,15000,15000,30000,30000
 test eax,eax
 jz .done
 movzx eax,word [uc+24]
 invoke WinHttpConnect,[session],addr hostW,eax,0
 test eax,eax
 jz .done
 mov [conn],eax
 mov ecx,[methodW]
 test ecx,ecx
 jnz @f
 mov ecx,yggGetW
@@:
 invoke WinHttpOpenRequest,[conn],ecx,addr targetW,0,0,0,[flags]
 test eax,eax
 jz .done
 mov [req],eax
 ; Redirect policy: never follow on POST; disallow HTTPS->HTTP on GET discovery.
 mov [policy],0
 cmp [allowRedirect],0
 je .setPolicy
 mov [policy],1
.setPolicy:
 invoke WinHttpSetOption,[req],88,addr policy,4
 test eax,eax
 jz .done
 stdcall YggCancelled
 test eax,eax
 jnz .done
 mov [hdrLen],0
 cmp [headersW],0
 je @f
 mov [hdrLen],-1
@@:
 invoke WinHttpSendRequest,[req],[headersW],[hdrLen],[bodyA],[bodyLen],[bodyLen],0
 test eax,eax
 jz .done
 invoke WinHttpReceiveResponse,[req],0
 test eax,eax
 jz .done
 mov [sz],4
 invoke WinHttpQueryHeaders,[req],20000013h,0,yggHttpCode,addr sz,0
 test eax,eax
 jz .done
 ; Optional ALI header query
 cmp [outAliA],0
 je .allocBuf
 mov [sz],1020
 invoke WinHttpQueryHeaders,[req],0FFFFh,yggAliHeaderW,addr aliW,addr sz,0
 test eax,eax
 jz .allocBuf
 invoke WideCharToMultiByte,65001,0,addr aliW,-1,[outAliA],[aliCap],0,0
.allocBuf:
 mov [cap],16385
 mov eax,[maxBytes]
 inc eax
 cmp eax,[cap]
 jae @f
 mov [cap],eax
@@:
 invoke GetProcessHeap
 invoke HeapAlloc,eax,0,[cap]
 test eax,eax
 jz .done
 mov [buf],eax
.read:
 stdcall YggCancelled
 test eax,eax
 jnz .done
 mov eax,[total]
 add eax,16385
 cmp eax,[cap]
 jbe .doRead
 mov ebx,[maxBytes]
 inc ebx
 cmp [cap],ebx
 jae .spaceCheck
 cmp eax,ebx
 jbe @f
 mov eax,ebx
@@:
 mov [cap],eax
 mov ebx,eax
 invoke GetProcessHeap
 invoke HeapReAlloc,eax,0,[buf],ebx
 test eax,eax
 jz .done
 mov [buf],eax
.spaceCheck:
 mov ebx,[maxBytes]
 inc ebx
 sub ebx,[total]
 jbe .done
 jmp .readChunk
.doRead:
 mov ebx,16384
.readChunk:
 cmp ebx,16384
 jbe @f
 mov ebx,16384
@@:
 mov edi,[buf]
 add edi,[total]
 invoke WinHttpReadData,[req],edi,ebx,addr got
 test eax,eax
 jz .done
 mov eax,[got]
 cmp eax,ebx
 ja .done
 test eax,eax
 jz .complete
 add [total],eax
 mov eax,[total]
 cmp eax,[maxBytes]
 ja .done
 jmp .read
.complete:
 mov eax,[buf]
 mov edx,[total]
 mov byte [eax+edx],0
 cmp [outBytes],0
 je @f
 mov edi,[outBytes]
 mov [edi],edx
@@:
 mov [res],eax
 mov [buf],0
.done:
 cmp [req],0
 je .clConn
 invoke WinHttpCloseHandle,[req]
.clConn:
 cmp [conn],0
 je .clSess
 invoke WinHttpCloseHandle,[conn]
.clSess:
 cmp [session],0
 je .clBuf
 invoke WinHttpCloseHandle,[session]
.clBuf:
 stdcall FreeMem,[buf]
 mov eax,[res]
 ret
endp

; Generate 32-char lowercase hex clientToken if empty (CryptGenRandom).
proc YggEnsureClientToken uses ebx esi edi
 locals
  prov dd ?
  raw rb 16
 endl
 cmp byte [yggClientToken],0
 jne .ok
 mov [prov],0
 invoke CryptAcquireContextW,addr prov,0,0,24,0F0000000h
 test eax,eax
 jz .fallback
 invoke CryptGenRandom,[prov],16,addr raw
 mov ebx,eax
 invoke CryptReleaseContext,[prov],0
 test ebx,ebx
 jnz .encode
.fallback:
 ; Fallback deterministic-free mix from QPC/PID/Tick if CryptoAPI unavailable
 invoke GetCurrentProcessId
 mov dword [raw],eax
 invoke GetTickCount
 mov dword [raw+4],eax
 invoke QueryPerformanceCounter,addr raw+8
.encode:
 lea esi,[raw]
 mov edi,yggClientToken
 mov ecx,16
.hex:
 lodsb
 movzx edx,al
 shr edx,4
 mov bl,[yggHexLower+edx]
 mov [edi],bl
 and eax,15
 mov bl,[yggHexLower+eax]
 mov [edi+1],bl
 add edi,2
 loop .hex
 mov byte [edi],0
.ok:
 mov eax,1
 ret
endp

; Read a safe non-empty UTF-8 string field from JSON object (no control chars / embedded NUL).
proc YggReadString uses ebx esi,ctx,obj,key,dst,cap
 stdcall JsonGet,[ctx],[obj],[key]
 test eax,eax
 jz .bad
 stdcall JsonString,[ctx],eax,[dst],[cap]
 test eax,eax
 jz .bad
 cmp eax,[cap]
 jae .bad
 mov ebx,eax
 invoke lstrlenA,[dst]
 cmp eax,ebx
 jne .bad
 mov esi,[dst]
.chk:
 lodsb
 test al,al
 jz .ok
 cmp al,32
 jb .bad
 cmp al,127
 je .bad
 jmp .chk
.ok:
 mov eax,1
 ret
.bad:
 cmp [cap],0
 je @f
 mov esi,[dst]
 mov byte [esi],0
@@:
 xor eax,eax
 ret
endp

; Resolve ALI header (at most 1 hop) and fetch Yggdrasil root metadata JSON.
; Populates yggApiRoot, yggServerName, yggHomepageUrl, yggPrefetchedB64.
proc YggResolveApiRoot uses ebx esi edi,rawUrlA
 locals
  curUrl rb 512
  aliRaw rb 512
  nextUrl rb 512
  resp dd ?
  respBytes dd ?
  ctx dd ?
  root dd ?
  meta dd ?
  links dd ?
  hops dd ?
  ok dd ?
 endl
 mov [resp],0
 mov [ctx],0
 mov [ok],0
 mov [hops],0
 stdcall YggNormalizeUrl,[rawUrlA],addr curUrl,512
 test eax,eax
 jz .badUrl
.fetch:
 stdcall YggFreeText,[resp]
 mov [resp],0
 stdcall YggHttpRequest,addr curUrl,yggGetW,yggAcceptHeaderW,0,0,1,addr aliRaw,512,addr respBytes,YGG_META_MAX
 test eax,eax
 jz .netFail
 mov [resp],eax
 cmp byte [aliRaw],0
 je .parseMeta
 cmp [hops],0
 jne .parseMeta
 inc [hops]
 stdcall YggResolveAliUrl,addr curUrl,addr aliRaw,addr nextUrl,512
 test eax,eax
 jz .parseMeta
 invoke lstrcmpiA,addr curUrl,addr nextUrl
 test eax,eax
 jz .parseMeta
 invoke lstrcpyA,addr curUrl,addr nextUrl
 jmp .fetch
.parseMeta:
 cmp [yggHttpCode],200
 jne .serverFail
 cmp [respBytes],2
 jb .serverFail
 stdcall JsonParse,[resp]
 test eax,eax
 jz .serverFail
 mov [ctx],eax
 stdcall JsonRoot,eax
 test eax,eax
 jz .serverFail
 mov [root],eax
 cmp dword [eax],J_OBJ
 jne .serverFail
 ; Base64-encode exact metadata response for -Dauthlibinjector.yggdrasil.prefetched
 stdcall YggBase64Encode,[resp],[respBytes],yggPrefetchedB64,65536
 test eax,eax
 jz .serverFail
 invoke lstrcpyA,yggApiRoot,addr curUrl
 ; Extract friendly meta.serverName (fallback to host)
 mov byte [yggServerName],0
 mov byte [yggHomepageUrl],0
 stdcall JsonGet,[ctx],[root],yggKMeta
 test eax,eax
 jz .fallbackName
 mov [meta],eax
 stdcall YggReadString,[ctx],eax,yggKServerName,yggServerName,128
 stdcall JsonGet,[ctx],[meta],yggKLinks
 test eax,eax
 jz .fallbackName
 mov [links],eax
 stdcall YggReadString,[ctx],eax,yggKHomepage,addr nextUrl,512
 test eax,eax
 jnz .checkHome
 stdcall YggReadString,[ctx],[links],yggKRegister,addr nextUrl,512
 test eax,eax
 jz .fallbackName
.checkHome:
 stdcall YggValidateUrl,addr nextUrl
 test eax,eax
 jz .fallbackName
 invoke lstrcpyA,yggHomepageUrl,addr nextUrl
.fallbackName:
 cmp byte [yggServerName],0
 jne .doneOk
 stdcall YggExtractHostA,yggApiRoot,yggServerName,128
.doneOk:
 mov [ok],1
 jmp .done
.badUrl:
 stdcall SetStatusA,yggMsgBadUrl
 jmp .done
.netFail:
 stdcall YggCancelled
 test eax,eax
 jnz .cancelled
 stdcall SetStatusA,yggMsgNetwork
 jmp .done
.cancelled:
 stdcall SetStatusA,yggMsgCancel
 jmp .done
.serverFail:
 stdcall SetStatusA,yggMsgServerFail
.done:
 cmp [ctx],0
 je @f
 stdcall JsonFree,[ctx]
@@:
 stdcall YggFreeText,[resp]
 mov eax,[ok]
 ret
endp

; Parse a single {id, name} profile object into nameDst (64) and uuidDst (64).
proc YggParseProfileObj uses ebx,ctx,obj,nameDst,uuidDst
 locals
  rawUuid rb 64
 endl
 stdcall YggReadString,[ctx],[obj],yggKName,[nameDst],64
 test eax,eax
 jz .bad
 stdcall YggReadString,[ctx],[obj],yggKId,addr rawUuid,64
 test eax,eax
 jz .bad
 stdcall YggNormalizeUuid,addr rawUuid,[uuidDst]
 test eax,eax
 jz .bad
 mov eax,1
 ret
.bad:
 xor eax,eax
 ret
endp

; Build and execute POST <yggApiRoot>/authserver/refresh.
; If bindProfIdx >= 0, includes selectedProfile from yggProfiles[bindProfIdx].
; Returns 1 on HTTP 200 (updates yggAccessToken and selected profile), 0 otherwise.
proc YggRefreshToken uses ebx esi edi,bindProfIdx
 locals
  urlA rb 600
  resp dd ?
  respBytes dd ?
  ctx dd ?
  root dd ?
  newTok rb 4096
  pName rb 64
  pUuid rb 64
  ok dd ?
 endl
 mov [resp],0
 mov [ctx],0
 mov [ok],0
 cmp byte [yggApiRoot],0
 je .done
 cmp byte [yggAccessToken],0
 je .done
 stdcall YggEnsureClientToken
 stdcall AuthJsonEscape,yggAccessToken,yggEsc1,4096
 test eax,eax
 jz .done
 stdcall AuthJsonEscape,yggClientToken,yggEsc2,4096
 test eax,eax
 jz .done
 mov byte [yggBodyA],0
 stdcall AuthAppend,yggBodyA,yggRefPre1
 stdcall AuthAppend,yggBodyA,yggEsc1
 stdcall AuthAppend,yggBodyA,yggRefPre2
 stdcall AuthAppend,yggBodyA,yggEsc2
 cmp [bindProfIdx],0
 jl .noBind
 mov eax,[bindProfIdx]
 cmp eax,[yggProfileCount]
 jae .done
 imul eax,YGG_PROF_STRIDE
 lea esi,[yggProfiles+eax]
 lea edx,[esi+YGG_PROF_UUID]
 stdcall AuthJsonEscape,edx,yggEsc1,4096
 test eax,eax
 jz .done
 lea edx,[esi+YGG_PROF_NAME]
 stdcall AuthJsonEscape,edx,yggEsc2,4096
 test eax,eax
 jz .done
 stdcall AuthAppend,yggBodyA,yggRefProf1
 stdcall AuthAppend,yggBodyA,yggEsc1
 stdcall AuthAppend,yggBodyA,yggRefProf2
 stdcall AuthAppend,yggBodyA,yggEsc2
 stdcall AuthAppend,yggBodyA,yggRefProf3
 jmp .send
.noBind:
 stdcall AuthAppend,yggBodyA,yggRefPre3
.send:
 invoke lstrcpyA,addr urlA,yggApiRoot
 invoke lstrcatA,addr urlA,yggRefreshPathA
 invoke lstrlenA,yggBodyA
 stdcall YggHttpRequest,addr urlA,yggPostW,yggJsonHeaderW,yggBodyA,eax,0,0,0,addr respBytes,YGG_JSON_MAX
 test eax,eax
 jz .done
 mov [resp],eax
 cmp [yggHttpCode],200
 jne .done
 stdcall JsonParse,[resp]
 test eax,eax
 jz .done
 mov [ctx],eax
 stdcall JsonRoot,eax
 test eax,eax
 jz .done
 mov [root],eax
 stdcall YggReadString,[ctx],[root],yggKAccessToken,addr newTok,4096
 test eax,eax
 jz .done
 invoke lstrcpyA,yggAccessToken,addr newTok
 ; Update clientToken if server returned one
 stdcall YggReadString,[ctx],[root],yggKClientToken,yggEsc3,128
 test eax,eax
 jz @f
 invoke lstrcpyA,yggClientToken,yggEsc3
@@:
 ; Update selectedProfile if returned
 stdcall JsonGet,[ctx],[root],yggKSelectedProf
 test eax,eax
 jz .applyBound
 stdcall YggParseProfileObj,[ctx],eax,addr pName,addr pUuid
 test eax,eax
 jz .done
 invoke lstrcpyA,yggProfileName,addr pName
 invoke lstrcpyA,yggProfileUuid,addr pUuid
 jmp .syncIdx
.applyBound:
 cmp [bindProfIdx],0
 jl .commitOk
 mov eax,[bindProfIdx]
 imul eax,YGG_PROF_STRIDE
 lea esi,[yggProfiles+eax]
 lea edx,[esi+YGG_PROF_NAME]
 invoke lstrcpyA,yggProfileName,edx
 lea edx,[esi+YGG_PROF_UUID]
 invoke lstrcpyA,yggProfileUuid,edx
.syncIdx:
 ; Keep yggSelectedIndex aligned with yggProfileUuid
 xor esi,esi
.findIdx:
 cmp esi,[yggProfileCount]
 jae .commitOk
 mov eax,esi
 imul eax,YGG_PROF_STRIDE
 lea edx,[yggProfiles+eax+YGG_PROF_UUID]
 invoke lstrcmpiA,edx,yggProfileUuid
 test eax,eax
 jnz .nextIdx
 mov [yggSelectedIndex],esi
 jmp .commitOk
.nextIdx:
 inc esi
 jmp .findIdx
.commitOk:
 mov [ok],1
.done:
 lea edi,[newTok]
 xor eax,eax
 mov ecx,4096
 rep stosb
 cmp [ctx],0
 je @f
 stdcall JsonFree,[ctx]
@@:
 stdcall YggFreeText,[resp]
 mov eax,[ok]
 ret
endp

; POST <yggApiRoot>/authserver/validate -> 1 if HTTP 204/200, 0 if rejected/error.
; Sets yggHttpCode (0 on network error, 204 on valid, 403/401 on invalid).
proc YggValidateToken uses ebx esi edi
 locals
  urlA rb 600
  resp dd ?
  respBytes dd ?
  ok dd ?
 endl
 mov [resp],0
 mov [ok],0
 cmp byte [yggApiRoot],0
 je .done
 cmp byte [yggAccessToken],0
 je .done
 stdcall AuthJsonEscape,yggAccessToken,yggEsc1,4096
 test eax,eax
 jz .done
 stdcall AuthJsonEscape,yggClientToken,yggEsc2,4096
 test eax,eax
 jz .done
 mov byte [yggBodyA],0
 stdcall AuthAppend,yggBodyA,yggRefPre1
 stdcall AuthAppend,yggBodyA,yggEsc1
 stdcall AuthAppend,yggBodyA,yggRefPre2
 stdcall AuthAppend,yggBodyA,yggEsc2
 stdcall AuthAppend,yggBodyA,yggValClose
 invoke lstrcpyA,addr urlA,yggApiRoot
 invoke lstrcatA,addr urlA,yggValidatePathA
 invoke lstrlenA,yggBodyA
 stdcall YggHttpRequest,addr urlA,yggPostW,yggJsonHeaderW,yggBodyA,eax,0,0,0,addr respBytes,16384
 test eax,eax
 jz .done
 mov [resp],eax
 cmp [yggHttpCode],204
 je .valid
 cmp [yggHttpCode],200
 jne .done
.valid:
 mov [ok],1
.done:
 stdcall YggFreeText,[resp]
 mov eax,[ok]
 ret
endp

; Best-effort POST <yggApiRoot>/authserver/invalidate (used in tests/workers).
proc YggInvalidateToken uses ebx esi edi
 locals
  urlA rb 600
  resp dd ?
  respBytes dd ?
 endl
 mov [resp],0
 cmp byte [yggApiRoot],0
 je .done
 cmp byte [yggAccessToken],0
 je .done
 stdcall AuthJsonEscape,yggAccessToken,yggEsc1,4096
 test eax,eax
 jz .done
 stdcall AuthJsonEscape,yggClientToken,yggEsc2,4096
 test eax,eax
 jz .done
 mov byte [yggBodyA],0
 stdcall AuthAppend,yggBodyA,yggRefPre1
 stdcall AuthAppend,yggBodyA,yggEsc1
 stdcall AuthAppend,yggBodyA,yggRefPre2
 stdcall AuthAppend,yggBodyA,yggEsc2
 stdcall AuthAppend,yggBodyA,yggValClose
 invoke lstrcpyA,addr urlA,yggApiRoot
 invoke lstrcatA,addr urlA,yggInvalidatePathA
 invoke lstrlenA,yggBodyA
 stdcall YggHttpRequest,addr urlA,yggPostW,yggJsonHeaderW,yggBodyA,eax,0,0,0,addr respBytes,16384
 mov [resp],eax
.done:
 stdcall YggFreeText,[resp]
 mov eax,1
 ret
endp

; ---- DPAPI protected session cache (offset.yggdrasil) ----
proc YggCachePaths uses esi edi
 invoke GetModuleFileNameW,0,yggCachePathW,900
 test eax,eax
 jz .bad
 cmp eax,890
 jae .bad
 mov esi,yggCachePathW
 xor edi,edi
.scan:
 mov ax,[esi]
 test ax,ax
 jz .found
 cmp ax,92
 je .mark
 cmp ax,'/'
 jne .next
.mark:
 mov edi,esi
.next:
 add esi,2
 jmp .scan
.found:
 test edi,edi
 jz .bad
 mov word [edi],0
 invoke lstrcatW,yggCachePathW,yggCacheSuffixW
 mov eax,1
 ret
.bad:
 xor eax,eax
 ret
endp

proc YggCacheTargetSafe uses ebx,allowMissing
 locals
  information rd 13
  handle dd ?
 endl
 invoke CreateFileW,yggCachePathW,080h,7,0,OPEN_EXISTING,00200080h,0
 cmp eax,-1
 jne .opened
 cmp [allowMissing],0
 je .bad
 invoke GetLastError
 cmp eax,2
 je .ok
 cmp eax,3
 je .ok
 jmp .bad
.opened:
 mov [handle],eax
 invoke GetFileInformationByHandle,eax,addr information
 mov ebx,eax
 invoke CloseHandle,[handle]
 test ebx,ebx
 jz .bad
 test dword [information],0410h
 jnz .bad
 cmp dword [information+40],1
 jne .bad
.ok:
 mov eax,1
 ret
.bad:
 xor eax,eax
 ret
endp

proc YggCreateCacheTemp uses ebx esi
 locals
  suffix rw 64
  pid dd ?
  tick dd ?
  attempts dd ?
 endl
 invoke GetCurrentProcessId
 mov [pid],eax
 invoke GetTickCount
 mov [tick],eax
 mov [attempts],32
.attempt:
 inc [yggCacheSerial]
 cinvoke wsprintfW,addr suffix,yggCacheFmtW,[pid],[tick],[yggCacheSerial]
 invoke lstrcpyW,yggCacheTempW,yggCachePathW
 invoke lstrcatW,yggCacheTempW,addr suffix
 invoke CreateFileW,yggCacheTempW,GENERIC_WRITE,0,0,CREATE_NEW,00200080h,0
 cmp eax,-1
 jne .done
 invoke GetLastError
 cmp eax,80
 je .coll
 cmp eax,183
 jne .bad
.coll:
 dec [attempts]
 jnz .attempt
.bad:
 mov eax,-1
.done:
 ret
endp

; Pack WORD length + raw bytes into *pCur up to pEnd. Returns 1 ok, 0 overflow.
proc YggPackStr uses esi edi,pCur,pEnd,srcA
 invoke lstrlenA,[srcA]
 mov ecx,eax
 cmp ecx,4095
 ja .bad
 mov edx,[pCur]
 mov edi,[edx]
 lea eax,[edi+ecx+2]
 cmp eax,[pEnd]
 ja .bad
 mov word [edi],cx
 add edi,2
 mov esi,[srcA]
 rep movsb
 mov [edx],edi
 mov eax,1
 ret
.bad:
 xor eax,eax
 ret
endp

; Unpack WORD length + raw bytes from *pCur up to pEnd into dstA (cap). Returns 1 ok.
proc YggUnpackStr uses esi edi,pCur,pEnd,dstA,cap
 mov edx,[pCur]
 mov esi,[edx]
 lea eax,[esi+2]
 cmp eax,[pEnd]
 ja .bad
 movzx ecx,word [esi]
 add esi,2
 cmp ecx,[cap]
 jae .bad
 lea eax,[esi+ecx]
 cmp eax,[pEnd]
 ja .bad
 mov edi,[dstA]
 rep movsb
 mov byte [edi],0
 mov [edx],esi
 mov eax,1
 ret
.bad:
 xor eax,eax
 ret
endp

proc YggSaveCache uses ebx esi edi
 locals
  inBlob rd 2
  outBlob rd 2
  cur dd ?
  endPtr dd ?
  fh dd ?
  written dd ?
  ok dd ?
  owned dd ?
  idx dd ?
 endl
 mov [ok],0
 mov [owned],0
 mov dword [outBlob],0
 mov dword [outBlob+4],0
 cmp byte [yggApiRoot],0
 je .finish
 cmp byte [yggAccessToken],0
 je .finish
 cmp byte [yggProfileUuid],0
 je .finish
 stdcall YggCachePaths
 test eax,eax
 jz .finish
 stdcall YggCacheTargetSafe,1
 test eax,eax
 jz .finish
 mov dword [yggCachePlain],YGG_CACHE_MAGIC
 mov eax,[yggProfileCount]
 cmp eax,YGG_MAX_PROFILES
 jbe @f
 mov eax,YGG_MAX_PROFILES
@@:
 mov dword [yggCachePlain+4],eax
 mov eax,[yggSelectedIndex]
 mov dword [yggCachePlain+8],eax
 mov [cur],yggCachePlain+12
 mov [endPtr],yggCachePlain+8192
 stdcall YggPackStr,addr cur,[endPtr],yggApiRoot
 test eax,eax
 jz .finish
 stdcall YggPackStr,addr cur,[endPtr],yggServerName
 test eax,eax
 jz .finish
 stdcall YggPackStr,addr cur,[endPtr],yggHomepageUrl
 test eax,eax
 jz .finish
 stdcall YggPackStr,addr cur,[endPtr],yggClientToken
 test eax,eax
 jz .finish
 stdcall YggPackStr,addr cur,[endPtr],yggAccessToken
 test eax,eax
 jz .finish
 stdcall YggPackStr,addr cur,[endPtr],yggProfileName
 test eax,eax
 jz .finish
 stdcall YggPackStr,addr cur,[endPtr],yggProfileUuid
 test eax,eax
 jz .finish
 mov [idx],0
.packProfs:
 mov eax,[idx]
 cmp eax,dword [yggCachePlain+4]
 jae .encrypt
 imul eax,YGG_PROF_STRIDE
 lea esi,[yggProfiles+eax]
 lea eax,[esi+YGG_PROF_NAME]
 stdcall YggPackStr,addr cur,[endPtr],eax
 test eax,eax
 jz .finish
 lea eax,[esi+YGG_PROF_UUID]
 stdcall YggPackStr,addr cur,[endPtr],eax
 test eax,eax
 jz .finish
 inc [idx]
 jmp .packProfs
.encrypt:
 mov eax,[cur]
 sub eax,yggCachePlain
 mov [inBlob],eax
 mov dword [inBlob+4],yggCachePlain
 invoke CryptProtectData,addr inBlob,0,yggCacheEntropyBlob,0,0,1,addr outBlob
 test eax,eax
 jz .finish
 cmp dword [outBlob],65536
 ja .release
 stdcall YggCreateCacheTemp
 cmp eax,-1
 je .release
 mov [fh],eax
 mov [owned],1
 invoke WriteFile,eax,[outBlob+4],[outBlob],addr written,0
 mov ebx,eax
 invoke CloseHandle,[fh]
 test ebx,ebx
 jz .rmTemp
 mov eax,[written]
 cmp eax,[outBlob]
 jne .rmTemp
 stdcall YggCacheTargetSafe,1
 test eax,eax
 jz .rmTemp
 invoke MoveFileExW,yggCacheTempW,yggCachePathW,9
 mov [ok],eax
 test eax,eax
 jz .rmTemp
 mov [owned],0
.rmTemp:
 cmp [owned],0
 je .release
 invoke DeleteFileW,yggCacheTempW
.release:
 mov edi,[outBlob+4]
 test edi,edi
 je .finish
 mov ecx,[outBlob]
 xor eax,eax
 rep stosb
 invoke LocalFree,[outBlob+4]
.finish:
 mov edi,yggCachePlain
 mov ecx,8192
 xor eax,eax
 rep stosb
 mov eax,[ok]
 mov [yggCacheOkay],eax
 ret
endp

proc YggReadCache uses ebx esi edi
 locals
  inBlob rd 2
  outBlob rd 2
  fh dd ?
  cipher dd ?
  sz dd ?
  got dd ?
  ok dd ?
  info rd 13
  cur dd ?
  endPtr dd ?
  pCount dd ?
  pSel dd ?
  idx dd ?
 endl
 mov [ok],0
 mov [cipher],0
 mov dword [outBlob],0
 mov dword [outBlob+4],0
 stdcall YggClearSession
 stdcall YggCachePaths
 test eax,eax
 jz .finish
 invoke CreateFileW,yggCachePathW,GENERIC_READ,FILE_SHARE_READ,0,OPEN_EXISTING,00200080h,0
 cmp eax,-1
 je .finish
 mov [fh],eax
 invoke GetFileInformationByHandle,eax,addr info
 test eax,eax
 jz .close
 test dword [info],0410h
 jnz .close
 cmp dword [info+40],1
 jne .close
 cmp dword [info+32],0
 jne .close
 mov eax,dword [info+36]
 cmp eax,16
 jb .close
 cmp eax,65536
 ja .close
 mov [sz],eax
 invoke GetProcessHeap
 invoke HeapAlloc,eax,0,[sz]
 mov [cipher],eax
 test eax,eax
 jz .close
 invoke ReadFile,[fh],[cipher],[sz],addr got,0
 mov ebx,eax
 invoke CloseHandle,[fh]
 test ebx,ebx
 jz .release
 mov eax,[got]
 cmp eax,[sz]
 jne .release
 mov eax,[sz]
 mov [inBlob],eax
 mov eax,[cipher]
 mov [inBlob+4],eax
 invoke CryptUnprotectData,addr inBlob,0,yggCacheEntropyBlob,0,0,1,addr outBlob
 test eax,eax
 jz .release
 mov esi,[outBlob+4]
 mov eax,[outBlob]
 cmp eax,12
 jb .release
 cmp eax,8192
 ja .release
 cmp dword [esi],YGG_CACHE_MAGIC
 jne .release
 mov ebx,dword [esi+4]
 cmp ebx,YGG_MAX_PROFILES
 ja .release
 mov [pCount],ebx
 mov eax,dword [esi+8]
 mov [pSel],eax
 lea edx,[esi+12]
 mov [cur],edx
 mov edx,[outBlob]
 add edx,esi
 mov [endPtr],edx
 stdcall YggUnpackStr,addr cur,[endPtr],yggApiRoot,512
 test eax,eax
 jz .badData
 stdcall YggValidateUrl,yggApiRoot
 test eax,eax
 jz .badData
 stdcall YggUnpackStr,addr cur,[endPtr],yggServerName,128
 test eax,eax
 jz .badData
 stdcall YggUnpackStr,addr cur,[endPtr],yggHomepageUrl,512
 test eax,eax
 jz .badData
 stdcall YggUnpackStr,addr cur,[endPtr],yggClientToken,128
 test eax,eax
 jz .badData
 stdcall YggUnpackStr,addr cur,[endPtr],yggAccessToken,4096
 test eax,eax
 jz .badData
 stdcall YggUnpackStr,addr cur,[endPtr],yggProfileName,64
 test eax,eax
 jz .badData
 stdcall YggUnpackStr,addr cur,[endPtr],yggProfileUuid,64
 test eax,eax
 jz .badData
 cmp byte [yggAccessToken],0
 je .badData
 cmp byte [yggProfileName],0
 je .badData
 cmp byte [yggProfileUuid],0
 je .badData
 mov [idx],0
.unpackProfs:
 mov eax,[idx]
 cmp eax,[pCount]
 jae .profsDone
 imul eax,YGG_PROF_STRIDE
 lea esi,[yggProfiles+eax]
 lea eax,[esi+YGG_PROF_NAME]
 stdcall YggUnpackStr,addr cur,[endPtr],eax,64
 test eax,eax
 jz .badData
 lea eax,[esi+YGG_PROF_UUID]
 stdcall YggUnpackStr,addr cur,[endPtr],eax,64
 test eax,eax
 jz .badData
 inc [idx]
 jmp .unpackProfs
.profsDone:
 mov eax,[pCount]
 mov [yggProfileCount],eax
 mov eax,[pSel]
 cmp eax,[pCount]
 jb @f
 xor eax,eax
@@:
 mov [yggSelectedIndex],eax
 mov [yggHasSession],1
 ; Keep server URL visible in UI field when empty
 cmp byte [yggServerInput],0
 jne @f
 invoke lstrcpyA,yggServerInput,yggApiRoot
@@:
 mov [ok],1
 jmp .release
.badData:
 stdcall YggClearSession
 jmp .release
.close:
 invoke CloseHandle,[fh]
.release:
 mov edi,[outBlob+4]
 test edi,edi
 je .freeCipher
 mov ecx,[outBlob]
 xor eax,eax
 rep stosb
 invoke LocalFree,[outBlob+4]
.freeCipher:
 stdcall FreeMem,[cipher]
.finish:
 mov eax,[ok]
 ret
endp

proc YggDeleteCache
 stdcall YggCachePaths
 test eax,eax
 jz .done
 stdcall YggCacheTargetSafe,1
 test eax,eax
 jz .done
 invoke GetFileAttributesW,yggCachePathW
 cmp eax,-1
 je .missing
 invoke DeleteFileW,yggCachePathW
 ret
.missing:
 mov eax,1
.done:
 ret
endp

proc YggLoad
 stdcall YggReadCache
 ret
endp

proc YggLogout
 mov [authCancel],1
 stdcall YggClearSession
 stdcall YggWipeSecrets
 stdcall YggDeleteCache
 stdcall SetStatusA,yggMsgLogout
 ret
endp

; Full Yggdrasil login flow:
; 1) Normalize URL & ALI-discover yggApiRoot + Base64 prefetched metadata
; 2) POST /authserver/authenticate
; 3) Parse availableProfiles[] and selectedProfile (if omitted, bind requested/first via /refresh)
; 4) Persist DPAPI cache and wipe password from RAM
; targetProfIdx: -1 for default/server-selected, >= 0 to request a specific profile index
proc YggLogin uses ebx esi edi,serverUrlA,userA,passA,targetProfIdx
 locals
  urlA rb 600
  resp dd ?
  respBytes dd ?
  ctx dd ?
  root dd ?
  arr dd ?
  cnt dd ?
  idx dd ?
  pName rb 64
  pUuid rb 64
  hasSel dd ?
  bindIdx dd ?
  ok dd ?
 endl
 mov [resp],0
 mov [ctx],0
 mov [ok],0
 mov [yggResult],0
 mov esi,[serverUrlA]
 test esi,esi
 jz .badUrl
 cmp byte [esi],0
 je .badUrl
 mov esi,[userA]
 test esi,esi
 jz .needCreds
 cmp byte [esi],0
 je .needCreds
 mov esi,[passA]
 test esi,esi
 jz .needCreds
 cmp byte [esi],0
 je .needCreds
 stdcall SetStatusA,yggMsgDiscover
 stdcall YggResolveApiRoot,[serverUrlA]
 test eax,eax
 jz .done
 stdcall YggCancelled
 test eax,eax
 jnz .cancel
 stdcall SetStatusA,yggMsgAuth
 stdcall YggEnsureClientToken
 stdcall AuthJsonEscape,[userA],yggEsc1,4096
 test eax,eax
 jz .fmtFail
 stdcall AuthJsonEscape,[passA],yggEsc2,4096
 test eax,eax
 jz .fmtFail
 stdcall AuthJsonEscape,yggClientToken,yggEsc3,1024
 test eax,eax
 jz .fmtFail
 mov byte [yggBodyA],0
 stdcall AuthAppend,yggBodyA,yggAuthPre1
 stdcall AuthAppend,yggBodyA,yggEsc1
 stdcall AuthAppend,yggBodyA,yggAuthPre2
 stdcall AuthAppend,yggBodyA,yggEsc2
 stdcall AuthAppend,yggBodyA,yggAuthPre3
 stdcall AuthAppend,yggBodyA,yggEsc3
 stdcall AuthAppend,yggBodyA,yggAuthPre4
 invoke lstrcpyA,addr urlA,yggApiRoot
 invoke lstrcatA,addr urlA,yggAuthPathA
 invoke lstrlenA,yggBodyA
 stdcall YggHttpRequest,addr urlA,yggPostW,yggJsonHeaderW,yggBodyA,eax,0,0,0,addr respBytes,YGG_JSON_MAX
 test eax,eax
 jz .netFail
 mov [resp],eax
 cmp [yggHttpCode],200
 jne .credFail
 stdcall JsonParse,[resp]
 test eax,eax
 jz .fmtFail
 mov [ctx],eax
 stdcall JsonRoot,eax
 test eax,eax
 jz .fmtFail
 mov [root],eax
 ; Extract accessToken (into yggEsc1 temporarily until validated)
 stdcall YggReadString,[ctx],[root],yggKAccessToken,yggEsc1,4096
 test eax,eax
 jz .fmtFail
 invoke lstrcpyA,yggAccessToken,yggEsc1
 stdcall YggReadString,[ctx],[root],yggKClientToken,yggEsc3,128
 test eax,eax
 jz @f
 invoke lstrcpyA,yggClientToken,yggEsc3
@@:
 ; Parse availableProfiles[]
 mov [yggProfileCount],0
 mov [yggSelectedIndex],0
 stdcall JsonGet,[ctx],[root],yggKAvailProfs
 test eax,eax
 jz .checkSelected
 mov [arr],eax
 stdcall JsonCount,[ctx],eax
 mov [cnt],eax
 cmp [cnt],YGG_MAX_PROFILES
 jbe @f
 mov [cnt],YGG_MAX_PROFILES
@@:
 mov [idx],0
.profLoop:
 mov eax,[idx]
 cmp eax,[cnt]
 jae .checkSelected
 stdcall JsonAt,[ctx],[arr],eax
 test eax,eax
 jz .nextProf
 stdcall YggParseProfileObj,[ctx],eax,addr pName,addr pUuid
 test eax,eax
 jz .nextProf
 mov eax,[yggProfileCount]
 imul eax,YGG_PROF_STRIDE
 lea edi,[yggProfiles+eax]
 lea eax,[edi+YGG_PROF_NAME]
 invoke lstrcpyA,eax,addr pName
 lea eax,[edi+YGG_PROF_UUID]
 invoke lstrcpyA,eax,addr pUuid
 inc [yggProfileCount]
.nextProf:
 inc [idx]
 jmp .profLoop
.checkSelected:
 mov [hasSel],0
 stdcall JsonGet,[ctx],[root],yggKSelectedProf
 test eax,eax
 jz .needBind
 stdcall YggParseProfileObj,[ctx],eax,addr pName,addr pUuid
 test eax,eax
 jz .needBind
 invoke lstrcpyA,yggProfileName,addr pName
 invoke lstrcpyA,yggProfileUuid,addr pUuid
 mov [hasSel],1
 ; If availableProfiles was empty, populate entry 0 from selectedProfile
 cmp [yggProfileCount],0
 jne .matchSelIdx
 invoke lstrcpyA,yggProfiles+YGG_PROF_NAME,addr pName
 invoke lstrcpyA,yggProfiles+YGG_PROF_UUID,addr pUuid
 mov [yggProfileCount],1
 mov [yggSelectedIndex],0
 jmp .commit
.matchSelIdx:
 xor esi,esi
.matchLoop:
 cmp esi,[yggProfileCount]
 jae .commit
 mov eax,esi
 imul eax,YGG_PROF_STRIDE
 lea edx,[yggProfiles+eax+YGG_PROF_UUID]
 invoke lstrcmpiA,edx,yggProfileUuid
 test eax,eax
 jnz .nextMatch
 mov [yggSelectedIndex],esi
 jmp .commit
.nextMatch:
 inc esi
 jmp .matchLoop
.needBind:
 cmp [yggProfileCount],0
 je .noProfiles
 mov eax,[targetProfIdx]
 cmp eax,0
 jl .pickFirst
 cmp eax,[yggProfileCount]
 jb .doBind
.pickFirst:
 xor eax,eax
.doBind:
 mov [bindIdx],eax
 stdcall YggRefreshToken,eax
 test eax,eax
 jz .fmtFail
.commit:
 mov [yggReady],1
 mov [yggHasSession],1
 invoke lstrcpyA,yggServerInput,yggApiRoot
 stdcall YggSaveCache
 mov [ok],1
 mov [yggResult],1
 mov byte [yggDisplayA],0
 mov eax,yggMsgSignedPre
 if defined OFFSET_I18N
 stdcall LangTrA,eax
 end if
 stdcall AuthAppend,yggDisplayA,eax
 stdcall AuthAppend,yggDisplayA,yggProfileName
 stdcall SetStatusA,yggDisplayA
 jmp .done
.badUrl:
 stdcall SetStatusA,yggMsgBadUrl
 jmp .done
.needCreds:
 stdcall SetStatusA,yggMsgNeedCreds
 jmp .done
.credFail:
 stdcall SetStatusA,yggMsgBadCreds
 jmp .done
.noProfiles:
 stdcall SetStatusA,yggMsgNoProfile
 jmp .done
.netFail:
 stdcall YggCancelled
 test eax,eax
 jnz .cancel
 stdcall SetStatusA,yggMsgNetwork
 jmp .done
.fmtFail:
 stdcall SetStatusA,yggMsgFormat
 jmp .done
.cancel:
 stdcall SetStatusA,yggMsgCancel
.done:
 cmp [ctx],0
 je @f
 stdcall JsonFree,[ctx]
@@:
 stdcall YggFreeText,[resp]
 stdcall YggWipeSecrets
 mov eax,[ok]
 ret
endp

; Switch active character to targetIdx in yggProfiles[].
; If passA is non-empty (and userA non-empty), re-authenticates & binds targetIdx;
; otherwise attempts /authserver/refresh with selectedProfile.
proc YggSwitchProfile uses ebx esi edi,targetIdx,userA,passA
 locals
  ok dd ?
 endl
 mov [ok],0
 mov [yggResult],0
 cmp [yggReady],1
 jne .needLogin
 mov eax,[targetIdx]
 cmp eax,[yggProfileCount]
 jae .done
 cmp eax,[yggSelectedIndex]
 je .already
 stdcall SetStatusA,yggMsgSwitch
 mov esi,[passA]
 test esi,esi
 jz .tryRefresh
 cmp byte [esi],0
 je .tryRefresh
 mov edi,[userA]
 test edi,edi
 jz .tryRefresh
 cmp byte [edi],0
 je .tryRefresh
 ; Re-authenticate with password and request exact target profile index
 stdcall YggLogin,yggApiRoot,[userA],[passA],[targetIdx]
 mov [ok],eax
 jmp .done
.tryRefresh:
 stdcall YggRefreshToken,[targetIdx]
 test eax,eax
 jz .needPass
 stdcall YggSaveCache
 mov [ok],1
 mov [yggResult],1
 mov byte [yggDisplayA],0
 mov eax,yggMsgSwitchedPre
 if defined OFFSET_I18N
 stdcall LangTrA,eax
 end if
 stdcall AuthAppend,yggDisplayA,eax
 stdcall AuthAppend,yggDisplayA,yggProfileName
 stdcall SetStatusA,yggDisplayA
 jmp .done
.already:
 mov [ok],1
 mov [yggResult],1
 jmp .done
.needPass:
 stdcall SetStatusA,yggMsgSwitchFail
 jmp .done
.needLogin:
 stdcall SetStatusA,yggMsgNeedLogin
.done:
 stdcall YggWipeSecrets
 mov eax,[ok]
 ret
endp

; Noninteractive session check used by launch, startup restore, and skin refresh.
proc YggEnsureSession uses ebx
 stdcall YggCancelled
 test eax,eax
 jnz .cancel
 cmp [yggHasSession],1
 je .haveData
 cmp [yggReady],1
 jne .needLogin
.haveData:
 cmp byte [yggApiRoot],0
 je .needLogin
 cmp byte [yggAccessToken],0
 je .needLogin
 cmp byte [yggProfileName],0
 je .needLogin
 cmp byte [yggProfileUuid],0
 je .needLogin
 ; Populate prefetched metadata once per process if missing
 cmp byte [yggPrefetchedB64],0
 jne .validate
 stdcall YggResolveApiRoot,yggApiRoot
 ; Even if metadata refresh transiently failed, still check token below if online
.validate:
 stdcall YggValidateToken
 test eax,eax
 jnz .valid
 cmp [yggHttpCode],0
 je .netErr
 ; Token not accepted (403/401) -> attempt /authserver/refresh
 stdcall YggRefreshToken,-1
 test eax,eax
 jnz .refreshed
 cmp [yggHttpCode],0
 je .netErr
 ; Revoked / expired -> clear token & cache so user signs in again
 stdcall YggClearSession
 stdcall YggDeleteCache
 stdcall SetStatusA,yggMsgExpired
 xor eax,eax
 ret
.refreshed:
 stdcall YggSaveCache
.valid:
 mov [yggReady],1
 mov [yggHasSession],1
 mov eax,1
 ret
.netErr:
 stdcall YggCancelled
 test eax,eax
 jnz .cancel
 stdcall SetStatusA,yggMsgNetwork
 xor eax,eax
 ret
.needLogin:
 stdcall SetStatusA,yggMsgNeedLogin
 xor eax,eax
 ret
.cancel:
 stdcall SetStatusA,yggMsgCancel
 xor eax,eax
 ret
endp

; ---- authlib-injector.jar verification & auto-download ----
proc YggCheckJarFile uses ebx,pathW
 locals
  fh dd ?
  sz dd ?
  got dd ?
  magic dd ?
  ok dd ?
 endl
 mov [ok],0
 invoke CreateFileW,[pathW],GENERIC_READ,FILE_SHARE_READ,0,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0
 cmp eax,-1
 je .done
 mov [fh],eax
 invoke GetFileSize,eax,0
 cmp eax,-1
 je .close
 cmp eax,10240
 jb .close
 cmp eax,16777216
 ja .close
 invoke ReadFile,[fh],addr magic,4,addr got,0
 test eax,eax
 jz .close
 cmp [got],4
 jne .close
 cmp [magic],04034B50h ; PK\x03\x04
 jne .close
 mov [ok],1
.close:
 invoke CloseHandle,[fh]
.done:
 mov eax,[ok]
 ret
endp

proc YggBuildInjectorPath
 invoke lstrcpyW,yggInjectorPathW,gameDir
 invoke lstrcatW,yggInjectorPathW,yggInjFileRelW
 ret
endp

proc YggRefreshInjectorFlag
 stdcall YggBuildInjectorPath
 stdcall YggCheckJarFile,yggInjectorPathW
 mov [yggInjectorReady],eax
 ret
endp

; Case-insensitive 64-hex SHA-256 verification using common.inc DigestFile (CALG_SHA_256 = 800Ch).
proc YggVerifySha256 uses ebx esi edi,pathW,expectedHexA
 local actual[65]:BYTE
 invoke lstrlenA,[expectedHexA]
 cmp eax,64
 jne .bad
 stdcall DigestFile,[pathW],addr actual,800Ch,32
 test eax,eax
 jz .bad
 lea esi,[actual]
 mov edi,[expectedHexA]
 mov ecx,64
.cmp:
 lodsb
 mov bl,[edi]
 cmp bl,'A'
 jb @f
 cmp bl,'Z'
 ja @f
 add bl,32
@@:
 cmp al,bl
 jne .bad
 inc edi
 loop .cmp
 mov eax,1
 ret
.bad:
 xor eax,eax
 ret
endp

; Ensure <gameDir>\libraries\moe\yushi\authlib-injector\authlib-injector.jar exists and is valid.
proc YggEnsureInjectorJar uses ebx esi edi
 locals
  dirW rw 1024
  dlPathW rw 1024
  resp dd ?
  respBytes dd ?
  ctx dd ?
  root dd ?
  dlUrl rb 512
  sha256 rb 80
  idx dd ?
  ok dd ?
 endl
 mov [ok],0
 mov [resp],0
 mov [ctx],0
 stdcall YggBuildInjectorPath
 stdcall YggCheckJarFile,yggInjectorPathW
 test eax,eax
 jnz .ready
 stdcall SetStatusA,yggMsgFetchInj
 invoke lstrcpyW,addr dirW,gameDir
 invoke lstrcatW,addr dirW,yggInjDirRelW
 stdcall EnsureDirectory,addr dirW
 test eax,eax
 jz .fail
 invoke lstrcpyW,addr dlPathW,yggInjectorPathW
 invoke lstrcatW,addr dlPathW,yggInjDlSuffixW
 mov [idx],0
.mirrorLoop:
 cmp [idx],2
 jae .fail
 stdcall YggCancelled
 test eax,eax
 jnz .cancel
 stdcall YggFreeText,[resp]
 mov [resp],0
 cmp [ctx],0
 je @f
 stdcall JsonFree,[ctx]
 mov [ctx],0
@@:
 mov eax,[idx]
 mov ebx,[yggInjMirrors+eax*4]
 stdcall YggHttpRequest,ebx,yggGetW,yggAcceptHeaderW,0,0,1,0,0,addr respBytes,65536
 test eax,eax
 jz .nextMirror
 mov [resp],eax
 cmp [yggHttpCode],200
 jne .nextMirror
 stdcall JsonParse,[resp]
 test eax,eax
 jz .nextMirror
 mov [ctx],eax
 stdcall JsonRoot,eax
 test eax,eax
 jz .nextMirror
 mov [root],eax
 stdcall YggReadString,[ctx],[root],yggKDownloadUrl,addr dlUrl,512
 test eax,eax
 jz .nextMirror
 stdcall YggValidateUrl,addr dlUrl
 test eax,eax
 jz .nextMirror
 stdcall JsonGet,[ctx],[root],yggKChecksums
 test eax,eax
 jz .nextMirror
 stdcall YggReadString,[ctx],eax,yggKSha256,addr sha256,80
 test eax,eax
 jz .nextMirror
 invoke DeleteFileW,addr dlPathW
 stdcall HttpDownload,addr dlUrl,addr dlPathW,0
 test eax,eax
 jz .nextMirror
 stdcall YggVerifySha256,addr dlPathW,addr sha256
 test eax,eax
 jz .badFile
 stdcall YggCheckJarFile,addr dlPathW
 test eax,eax
 jz .badFile
 invoke MoveFileExW,addr dlPathW,yggInjectorPathW,9
 test eax,eax
 jnz .ready
.badFile:
 invoke DeleteFileW,addr dlPathW
.nextMirror:
 inc [idx]
 jmp .mirrorLoop
.ready:
 mov [yggInjectorReady],1
 mov [ok],1
 jmp .done
.cancel:
 stdcall SetStatusA,yggMsgCancel
 jmp .done
.fail:
 stdcall SetStatusA,yggMsgInjFail
.done:
 cmp [ctx],0
 je @f
 stdcall JsonFree,[ctx]
@@:
 stdcall YggFreeText,[resp]
 mov eax,[ok]
 ret
endp

; ---- Third-party skin preview loader (called by SkinRefresh when onlineMode == 2) ----
proc YggLoadCurrentSkin uses ebx esi edi
 locals
  urlA rb 600
  skinUrl rb 512
  modelStr rb 32
  tempW rw 2048
  resp dd ?
  respBytes dd ?
  pngData dd ?
  pngBytes dd ?
  ctx dd ?
  root dd ?
  props dd ?
  cnt dd ?
  idx dd ?
  item dd ?
  pName rb 64
  ctx2 dd ?
  root2 dd ?
  skinObj dd ?
  w dd ?
  h dd ?
  model dd ?
  ok dd ?
 endl
 mov [resp],0
 mov [pngData],0
 mov [ctx],0
 mov [ctx2],0
 mov [model],0
 mov [ok],0
 stdcall SkClearCurrent
 cmp [yggReady],1
 jne .done
 cmp byte [yggApiRoot],0
 je .done
 cmp byte [yggProfileUuid],0
 je .done
 invoke lstrcpyA,addr urlA,yggApiRoot
 invoke lstrcatA,addr urlA,yggProfilePathA
 invoke lstrcatA,addr urlA,yggProfileUuid
 stdcall YggHttpRequest,addr urlA,yggGetW,yggAcceptHeaderW,0,0,1,0,0,addr respBytes,YGG_JSON_MAX
 test eax,eax
 jz .done
 mov [resp],eax
 cmp [yggHttpCode],200
 jne .done
 stdcall JsonParse,[resp]
 test eax,eax
 jz .done
 mov [ctx],eax
 stdcall JsonRoot,eax
 test eax,eax
 jz .done
 mov [root],eax
 stdcall JsonGet,[ctx],[root],yggKProperties
 test eax,eax
 jz .done
 mov [props],eax
 stdcall JsonCount,[ctx],eax
 mov [cnt],eax
 mov [idx],0
 mov byte [yggTexB64],0
.propLoop:
 mov eax,[idx]
 cmp eax,[cnt]
 jae .propDone
 stdcall JsonAt,[ctx],[props],eax
 test eax,eax
 jz .nextProp
 mov [item],eax
 stdcall YggReadString,[ctx],eax,yggKName,addr pName,64
 test eax,eax
 jz .nextProp
 invoke lstrcmpA,addr pName,yggKTextures
 test eax,eax
 jnz .nextProp
 stdcall YggReadString,[ctx],[item],yggKValue,yggTexB64,8192
 jmp .propDone
.nextProp:
 inc [idx]
 jmp .propLoop
.propDone:
 invoke lstrcpyA,skinNameA,yggProfileName
 invoke lstrcpyA,skinUuidA,yggProfileUuid
 mov [skinReady],1
 cmp byte [yggTexB64],0
 je .noSkinOk
 stdcall YggBase64Decode,yggTexB64,yggTexJson,8192
 cmp eax,2
 jl .done
 stdcall JsonParse,yggTexJson
 test eax,eax
 jz .done
 mov [ctx2],eax
 stdcall JsonRoot,eax
 test eax,eax
 jz .done
 mov [root2],eax
 stdcall JsonGet,[ctx2],[root2],yggKTextures
 test eax,eax
 jz .noSkinOk
 stdcall JsonGet,[ctx2],eax,yggKSkin
 test eax,eax
 jz .noSkinOk
 mov [skinObj],eax
 stdcall YggReadString,[ctx2],eax,yggKUrl,addr skinUrl,512
 test eax,eax
 jz .noSkinOk
 ; Optional slim model detection
 stdcall JsonGet,[ctx2],[skinObj],yggKMetadata
 test eax,eax
 jz .dlSkin
 stdcall YggReadString,[ctx2],eax,yggKModel,addr modelStr,32
 test eax,eax
 jz .dlSkin
 invoke lstrcmpiA,addr modelStr,yggKSlim
 test eax,eax
 jnz .dlSkin
 mov [model],1
.dlSkin:
 ; Upgrade legacy remote http:// texture URL to https:// before validation
 stdcall YggValidateUrl,addr skinUrl
 test eax,eax
 jnz .urlReady
 stdcall YggPrefixI,addr skinUrl,yggHttpPrefixA
 test eax,eax
 jz .done
 mov esi,eax
 invoke lstrcpyA,addr urlA,yggHttpsPrefixA
 invoke lstrcatA,addr urlA,esi
 stdcall YggValidateUrl,addr urlA
 test eax,eax
 jz .done
 invoke lstrcpyA,addr skinUrl,addr urlA
.urlReady:
 invoke lstrcpyA,skinUrlA,addr skinUrl
 mov eax,[model]
 mov [skinModel],eax
 stdcall YggHttpRequest,addr skinUrl,yggGetW,0,0,0,1,0,0,addr pngBytes,SK_PNG_MAX
 test eax,eax
 jz .done
 mov [pngData],eax
 cmp [yggHttpCode],200
 jne .done
 stdcall SkPngFile,[pngData],[pngBytes],addr tempW,addr w,addr h
 test eax,eax
 jz .done
 mov eax,[pngData]
 mov [skCurrentData],eax
 mov [pngData],0
 mov eax,[pngBytes]
 mov [skCurrentBytes],eax
 mov eax,[w]
 mov [skinCurrentWidth],eax
 mov eax,[h]
 mov [skinCurrentHeight],eax
 invoke lstrcpyW,skinCurrentPathW,addr tempW
 invoke lstrcpyW,skinPreviewPathW,addr tempW
 mov [skinCurrentReady],1
.noSkinOk:
 mov [ok],1
.done:
 stdcall FreeMem,[pngData]
 cmp [ctx2],0
 je @f
 stdcall JsonFree,[ctx2]
@@:
 cmp [ctx],0
 je @f
 stdcall JsonFree,[ctx]
@@:
 stdcall YggFreeText,[resp]
 mov eax,[ok]
 ret
endp
